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
> D2 is the e-stop input, wired through 1 kΩ (R16) to the stop line that every
> slice in the Loaf shares: a HIGH on D2 holds an open stop line at run, and a LOW
> pulls a running line down, to a stop or to a level that slices may read either
> way. There is no firmware for this board yet.

**Site:** [schematic, board renders, fab outputs and case](https://feastorg.github.io/hardware/Slice_LOAD/)

## Connections

Four 5-position screw terminals (3.5 mm) on the right-hand edge, one per
bridge. Each position is marked on the silkscreen: E+ and E- are the
excitation (+5VA and GNDA), A+ and A- the bridge signal, SH the cable
shield (GNDA). Two of the four are turned the other way, so pin 1 is not
in the same place on each: wire by the silk labels. Top to bottom:

| Ref | Label on the board | What it carries |
| --- | --- | --- |
| J3 | SH A+ A- E- E+ | bridge SIG2: pin 1 E+ (+5VA), 2 E- (GNDA), 3 A- (SIG2-), 4 A+ (SIG2+), 5 SH (GNDA) |
| J5 | SH A+ A- E- E+ | bridge SIG4: pin 1 E+ (+5VA), 2 E- (GNDA), 3 A- (SIG4-), 4 A+ (SIG4+), 5 SH (GNDA) |
| J4 | E+ E- A- A+ SH | bridge SIG3: pin 1 SH (GNDA), 2 A+ (SIG3+), 3 A- (SIG3-), 4 E- (GNDA), 5 E+ (+5VA) |
| J2 | E+ E- A- A+ SH | bridge SIG1: pin 1 SH (GNDA), 2 A+ (SIG1+), 3 A- (SIG1-), 4 E- (GNDA), 5 E+ (+5VA) |

## Nano pin map

| Pin | Net | Purpose |
| --- | --- | --- |
| D2 | (E-stop) | E-stop input, LOW = stop: bus E_STOP through R16 (1k), 100k pull-down R17 |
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

The schematic's tables: G0/G1 = 00, 01, 10, 11 give a gain of 1, 2, 64,
128; A0/A1 = 00, 01, 10, 11 select channel 1, 2, 3, 4.

## Status

- Built: not yet built. The silkscreen title reads
  `BREAD Slice / Load Cell / Amplifier / SLC_LOAD / G3 r1 12-2026`.
- Assembly: snap the JLC panel's rails off and sand the edge before soldering the
  hand parts; a break-off tab sits partly in front of D1.
- Tested: no bench records yet.
- Known issues:
  [#2](https://github.com/feastorg/Slice_LOAD/issues/2) (r2: close the
  GND slots under the ADC bus and finish the excitation feed),
  [#9](https://github.com/feastorg/Slice_LOAD/issues/9) (core v1
  follow-ups).

## Use

Firmware: none for this board yet. `firmware/sparkfun-firmware/` holds
SparkFun's HX711 examples, which go with the earlier HX711 design in
`hardware-old/`, not with the ADS1234. Do not run them here: they drive the
e-stop line (see the warning at the top). A sketch for this board must read
the e-stop (D2 on a Nano) with no internal pull-up, as
[Slice firmware](https://github.com/feastorg/bread-infra/blob/main/spec/slice/firmware.md#e-stop-input)
requires of a G3 board.
