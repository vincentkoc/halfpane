// Command parity prints the checksum of the parity screen. It runs under Go and TinyGo.
package main

import (
	"fmt"

	bistable "github.com/vincentkoc/bistable/go"
)

type hash uint32

func (h *hash) Flush(_ bistable.Rect, pixels []byte, _ bistable.Plane) {
	for _, b := range pixels {
		*h = (*h ^ hash(b)) * 16777619
	}
}
func (h *hash) Refresh(bistable.Rect, bool) {}
func (h *hash) Busy() bool                  { return false }

func main() {
	h := hash(2166136261)
	ui, err := bistable.NewUI(bistable.Panel{Width: 296, Height: 128}, &h, 2048, 37*16)
	if err != nil {
		panic(err)
	}
	pan, mode, level, fan := int32(25), int32(1), int32(40), true
	ui.Begin(0)
	ui.Rows(2)
	ui.Cols(3)
	ui.Meter("GAIN", 70, 0, 100, nil)
	ui.Knob("PAN", &pan, 0, 100, nil)
	ui.Value("TEMP", 215, &bistable.Opt{Decimals: 1, Unit: "°C"})
	ui.Done()
	ui.Auto(4, 60, 20)
	ui.Switch("FAN", &fan, nil)
	ui.Select("MODE", []string{"A", "B", "C"}, &mode, nil)
	ui.Fader("MIX", &level, 0, 100, nil)
	ui.Lamp("LINK", true, nil)
	ui.Done()
	ui.Done()
	if _, err := ui.End(); err != nil {
		panic(err)
	}
	ui.Close()
	others()
	pictures()
	waterfall()
	studio()
	fmt.Printf("%08x\n", uint32(h))
}

func others() {
	var h hash
	ui, err := bistable.NewUI(bistable.Panel{Width: 320, Height: 240, Format: bistable.RGB565}, &h, 4096, 640*8)
	if err != nil {
		panic(err)
	}
	if !ui.Icons() || !ui.Smooth() {
		panic("fonts did not load")
	}
	index, from, to := int32(1), int32(20), int32(80)
	ui.Begin(0)
	if cell := ui.Peek(); cell.W < 300 || cell.W > 320 || cell.H < 220 || cell.H > 240 {
		panic("the first cell is not the whole screen")
	}
	ui.Auto(12, 70, 40)
	ui.Gauge("CPU", 40, 0, 100, nil)
	ui.Bars("BANDS", []int32{1, 5, 3, 9}, 0, 10, nil)
	ui.Time("LEFT", 75, nil)
	ui.Change("TEMP", 21, 19, nil)
	ui.Count("STEPS", 700, 1000, nil)
	ui.Table([]string{"IP", "UP"}, []string{"10.0.0.2", "3 D"}, nil)
	ui.Log([]string{"BOOT", "READY"}, nil)
	ui.Notice(bistable.IconAlert, "DOOR OPEN", nil)
	ui.Keys("KEYS", 0, 12, 0x91, nil)
	ui.List("MODE", []string{"A", "B", "C"}, &index, nil)
	hit := ui.Pads("PADS", []string{"1", "2", "3", "4"}, 2, nil)
	ui.Range("LOOP", &from, &to, 0, 100, nil)
	ui.Done()
	if out, err := ui.End(); err != nil || out != bistable.Drew || hit != -1 || index != 1 || from != 20 || to != 80 {
		panic("the other widgets did not draw")
	}
	ui.Close()
}

func studio() {
	var h hash
	ui, err := bistable.NewUI(bistable.Panel{Width: 320, Height: 240}, &h, 8192, 40*16)
	if err != nil {
		panic(err)
	}
	bits := []byte{0xF0, 0x90, 0x90, 0xF0, 0x00, 0x60, 0x60, 0x00}
	box := bistable.NewDrawing(bits, 4, 4, 2)
	if box == nil || bistable.NewDrawing(bits, 4, 4, 3) != nil {
		panic("drawings were not checked")
	}
	pan, send := int32(-14), int32(60)
	for i, want := range []bistable.Outcome{bistable.Drew, bistable.Idle, bistable.Drew} {
		ui.Begin(uint32(i))
		ui.Auto(12, 70, 50)
		ui.Plate("TR", "4", "ST", nil)
		ui.Levels("OUT", []string{"L", "R"}, []int32{40, 70, 90}, 0, 100, 1, nil)
		ui.Levels("", nil, []int32{40, 70, 90}, 0, 100, -1, nil)
		ui.Curve("EQ", []int32{0, 5, 9, 9}, 0, 10, nil)
		ui.VU("COMP", 40, 0, 100, nil)
		ui.Wave("TRIM", []int32{1, 9, 4, 7, 2}, 1, 3, nil)
		ui.Hints([]string{"HIGH", "MID"}, nil, nil)
		ui.Hints([]string{"HIGH", "MID"}, []int32{80, 20}, nil)
		ui.Art("BEAT", bistable.ArtMetronome(), i/2, nil)
		ui.Art("", box, i/2, nil)
		ui.Balance("PAN", "L", "R", &pan, -50, 50, nil)
		ui.Ruler("SEND", &send, 0, 100, nil)
		ui.Done()
		if out, err := ui.End(); err != nil || out != want || pan != -14 || send != 60 {
			panic("the studio widgets did not draw")
		}
	}
	ui.Begin(9)
	if !ui.QR("", "WIFI:T:WPA;S:Bench;P:tea;;", nil) {
		panic("the QR code did not fit")
	}
	if _, err := ui.End(); err != nil {
		panic(err)
	}
	ui.Close()
	box.Free()
}

func waterfall() {
	var h hash
	ui, err := bistable.NewUI(bistable.Panel{Width: 320, Height: 240}, &h, 4096, 40*16)
	if err != nil {
		panic(err)
	}
	band := bistable.NewPicture(make([]byte, 32*8), 32, 8, bistable.PictureGray)
	path := []bistable.Blip{{X: -50, Y: -50}, {Y: 20}, {X: 60, Y: 40, Mark: bistable.Diamond, Ink: bistable.AccentD}}
	name, last := "ab", bistable.None
	for i, want := range []bistable.Outcome{bistable.Drew, bistable.Drew, bistable.Waiting} {
		if i == 1 {
			band.SetRow(7, []byte{9, 99, 255})
			ui.Touch(20, 180, true)
			ui.Touch(20, 180, false)
		}
		if i == 2 {
			for _, c := range []byte("cd\bd\r") {
				ui.Type(c)
			}
		}
		ui.Begin(uint32(i))
		ui.Rows(2)
		ui.Cols(2)
		ui.Waterfall("BAND", band, 3, nil)
		ui.Callout(0, 0, []string{"HZ"}, []string{"440"}, nil)
		ui.Trail("", path, nil)
		ui.Done()
		last = ui.Input("NAME", &name, 3, nil)
		ui.Done()
		if out, err := ui.End(); err != nil || out != want {
			panic("the waterfall did not draw")
		}
	}
	if name != "abd" || last != bistable.Committed {
		panic("typing gave " + name)
	}
	ui.Close()
	band.Free()
}

func pictures() {
	var h hash
	panel := bistable.Panel{Width: 320, Height: 240, PaperIsOne: true}
	gray := make([]byte, 40*30)
	for i := range gray {
		gray[i] = byte(i)
	}
	photo := bistable.NewPicture(gray, 40, 30, bistable.PictureGray)
	ready := panel.Dither(photo, 100, 60)
	if ready == nil || bistable.NewPicture(gray, 41, 30, bistable.PictureGray) != nil {
		panic("pictures were not checked")
	}
	ui, err := bistable.NewUI(panel, &h, 4096, 40*16)
	if err != nil {
		panic(err)
	}
	for i, want := range []bistable.Outcome{bistable.Drew, bistable.Idle, bistable.Drew} {
		if i == 2 {
			photo.Update(gray)
		}
		ui.Begin(uint32(i))
		ui.Auto(5, 90, 90)
		ui.Image("LIVE", photo, true, nil)
		ui.Image("", ready, false, nil)
		ui.Horizon("", 5, -12, nil)
		ui.Tape("ALT", 2480, 0, 9000, &bistable.Opt{Step: 100})
		ui.Compass("HDG", 42, 90, nil)
		ui.Done()
		if out, err := ui.End(); err != nil || out != want {
			panic("pictures did not draw")
		}
	}
	ui.Close()
	photo.Free()
	ready.Free()
}
