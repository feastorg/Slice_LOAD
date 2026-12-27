# Load Cell Amplifier (LOAD)

LOAD reads up to four load cells or strain-gauge bridges with a TI
ADS1234, a 4-channel 24-bit bridge ADC with a programmable gain of 1, 2,
64 or 128 and a data rate of 10 or 80 samples per second. A TPS7A4901
low-noise regulator makes the 5 V analog rail (+5VA) that excites the
bridges and powers the ADC's analog side. The Nano sets channel, gain,
rate and power-down on digital pins and reads the conversions over SPI.

**Board:** S, 70 × 100 mm · **MCU:** Arduino Nano ·
**Generation:** G3 · details in [`slice.yaml`](slice.yaml)

> **Warning: do not run the sketches in `firmware/sparkfun-firmware/` on this
> board.** They are for an older HX711 board and drive D2 as a clock output. Here
> D2 is the e-stop input. The buffer U4 keeps them off the stop line that every
> slice in the Loaf shares, but this Slice would no longer see a stop. The only
> sketch for this board is `firmware/src/main.cpp`.

**Site:** [schematic, board renders, fab outputs and case](https://feastorg.github.io/hardware/Slice_LOAD/)

## Connections

Four 5-position screw terminals (3.5 mm) on the right-hand edge, one per
bridge. Each position is marked on the silkscreen, to the left of the
terminal, with its channel (CH1-CH4). E+ and E- are the excitation (+5VA and GNDA), A+ and A- the bridge signal, SH the cable
shield (GNDA). All four blocks face the edge and pin 1 is the lowest on each,
but the signals run in opposite order on J3/J5 and J4/J2: wire by the silk
labels. An unused or disconnected channel reads an unpredictable value, not
zero. Top to bottom:

| Ref | Label on the board | What it carries |
| --- | --- | --- |
| J3 | SH A+ A- E- E+ | bridge SIG2: pin 1 E+ (+5VA), 2 E- (GNDA), 3 A- (SIG2-), 4 A+ (SIG2+), 5 SH (GNDA) |
| J5 | SH A+ A- E- E+ | bridge SIG4: pin 1 E+ (+5VA), 2 E- (GNDA), 3 A- (SIG4-), 4 A+ (SIG4+), 5 SH (GNDA) |
| J4 | E+ E- A- A+ SH | bridge SIG3: pin 1 SH (GNDA), 2 A+ (SIG3+), 3 A- (SIG3-), 4 E- (GNDA), 5 E+ (+5VA) |
| J2 | E+ E- A- A+ SH | bridge SIG1: pin 1 SH (GNDA), 2 A+ (SIG1+), 3 A- (SIG1-), 4 E- (GNDA), 5 E+ (+5VA) |

### Wiring a load cell

Wire with the slice's power off. Colours differ between makers: go by the cell's
own sheet.

- **4 wires:** excitation to E+ and E-, signal to A+ and A-. If the reading falls
  as the load grows, swap A+ and A-.
- **6 wires:** join sense+ to the excitation+ wire in E+, and sense- to the
  excitation- wire in E-. The board has no sense inputs, so it does not correct
  for the cable's resistance: calibrate with the cable that stays on.
- **Shield:** to SH, at this end only. Leave it open at the cell, unless its maker
  says otherwise. SH is the board's analog ground, not a separate earth.
- **3 wires** (half bridges, single gauges) need completion resistors, which this
  board does not have.

The limits:

- **Excitation is 5 V and fixed**, from U3 (+5VA). Use cells rated for at least
  5 V. The ADC takes the same voltage as its reference, so the reading does not
  depend on its exact value.
- **Keep the four bridges under 100 mA in all.** Four of 350 Ω draw 57 mA. One of
  120 Ω draws 42 mA, so two at most. U3 gives 150 mA, but at 100 mA from 12 V it
  already loses 0.7 W, a rise of about 45 °C (63 °C/W, calculated).
- **Range:** ±19.5 mV at a gain of 128 and ±39 mV at 64. At 5 V that takes cells of
  up to 3.9 mV/V and 7.8 mV/V. At both gains, A+ and A- must stay between 1.5 V
  and 3.5 V, as an ordinary bridge fed from E+ and E- does.
- **Bridges only, fed only from E+ and E-. Never connect a load cell transmitter or
  amplifier (0-10 V, 4-20 mA), or a bridge with its own supply: 12 V on A+ or A-
  can destroy the ADC.** Each signal line has only 1 kΩ in front of the ADC, no
  clamp. 12 V then puts about 6 mA into the ADC with the slice on and about 11 mA
  with it off, where its absolute maximum is 10 mA (calculated).
- **There is no excitation without the bus 12 V.** On USB alone the readings mean
  nothing.
- The four channels share one ground, joined to the bus ground. There is no
  isolation.

## Nano pin map

| Pin | Net | Purpose |
| --- | --- | --- |
| D2 | (E-stop) | E-stop input, LOW = stop, through the buffer U4 |
| D3 | INT | bus INT |
| D4 | SYNC | bus SYNC |
| D5 | LED | WS2812B status LED |
| D6 | GAIN_SEL_1 | ADS1234 gain select G1 |
| D7 | GAIN_SEL_0 | ADS1234 gain select G0 |
| D8 | CH_SEL_0 | ADS1234 channel select A0 |
| D9 | CH_SEL_1 | ADS1234 channel select A1 |
| D10 | SPEED | ADS1234 data rate: LOW 10 SPS, HIGH 80 SPS |
| D11 | PWDN | ADS1234 power-down |
| D12 | MISO | ADS1234 data out |
| D13 | SCK | ADS1234 serial clock |
| A4 / A5 | I2C_DAT / I2C_CLK | bus I2C |

G1/G0 = 00, 01, 10, 11 give a gain of 1, 2, 64, 128; A1/A0 = 00, 01, 10, 11
select channel 1, 2, 3, 4 (ADS1234 data sheet SBAS350G, Tables 8-3 and 8-2).

R18 (22k) holds PWDN low, and the ADC in power-down, until firmware drives the
pin, also while the Nano resets. At power-up and after every Nano reset, firmware
must wait until both supplies are up, 100 ms is ample, then drive PWDN high, low
and high again, each step at least 26 µs (section 8.4.5).

**Do not use the SPI peripheral or `SPI.begin()`:** D11 is PWDN and D10 is SPEED.
Clock D13 and read D12 in software.

## Status

- Built: not yet built. The silkscreen title reads
  `BREAD Slice / Load Cell / Amplifier / SLC_LOAD / G3 r1 12-2026`.
- Assembly: snap the JLC panel's rails off and sand the edge before soldering the
  hand parts; a break-off tab sits partly in front of D1.
- Hand parts: A1 (Arduino A000005), D1, J1 (Sullins PPTC101LGBN-RC) and J2-J5 (4UCON 20223),
  all on the front.
- Tested: no bench records yet. The first power-up is in [Testing](docs/testing.md).
- Known issues:
  [#2](https://github.com/feastorg/Slice_LOAD/issues/2) (r2: close the
  GND slots under the ADC bus and finish the excitation feed),
  [#9](https://github.com/feastorg/Slice_LOAD/issues/9) (core v1
  follow-ups).

## Use

The 5 V buck starts at about 7.6 V on the bus (8.1 V at most) and stops at about 6.7 V (7.4 V at
most), so it stays off while only USB feeds the Slice. USB still puts about 4 V on the bus of an
unpowered Loaf: do not plug USB into a Slice there. Unplug it before you switch the Loaf off: other
Slices may lack this protection.

Firmware: `firmware/src/` holds a test sketch for the bench. It prints each reading
as a percentage of full scale and the e-stop input, and sets the channel, the gain
and the rate on single characters. [Testing](docs/testing.md) uses it. It does no
calibration, and it has not run on hardware.

`firmware/sparkfun-firmware/` holds
SparkFun's HX711 examples, which go with the earlier HX711 design in
`hardware-old/`, not with the ADS1234. Do not run them here: they drive
D2, the e-stop input (see the warning at the top).

**D2 is the stack's e-stop.** Never make it an output and never switch its pull-up on: U4 keeps
such a sketch from holding the other Slices at run, but this Slice would no longer see a stop.
Do not run example sketches that use pins 2 to 5: D3, D4 and D5 are INT, SYNC and the status LED.
([Slice firmware](https://github.com/feastorg/bread-infra/blob/main/spec/slice/firmware.md#e-stop-input))
