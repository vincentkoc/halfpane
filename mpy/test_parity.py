import sys

sys.path.insert(0, "mpy")
import bistable


class Hash:
    def __init__(self):
        self.value = 2166136261

    def flush(self, x, y, w, h, pixels, plane):
        for b in pixels:
            self.value = (self.value ^ b) * 16777619 & 0xFFFFFFFF


device = Hash()
ui = bistable.UI(device, 296, 128)
ui.begin(0)
with ui.rows(2):
    with ui.cols(3):
        ui.meter("GAIN", 70, 0, 100)
        assert ui.knob("PAN", 25, 0, 100) == 25
        ui.value("TEMP", 215, decimals=1, unit="\u00b0C")
    with ui.auto(4, 60, 20):
        assert ui.switch("FAN", True) is True
        assert ui.select("MODE", 1, ("A", "B", "C")) == 1
        assert ui.fader("MIX", 40, 0, 100) == 40
        ui.lamp("LINK", True)
assert ui.end() == bistable.DREW
want = open("test/parity.txt").read().strip()
got = "%08x" % device.value
assert got == want, (got, want)

level = 40
for key in (None, bistable.NEXT, bistable.OK, bistable.NEXT, bistable.OK):
    if key is not None:
        ui.key(key)
    ui.begin(0)
    with ui.rows((2, 1)):
        level = ui.fader("MIX", level, 0, 100)
        event = ui.event
        with ui.cols(4):
            ui.spark("S", (1, 5, 2, 9), history=None)
            ui.scope("R", ((10, 20, bistable.PLUS, bistable.INK),), 30)
            ui.timeline(("X", "Y"), ((3, 1, bistable.TICK, bistable.A),), 0, 9, 4)
            assert ui.xy("P", 1, 2, 0, 9) == (1, 2)
    ui.end()
assert level == 41 and event == bistable.COMMITTED

try:
    ui.begin(0)
    ui.value("A", 1)
    ui.value("B", 2)
    ui.end()
    raise SystemExit("a layout mistake was hidden")
except ValueError:
    pass
print("ok micropython", got)

ui = bistable.UI(Hash(), 160, 80, format=bistable.RGB565, colors=bistable.LIGHT)
import bistable_icons as icons

ui.begin(0)
with ui.rows((-9, 1, 1)):
    ui.status("KITCHEN", ("09:41", icons.WIFI_3, icons.BATTERY_2))
    ui.icon(icons.SUN, "SUNNY", ink=bistable.B)
    assert ui.steps("KCK", 0x11, 16, 3) == 0x11
assert ui.end() == bistable.DREW
print("ok micropython icons")

ui = bistable.UI(Hash(), 320, 240, format=bistable.RGB565, memory=4096, rows=4)
ui.begin(0)
with ui.auto(12, 70, 40):
    ui.gauge("CPU", 40, 0, 100)
    ui.bars("BANDS", (1, 5, 3, 9), 0, 10)
    ui.time("LEFT", 75)
    ui.change("TEMP", 21, 19)
    ui.count("STEPS", 700, 1000)
    ui.table((("IP", "10.0.0.2"), ("UP", "3 D")))
    ui.log(("BOOT", "READY"))
    ui.notice(icons.ALERT, "DOOR OPEN")
    ui.keys("KEYS", 0, 12, 0x91)
    assert ui.list("MODE", 1, ("A", "B", "C")) == 1
    assert ui.pads("PADS", ("1", "2", "3", "4"), 2) == -1
    assert ui.range("LOOP", 20, 80, 0, 100) == (20, 80)
assert ui.end() == bistable.DREW
print("ok micropython widgets")

import gc

ui = bistable.UI(Hash(), 320, 240, memory=4096)
photo = bistable.Picture(bytes(range(200)) * 6, 40, 30, bistable.PIC_GRAY)
ready = ui.dither(photo, 100, 60)
assert (ready.width, ready.height, ready.format) == (80, 60, bistable.PIC_CODES)
for now, want in enumerate((bistable.DREW, bistable.IDLE, bistable.DREW)):
    photo.stamp = now // 2
    ui.begin(now)
    with ui.auto(5, 90, 90):
        ui.image("LIVE", photo, fill=True)
        ui.image(None, ready)
        ui.horizon(None, 5, -12)
        ui.tape("ALT", 2480, 0, 9000, step=100)
        ui.compass("HDG", 42, 90)
    gc.collect()
    assert ui.end() == want
try:
    ui.begin(9)
    ui.image(None, bistable.Picture(b"abc", 40, 30))
    raise SystemExit("a short picture was accepted")
except ValueError:
    pass
color = bistable.UI(Hash(), 320, 240, format=bistable.RGB565)
assert color.dither(photo, 100, 60) is photo
print("ok micropython pictures")

ui = bistable.UI(Hash(), 320, 240, memory=4096)
band = bistable.Picture(bytearray(32 * 8), 32, 8, bistable.PIC_GRAY)
name = "ab"
for now, want in enumerate((bistable.DREW, bistable.DREW, bistable.WAITING)):
    if now == 1:
        band.pixels[33] = 255
        ui.touch(20, 180, True)
        ui.touch(20, 180, False)
    if now == 2:
        for c in b"cd\x08d\r":
            ui.type(c)
    ui.begin(now)
    with ui.rows(2):
        with ui.cols(2):
            ui.waterfall("BAND", band, 3)
            ui.callout(0, 0, (("HZ", "440"),))
            ui.trail(None, ((-50, -50, 0, 0), (0, 20, 0, 0), (60, 40, bistable.DIAMOND, bistable.D)))
        name = ui.input("NAME", name, 3)
        event = ui.event
    assert ui.end() == want
assert name == "abd" and event == bistable.COMMITTED, name
print("ok micropython text")

import bistable_art as art

ui = bistable.UI(Hash(), 320, 240, memory=8192)
square = (b"\xf0\x90\x90\xf0\x00\x60\x60\x00", 4, 4, 2)
for now, want in enumerate((bistable.DREW, bistable.IDLE, bistable.DREW)):
    ui.begin(now)
    with ui.auto(12, 70, 50):
        ui.plate("TR", "4", "ST")
        ui.levels("OUT", (40, 70, 90), 0, 100, names=("L", "R"), at=1)
        ui.levels(None, (40, 70, 90), 0, 100)
        ui.curve("EQ", (0, 5, 9, 9), 0, 10)
        ui.vu("COMP", 40, 0, 100)
        ui.wave("TRIM", (1, 9, 4, 7, 2), 1, 3)
        ui.hints(("HIGH", "MID"))
        ui.hints(("HIGH", "MID"), (80, 20))
        ui.art("BEAT", art.METRONOME, now // 2)
        ui.art(None, square, now // 2)
        assert ui.balance("PAN", -14, -50, 50) == -14
        assert ui.ruler("SEND", 60, 0, 100) == 60
    gc.collect()
    assert ui.end() == want
ui.begin(9)
assert ui.qr(None, "WIFI:T:WPA;S:Bench;P:tea;;")
ui.end()
ui.begin(10)
assert not ui.qr(None, "x" * 135)
ui.end()
try:
    ui.begin(11)
    ui.art(None, (b"abc", 4, 4, 1))
    raise SystemExit("a short drawing was accepted")
except ValueError:
    pass
print("ok micropython studio")

import bistable_hebrew


class Listener(Hash):
    def tell(self, said, id, kind, value, second, selected, editing, area):
        self.heard.append((said, id, kind >= bistable.BUTTON, selected))


for rtl in (False, True):
    device = Listener()
    ui = bistable.UI(device, 128, 64, bistable.MONO_PAGES)
    ui.font(bistable_hebrew.FONT)
    ui.rtl(rtl)
    for step in range(2):
        device.heard = []
        ui.begin(step)
        with ui.rows(3):
            ui.value("\u05d0", 7)
            ui.fader("MIX", 40, 0, 100)
            ui.switch("FAN", True)
        ui.end()
        assert [w[0] for w in device.heard] == ["\u05d0, 7", "MIX, 40", "FAN, ON"], device.heard
        assert [w[2:] for w in device.heard] == [(False, False), (True, False), (True, step == 1)], device.heard
        ui.pick(device.heard[2][1])
print("ok micropython listening")
