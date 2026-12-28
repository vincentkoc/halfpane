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
