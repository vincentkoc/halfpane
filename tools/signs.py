"""Shapes for the smooth icons, on a grid 16 wide and 14 high."""

from math import cos, pi, sin

from PIL import Image, ImageDraw

W, H, LINE = 16, 14, 1.5


class Sign:
    def __init__(self, fine):
        self.k = fine
        self.image = Image.new("L", (W * fine, H * fine))
        self.pen = ImageDraw.Draw(self.image)

    def dot(self, x, y, r, on=1):
        k = self.k
        self.pen.ellipse([(x - r) * k, (y - r) * k, (x + r) * k, (y + r) * k], fill=255 * on)

    def path(self, points, width=LINE, on=1):
        k = self.k
        for (ax, ay), (bx, by) in zip(points, points[1:]):
            steps = max(int(max(abs(bx - ax), abs(by - ay)) * 8), 1)
            for i in range(steps + 1):
                t = i / steps
                self.dot(ax + (bx - ax) * t, ay + (by - ay) * t, width / 2, on)
        return k

    def arc(self, x, y, r, start, end, width=LINE, on=1):
        n = 48
        self.path([(x + r * cos(pi * (start + (end - start) * i / n) / 180), y + r * sin(pi * (start + (end - start) * i / n) / 180)) for i in range(n + 1)], width, on)

    def shape(self, points, on=1, round=0.6):
        self.pen.polygon([(x * self.k, y * self.k) for x, y in points], fill=255 * on)
        if round:
            self.path([*points, points[0]], round, on)

    def bar(self, x0, y0, x1, y1, r=0.8, on=1):
        k = self.k
        self.pen.rounded_rectangle([x0 * k, y0 * k, x1 * k, y1 * k], r * k, fill=255 * on)


def wifi(s, bars):
    s.dot(8, 11.3, 1.3)
    for i, r in enumerate((4.6, 7.9)):
        if bars > i + 1:
            s.arc(8, 11.6, r, 225, 315, 1.6)


def battery(s, cells, full=False):
    s.bar(0.9, 3, 13.4, 11, 1.8)
    s.bar(2.2, 4.3, 12.1, 9.7, 0.8, 0)
    s.bar(13.9, 5.4, 15.2, 8.6, 0.6)
    if full:
        s.bar(3.2, 5.3, 11.1, 8.7, 0.4)
    for i in range(cells):
        s.bar(3.2 + i * 2.8, 5.3, 5.3 + i * 2.8, 8.7, 0.3)


def cloud(s, y=0):
    s.dot(4.3, 8.6 + y, 2.9)
    s.dot(8.4, 6.2 + y, 4)
    s.dot(12.2, 8.7 + y, 2.8)
    s.bar(4, 8.4 + y, 12.4, 11.5 + y, 0.4)


def speaker(s):
    s.shape([(1.6, 5), (4, 5), (7.2, 2.2), (7.2, 11.8), (4, 9), (1.6, 9)])


def lock(s, shut):
    s.bar(2.9, 6.3, 13.1, 13, 1.3)
    s.path([(5, 7), (5, 4.6)])
    s.arc(8, 4.4, 3, 180, 360 if shut else 335)
    if shut:
        s.path([(11, 7), (11, 4.6)])
    s.dot(8, 9, 1.1, 0)
    s.path([(8, 9), (8, 10.8)], 1, 0)


def arrow(s, dx, dy):
    tip = (8 + dx * 5.2, 7 + dy * 5.2)
    s.path([(8 - dx * 5, 7 - dy * 5), tip], 1.9)
    s.path([(tip[0] - dx * 4 + dy * 4, tip[1] - dy * 4 + dx * 4), tip, (tip[0] - dx * 4 - dy * 4, tip[1] - dy * 4 - dx * 4)], 1.9)


def wifi_off(s):
    wifi(s, 3)
    s.path([(2.6, 1.6), (13.6, 12.8)], 3.6, 0)
    s.path([(3, 1.6), (13.6, 12.6)], 1.6)


def charging(s):
    battery(s, 0)
    s.shape([(8.6, 2), (4.8, 7.6), (7.3, 7.6), (6.2, 12), (10.2, 6.2), (7.7, 6.2)], 0, 2.4)
    s.shape([(8.6, 2), (4.8, 7.6), (7.3, 7.6), (6.2, 12), (10.2, 6.2), (7.7, 6.2)])


def power(s):
    s.shape([(9.6, 1), (3.6, 7.9), (7.2, 7.9), (6, 13), (12.4, 5.8), (8.6, 5.8)])


def plug(s):
    s.path([(5.6, 1.4), (5.6, 4.6)], 1.7)
    s.path([(10.4, 1.4), (10.4, 4.6)], 1.7)
    s.bar(3, 4.6, 13, 7.4, 0.7)
    s.pen.pieslice([3.4 * s.k, 2.2 * s.k, 12.6 * s.k, 11.4 * s.k], 0, 180, fill=255)
    s.path([(8, 10), (8, 12.8)], 1.8)


def sun(s):
    s.dot(8, 7, 3)
    for i in range(8):
        a = i * pi / 4
        s.path([(8 + 4.7 * cos(a), 7 + 4.7 * sin(a)), (8 + 5.9 * cos(a), 7 + 5.9 * sin(a))], 1.5)


def moon(s):
    s.dot(7.6, 7.2, 5.8)
    s.dot(10.6, 4.9, 4.9, 0)


def rain(s):
    s.dot(4.4, 6, 2.5)
    s.dot(8.4, 4.5, 3.6)
    s.dot(12.1, 6.1, 2.4)
    s.bar(4.1, 5.9, 12.3, 8.5, 0.4)
    for x in (4.6, 8, 11.4):
        s.path([(x + 0.4, 10.7), (x - 0.5, 12.7)], 1.4)


def snow(s):
    for i in range(3):
        a = i * pi / 3 + pi / 2
        x, y = 5.7 * cos(a), 5.7 * sin(a)
        s.path([(8 - x, 7 - y), (8 + x, 7 + y)], 1.4)
        for side in (1, -1):
            bx, by = 8 + side * x * 0.58, 7 + side * y * 0.58
            for turn in (0.75, -0.75):
                b = a + (pi if side < 0 else 0) + turn
                s.path([(bx, by), (bx + 2 * cos(b), by + 2 * sin(b))], 1.2)


def temperature(s):
    s.path([(7, 3), (7, 10)], 4.4)
    s.dot(7, 10.4, 3.1)
    s.path([(7, 3), (7, 8)], 1.7, 0)
    s.path([(7, 5.6), (7, 10)], 1)
    for y in (3, 5.2, 7.4):
        s.path([(11, y), (12.6, y)], 1.2)


def water(s):
    s.dot(8, 8.8, 4.2)
    s.shape([(8, 1), (4.2, 7.2), (11.8, 7.2)])
    s.arc(8, 8.8, 2.4, 60, 120, 1.1, 0)


def fan(s):
    for i in range(3):
        a = i * 2 * pi / 3 - pi / 2
        s.dot(8 + 3.2 * cos(a), 7.3 + 3.2 * sin(a), 2.5)
        s.dot(8 + 3.9 * cos(a + 0.45), 7.3 + 3.9 * sin(a + 0.45), 1.8)
    s.dot(8, 7.3, 1.9)
    s.dot(8, 7.3, 1, 0)


def heat(s):
    s.dot(8, 9, 4.3)
    s.shape([(7.6, 0.9), (10.4, 4.2), (12.2, 7.8), (4, 8), (4.4, 5.2), (5.7, 6)], 1, 0.8)
    s.dot(8, 10.6, 1.7, 0)
    s.shape([(8.2, 7.2), (9.5, 10), (6.5, 10)], 0)


def light(s):
    s.dot(8, 5.2, 4.3)
    s.bar(6, 8, 10, 10, 0.4)
    s.path([(6.6, 11.3), (9.4, 11.3)], 1.1)
    s.path([(7.4, 13), (8.6, 13)], 1.1)


def home(s):
    s.shape([(8, 1.3), (1.6, 7.2), (14.4, 7.2)], 1, 1)
    s.bar(3.6, 6.6, 12.4, 12.9, 0.7)
    s.bar(6.7, 8.8, 9.3, 13.4, 0.5, 0)


def settings(s):
    s.dot(8, 7, 4.5)
    for i in range(8):
        a = i * pi / 4
        s.path([(8 + 4 * cos(a), 7 + 4 * sin(a)), (8 + 5.4 * cos(a), 7 + 5.4 * sin(a))], 2)
    s.dot(8, 7, 2.1, 0)


def bell(s):
    s.dot(8, 5.6, 3.9)
    s.shape([(4.1, 5.6), (11.9, 5.6), (12.3, 9), (13.6, 10.4), (2.4, 10.4), (3.7, 9)])
    s.path([(8, 1.3), (8, 3)], 1.5)
    s.arc(8, 11.3, 1.3, 0, 180, 1.2)


def alert(s):
    s.shape([(8, 1.8), (1.9, 12.2), (14.1, 12.2)], 1, 1.4)
    s.path([(8, 5.4), (8, 8.2)], 1.5, 0)
    s.dot(8, 10.6, 0.85, 0)


def volume(s):
    speaker(s)
    s.arc(7.4, 7, 2.9, -48, 48)
    s.arc(7.4, 7, 5.9, -48, 48)


def mute(s):
    speaker(s)
    s.path([(10, 4.8), (14.2, 9.2)], 1.6)
    s.path([(14.2, 4.8), (10, 9.2)], 1.6)


def mic(s):
    s.path([(8, 3.2), (8, 6.4)], 4.6)
    s.arc(8, 6.4, 4.3, 0, 180, 1.4)
    s.path([(8, 10.7), (8, 12.7)], 1.4)
    s.path([(5.6, 13), (10.4, 13)], 1.3)


def skip(s, way):
    x = lambda v: v if way > 0 else 16 - v
    s.shape([(x(2.6), 1.9), (x(10), 7), (x(2.6), 12.1)], 1, 1)
    s.path([(x(12.4), 2.3), (x(12.4), 11.7)], 2)


def clock(s):
    s.dot(8, 7, 6.2)
    s.dot(8, 7, 4.8, 0)
    s.path([(8, 4), (8, 7.2), (10.2, 8.4)], 1.4)


def calendar(s):
    s.bar(2, 2.4, 14, 13, 1.5)
    s.bar(3.4, 5.6, 12.6, 11.6, 0.5, 0)
    s.path([(5, 1.2), (5, 3)], 1.5)
    s.path([(11, 1.2), (11, 3)], 1.5)
    for x in (5.4, 8, 10.6):
        for y in (7.2, 9.9):
            s.dot(x, y, 0.75)


def heart(s):
    s.dot(5, 4.8, 3.3)
    s.dot(11, 4.8, 3.3)
    s.shape([(2.4, 6.6), (5, 4), (8, 4.6), (11, 4), (13.6, 6.6), (8, 12.4)], 1, 0.8)


def person(s):
    s.dot(8, 4, 2.9)
    s.pen.pieslice([2.4 * s.k, 8 * s.k, 13.6 * s.k, 18 * s.k], 180, 360, fill=255)


def loop(s):
    s.arc(5.4, 7, 4, 140, 270)
    s.path([(5.4, 3), (11, 3)])
    s.shape([(10.4, 0.8), (13.6, 3), (10.4, 5.2)])
    s.arc(10.6, 7, 4, -40, 90)
    s.path([(10.6, 11), (5, 11)])
    s.shape([(5.6, 8.8), (2.4, 11), (5.6, 13.2)])


def headphones(s):
    s.arc(8, 7.6, 5.7, 180, 360, 1.6)
    s.path([(2.3, 7.6), (2.3, 9)], 1.6)
    s.path([(13.7, 7.6), (13.7, 9)], 1.6)
    s.bar(1.4, 8, 4.8, 13, 1)
    s.bar(11.2, 8, 14.6, 13, 1)


def jack(s):
    s.shape([(8, 0.8), (9.6, 2.4), (8.9, 3.4), (7.1, 3.4), (6.4, 2.4)])
    s.bar(6.6, 3.8, 9.4, 7, 0.2)
    s.path([(6, 5.2), (10, 5.2)], 0.6, 0)
    s.bar(5, 7.2, 11, 11, 0.8)
    s.path([(8, 11), (8, 13.2)], 1.6)


def usb(s):
    s.path([(8, 2.6), (8, 11)], 1.5)
    s.shape([(8, 0.7), (10, 3.6), (6, 3.6)])
    s.dot(8, 11.6, 1.8)
    s.path([(8, 9.6), (4, 7.4), (4, 5.6)], 1.3)
    s.dot(4, 5.2, 1.3)
    s.path([(8, 8), (12, 6), (12, 4.6)], 1.3)
    s.bar(10.8, 2.8, 13.2, 5.2, 0.2)


def metronome(s):
    s.path([(6.2, 1.6), (9.8, 1.6), (12.6, 12.4), (3.4, 12.4), (6.2, 1.6)], 1.4)
    s.bar(3.4, 9.4, 12.6, 12.8, 0.4)
    s.path([(8, 9.4), (13, 2.6)], 2.6, 0)
    s.path([(8, 9.4), (13, 2.6)], 1.2)
    s.dot(11.4, 4.8, 1.3)


def stereo(s):
    s.arc(5.6, 7, 3.9, 0, 360)
    s.arc(10.4, 7, 3.9, 0, 360)


def camera(s):
    s.bar(5, 1.4, 11, 5, 0.8)
    s.bar(1, 3.2, 15, 12.6, 1.4)
    s.dot(8, 7.9, 3.6, 0)
    s.dot(8, 7.9, 2.2)


def leaf(s):
    s.shape([(13.6, 1.2), (8, 1.8), (4.2, 4.2), (3, 7.6), (4.4, 10.6), (8.4, 10.8), (11.8, 8.4), (13.4, 5)], 1, 1.2)
    s.path([(10.4, 4.4), (4, 10.6)], 1.1, 0)
    s.path([(4, 10.4), (1.8, 12.8)], 1.5)


def cup(s):
    s.arc(11.6, 7.6, 2.4, -90, 90)
    s.bar(2, 4.6, 11.4, 9, 0.4)
    s.bar(3, 7, 10.4, 11, 1.8)
    s.path([(1.6, 12.8), (12, 12.8)], 1.2)
    for x in (4.8, 8.2):
        s.path([(x, 3), (x + 0.6, 1)], 1.2)


def timer(s):
    s.path([(3.6, 1.4), (12.4, 1.4)], 1.6)
    s.path([(3.6, 12.6), (12.4, 12.6)], 1.6)
    s.path([(4.8, 1.8), (4.8, 3.6), (8, 7), (4.8, 10.4), (4.8, 12.2)], 1.3)
    s.path([(11.2, 1.8), (11.2, 3.6), (8, 7), (11.2, 10.4), (11.2, 12.2)], 1.3)
    s.shape([(8, 8.6), (10.6, 11.6), (5.4, 11.6)])


def wave(s):
    s.path([(1.6 + i * 12.8 / 48, 7 - 4.6 * sin(2 * pi * i / 48)) for i in range(49)], 1.7)


SIGNS = [
    wifi_off, lambda s: wifi(s, 1), lambda s: wifi(s, 2), lambda s: wifi(s, 3),
    lambda s: battery(s, 0), lambda s: battery(s, 1), lambda s: battery(s, 2), lambda s: battery(s, 3),
    lambda s: battery(s, 0, True), charging, power, plug, sun, moon, cloud, rain, snow, temperature, water, fan,
    heat, light, home, settings, lambda s: lock(s, True), lambda s: lock(s, False), bell, alert,
    lambda s: s.path([(2.6, 7.4), (6.2, 11), (13.4, 3.2)], 2),
    lambda s: (s.path([(3.4, 2.4), (12.6, 11.6)], 2), s.path([(12.6, 2.4), (3.4, 11.6)], 2)),
    lambda s: s.shape([(4.2, 1.8), (13, 7), (4.2, 12.2)], 1, 1.2),
    lambda s: (s.bar(3.4, 1.4, 6.8, 12.6), s.bar(9.2, 1.4, 12.6, 12.6)),
    lambda s: s.bar(2.7, 1.7, 13.3, 12.3, 1.2), lambda s: skip(s, 1), lambda s: skip(s, -1), volume, mute, mic,
    lambda s: s.path([(4.6, 4), (11.2, 10), (8, 12.8), (8, 1.2), (11.2, 4), (4.6, 10)], 1.4),
    lambda s: [s.bar(1.2 + i * 3.6, 10 - i * 2.8, 3.8 + i * 3.6, 13, 0.6) for i in range(4)],
    clock, calendar, heart, lambda s: arrow(s, 0, -1), lambda s: arrow(s, 0, 1), lambda s: arrow(s, -1, 0),
    lambda s: arrow(s, 1, 0), person,
    lambda s: s.dot(8, 7, 4.8), loop, headphones, jack, usb, metronome, lambda s: s.arc(8, 7, 4.4, 0, 360), stereo, wave,
    lambda s: s.path([(1.6, 10.6), (8, 3), (14.4, 10.6)], 1.7),
    lambda s: s.path([(1.8, 10.8), (7.8, 3.2), (7.8, 10.8), (14, 3.2), (14, 10.8)], 1.6),
    lambda s: s.path([(1.8, 10.8), (1.8, 3.2), (8, 3.2), (8, 10.8), (14.2, 10.8), (14.2, 3.2)], 1.7),
    camera, leaf, cup, timer,
]


def draw(index, fine):
    sign = Sign(fine)
    SIGNS[index](sign)
    return sign.image
