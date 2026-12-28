// Package bistable is an adaptive UI kit for e-ink, small screens and DIY hardware.
// It works with Go and TinyGo.
package bistable

/*
#cgo CFLAGS: -std=gnu99
#include <stdlib.h>
#include "glue.h"
*/
import "C"

import (
	"errors"
	"unsafe"
)

// Format is how pixels are packed for the panel.
type Format uint8

const (
	Mono      Format = iota // 1 bit, rows, leftmost pixel in the high bit
	MonoPages               // 1 bit, eight-pixel pages, as on SSD1306
	Gray2                   // 2 bits, four grays
	BlackRed                // black and red planes
	RGB565                  // 16-bit colour, high byte first
	InkBytes                // one ink number per byte
	Index2                  // 2 bits, panel colours of black, white, yellow and red e-paper
	Index4                  // 4 bits, panel colours of six-colour e-paper
)

// Plane is which image a flush belongs to.
type Plane int

const (
	New Plane = iota // the image to show next
	Old              // the image already shown
	Red              // the red plane
)

// Ink is a colour role.
type Ink uint8

const (
	DefaultInk Ink = 0
	MainInk    Ink = 1
	Muted      Ink = 2
	AccentA    Ink = 4
	AccentB    Ink = 5
	AccentC    Ink = 6
	AccentD    Ink = 7
)

// Motion is when a change is worth a refresh on e-paper.
type Motion uint8

const (
	DefaultMotion Motion = iota
	Static               // at once
	Settle               // once it stops changing
	Live                 // at the panel's live interval
)

// Event is what a control did this frame.
type Event int

const (
	None      Event = iota
	Changed         // the value moved
	Committed       // the user finished; save it now
)

// Outcome is what End did.
type Outcome int

const (
	Idle Outcome = iota
	Drew
	Waiting
	Refreshing
)

// Key is a navigation key.
type Key int

const (
	Next Key = iota
	Previous
	OK
	Back
)

// Mark is a shape on a scope or timeline.
type Mark uint8

const (
	Square Mark = iota
	Diamond
	Plus
	Cross
	Tick
)

var (
	ErrMemory = errors.New("bistable: not enough memory for this screen")
	ErrLayout = errors.New("bistable: widgets do not match cells")
	ErrInit   = errors.New("bistable: memory or strip too small for this panel")
)

// Rect is an area in pixels.
type Rect struct{ X, Y, W, H int }

// Device is your display. Pixels are only valid during the call.
type Device interface {
	Flush(area Rect, pixels []byte, plane Plane)
	Refresh(area Rect, full bool)
	Busy() bool
}

// Colors picks a ready-made palette for colour screens.
type Colors uint8

const (
	Dark Colors = iota
	Light
	Amber
)

// Panel holds panel settings.
type Panel struct {
	Width, Height int
	Format        Format
	PaperIsOne    bool
	Bistable      bool
	OldPlane      bool
	Zoom          int
	PartialLimit  int
	SettleMs      int
	FullEveryMs   int
	LiveEveryMs   int
	FullOnly      bool
	Colors        Colors
	Palette       *[8]uint16 // your own colours, RGB565 or panel codes
}

// EPaper returns settings for a black and white e-paper panel.
// The timings are starting points for your panel.
func EPaper(w, h int) Panel {
	return Panel{Width: w, Height: h, PaperIsOne: true, Bistable: true, OldPlane: true,
		PartialLimit: 20, SettleMs: 400, FullEveryMs: 3600000, LiveEveryMs: 30000}
}

// ColorEPaper returns settings for colour e-paper: Index2 for four colours, Index4 for six.
func ColorEPaper(w, h int, f Format) Panel {
	return Panel{Width: w, Height: h, Format: f, Bistable: true, FullOnly: true,
		SettleMs: 400, FullEveryMs: 3600000, LiveEveryMs: 600000}
}

// Opt holds optional extras for a widget. A nil *Opt is fine.
type Opt struct {
	Unit     string
	Decimals int
	Ink      Ink
	Motion   Motion
	MaxParts int
	Step     int32
	HasPeak  bool
	Peak     int32
	History  []int32
}

// Blip is a mark on a scope. Positions run from -100 to 100.
type Blip struct {
	X, Y int8
	Mark Mark
	Ink  Ink
}

// Moment is a mark on a timeline.
type Moment struct {
	At   int32
	Lane uint8
	Mark Mark
	Ink  Ink
}

// UI is one screen.
type UI struct {
	g     *C.glue
	ui    *C.bi_ui
	id    uintptr
	fonts []unsafe.Pointer
}

var devices []Device

// NewUI binds a device. memory suits about ten widgets at 2048; strip must hold at least one row.
func NewUI(p Panel, d Device, memory, strip int) (*UI, error) {
	flags := 0
	if p.PaperIsOne {
		flags |= C.BI_PAPER_IS_1
	}
	if p.Bistable {
		flags |= C.BI_BISTABLE
	}
	if p.OldPlane {
		flags |= C.BI_OLD_PLANE
	}
	if p.FullOnly {
		flags |= C.BI_FULL_ONLY
	}
	var c C.bi_panel
	c.w, c.h = C.int16_t(p.Width), C.int16_t(p.Height)
	c.format, c.flags = C.uint8_t(p.Format), C.uint8_t(flags)
	c.zoom, c.align = C.uint8_t(p.Zoom), 1
	if p.Bistable {
		c.align = 8
	}
	c.partial_limit, c.settle_ms = C.uint16_t(p.PartialLimit), C.uint16_t(p.SettleMs)
	c.full_every_ms, c.live_every_ms = C.uint32_t(p.FullEveryMs), C.uint32_t(p.LiveEveryMs)
	id := uintptr(len(devices))
	for i, used := range devices {
		if used == nil {
			id = uintptr(i)
			break
		}
	}
	if id == uintptr(len(devices)) {
		devices = append(devices, d)
	} else {
		devices[id] = d
	}
	g := C.glue_new(&c, C.uintptr_t(id), C.size_t(memory&^3), C.size_t(strip))
	if g == nil {
		devices[id] = nil
		return nil, ErrInit
	}
	switch {
	case p.Palette != nil:
		for i, v := range p.Palette {
			g.palette[i] = C.uint16_t(v)
		}
		g.panel.palette = &g.palette[0]
	case p.Format == Index2:
		g.panel.palette = &C.bi_colors_bwry[0]
	case p.Format == Index4:
		g.panel.palette = &C.bi_colors_e6[0]
	case p.Colors == Light:
		g.panel.palette = &C.bi_theme_light[0]
	case p.Colors == Amber:
		g.panel.palette = &C.bi_theme_amber[0]
	}
	return &UI{g: g, ui: &g.ui, id: id}, nil
}

// Close frees the screen.
func (u *UI) Close() {
	if u.g == nil {
		return
	}
	C.glue_free(u.g)
	for _, f := range u.fonts {
		C.free(f)
	}
	u.fonts = nil
	devices[u.id] = nil
	u.g, u.ui = nil, nil
}

//export bistableFlush
func bistableFlush(id C.uintptr_t, x, y, w, h C.int, px unsafe.Pointer, n, plane C.int) {
	devices[id].Flush(Rect{int(x), int(y), int(w), int(h)}, unsafe.Slice((*byte)(px), int(n)), Plane(plane))
}

//export bistableRefresh
func bistableRefresh(id C.uintptr_t, x, y, w, h, mode C.int) {
	devices[id].Refresh(Rect{int(x), int(y), int(w), int(h)}, mode == C.BI_REFRESH_FULL)
}

//export bistableBusy
func bistableBusy(id C.uintptr_t) C.int {
	if devices[id].Busy() {
		return 1
	}
	return 0
}

type text struct {
	short [24]C.char
	long  []C.char
}

func (t *text) set(s string) *C.char {
	b := t.short[:]
	if len(s) >= len(b) {
		t.long = make([]C.char, len(s)+1)
		b = t.long
	}
	for i := 0; i < len(s); i++ {
		b[i] = C.char(s[i])
	}
	b[len(s)] = 0
	return &b[0]
}

func (o *Opt) with(f func(*C.bi_opt)) {
	if o == nil {
		f(nil)
		return
	}
	n := len(o.Unit) + 1
	size := C.size_t(unsafe.Sizeof(C.bi_opt{}))
	block := C.malloc(size + C.size_t(len(o.History)*4+n))
	c := (*C.bi_opt)(block)
	*c = C.bi_opt{}
	history := unsafe.Slice((*int32)(unsafe.Add(block, uintptr(size))), len(o.History))
	copy(history, o.History)
	unit := unsafe.Slice((*byte)(unsafe.Add(block, uintptr(size)+uintptr(len(o.History)*4))), n)
	copy(unit, o.Unit)
	unit[n-1] = 0
	if n > 1 {
		c.unit = (*C.char)(unsafe.Pointer(&unit[0]))
	}
	if len(o.History) > 0 {
		c.history = (*C.int32_t)(unsafe.Pointer(&history[0]))
		c.history_len = C.uint16_t(min(len(o.History), 65535))
	}
	c.decimals, c.ink, c.motion = C.uint8_t(o.Decimals), C.uint8_t(o.Ink), C.uint8_t(o.Motion)
	c.max_parts, c.step = C.uint8_t(o.MaxParts), C.int32_t(o.Step)
	c.has_peak, c.peak = C._Bool(o.HasPeak), C.int32_t(o.Peak)
	f(c)
	C.free(block)
}

func withNames(names []string, f func(**C.char)) {
	total := 0
	for _, s := range names {
		total += len(s) + 1
	}
	word := int(unsafe.Sizeof(uintptr(0)))
	block := C.malloc(C.size_t(len(names)*word + total + 1))
	list := unsafe.Slice((**C.char)(block), len(names))
	bytes := unsafe.Slice((*byte)(unsafe.Add(block, len(names)*word)), total+1)
	at := 0
	for i, s := range names {
		copy(bytes[at:], s)
		bytes[at+len(s)] = 0
		list[i] = (*C.char)(unsafe.Pointer(&bytes[at]))
		at += len(s) + 1
	}
	f((**C.char)(block))
	C.free(block)
}

// Font adds a font made by tools/font.py. Up to four fit, and the data is copied.
func (u *UI) Font(font []byte) bool {
	if len(font) == 0 {
		return false
	}
	block := C.malloc(C.size_t(len(font)))
	copy(unsafe.Slice((*byte)(block), len(font)), font)
	if !bool(C.bi_font(u.ui, (*C.uint8_t)(block), C.size_t(len(font)))) {
		C.free(block)
		return false
	}
	u.fonts = append(u.fonts, block)
	return true
}

// Icons adds the built-in icons, named Icon... in this package.
func (u *UI) Icons() bool {
	return bool(C.bi_font(u.ui, &C.bi_icons[0], C.BI_ICONS_SIZE))
}

// Smooth adds smooth letters and icons for colour screens.
func (u *UI) Smooth() bool {
	return bool(C.bi_font(u.ui, &C.bi_smooth[0], C.BI_SMOOTH_SIZE))
}

// Begin starts a frame. now is in milliseconds and may wrap.
func (u *UI) Begin(now uint32) { C.bi_begin(u.ui, C.uint32_t(now)) }

// End finishes a frame and sends what changed.
func (u *UI) End() (Outcome, error) {
	switch r := C.bi_end(u.ui); r {
	case C.BI_ERR_MEMORY:
		return Idle, ErrMemory
	case C.BI_ERR_LAYOUT:
		return Idle, ErrLayout
	default:
		return Outcome(r), nil
	}
}

// WakeMs is the time until the next frame is needed. ok is false if only input can change the screen.
func (u *UI) WakeMs() (ms uint32, ok bool) {
	ms = uint32(C.bi_wake_ms(u.ui))
	return ms, ms != 0xFFFFFFFF
}

// Invalidate redraws everything on the next frame.
func (u *UI) Invalidate() { C.bi_invalidate(u.ui) }

// Key sends a key.
func (u *UI) Key(k Key) { C.bi_key(u.ui, C.int(k)) }

// Turn sends encoder steps.
func (u *UI) Turn(steps int) { C.bi_turn(u.ui, C.int(steps)) }

// Button reports the only button: a short press moves, a long press is OK.
func (u *UI) Button(down bool, now uint32) { C.bi_button(u.ui, C._Bool(down), C.uint32_t(now)) }

// Touch reports a touch.
func (u *UI) Touch(x, y int, down bool) { C.bi_touch(u.ui, C.int(x), C.int(y), C._Bool(down)) }

// Type sends a key from a real keyboard to the Input in use: printable ASCII, 8 to delete or 13 to finish.
func (u *UI) Type(character byte) { C.bi_type(u.ui, C.int(character)) }

func weights(w []int16) *C.int16_t {
	if len(w) == 0 {
		return nil
	}
	return (*C.int16_t)(unsafe.Pointer(&w[0]))
}

// Rows splits the cell. Weights are optional: positive shares space, negative is pixels.
func (u *UI) Rows(n int, w ...int16) {
	if len(w) != 0 {
		n = len(w)
	}
	C.bi_rows(u.ui, C.int(n), weights(w))
}

// Cols splits the cell. Weights are optional: positive shares space, negative is pixels.
func (u *UI) Cols(n int, w ...int16) {
	if len(w) != 0 {
		n = len(w)
	}
	C.bi_cols(u.ui, C.int(n), weights(w))
}

// Auto picks a grid for n cells of at least this size, and pages if they do not fit.
func (u *UI) Auto(n, minW, minH int) { C.bi_auto(u.ui, C.int(n), C.int(minW), C.int(minH)) }

// Group frames one cell with a title when there is room.
func (u *UI) Group(title string) {
	var t text
	C.bi_group(u.ui, t.set(title))
}

// Done closes a container.
func (u *UI) Done() { C.bi_done(u.ui) }

// Skip leaves a cell empty.
func (u *UI) Skip() { C.bi_skip(u.ui) }

// Peek is the next cell's area.
func (u *UI) Peek() Rect {
	var r C.bi_rect
	C.glue_peek(u.g, &r)
	return Rect{int(r.x), int(r.y), int(r.w), int(r.h)}
}

// Label is wrapped text.
func (u *UI) Label(s string, o *Opt) {
	var t text
	o.with(func(c *C.bi_opt) { C.bi_label(u.ui, t.set(s), c) })
}

// Title is one line, as large as fits.
func (u *UI) Title(s string, o *Opt) {
	var t text
	o.with(func(c *C.bi_opt) { C.bi_title(u.ui, t.set(s), c) })
}

// Icon is an icon as large as fits, with an optional name.
func (u *UI) Icon(icon, label string, o *Opt) {
	var i, t text
	name := (*C.char)(nil)
	if label != "" {
		name = t.set(label)
	}
	o.with(func(c *C.bi_opt) { C.bi_icon(u.ui, i.set(icon), name, c) })
}

// Status is a title with badges on the right. The last badge is the last to go when space runs out.
func (u *UI) Status(title string, badges []string, o *Opt) {
	var t text
	withNames(badges, func(list **C.char) {
		o.with(func(c *C.bi_opt) { C.bi_status(u.ui, t.set(title), list, C.int(len(badges)), c) })
	})
}

// Steps is a row of up to 32 steps. now is the step being played, or -1.
func (u *UI) Steps(label string, bits *uint32, n, now int, o *Opt) (e Event) {
	var t text
	v := C.uint32_t(*bits)
	o.with(func(c *C.bi_opt) { e = Event(C.bi_steps(u.ui, t.set(label), &v, C.int(n), C.int(now), c)) })
	*bits = uint32(v)
	return e
}

// PictureFormat is how the pixels of a picture are stored.
type PictureFormat uint8

const (
	PictureGray   PictureFormat = iota // one byte per pixel
	PictureRGB565                      // two bytes per pixel, high byte first
	PictureBits                        // one bit per pixel, 1 is white, shown dot for dot
	PictureCodes                       // made by Dither or tools/image.py, shown dot for dot
)

// Picture is a picture for UI.Image. It keeps its own copy of the pixels.
type Picture struct {
	c  C.bi_picture
	px unsafe.Pointer
	n  int
}

// NewPicture copies pixels. It returns nil if there are too few for the size.
func NewPicture(pixels []byte, w, h int, format PictureFormat) *Picture {
	row := [...]int{w, w * 2, (w + 7) / 8, (w + 1) / 2}
	if w < 1 || h < 1 || w > 65535 || h > 65535 || int(format) >= len(row) || len(pixels)/row[format] < h {
		return nil
	}
	p := &Picture{n: row[format] * h}
	p.px = C.malloc(C.size_t(p.n))
	p.c.px = (*C.uint8_t)(p.px)
	p.c.w, p.c.h, p.c.format = C.uint16_t(w), C.uint16_t(h), C.uint8_t(format)
	copy(unsafe.Slice((*byte)(p.px), p.n), pixels)
	return p
}

// Update replaces the pixels, and draws them on the next frame. On e-paper, wait until the refresh has finished.
func (p *Picture) Update(pixels []byte) {
	copy(unsafe.Slice((*byte)(p.px), p.n), pixels)
	p.c.stamp++
}

// SetRow replaces one row of pixels, such as the newest row of a Waterfall.
func (p *Picture) SetRow(row int, pixels []byte) {
	size := p.n / int(p.c.h)
	copy(unsafe.Slice((*byte)(unsafe.Add(p.px, row*size)), p.n-row*size)[:size], pixels)
	p.c.stamp++
}

// Free releases the pixels. Close every screen that shows the picture first.
func (p *Picture) Free() {
	C.free(p.px)
	p.px, p.c.px, p.n = nil, nil, 0
}

// Dither prepares a picture for this panel by spreading the error of each dot to its neighbours. This looks
// better than what Image does by itself. w and h are the space it has. It returns nil for RGB565 panels,
// which do not need it.
func (p Panel) Dither(from *Picture, w, h int) *Picture {
	if w < 1 || h < 1 || w > 4096 || h > 4096 {
		return nil
	}
	var panel C.bi_panel
	panel.format = C.uint8_t(p.Format)
	if p.PaperIsOne {
		panel.flags = C.BI_PAPER_IS_1
	}
	out := &Picture{n: (w + 1) / 2 * h}
	out.px = C.malloc(C.size_t(out.n))
	work := C.malloc(C.size_t((w + 2) * 12))
	ok := bool(C.bi_dither(&panel, &from.c, C.int(w), C.int(h), (*C.uint8_t)(out.px), (*C.int16_t)(work), &out.c))
	C.free(work)
	if !ok {
		C.free(out.px)
		return nil
	}
	return out
}

func (t *text) optional(s string) *C.char {
	if s == "" {
		return nil
	}
	return t.set(s)
}

// Image is a picture, dithered for the panel. fill crops it to fill the space.
func (u *UI) Image(label string, p *Picture, fill bool, o *Opt) {
	var t text
	c := p.c
	c.fill = C._Bool(fill)
	o.with(func(opt *C.bi_opt) { C.bi_image(u.ui, t.optional(label), &c, opt) })
}

// Horizon is an artificial horizon, in degrees. Nose up and right wing down are positive.
func (u *UI) Horizon(label string, pitch, roll int, o *Opt) {
	var t text
	o.with(func(c *C.bi_opt) { C.bi_horizon(u.ui, t.optional(label), C.int(pitch), C.int(roll), c) })
}

// Tape slides past a number. Opt.Step is the distance between numbers, 10 by default.
func (u *UI) Tape(label string, v, lo, hi int32, o *Opt) {
	var t text
	o.with(func(c *C.bi_opt) { C.bi_tape(u.ui, t.set(label), C.int32_t(v), C.int32_t(lo), C.int32_t(hi), c) })
}

// Compass is a compass card. bug marks a bearing, or is -1.
func (u *UI) Compass(label string, heading, bug int, o *Opt) {
	var t text
	o.with(func(c *C.bi_opt) { C.bi_compass(u.ui, t.set(label), C.int(heading), C.int(bug), c) })
}

// Waterfall shows rows of readings from 0 to 255 as shades, newest at the top. data is a PictureGray with
// one row for each moment, and newest is the row written last. Going down the screen, it reads backwards
// from there and wraps.
func (u *UI) Waterfall(label string, data *Picture, newest int, o *Opt) {
	var t text
	o.with(func(c *C.bi_opt) {
		C.bi_waterfall(u.ui, t.optional(label), data.c.px, C.int(data.n/int(data.c.h)), C.int(data.c.h), C.int(newest), c)
	})
}

func marks(blips []Blip) []C.bi_blip {
	list := make([]C.bi_blip, len(blips)+1)
	for i, b := range blips {
		list[i].x, list[i].y = C.int8_t(b.X), C.int8_t(b.Y)
		list[i].mark, list[i].ink = C.uint8_t(b.Mark), C.uint8_t(b.Ink)
	}
	return list
}

// Trail is where something has been, from oldest to newest. Older parts fade.
func (u *UI) Trail(label string, path []Blip, o *Opt) {
	var t text
	list := marks(path)
	o.with(func(c *C.bi_opt) { C.bi_trail(u.ui, t.optional(label), &list[0], C.int(len(path)), c) })
}

// Callout is names and values in a small box that points at a spot on the widget drawn just before.
// It takes no cell. x and y go from -100 to 100.
func (u *UI) Callout(x, y int, names, values []string, o *Opt) {
	n := C.int(min(len(names), len(values)))
	withNames(names, func(left **C.char) {
		withNames(values, func(right **C.char) {
			o.with(func(c *C.bi_opt) { C.bi_callout(u.ui, C.int(x), C.int(y), left, right, n, c) })
		})
	})
}

// Input is text the user can edit in place, up to limit bytes long. OK or a touch opens a keyboard, and
// Committed means the user has finished.
func (u *UI) Input(label string, s *string, limit int, o *Opt) (e Event) {
	var t text
	size := max(limit, len(*s)) + 1
	block := C.malloc(C.size_t(size))
	b := unsafe.Slice((*byte)(block), size)
	b[copy(b, *s)] = 0
	o.with(func(c *C.bi_opt) { e = Event(C.bi_input(u.ui, t.set(label), (*C.char)(block), C.size_t(limit+1), c)) })
	if e != None {
		*s = C.GoString((*C.char)(block))
	}
	C.free(block)
	return e
}

// Drawing is a picture in one ink for UI.Art. The built-in ones are named Art... in this package.
type Drawing struct {
	c   C.bi_drawing
	own unsafe.Pointer
}

// NewDrawing copies one bit per pixel, with the leftmost pixel in the high bit of each byte. Frames follow
// each other. It returns nil if there are too few bits for the size.
func NewDrawing(bits []byte, w, h, frames int) *Drawing {
	if w < 1 || h < 1 || frames < 1 || w > 255 || h > 255 || frames > 255 || len(bits) < (w+7)/8*h*frames {
		return nil
	}
	size := (w + 7) / 8 * h * frames
	d := &Drawing{own: C.malloc(C.size_t(size))}
	copy(unsafe.Slice((*byte)(d.own), size), bits)
	d.c.bits = (*C.uint8_t)(d.own)
	d.c.w, d.c.h, d.c.frames = C.uint8_t(w), C.uint8_t(h), C.uint8_t(frames)
	return d
}

// Free releases a drawing made by NewDrawing. Close every screen that shows it first.
func (d *Drawing) Free() {
	C.free(d.own)
	d.own, d.c.bits = nil, nil
}

// Art is a drawing at the largest whole size that fits.
func (u *UI) Art(label string, d *Drawing, frame int, o *Opt) {
	var t text
	o.with(func(c *C.bi_opt) { C.bi_art(u.ui, t.optional(label), &d.c, C.int(frame), c) })
}

// QR is a QR code for up to 134 bytes of text. It is always dark on light. It returns false if the text is
// too long or the cell too small.
func (u *UI) QR(label, s string, o *Opt) (drawn bool) {
	var t, code text
	o.with(func(c *C.bi_opt) { drawn = bool(C.bi_qr(u.ui, t.optional(label), code.set(s), c)) })
	return drawn
}

// Plate is what is being edited: big in a solid block, with a name and a note beside it.
func (u *UI) Plate(label, big, note string, o *Opt) {
	var t, b, n text
	o.with(func(c *C.bi_opt) { C.bi_plate(u.ui, t.optional(label), b.set(big), n.optional(note), c) })
}

// Levels is up to 32 upright meters side by side. names may be nil, and at marks one of them, or is -1.
func (u *UI) Levels(label string, names []string, values []int32, lo, hi int32, at int, o *Opt) {
	var t text
	if len(names) != 0 {
		values = values[:min(len(names), len(values))]
	}
	p, n := numbers(values)
	withNames(names, func(list **C.char) {
		if len(names) == 0 {
			list = nil
		}
		o.with(func(c *C.bi_opt) {
			C.bi_levels(u.ui, t.optional(label), list, p, n, C.int32_t(lo), C.int32_t(hi), C.int(at), c)
		})
	})
}

// Curve is a curve on a dotted grid with a fixed range, such as a filter or a heating plan.
func (u *UI) Curve(label string, data []int32, lo, hi int32, o *Opt) {
	var t text
	p, n := numbers(data)
	o.with(func(c *C.bi_opt) { C.bi_curve(u.ui, t.optional(label), p, n, C.int32_t(lo), C.int32_t(hi), c) })
}

// VU is a needle meter.
func (u *UI) VU(label string, v, lo, hi int32, o *Opt) {
	var t text
	o.with(func(c *C.bi_opt) { C.bi_vu(u.ui, t.optional(label), C.int32_t(v), C.int32_t(lo), C.int32_t(hi), c) })
}

// Wave is a recording as a waveform. The part from from up to to is solid, and the rest is faint.
func (u *UI) Wave(label string, data []int32, from, to int, o *Opt) {
	var t text
	p, n := numbers(data)
	o.with(func(c *C.bi_opt) { C.bi_wave(u.ui, t.optional(label), p, n, C.int(from), C.int(to), c) })
}

// Hints is what the real knobs beside the screen do now, from top to bottom. values may be nil, or go from
// 0 to 100.
func (u *UI) Hints(names []string, values []int32, o *Opt) {
	n := len(names)
	if len(values) != 0 {
		n = min(n, len(values))
	}
	p, _ := numbers(values)
	withNames(names, func(list **C.char) {
		o.with(func(c *C.bi_opt) { C.bi_hints(u.ui, list, p, C.int(n), c) })
	})
}

// Value is a number.
func (u *UI) Value(label string, v int32, o *Opt) {
	var t text
	o.with(func(c *C.bi_opt) { C.bi_value(u.ui, t.set(label), C.int32_t(v), c) })
}

// Meter is a number with a bar.
func (u *UI) Meter(label string, v, lo, hi int32, o *Opt) {
	var t text
	o.with(func(c *C.bi_opt) {
		C.bi_meter(u.ui, t.set(label), C.int32_t(v), C.int32_t(lo), C.int32_t(hi), c)
	})
}

// Scale is a number on a ruler.
func (u *UI) Scale(label string, v, lo, hi int32, o *Opt) {
	var t text
	o.with(func(c *C.bi_opt) {
		C.bi_scale(u.ui, t.set(label), C.int32_t(v), C.int32_t(lo), C.int32_t(hi), c)
	})
}

func numbers(data []int32) (*C.int32_t, C.int) {
	if len(data) == 0 {
		return nil, 0
	}
	return (*C.int32_t)(unsafe.Pointer(&data[0])), C.int(len(data))
}

// Spark draws past values as a graph.
func (u *UI) Spark(label string, data []int32, o *Opt) {
	var t text
	p, n := numbers(data)
	o.with(func(c *C.bi_opt) { C.bi_spark(u.ui, t.set(label), p, n, c) })
}

// Bars draws values side by side as columns.
func (u *UI) Bars(label string, data []int32, lo, hi int32, o *Opt) {
	var t text
	p, n := numbers(data)
	o.with(func(c *C.bi_opt) { C.bi_bars(u.ui, t.set(label), p, n, C.int32_t(lo), C.int32_t(hi), c) })
}

// Gauge is a number inside a dial.
func (u *UI) Gauge(label string, v, lo, hi int32, o *Opt) {
	var t text
	o.with(func(c *C.bi_opt) {
		C.bi_gauge(u.ui, t.set(label), C.int32_t(v), C.int32_t(lo), C.int32_t(hi), c)
	})
}

// Time is a clock or a countdown, from seconds.
func (u *UI) Time(label string, seconds int32, o *Opt) {
	var t text
	o.with(func(c *C.bi_opt) { C.bi_time(u.ui, t.set(label), C.int32_t(seconds), c) })
}

// Change is a number and how far it moved.
func (u *UI) Change(label string, v, before int32, o *Opt) {
	var t text
	o.with(func(c *C.bi_opt) { C.bi_change(u.ui, t.set(label), C.int32_t(v), C.int32_t(before), c) })
}

// Count is a number out of a total.
func (u *UI) Count(label string, v, of int32, o *Opt) {
	var t text
	o.with(func(c *C.bi_opt) { C.bi_count(u.ui, t.set(label), C.int32_t(v), C.int32_t(of), c) })
}

// Table is names with their values.
func (u *UI) Table(names, values []string, o *Opt) {
	n := C.int(min(len(names), len(values)))
	withNames(names, func(left **C.char) {
		withNames(values, func(right **C.char) {
			o.with(func(c *C.bi_opt) { C.bi_table(u.ui, left, right, n, c) })
		})
	})
}

// Log is the last lines that fit, newest at the bottom.
func (u *UI) Log(lines []string, o *Opt) {
	withNames(lines, func(list **C.char) {
		o.with(func(c *C.bi_opt) { C.bi_log(u.ui, list, C.int(len(lines)), c) })
	})
}

// Notice is a message with an icon.
func (u *UI) Notice(icon, s string, o *Opt) {
	var i, t text
	o.with(func(c *C.bi_opt) { C.bi_notice(u.ui, i.set(icon), t.set(s), c) })
}

// Keys is a piano from note low, where 0 is a C. Bit 0 of down is the first key.
func (u *UI) Keys(label string, low, n int, down uint32, o *Opt) {
	var t text
	o.with(func(c *C.bi_opt) { C.bi_keys(u.ui, t.set(label), C.int(low), C.int(n), C.uint32_t(down), c) })
}

// Lamp is an indicator.
func (u *UI) Lamp(label string, on bool, o *Opt) {
	var t text
	o.with(func(c *C.bi_opt) { C.bi_lamp(u.ui, t.set(label), C._Bool(on), c) })
}

// Scope is a round plot. sweep is 0 to 255 around the circle, or -1 for none.
func (u *UI) Scope(label string, blips []Blip, sweep int, o *Opt) {
	var t text
	list := marks(blips)
	o.with(func(c *C.bi_opt) { C.bi_scope(u.ui, t.set(label), &list[0], C.int(len(blips)), C.int(sweep), c) })
}

// Timeline draws moments on lanes.
func (u *UI) Timeline(lanes []string, moments []Moment, from, to, now int32, o *Opt) {
	list := make([]C.bi_event, len(moments)+1)
	for i, m := range moments {
		list[i].at, list[i].lane = C.int32_t(m.At), C.uint8_t(m.Lane)
		list[i].mark, list[i].ink = C.uint8_t(m.Mark), C.uint8_t(m.Ink)
	}
	withNames(lanes, func(names **C.char) {
		o.with(func(c *C.bi_opt) {
			C.bi_timeline(u.ui, names, C.int(len(lanes)), &list[0], C.int(len(moments)),
				C.int32_t(from), C.int32_t(to), C.int32_t(now), c)
		})
	})
}

// Press is a button.
func (u *UI) Press(label string, o *Opt) (pressed bool) {
	var t text
	o.with(func(c *C.bi_opt) { pressed = C.bi_press(u.ui, t.set(label), c) == C.BI_COMMITTED })
	return pressed
}

// Switch is an on/off switch.
func (u *UI) Switch(label string, on *bool, o *Opt) (e Event) {
	var t text
	v := C._Bool(*on)
	o.with(func(c *C.bi_opt) { e = Event(C.bi_switch(u.ui, t.set(label), &v, c)) })
	*on = bool(v)
	return e
}

// Select picks one of the names.
func (u *UI) Select(label string, names []string, index *int32, o *Opt) (e Event) {
	var t text
	v := C.int32_t(*index)
	withNames(names, func(list **C.char) {
		o.with(func(c *C.bi_opt) {
			e = Event(C.bi_select(u.ui, t.set(label), list, C.int(len(names)), &v, c))
		})
	})
	*index = int32(v)
	return e
}

// List is a list of names that scrolls.
func (u *UI) List(label string, names []string, index *int32, o *Opt) (e Event) {
	var t text
	v := C.int32_t(*index)
	withNames(names, func(list **C.char) {
		o.with(func(c *C.bi_opt) {
			e = Event(C.bi_list(u.ui, t.set(label), list, C.int(len(names)), &v, c))
		})
	})
	*index = int32(v)
	return e
}

// Pads is up to 32 buttons in a grid. It returns the one that was hit, or -1.
func (u *UI) Pads(label string, names []string, across int, o *Opt) (hit int) {
	var t text
	n := C.int(min(len(names), 32))
	withNames(names, func(list **C.char) {
		o.with(func(c *C.bi_opt) { hit = int(C.bi_pads(u.ui, t.set(label), list, n, C.int(across), c)) })
	})
	return hit
}

// Range is the two ends of a range.
func (u *UI) Range(label string, from, to *int32, lo, hi int32, o *Opt) (e Event) {
	var t text
	a, b := C.int32_t(*from), C.int32_t(*to)
	o.with(func(c *C.bi_opt) {
		e = Event(C.bi_range(u.ui, t.set(label), &a, &b, C.int32_t(lo), C.int32_t(hi), c))
	})
	*from, *to = int32(a), int32(b)
	return e
}

// Fader is a slider.
func (u *UI) Fader(label string, value *int32, lo, hi int32, o *Opt) (e Event) {
	var t text
	v := C.int32_t(*value)
	o.with(func(c *C.bi_opt) {
		e = Event(C.bi_fader(u.ui, t.set(label), &v, C.int32_t(lo), C.int32_t(hi), c))
	})
	*value = int32(v)
	return e
}

// Knob is a dial.
func (u *UI) Knob(label string, value *int32, lo, hi int32, o *Opt) (e Event) {
	var t text
	v := C.int32_t(*value)
	o.with(func(c *C.bi_opt) {
		e = Event(C.bi_knob(u.ui, t.set(label), &v, C.int32_t(lo), C.int32_t(hi), c))
	})
	*value = int32(v)
	return e
}

// Stepper is a number with minus and plus.
func (u *UI) Stepper(label string, value *int32, lo, hi int32, o *Opt) (e Event) {
	var t text
	v := C.int32_t(*value)
	o.with(func(c *C.bi_opt) {
		e = Event(C.bi_stepper(u.ui, t.set(label), &v, C.int32_t(lo), C.int32_t(hi), c))
	})
	*value = int32(v)
	return e
}

// XY is two values on a pad.
func (u *UI) XY(label string, x, y *int32, lo, hi int32, o *Opt) (e Event) {
	var t text
	cx, cy := C.int32_t(*x), C.int32_t(*y)
	o.with(func(c *C.bi_opt) {
		e = Event(C.bi_xy(u.ui, t.set(label), &cx, &cy, C.int32_t(lo), C.int32_t(hi), c))
	})
	*x, *y = int32(cx), int32(cy)
	return e
}

// Balance is a value with a middle, such as pan. low and high name the ends.
func (u *UI) Balance(label, low, high string, value *int32, lo, hi int32, o *Opt) (e Event) {
	var t, a, b text
	v := C.int32_t(*value)
	o.with(func(c *C.bi_opt) {
		e = Event(C.bi_balance(u.ui, t.set(label), a.optional(low), b.optional(high), &v, C.int32_t(lo), C.int32_t(hi), c))
	})
	*value = int32(v)
	return e
}

// Ruler is a tall ruler with a tag that carries the number.
func (u *UI) Ruler(label string, value *int32, lo, hi int32, o *Opt) (e Event) {
	var t text
	v := C.int32_t(*value)
	o.with(func(c *C.bi_opt) {
		e = Event(C.bi_ruler(u.ui, t.set(label), &v, C.int32_t(lo), C.int32_t(hi), c))
	})
	*value = int32(v)
	return e
}
