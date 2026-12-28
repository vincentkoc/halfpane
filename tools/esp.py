# /// script
# requires-python = ">=3.10"
# dependencies = ["esptool>=5,<6", "pyusb"]
# ///
"""esptool for CH340K boards that macOS gives no serial port. Takes the same arguments as esptool."""

import sys
from pathlib import Path

import usb.backend.libusb1

sys.path.insert(0, str(Path(__file__).parent))
usb.backend.libusb1.get_backend(find_library=lambda _: "/opt/homebrew/lib/libusb-1.0.dylib")

import ch340.protocol_ch340  # noqa: E402,F401
import esp_pylib.serial_reset  # noqa: E402
import esptool  # noqa: E402

esp_pylib.serial_reset.set_dtr_rts = lambda port, dtr, rts: port.set_lines(dtr, rts)
esptool.main(["--port", "ch340://board", *sys.argv[1:]])
