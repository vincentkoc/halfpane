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
	RestMs        int // shortest time between refreshes; see Risks before lowering it
	RenewMs       int // longest time without a refresh
	FullOnly      bool
	Colors        Colors
	Palette       *[8]uint16 // your own colours, RGB565 or panel codes
}

// EPaper returns settings for a black and white e-paper panel.
// The timings are starting points for your panel.
func EPaper(w, h int) Panel {
	return Panel{Width: w, Height: h, PaperIsOne: true, Bistable: true, OldPlane: true,
		PartialLimit: 20, SettleMs: 400, FullEveryMs: 3600000, LiveEveryMs: 30000, RenewMs: 86400000}
}

// ColorEPaper returns settings for colour e-paper: Index2 for four colours, Index4 for six.
func ColorEPaper(w, h int, f Format) Panel {
	return Panel{Width: w, Height: h, Format: f, Bistable: true, FullOnly: true,
		SettleMs: 400, FullEveryMs: 3600000, LiveEveryMs: 600000, RestMs: 180000, RenewMs: 86400000}
}

// Risk says what Panel.Risks found.
type Risk int

const (
	RiskRest    Risk = C.BI_RISK_REST    // a colour or full-refresh panel may refresh again within 180 seconds
	RiskRenew   Risk = C.BI_RISK_RENEW   // a day can pass without a refresh
	RiskPartial Risk = C.BI_RISK_PARTIAL // ghosts are never cleared, or a three-colour panel gets part refreshes
)

// Risks checks e-paper settings you have changed against what panel makers usually ask for.
// It returns 0 or a mix of risks. Your panel's data sheet has the last word.
func (p Panel) Risks() Risk {
	c := p.settings()
	return Risk(C.bi_risks(&c))
}

func (p Panel) settings() C.bi_panel {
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
	c.rest_ms, c.renew_ms = C.uint32_t(p.RestMs), C.uint32_t(p.RenewMs)
	return c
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
	call  scratch
}

var devices []Device

// NewUI binds a device. memory suits about ten widgets at 2048; strip must hold at least one row.
func NewUI(p Panel, d Device, memory, strip int) (*UI, error) {
	c := p.settings()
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
	if _, ok := d.(Listener); ok {
		C.glue_listen(g)
	}
	return &UI{g: g, ui: &g.ui, id: id}, nil
}

// Close frees the screen.
func (u *UI) Close() {
	if u.g == nil {
		return
	}
	C.glue_free(u.g)
	u.call.free()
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

// Kind is what a widget is.
type Kind uint8

const (
	KindText    Kind = C.BI_IS_TEXT
	KindReading Kind = C.BI_IS_READING // a number
	KindGraph   Kind = C.BI_IS_GRAPH
	KindPicture Kind = C.BI_IS_PICTURE
	KindLamp    Kind = C.BI_IS_LAMP
	KindTilt    Kind = C.BI_IS_TILT // pitch, and roll as the second number
	KindButton  Kind = C.BI_IS_BUTTON
	KindSwitch  Kind = C.BI_IS_SWITCH
	KindSlider  Kind = C.BI_IS_SLIDER
	KindPair    Kind = C.BI_IS_PAIR // two numbers to change
	KindChoice  Kind = C.BI_IS_CHOICE
	KindField   Kind = C.BI_IS_FIELD
	KindGrid    Kind = C.BI_IS_GRID // steps or pads
)

// Control is true for widgets that can be selected and changed.
func (k Kind) Control() bool { return k >= KindButton }

// About is what one widget shows.
type About struct {
	Said          string // all of it in words, such as "FAN, ON"
	ID            uint32 // stays the same from frame to frame; give it to UI.Pick
	Kind          Kind
	Area          Rect // in pixels
	Value, Second int32
	Low, High     int32
	Decimals      int
	Selected      bool
	Editing       bool // the keys change its value
}

// Listener is a Device that also wants to know what each widget shows, for speech or a screen reader.
// Tell is called for each widget on the screen, in order, while you draw.
type Listener interface {
	Tell(About)
}

//export bistableTell
func bistableTell(id C.uintptr_t, p unsafe.Pointer, said *C.char, n C.int) {
	a := (*C.bi_about)(p)
	devices[id].(Listener).Tell(About{
		Said: C.GoStringN(said, n), ID: uint32(a.id), Kind: Kind(a.kind),
		Area:  Rect{int(a.r.x), int(a.r.y), int(a.r.w), int(a.r.h)},
		Value: int32(a.value), Second: int32(a.second), Low: int32(a.lo), High: int32(a.hi),
		Decimals: int(a.decimals), Selected: bool(a.selected), Editing: a.editing != 0,
	})
}

// scratch is C memory for the text, options and values of one call. Each call uses it again.
type scratch struct {
	block     unsafe.Pointer
	size, end int
	outgrown  []unsafe.Pointer
}

func (s *scratch) take(n int) unsafe.Pointer {
	if s.end == 0 {
		s.drop()
	}
	n = (n + 7) &^ 7
	if s.end+n > s.size {
		if s.block != nil {
			s.outgrown = append(s.outgrown, s.block)
		}
		s.size, s.end = 2*s.size+n+256, 0
		s.block = C.malloc(C.size_t(s.size))
	}
	p := unsafe.Add(s.block, s.end)
	s.end += n
	return p
}

func (s *scratch) drop() {
	for _, block := range s.outgrown {
		C.free(block)
	}
	s.outgrown = s.outgrown[:0]
}

func (s *scratch) free() {
	s.drop()
	C.free(s.block)
	*s = scratch{}
}

func (u *UI) text(s string) *C.char {
	p := u.call.take(len(s) + 1)
	b := unsafe.Slice((*byte)(p), len(s)+1)
	copy(b, s)
	b[len(s)] = 0
	return (*C.char)(p)
}

func (u *UI) optional(s string) *C.char {
	if s == "" {
		return nil
	}
	return u.text(s)
}

func (u *UI) texts(list []string) **C.char {
	p := u.call.take((len(list) + 1) * int(unsafe.Sizeof(uintptr(0))))
	for i, s := range list {
		unsafe.Slice((**C.char)(p), len(list))[i] = u.text(s)
	}
	return (**C.char)(p)
}

func (u *UI) number(v int32) *C.int32_t {
	p := (*C.int32_t)(u.call.take(4))
	*p = C.int32_t(v)
	return p
}

// opt is the last argument of every call, so the next call may write over everything taken so far.
func (u *UI) opt(o *Opt) *C.bi_opt {
	var c *C.bi_opt
	if o != nil {
		c = (*C.bi_opt)(u.call.take(int(unsafe.Sizeof(C.bi_opt{}))))
		*c = C.bi_opt{}
		c.unit = u.optional(o.Unit)
		if n := min(len(o.History), 65535); n > 0 {
			history := u.call.take(4 * n)
			copy(unsafe.Slice((*int32)(history), n), o.History)
			c.history, c.history_len = (*C.int32_t)(history), C.uint16_t(n)
		}
		c.decimals, c.ink, c.motion = C.uint8_t(o.Decimals), C.uint8_t(o.Ink), C.uint8_t(o.Motion)
		c.max_parts, c.step = C.uint8_t(o.MaxParts), C.int32_t(o.Step)
		c.has_peak, c.peak = C._Bool(o.HasPeak), C.int32_t(o.Peak)
	}
	u.call.end = 0
	return c
}

// Font adds a font made by tools/font.py. Up to five fit, and the data is copied.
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

// Hebrew adds Hebrew letters. Use them with RTL.
func (u *UI) Hebrew() bool {
	return bool(C.bi_font(u.ui, &C.bi_hebrew[0], C.BI_HEBREW_SIZE))
}

// Smooth adds smooth letters and icons for colour screens.
func (u *UI) Smooth() bool {
	return bool(C.bi_font(u.ui, &C.bi_smooth[0], C.BI_SMOOTH_SIZE))
}

// RTL lays the screen out from right to left, for Hebrew and Arabic. Numbers and Latin words still read from
// left to right. Graphs, dials, maps and keyboards keep their direction.
func (u *UI) RTL(on bool) { C.bi_rtl(u.ui, C._Bool(on)) }

// Pick selects a control by its About.ID, for a screen reader that moves by itself.
func (u *UI) Pick(id uint32) { C.bi_pick(u.ui, C.uint32_t(id)) }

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
	C.bi_group(u.ui, u.text(title))
	u.call.end = 0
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
	C.bi_label(u.ui, u.text(s), u.opt(o))
}

// Title is one line, as large as fits.
func (u *UI) Title(s string, o *Opt) {
	C.bi_title(u.ui, u.text(s), u.opt(o))
}

// Icon is an icon as large as fits, with an optional name.
func (u *UI) Icon(icon, label string, o *Opt) {
	C.bi_icon(u.ui, u.text(icon), u.optional(label), u.opt(o))
}

// Status is a title with badges on the right. The last badge is the last to go when space runs out.
func (u *UI) Status(title string, badges []string, o *Opt) {
	C.bi_status(u.ui, u.text(title), u.texts(badges), C.int(len(badges)), u.opt(o))
}

// Steps is a row of up to 32 steps. now is the step being played, or -1.
func (u *UI) Steps(label string, bits *uint32, n, now int, o *Opt) Event {
	v := u.number(int32(*bits))
	e := Event(C.bi_steps(u.ui, u.text(label), (*C.uint32_t)(unsafe.Pointer(v)), C.int(n), C.int(now), u.opt(o)))
	*bits = uint32(*v)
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

// Image is a picture, dithered for the panel. fill crops it to fill the space.
func (u *UI) Image(label string, p *Picture, fill bool, o *Opt) {
	c := (*C.bi_picture)(u.call.take(int(unsafe.Sizeof(p.c))))
	*c = p.c
	c.fill = C._Bool(fill)
	C.bi_image(u.ui, u.optional(label), c, u.opt(o))
}

// Horizon is an artificial horizon, in degrees. Nose up and right wing down are positive.
func (u *UI) Horizon(label string, pitch, roll int, o *Opt) {
	C.bi_horizon(u.ui, u.optional(label), C.int(pitch), C.int(roll), u.opt(o))
}

// Tape slides past a number. Opt.Step is the distance between numbers, 10 by default.
func (u *UI) Tape(label string, v, lo, hi int32, o *Opt) {
	C.bi_tape(u.ui, u.text(label), C.int32_t(v), C.int32_t(lo), C.int32_t(hi), u.opt(o))
}

// Compass is a compass card. bug marks a bearing, or is -1.
func (u *UI) Compass(label string, heading, bug int, o *Opt) {
	C.bi_compass(u.ui, u.text(label), C.int(heading), C.int(bug), u.opt(o))
}

// Waterfall shows rows of readings from 0 to 255 as shades, newest at the top. data is a PictureGray with
// one row for each moment, and newest is the row written last. Going down the screen, it reads backwards
// from there and wraps.
func (u *UI) Waterfall(label string, data *Picture, newest int, o *Opt) {
	C.bi_waterfall(u.ui, u.optional(label), data.c.px, C.int(data.n/int(data.c.h)), C.int(data.c.h), C.int(newest), u.opt(o))
}

var (
	_ [unsafe.Sizeof(C.bi_blip{})]byte  = [unsafe.Sizeof(Blip{})]byte{}
	_ [unsafe.Sizeof(C.bi_event{})]byte = [unsafe.Sizeof(Moment{})]byte{}
)

func marks(blips []Blip) (*C.bi_blip, C.int) {
	if len(blips) == 0 {
		return nil, 0
	}
	return (*C.bi_blip)(unsafe.Pointer(&blips[0])), C.int(len(blips))
}

// Trail is where something has been, from oldest to newest. Older parts fade.
func (u *UI) Trail(label string, path []Blip, o *Opt) {
	p, n := marks(path)
	C.bi_trail(u.ui, u.optional(label), p, n, u.opt(o))
}

// Callout is names and values in a small box that points at a spot on the widget drawn just before.
// It takes no cell. x and y go from -100 to 100.
func (u *UI) Callout(x, y int, names, values []string, o *Opt) {
	n := C.int(min(len(names), len(values)))
	C.bi_callout(u.ui, C.int(x), C.int(y), u.texts(names), u.texts(values), n, u.opt(o))
}

// Input is text the user can edit in place, up to limit bytes long. OK or a touch opens a keyboard, and
// Committed means the user has finished.
func (u *UI) Input(label string, s *string, limit int, o *Opt) Event {
	size := max(limit, len(*s)) + 1
	block := u.call.take(size)
	b := unsafe.Slice((*byte)(block), size)
	b[copy(b, *s)] = 0
	e := Event(C.bi_input(u.ui, u.text(label), (*C.char)(block), C.size_t(limit+1), u.opt(o)))
	if e != None {
		*s = C.GoString((*C.char)(block))
	}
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
	C.bi_art(u.ui, u.optional(label), &d.c, C.int(frame), u.opt(o))
}

// QR is a QR code for up to 134 bytes of text. It is always dark on light. It returns false if the text is
// too long or the cell too small.
func (u *UI) QR(label, s string, o *Opt) bool {
	return bool(C.bi_qr(u.ui, u.optional(label), u.text(s), u.opt(o)))
}

// Plate is what is being edited: big in a solid block, with a name and a note beside it.
func (u *UI) Plate(label, big, note string, o *Opt) {
	C.bi_plate(u.ui, u.optional(label), u.text(big), u.optional(note), u.opt(o))
}

// Levels is up to 32 upright meters side by side. names may be nil, and at marks one of them, or is -1.
func (u *UI) Levels(label string, names []string, values []int32, lo, hi int32, at int, o *Opt) {
	if len(names) != 0 {
		values = values[:min(len(names), len(values))]
	}
	p, n := numbers(values)
	list := u.texts(names)
	if len(names) == 0 {
		list = nil
	}
	C.bi_levels(u.ui, u.optional(label), list, p, n, C.int32_t(lo), C.int32_t(hi), C.int(at), u.opt(o))
}

// Curve is a curve on a dotted grid with a fixed range, such as a filter or a heating plan.
func (u *UI) Curve(label string, data []int32, lo, hi int32, o *Opt) {
	p, n := numbers(data)
	C.bi_curve(u.ui, u.optional(label), p, n, C.int32_t(lo), C.int32_t(hi), u.opt(o))
}

// VU is a needle meter.
func (u *UI) VU(label string, v, lo, hi int32, o *Opt) {
	C.bi_vu(u.ui, u.optional(label), C.int32_t(v), C.int32_t(lo), C.int32_t(hi), u.opt(o))
}

// Wave is a recording as a waveform. The part from from up to to is solid, and the rest is faint.
func (u *UI) Wave(label string, data []int32, from, to int, o *Opt) {
	p, n := numbers(data)
	C.bi_wave(u.ui, u.optional(label), p, n, C.int(from), C.int(to), u.opt(o))
}

// Hints is what the real knobs beside the screen do now, from top to bottom. values may be nil, or go from
// 0 to 100.
func (u *UI) Hints(names []string, values []int32, o *Opt) {
	n := len(names)
	if len(values) != 0 {
		n = min(n, len(values))
	}
	p, _ := numbers(values)
	C.bi_hints(u.ui, u.texts(names), p, C.int(n), u.opt(o))
}

// Value is a number.
func (u *UI) Value(label string, v int32, o *Opt) {
	C.bi_value(u.ui, u.text(label), C.int32_t(v), u.opt(o))
}

// Meter is a number with a bar.
func (u *UI) Meter(label string, v, lo, hi int32, o *Opt) {
	C.bi_meter(u.ui, u.text(label), C.int32_t(v), C.int32_t(lo), C.int32_t(hi), u.opt(o))
}

// Scale is a number on a ruler.
func (u *UI) Scale(label string, v, lo, hi int32, o *Opt) {
	C.bi_scale(u.ui, u.text(label), C.int32_t(v), C.int32_t(lo), C.int32_t(hi), u.opt(o))
}

func numbers(data []int32) (*C.int32_t, C.int) {
	if len(data) == 0 {
		return nil, 0
	}
	return (*C.int32_t)(unsafe.Pointer(&data[0])), C.int(len(data))
}

// Spark draws past values as a graph.
func (u *UI) Spark(label string, data []int32, o *Opt) {
	p, n := numbers(data)
	C.bi_spark(u.ui, u.text(label), p, n, u.opt(o))
}

// Bars draws values side by side as columns.
func (u *UI) Bars(label string, data []int32, lo, hi int32, o *Opt) {
	p, n := numbers(data)
	C.bi_bars(u.ui, u.text(label), p, n, C.int32_t(lo), C.int32_t(hi), u.opt(o))
}

// Gauge is a number inside a dial.
func (u *UI) Gauge(label string, v, lo, hi int32, o *Opt) {
	C.bi_gauge(u.ui, u.text(label), C.int32_t(v), C.int32_t(lo), C.int32_t(hi), u.opt(o))
}

// Time is a clock or a countdown, from seconds.
func (u *UI) Time(label string, seconds int32, o *Opt) {
	C.bi_time(u.ui, u.text(label), C.int32_t(seconds), u.opt(o))
}

// Change is a number and how far it moved.
func (u *UI) Change(label string, v, before int32, o *Opt) {
	C.bi_change(u.ui, u.text(label), C.int32_t(v), C.int32_t(before), u.opt(o))
}

// Count is a number out of a total.
func (u *UI) Count(label string, v, of int32, o *Opt) {
	C.bi_count(u.ui, u.text(label), C.int32_t(v), C.int32_t(of), u.opt(o))
}

// Table is names with their values.
func (u *UI) Table(names, values []string, o *Opt) {
	n := C.int(min(len(names), len(values)))
	C.bi_table(u.ui, u.texts(names), u.texts(values), n, u.opt(o))
}

// Log is the last lines that fit, newest at the bottom.
func (u *UI) Log(lines []string, o *Opt) {
	C.bi_log(u.ui, u.texts(lines), C.int(len(lines)), u.opt(o))
}

// Notice is a message with an icon.
func (u *UI) Notice(icon, s string, o *Opt) {
	C.bi_notice(u.ui, u.text(icon), u.text(s), u.opt(o))
}

// Keys is a piano from note low, where 0 is a C. Bit 0 of down is the first key.
func (u *UI) Keys(label string, low, n int, down uint32, o *Opt) {
	C.bi_keys(u.ui, u.text(label), C.int(low), C.int(n), C.uint32_t(down), u.opt(o))
}

// Lamp is an indicator.
func (u *UI) Lamp(label string, on bool, o *Opt) {
	C.bi_lamp(u.ui, u.text(label), C._Bool(on), u.opt(o))
}

// Scope is a round plot. sweep is 0 to 255 around the circle, or -1 for none.
func (u *UI) Scope(label string, blips []Blip, sweep int, o *Opt) {
	p, n := marks(blips)
	C.bi_scope(u.ui, u.text(label), p, n, C.int(sweep), u.opt(o))
}

// Timeline draws moments on lanes.
func (u *UI) Timeline(lanes []string, moments []Moment, from, to, now int32, o *Opt) {
	var list *C.bi_event
	if len(moments) != 0 {
		list = (*C.bi_event)(unsafe.Pointer(&moments[0]))
	}
	C.bi_timeline(u.ui, u.texts(lanes), C.int(len(lanes)), list, C.int(len(moments)),
		C.int32_t(from), C.int32_t(to), C.int32_t(now), u.opt(o))
}

// Press is a button.
func (u *UI) Press(label string, o *Opt) bool {
	return C.bi_press(u.ui, u.text(label), u.opt(o)) == C.BI_COMMITTED
}

// Switch is an on/off switch.
func (u *UI) Switch(label string, on *bool, o *Opt) Event {
	v := (*C._Bool)(u.call.take(1))
	*v = C._Bool(*on)
	e := Event(C.bi_switch(u.ui, u.text(label), v, u.opt(o)))
	*on = bool(*v)
	return e
}

// Select picks one of the names.
func (u *UI) Select(label string, names []string, index *int32, o *Opt) Event {
	v := u.number(*index)
	e := Event(C.bi_select(u.ui, u.text(label), u.texts(names), C.int(len(names)), v, u.opt(o)))
	*index = int32(*v)
	return e
}

// List is a list of names that scrolls.
func (u *UI) List(label string, names []string, index *int32, o *Opt) Event {
	v := u.number(*index)
	e := Event(C.bi_list(u.ui, u.text(label), u.texts(names), C.int(len(names)), v, u.opt(o)))
	*index = int32(*v)
	return e
}

// Pads is up to 32 buttons in a grid. It returns the one that was hit, or -1.
func (u *UI) Pads(label string, names []string, across int, o *Opt) int {
	n := C.int(min(len(names), 32))
	return int(C.bi_pads(u.ui, u.text(label), u.texts(names), n, C.int(across), u.opt(o)))
}

// Range is the two ends of a range.
func (u *UI) Range(label string, from, to *int32, lo, hi int32, o *Opt) Event {
	a, b := u.number(*from), u.number(*to)
	e := Event(C.bi_range(u.ui, u.text(label), a, b, C.int32_t(lo), C.int32_t(hi), u.opt(o)))
	*from, *to = int32(*a), int32(*b)
	return e
}

// Fader is a slider.
func (u *UI) Fader(label string, value *int32, lo, hi int32, o *Opt) Event {
	v := u.number(*value)
	e := Event(C.bi_fader(u.ui, u.text(label), v, C.int32_t(lo), C.int32_t(hi), u.opt(o)))
	*value = int32(*v)
	return e
}

// Knob is a dial.
func (u *UI) Knob(label string, value *int32, lo, hi int32, o *Opt) Event {
	v := u.number(*value)
	e := Event(C.bi_knob(u.ui, u.text(label), v, C.int32_t(lo), C.int32_t(hi), u.opt(o)))
	*value = int32(*v)
	return e
}

// Stepper is a number with minus and plus.
func (u *UI) Stepper(label string, value *int32, lo, hi int32, o *Opt) Event {
	v := u.number(*value)
	e := Event(C.bi_stepper(u.ui, u.text(label), v, C.int32_t(lo), C.int32_t(hi), u.opt(o)))
	*value = int32(*v)
	return e
}

// XY is two values on a pad.
func (u *UI) XY(label string, x, y *int32, lo, hi int32, o *Opt) Event {
	cx, cy := u.number(*x), u.number(*y)
	e := Event(C.bi_xy(u.ui, u.text(label), cx, cy, C.int32_t(lo), C.int32_t(hi), u.opt(o)))
	*x, *y = int32(*cx), int32(*cy)
	return e
}

// Balance is a value with a middle, such as pan. low and high name the ends.
func (u *UI) Balance(label, low, high string, value *int32, lo, hi int32, o *Opt) Event {
	v := u.number(*value)
	e := Event(C.bi_balance(u.ui, u.text(label), u.optional(low), u.optional(high), v, C.int32_t(lo), C.int32_t(hi), u.opt(o)))
	*value = int32(*v)
	return e
}

// Ruler is a tall ruler with a tag that carries the number.
func (u *UI) Ruler(label string, value *int32, lo, hi int32, o *Opt) Event {
	v := u.number(*value)
	e := Event(C.bi_ruler(u.ui, u.text(label), v, C.int32_t(lo), C.int32_t(hi), u.opt(o)))
	*value = int32(*v)
	return e
}
