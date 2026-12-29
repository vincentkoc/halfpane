//go:build tinygo

// Command xiao-epaper runs a room display on Seeed's XIAO 7.5" ePaper Panel (ESP32-C3, 800×480).
package main

import (
	"machine"
	"time"

	halfpane "github.com/vincentkoc/halfpane/go"
)

const (
	width, height, rows = 800, 480, 16

	pinReset = machine.GPIO2
	pinCS    = machine.GPIO3
	pinBusy  = machine.GPIO4
	pinDC    = machine.GPIO5
	pinClock = machine.GPIO8
	pinData  = machine.GPIO10
)

const (
	panelSetting   = 0x00
	powerSetting   = 0x01
	powerOff       = 0x02
	powerOn        = 0x04
	booster        = 0x06
	oldPicture     = 0x10
	show           = 0x12
	newPicture     = 0x13
	twoChips       = 0x15
	border         = 0x50
	gateTiming     = 0x60
	resolution     = 0x61
	window         = 0x90
	windowOn       = 0x91
	windowOff      = 0x92
	fixTemperature = 0xE0
	temperature    = 0xE5
)

type stage int

const (
	asleep stage = iota
	showing
	stopping
)

type screen struct {
	spi     *machine.SPI
	stage   stage
	shownAt time.Time
}

func (s *screen) send(code byte, data ...byte) {
	pinDC.Low()
	s.write([]byte{code})
	pinDC.High()
	if len(data) > 0 {
		s.write(data)
	}
}

func (s *screen) write(data []byte) {
	pinCS.Low()
	if err := s.spi.Tx(data, nil); err != nil {
		println("spi:", err.Error())
	}
	pinCS.High()
}

func working() bool { return !pinBusy.Get() }

func waitForPanel() {
	time.Sleep(20 * time.Millisecond)
	for working() {
		time.Sleep(time.Millisecond)
	}
}

func (s *screen) window(r halfpane.Rect) {
	right, bottom := r.X+r.W-1, r.Y+r.H-1
	s.send(window, byte(r.X>>8), byte(r.X), byte(right>>8), byte(right),
		byte(r.Y>>8), byte(r.Y), byte(bottom>>8), byte(bottom), 1)
}

// Flush sends one strip of the picture.
func (s *screen) Flush(r halfpane.Rect, pixels []byte, plane halfpane.Plane) {
	s.send(windowOn)
	s.window(r)
	if plane == halfpane.Old {
		s.send(oldPicture)
	} else {
		s.send(newPicture)
	}
	s.write(pixels)
	s.send(windowOff)
}

// Refresh starts to show the picture. Busy says when it is done.
func (s *screen) Refresh(r halfpane.Rect, full bool) {
	if full {
		s.send(border, 0x10, 0x07)
		s.send(fixTemperature, 0)
	} else {
		s.send(border, 0xA9, 0x07)
		s.send(fixTemperature, 2)
		s.send(temperature, 0x6E)
	}
	s.send(powerOn)
	waitForPanel()
	if !full {
		s.send(windowOn)
		s.window(r)
	}
	s.shownAt = time.Now()
	s.send(show)
	time.Sleep(20 * time.Millisecond)
	s.stage = showing
}

// Busy reports whether the panel is still working. It switches the high voltage off after each refresh.
func (s *screen) Busy() bool {
	if working() {
		return true
	}
	if s.stage == showing {
		println("refresh took", time.Since(s.shownAt).Milliseconds(), "ms")
		s.send(windowOff)
		s.send(powerOff)
		s.stage = stopping
		time.Sleep(20 * time.Millisecond)
		return true
	}
	s.stage = asleep
	return false
}

func startScreen() *screen {
	for _, p := range []machine.Pin{pinReset, pinCS, pinDC} {
		p.Configure(machine.PinConfig{Mode: machine.PinOutput})
	}
	pinBusy.Configure(machine.PinConfig{Mode: machine.PinInput})
	pinCS.High()
	s := &screen{spi: machine.SPI2}
	if err := s.spi.Configure(machine.SPIConfig{Frequency: 10e6, SCK: pinClock, SDO: pinData, SDI: machine.NoPin, CS: machine.NoPin}); err != nil {
		println("spi:", err.Error())
	}
	pinReset.Low()
	time.Sleep(20 * time.Millisecond)
	pinReset.High()
	time.Sleep(20 * time.Millisecond)
	waitForPanel()
	s.send(powerSetting, 0x07, 0x07, 0x3F, 0x3F)
	s.send(booster, 0x17, 0x17, 0x28, 0x17)
	s.send(panelSetting, 0x1F)
	s.send(resolution, width>>8, width&255, height>>8, height&255)
	s.send(twoChips, 0)
	s.send(gateTiming, 0x22)
	return s
}

func main() {
	time.Sleep(2 * time.Second)
	epd := startScreen()
	panel := halfpane.EPaper(width, height)
	panel.Zoom = 2
	ui, err := halfpane.NewUI(panel, epd, 6144, width/8*rows)
	if err != nil {
		println(err.Error())
		return
	}
	ui.Icons()

	start := time.Now()
	target, mode, fan := int32(215), int32(1), true
	history := make([]int32, 48)
	for i := range history {
		history[i] = 205 + int32((i*7)%13) - int32(i%5)
	}
	degrees := &halfpane.Opt{Decimals: 1, Unit: "°C"}
	percent := &halfpane.Opt{Unit: "%"}
	for {
		now := uint32(time.Since(start).Milliseconds())
		minutes := int32(now / 60000)
		ui.Begin(now)
		ui.Rows(2, -12, 1)
		ui.Status("LIVING ROOM", []string{halfpane.IconWifi3, halfpane.IconBattery3}, nil)
		ui.Auto(6, 110, 60)
		ui.Value("INSIDE", 210+minutes%8, degrees)
		ui.Spark("TODAY", history, degrees)
		ui.Meter("HUMIDITY", 48, 0, 100, percent)
		ui.Fader("TARGET", &target, 150, 300, degrees)
		ui.Select("MODE", []string{"OFF", "HEAT", "COOL"}, &mode, nil)
		ui.Switch("FAN", &fan, nil)
		ui.Done()
		ui.Done()
		outcome, err := ui.End()
		if err != nil {
			println(err.Error())
			return
		}
		if outcome == halfpane.Drew {
			println("drew at", now, "ms")
		}
		wait, ok := ui.WakeMs()
		if !ok || wait > 1000 {
			wait = 1000
		}
		time.Sleep(time.Duration(max(wait, 20)) * time.Millisecond)
	}
}
