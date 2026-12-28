"""pyserial driver for ch340:// so boards work on Macs without a CH340K kernel driver."""

import os
import threading
import time

import serial
import usb1
from serial.serialutil import PortNotOpenError, SerialBase, SerialException, to_bytes

VENDOR = 0x1A86
PRODUCTS = (0x7522, 0x7523, 0x5523)
CLOCK = 48_000_000
QUEUED = 64
PACKET = 32
SWAPPED = os.environ.get("CH340_SWAPPED") == "1"


def divisor(speed):
    def clock_div(ps, fact):
        return 1 << (12 - 3 * ps - fact)

    fact = 1
    for ps in (3, 2, 1, 0):
        if speed > round(CLOCK / (clock_div(ps, 1) * 512)):
            break
    div = CLOCK // (clock_div(ps, fact) * speed)
    clk = clock_div(ps, fact)
    if div < 9 or div > 255:
        div //= 2
        clk *= 2
        fact = 0
    if div < 2:
        raise ValueError(f"unsupported speed {speed}")
    if 16 * CLOCK // (clk * div) - 16 * speed >= 16 * speed - 16 * CLOCK // (clk * (div + 1)):
        div += 1
    if fact and div % 2 == 0:
        div //= 2
        fact = 0
    return (0x100 - div) << 8 | fact << 2 | ps


class Serial(SerialBase):
    BAUDRATES = SerialBase.BAUDRATES + (460800, 921600, 1500000, 2000000)

    def open(self):
        if self.is_open:
            raise SerialException("already open")
        self._usb = usb1.USBContext()
        self._usb.open()
        self._dev = next(
            (d.open() for d in self._usb.getDeviceIterator(skip_on_error=True)
             if d.getVendorID() == VENDOR and d.getProductID() in PRODUCTS), None)
        if self._dev is None:
            self._usb.close()
            raise SerialException("no CH340 board found")
        self._dev.claimInterface(0)
        self._buffer = bytearray()
        self._ready = threading.Condition()
        self._dev.controlRead(0xC0, 0x5F, 0, 0, 2, timeout=1000)
        self._out(0xA1, 0, 0)
        self._reconfigure_port()
        self.is_open = True
        self._lines()
        self._run = True
        self._reads = [self._dev.getTransfer() for _ in range(QUEUED)]
        for t in self._reads:
            t.setBulk(0x82, PACKET, callback=self._received)
            t.submit()
        self._thread = threading.Thread(target=self._pump, daemon=True)
        self._thread.start()

    def _out(self, request, value, index):
        self._dev.controlWrite(0x40, request, value, index, b"", timeout=1000)

    def _reconfigure_port(self):
        self._out(0x9A, 0x1312, divisor(self._baudrate) | 0x80)
        self._out(0x9A, 0x2518, 0xC3)

    def _lines(self):
        dtr, rts = (0x40, 0x20) if SWAPPED else (0x20, 0x40)
        self._out(0xA4, ~(dtr * bool(self._dtr_state) | rts * bool(self._rts_state)) & 0xFFFF, 0)

    def set_lines(self, dtr, rts):
        self._dtr_state, self._rts_state = dtr, rts
        self._lines()

    _update_dtr_state = _update_rts_state = lambda self: self._lines()

    def _update_break_state(self):
        pass

    def _received(self, transfer):
        if transfer.getStatus() == usb1.TRANSFER_COMPLETED:
            with self._ready:
                self._buffer += transfer.getBuffer()[: transfer.getActualLength()]
                self._ready.notify_all()
            if self._run:
                transfer.submit()

    def _pump(self):
        while self._run or any(t.isSubmitted() for t in self._reads):
            self._usb.handleEventsTimeout(0.05)

    def close(self):
        if not self.is_open:
            return
        self.is_open = self._run = False
        for t in self._reads:
            if t.isSubmitted():
                try:
                    t.cancel()
                except usb1.USBErrorNotFound:
                    pass
        self._thread.join(2)
        self._dev.releaseInterface(0)
        self._dev.close()
        self._usb.close()

    @property
    def in_waiting(self):
        return len(self._buffer)

    def read(self, size=1):
        if not self.is_open:
            raise PortNotOpenError()
        end = None if self._timeout is None else time.monotonic() + self._timeout
        with self._ready:
            while len(self._buffer) < size:
                left = None if end is None else end - time.monotonic()
                if left is not None and left <= 0:
                    break
                self._ready.wait(left)
            out = bytes(self._buffer[:size])
            del self._buffer[:size]
        return out

    def write(self, data):
        data = to_bytes(data)
        self._dev.bulkWrite(0x02, data, timeout=5000)
        return len(data)

    def flush(self):
        pass

    def reset_input_buffer(self):
        with self._ready:
            self._buffer.clear()

    def reset_output_buffer(self):
        pass


def serial_class_for_url(url):
    return url, Serial


serial.protocol_handler_packages.append(__package__ or "ch340")
