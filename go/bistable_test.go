package bistable

import "testing"

type nowhere struct{}

func (nowhere) Flush(Rect, []byte, Plane) {}
func (nowhere) Refresh(Rect, bool)        {}
func (nowhere) Busy() bool                { return false }

func page(t testing.TB) func() {
	ui, err := NewUI(Panel{Width: 128, Height: 128, Format: MonoPages}, nowhere{}, 8192, 2048)
	if err != nil {
		t.Fatal(err)
	}
	t.Cleanup(ui.Close)
	value, on, index, now := int32(40), true, int32(1), uint32(0)
	names, history := []string{"LOW", "HIGH"}, []int32{4, 8, 2, 9, 5}
	path := []Blip{{X: -50, Y: 20}, {X: 10, Y: -30, Mark: Diamond}}
	detail := &Opt{Unit: "C", Decimals: 1, History: history}
	return func() {
		now += 16
		ui.Begin(now)
		ui.Auto(8, 40, 20)
		ui.Value("ROOM", 215, detail)
		ui.Meter("LEVEL", 60, 0, 100, nil)
		ui.Fader("GAIN", &value, 0, 100, detail)
		ui.Switch("PUMP", &on, nil)
		ui.Select("MODE", names, &index, nil)
		ui.Spark("DAY", history, nil)
		ui.Trail("PATH", path, nil)
		ui.Table(names, names, nil)
		ui.Done()
		if _, err := ui.End(); err != nil {
			t.Fatal(err)
		}
	}
}

func TestFramesDoNotAllocate(t *testing.T) {
	frame := page(t)
	frame()
	if n := testing.AllocsPerRun(100, frame); n != 0 {
		t.Errorf("a frame allocates %v times", n)
	}
}

func BenchmarkFrame(b *testing.B) {
	frame := page(b)
	b.ReportAllocs()
	for i := 0; i < b.N; i++ {
		frame()
	}
}

type ear struct {
	nowhere
	heard []About
}

func (e *ear) Tell(a About) { e.heard = append(e.heard, a) }

func TestTellsWhatTheScreenShows(t *testing.T) {
	for _, rtl := range []bool{false, true} {
		e := &ear{}
		ui, err := NewUI(Panel{Width: 128, Height: 64, Format: MonoPages}, e, 2048, 1024)
		if err != nil {
			t.Fatal(err)
		}
		if !ui.Hebrew() {
			t.Fatal("no room for the Hebrew letters")
		}
		ui.RTL(rtl)
		level, fan := int32(40), true
		for pass := 0; pass < 2; pass++ {
			e.heard = nil
			ui.Begin(uint32(pass))
			ui.Rows(3)
			ui.Value("\u05d0", 7, nil)
			ui.Fader("MIX", &level, 0, 100, nil)
			ui.Switch("FAN", &fan, nil)
			ui.Done()
			if _, err := ui.End(); err != nil {
				t.Fatal(err)
			}
			for i, want := range []string{"\u05d0, 7", "MIX, 40", "FAN, ON"} {
				a := e.heard[i]
				if a.Said != want || a.Kind.Control() != (i > 0) || a.Selected != (pass == 1 && i == 2) {
					t.Errorf("pass %d: %+v, want %q", pass, a, want)
				}
			}
			ui.Pick(e.heard[2].ID)
		}
		ui.Close()
	}
}
