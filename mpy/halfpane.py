"""UI that holds still: an adaptive UI kit for e-ink and small screens."""

from array import array

import _halfpane as _b

MONO, MONO_PAGES, GRAY2, BLACK_RED, RGB565, INK_BYTES, INDEX2, INDEX4 = range(8)
DARK, LIGHT, AMBER = range(3)
NEW, OLD, RED = range(3)
INK, MUTED, A, B, C, D = 1, 2, 4, 5, 6, 7
STATIC, SETTLE, LIVE = 1, 2, 3
NONE, CHANGED, COMMITTED = range(3)
IDLE, DREW, WAITING, REFRESHING = range(4)
NEXT, PREV, OK, BACK = range(4)
SQUARE, DIAMOND, PLUS, CROSS, TICK = range(5)
PIC_GRAY, PIC_565, PIC_1, PIC_CODES = range(4)
TEXT, READING, GRAPH, PICTURE, LAMP, TILT, BUTTON, SWITCH, SLIDER, PAIR, CHOICE, FIELD, GRID = range(13)
_PLAIN = (None, 0, 0, 0, 0, 0, None, None)


class _Box:
    def __init__(self, ui):
        self.ui = ui

    def __enter__(self):
        return self.ui

    def __exit__(self, *_):
        _b.act(self.ui._s, 6)


def _ints(data):
    if data is None or isinstance(data, array):
        return data
    return array("i", data)


def _marks(rows):
    out = array("i")
    for row in rows:
        out.extend(array("i", row))
    return out


class Picture:
    """Pixels for ``UI.image``. Add one to ``stamp`` when they change.

    ``PIC_GRAY`` has one byte per pixel and ``PIC_565`` two, high byte first. ``PIC_1`` and
    ``PIC_CODES``, which ``UI.dither`` and tools/image.py make, are shown dot for dot.
    """

    def __init__(self, pixels, width, height, format=PIC_565):
        self.pixels = pixels
        self.width = width
        self.height = height
        self.format = format
        self.stamp = 0


class UI:
    """One screen.

    ``device`` needs ``flush(x, y, w, h, pixels, plane)``. E-paper also needs
    ``refresh(x, y, w, h, full)`` and may have ``busy()``. For speech or a screen reader, add
    ``tell(said, id, kind, value, second, selected, editing, area)``. It is called for each widget on the
    screen, in order, while you draw. ``said`` is all of it in words, and a ``kind`` from ``BUTTON`` on is
    a control. Color screens get smooth letters
    when Halfpane is built into the firmware.

    Color e-paper refreshes as a whole and rests 180 seconds between refreshes. All e-paper refreshes
    once a day. ``full_only``, ``rest_ms`` and ``renew_ms`` change that, and a warning is printed when
    your settings may harm the panel.
    """

    def __init__(self, device, width, height, format=MONO, paper_is_one=False, bistable=False,
                 old_plane=False, zoom=1, partial_limit=20, settle_ms=400, full_every_ms=3600000,
                 live_every_ms=30000, memory=2048, rows=16, full_only=None, colors=DARK, icons=True,
                 smooth=None, rest_ms=None, renew_ms=86400000):
        per_row = {MONO: (width + 7) // 8, BLACK_RED: (width + 7) // 8, GRAY2: (width + 3) // 4,
                   INDEX2: (width + 3) // 4, INDEX4: (width + 1) // 2,
                   RGB565: width * 2}.get(format, width)
        self.event = NONE
        self._device = device
        self._s = bytearray(_b.size())
        self._mem = bytearray(memory)
        self._strip = bytearray(per_row * rows)
        self._view = memoryview(self._strip)
        self._flush = lambda x, y, w, h, n, plane: device.flush(x, y, w, h, self._view[:n], plane)
        self._refresh = None
        if hasattr(device, "refresh"):
            self._refresh = lambda x, y, w, h, mode: device.refresh(x, y, w, h, bool(mode))
        self._busy = getattr(device, "busy", None)
        slow = format in (BLACK_RED, INDEX2, INDEX4)
        full_only = slow if full_only is None else full_only
        if rest_ms is None:
            rest_ms = 180000 if bistable and (slow or full_only) else 0
        flags = int(paper_is_one) | int(bistable) << 1 | int(old_plane) << 2 | int(full_only) << 3
        panel = (width, height, format, flags, zoom, partial_limit, settle_ms, full_every_ms, live_every_ms,
                 rest_ms, renew_ms, colors)
        self._tell = getattr(device, "tell", None)
        risks = _b.init(self._s, panel, self._mem, self._strip, self._flush, self._refresh, self._busy,
                        self._tell)
        for bit, about in ((1, "this panel should rest 180 seconds between refreshes (rest_ms)"),
                           (2, "e-paper should refresh at least once a day (renew_ms)"),
                           (4, "ghosts are never cleared, or this panel should only refresh as a whole (full_only)")):
            if risks & bit:
                print("halfpane: check your panel's data sheet,", about)
        self._fonts = []
        self._drawn = []
        self._drawing = []
        if icons:
            _b.font(self._s, None)
        if smooth or (smooth is None and format == RGB565):
            _b.font(self._s, True)

    def font(self, data):
        """Add a font made by tools/font.py. Up to four fit, counting the icons."""
        if not _b.font(self._s, data):
            raise ValueError("not a font, or no room for it")
        self._fonts.append(data)

    def rtl(self, on=True):
        """Lay the screen out from right to left. Numbers, graphs and dials keep their direction."""
        _b.act(self._s, 9, int(on))

    def pick(self, id):
        """Select a control by the ``id`` that the device's ``tell`` was given."""
        _b.act(self._s, 10, id)

    def begin(self, now_ms):
        _b.begin(self._s, now_ms & 0x3FFFFFFF)

    def end(self):
        result = _b.end(self._s)
        if result != REFRESHING and (self._drawn or self._drawing):
            self._drawn = self._drawing
        if self._drawing:
            self._drawing = []
        if result == 4:
            raise MemoryError("not enough memory for this screen")
        if result == 5:
            raise ValueError("widgets do not match cells")
        return result

    def wake_ms(self):
        """Milliseconds until the next frame is needed, or -1 if only input matters."""
        return _b.wake(self._s)

    def key(self, key):
        _b.act(self._s, 0, key)

    def turn(self, steps):
        _b.act(self._s, 1, steps)

    def button(self, down, now_ms):
        _b.act(self._s, 2, int(down), now_ms & 0x3FFFFFFF)

    def touch(self, x, y, down):
        _b.act(self._s, 3, x, y, int(down))

    def type(self, character):
        """A key from a real keyboard for the ``input`` in use: ASCII, 8 to delete or 13 to finish."""
        _b.act(self._s, 8, character)

    def invalidate(self):
        _b.act(self._s, 4)

    def rows(self, sizes):
        """A count, or a list: positive shares space, negative is pixels."""
        _b.split(self._s, False, (1,) * sizes if isinstance(sizes, int) else sizes)
        return _Box(self)

    def cols(self, sizes):
        """A count, or a list: positive shares space, negative is pixels."""
        _b.split(self._s, True, (1,) * sizes if isinstance(sizes, int) else sizes)
        return _Box(self)

    def auto(self, n, min_w, min_h):
        _b.act(self._s, 5, n, min_w, min_h)
        return _Box(self)

    def group(self, title):
        _b.widget(self._s, 0, title, _PLAIN)
        return _Box(self)

    def skip(self):
        _b.act(self._s, 7)

    def peek(self):
        return _b.peek(self._s)

    def _w(self, kind, label, opt, *args):
        if opt:
            known = ("unit", "decimals", "ink", "motion", "max_parts", "step", "peak", "history")
            for name in opt:
                if name not in known:
                    raise TypeError("unknown option " + name)
            get = opt.get
            packed = (get("unit"), get("decimals", 0), get("ink", 0), get("motion", 0),
                      get("max_parts", 0), get("step", 0), get("peak"), _ints(get("history")))
        else:
            packed = _PLAIN
        out = _b.widget(self._s, kind, label, packed, *args)
        self.event = out[0]
        return out

    def label(self, text, **opt):
        self._w(1, text, opt)

    def title(self, text, **opt):
        self._w(2, text, opt)

    def icon(self, icon, label=None, **opt):
        self._w(17, label, opt, icon)

    def status(self, title, badges, **opt):
        """``badges`` sit on the right. The last one is the last to go when space runs out."""
        self._w(18, title, opt, badges)

    def steps(self, label, bits, n, now=-1, **opt):
        """A row of up to 30 steps held as bits."""
        return self._w(19, label, opt, bits, n, now)[1]

    def image(self, label, picture, fill=False, **opt):
        """A picture, dithered for the panel. ``fill`` crops it to fill the space."""
        p = picture
        self._drawing.append(p.pixels)
        self._w(32, label, opt, p.pixels, p.width, p.height, p.format | int(fill) << 3, p.stamp & 0xFFFF)

    def dither(self, picture, width, height):
        """Prepare a picture for this panel, for a space of this size.

        It looks better than what ``image`` does by itself. RGB565 panels do not need it, so there
        the same picture is returned.
        """
        p = picture
        pixels = bytearray((width + 1) // 2 * height)
        work = bytearray((width + 2) * 12)
        size = _b.dither(self._s, p.pixels, p.width, p.height, p.format, (width, height, pixels, work))
        return Picture(pixels, size[0], size[1], PIC_CODES) if size else p

    def horizon(self, label, pitch, roll, **opt):
        """An artificial horizon, in degrees. Nose up and right wing down are positive."""
        self._w(33, label, opt, pitch, roll)

    def tape(self, label, value, lo, hi, **opt):
        """A tape that slides past a number. ``step`` is the distance between numbers."""
        self._w(34, label, opt, value, lo, hi)

    def compass(self, label, heading, bug=-1, **opt):
        """A compass card. ``bug`` marks a bearing."""
        self._w(35, label, opt, heading, bug)

    def waterfall(self, label, data, newest, **opt):
        """Rows of readings from 0 to 255 as shades, newest at the top.

        ``data`` is a ``PIC_GRAY`` picture with one row for each moment, and ``newest`` is the row
        written last. Going down the screen, it reads backwards from there and wraps.
        """
        self._drawing.append(data.pixels)
        self._w(36, label, opt, data.pixels, data.width, data.height, newest)

    def trail(self, label, path, **opt):
        """Where something has been: the last 64 of (x, y, mark, ink), from oldest to newest."""
        self._w(37, label, opt, _marks(path[-64:]))

    def callout(self, x, y, rows, **opt):
        """A small box of (name, value) rows that points at a spot on the widget drawn just before.

        It takes no cell. ``x`` and ``y`` go from -100 to 100.
        """
        self._w(38, None, opt, x, y, [r[0] for r in rows], [r[1] for r in rows])

    def input(self, label, text, limit=32, **opt):
        """Text the user can edit, up to ``limit`` bytes long. Returns the text.

        OK or a touch opens a keyboard. ``event`` is COMMITTED when the user has finished.
        """
        old = text.encode()[:limit]
        buffer = bytearray(limit + 1)
        buffer[:len(old)] = old
        if not self._w(39, label, opt, buffer)[0]:
            return text
        return bytes(buffer).split(b"\0", 1)[0].decode()

    def art(self, label, art, frame=0, **opt):
        """A drawing from halfpane_art, or your own (bits, width, height, frames), one bit per pixel."""
        self._drawing.append(art[0])
        self._w(46, label, opt, art[0], art[1], art[2], art[3], frame)

    def qr(self, label, text, **opt):
        """A QR code for up to 134 bytes. False if the text is too long or the cell too small."""
        return bool(self._w(47, label, opt, text)[1])

    def plate(self, label, big, note=None, **opt):
        """What is being edited: ``big`` in a solid block, with a name and a note beside it."""
        self._w(40, label, opt, big, note)

    def levels(self, label, values, lo, hi, names=None, at=-1, **opt):
        """Up to 32 upright meters side by side. ``at`` marks one of them."""
        self._w(41, label, opt, _ints(values), names, lo, hi, at)

    def curve(self, label, data, lo, hi, **opt):
        """A curve on a dotted grid with a fixed range, such as a filter or a heating plan."""
        self._w(42, label, opt, _ints(data), lo, hi)

    def vu(self, label, value, lo, hi, **opt):
        """A needle meter."""
        self._w(43, label, opt, value, lo, hi)

    def wave(self, label, data, start, end, **opt):
        """A recording as a waveform. The part from ``start`` up to ``end`` is solid, the rest is faint."""
        self._w(44, label, opt, _ints(data), start, end)

    def hints(self, names, values=None, **opt):
        """What the real knobs beside the screen do now. ``values`` go from 0 to 100."""
        self._w(45, None, opt, names, _ints(values))

    def balance(self, label, value, lo, hi, low="L", high="R", **opt):
        """A value with a middle, such as pan."""
        return self._w(48, label, opt, value, lo, hi, low, high)[1]

    def ruler(self, label, value, lo, hi, **opt):
        """A tall ruler with a tag that carries the number."""
        return self._w(49, label, opt, value, lo, hi)[1]

    def value(self, label, value, **opt):
        self._w(3, label, opt, value)

    def meter(self, label, value, lo, hi, **opt):
        self._w(4, label, opt, value, lo, hi)

    def scale(self, label, value, lo, hi, **opt):
        self._w(5, label, opt, value, lo, hi)

    def spark(self, label, data, **opt):
        self._w(6, label, opt, _ints(data))

    def lamp(self, label, on, **opt):
        self._w(7, label, opt, int(on))

    def gauge(self, label, value, lo, hi, **opt):
        self._w(20, label, opt, value, lo, hi)

    def bars(self, label, data, lo, hi, **opt):
        self._w(21, label, opt, _ints(data), lo, hi)

    def time(self, label, seconds, **opt):
        """A clock or a countdown, from seconds."""
        self._w(22, label, opt, seconds)

    def change(self, label, value, before, **opt):
        self._w(23, label, opt, value, before)

    def count(self, label, value, of, **opt):
        self._w(24, label, opt, value, of)

    def table(self, rows, **opt):
        """``rows`` is a list of (name, value) strings, at most 32."""
        self._w(25, None, opt, [r[0] for r in rows], [r[1] for r in rows])

    def log(self, lines, **opt):
        """The last lines that fit, newest at the bottom."""
        self._w(26, None, opt, lines[-32:])

    def notice(self, icon, text, **opt):
        self._w(27, text, opt, icon)

    def keys(self, label, low, n, down, **opt):
        """Piano keys from note ``low``, where 0 is a C. Bit 0 of ``down`` is the first key."""
        self._w(28, label, opt, low, n, down)

    def list(self, label, index, names, **opt):
        return self._w(29, label, opt, index, names)[1]

    def pads(self, label, names, across, **opt):
        """Buttons in a grid. Returns the one that was hit, or -1."""
        return self._w(30, label, opt, names, across)[1]

    def range(self, label, start, end, lo, hi, **opt):
        return self._w(31, label, opt, start, end, lo, hi)[1:]

    def press(self, label, **opt):
        return self._w(8, label, opt)[0] == COMMITTED

    def switch(self, label, on, **opt):
        return bool(self._w(9, label, opt, int(on))[1])

    def select(self, label, index, names, **opt):
        return self._w(10, label, opt, index, names)[1]

    def fader(self, label, value, lo, hi, **opt):
        return self._w(11, label, opt, value, lo, hi)[1]

    def knob(self, label, value, lo, hi, **opt):
        return self._w(12, label, opt, value, lo, hi)[1]

    def stepper(self, label, value, lo, hi, **opt):
        return self._w(13, label, opt, value, lo, hi)[1]

    def xy(self, label, x, y, lo, hi, **opt):
        return self._w(14, label, opt, x, y, lo, hi)[1:]

    def scope(self, label, blips, sweep=-1, **opt):
        """``blips`` is a list of (x, y, mark, ink), at most 64."""
        self._w(15, label, opt, _marks(blips), sweep)

    def timeline(self, lanes, events, start, end, now, **opt):
        """``events`` is a list of (at, lane, mark, ink), at most 32."""
        self._w(16, None, opt, lanes, _marks(events), start, end, now)
