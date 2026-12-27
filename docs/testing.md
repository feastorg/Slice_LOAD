---
title: "Testing Instructions"
description: "First power-up and first checks for the load cell amplifier."
---

# Testing

The board is not built, so nothing has been measured. If a step fails, switch off, do what it says, and
repeat it before you go on. Values marked "calculated" are mine.

- **The test sketch** is in `firmware/src/`, for steps 5 to 11. Load it from the repo's root:
  `pio run -d firmware -t upload`, then `pio device monitor -d firmware`, 115200 baud. It has not run on a
  board. **Do not load the sketches in `firmware/sparkfun-firmware/`:** they are for another board and drive
  the e-stop input.
  - It prints a line for each reading, such as `CH1 x128 D2=0 60.02 %`: the channel, the gain, D2, where 0
    is stop, and the ADC's code as a percentage of 2²³, not averaged. It starts at channel 1, a gain of 128
    and 10 readings a second.
  - Single characters: `1` to `4` set the channel, `h` and `f` a gain of 64 or 128, and `s` changes between
    10 and 80 readings a second. After each of them the lines stop for up to a second: it leaves out the
    four readings in which the ADC still settles.
  - `NO DATA, D12 stays HIGH` (or `LOW`) once a second in place of the percentage: the ADC does not answer.
    That is no reading.
  - D1 is blue for a second after a reset, then red while D2 is 0 and green while it is 1. **Without the
    stop lead `D2=0` and red are right.** Opening the monitor usually resets the Nano, and the settings with
    it.
  - On the desk, with the Nano alone, `NO DATA, D12 stays HIGH` and any `D2` are right. In the board on
    USB alone the ADC has no analog supply: `NO DATA` or any percentage is right.
- **You need** a 5 V Nano, and two 1 × 15 sockets for it, soldered in its place; a 12 V bench supply with a
  current limit and an output switch; a meter; an oscilloscope; 100 Ω, 1 W; two of 1 kΩ 1 % and one of 4.7 Ω
  1 % for the **test bridge**; the **stop lead**, a wire with 1 kΩ and a switch in it; a load cell for 5 V
  or more, with its datasheet; and at the end a Loaf with its e-stop wired.
- **What can hurt:** nothing protects against reversed polarity on J1. The ADC has no clamps: **no supply
  and no transmitter ever goes on A+ or A-,** only a bridge fed from E+ and E-. This board drives nothing,
  so nothing starts when the stop is released.
- **"Switch off"** means: USB out, then the 12 V. Wait until +5V reads under 1 V.
- **If something smokes or gets hot: the 12 V first, at the supply's output switch (in the Loaf, the Loaf's
  supply), then USB.**
- **Where to clip.** GND is J1 pins 1, 5 and 10, and every `E-` and `SH` of J2 to J5. The oscilloscope's
  ground is earthed and goes to GND only. +5V is C16, on the front below U2, the end nearer the bus socket.
- **Read the label at each terminal.** `CH1` and `CH3` run in the opposite order to `CH2` and `CH4`.

## Before power

1. **Look.** Lay the board on something that does not conduct, with the Nano out of its socket. D2, C18 and
   C19 stay empty. D1 shines out over the nearest board edge, and its pin 1 is at the end nearer the bus
   socket.
2. **Measure,** meter on ohms. A climbing reading can take a minute.

   | Red lead | Black lead | Good | If not |
   | --- | --- | --- | --- |
   | J1 pin 2 (12V) | GND | climbs above 10 kΩ | near 0: a short near U1, U3, C1 or C11 |
   | +5V | GND | climbs above 1 kΩ | near 0: a short near U1, L1, U2 or D1 |
   | U1 pin 1 (back, at `*`), on the pin itself | +5V | under 1 Ω | solder it: without it +5V can rise far above 5 V |
   | `E+` of CH1 | GND | climbs above 10 kΩ | near 0: a short at a terminal, C14 or U2 |
   | `E+` of CH1 | `E+` of CH2, CH3 and CH4 | under 1 Ω | a terminal is badly soldered |
   | each `A+` and `A-` | GND | climbs above 10 kΩ | near 0: a short at that terminal or at U2 |
   | `E+` of CH1 | each `A+` and `A-` | climbs above 10 kΩ | near 0: the same. The leads this way round: turned, a good board reads a diode |

## First power

Off the Loaf, J2 to J5 empty, Nano out. 12 V supply: minus to J1 pin 1 ("GND"), plus to J1 pin 2 ("12V"),
**limit 0.1 A**. Put the wires on with the output off, and check the polarity with the meter first. Pin 3,
beside the plus, is the bus clock: 12 V must not touch it.

3. Set 6 V and switch on: +5V stays near 0 V. Raise it slowly to 12 V: +5V comes at 7.1 to 8.1 V and reads
   4.9 to 5.1 V. The supply shows under 20 mA (calculated). Lower it: +5V goes at 6.1 to 7.4 V.
   - +5V above 5.3 V: the 12 V off at once, then check U1's pin 1. Supply at its limit: back to step 2.
   - +5V missing or late: check R19, R20, U1 and L1.
4. **The excitation.** At 12 V each `E+` reads 4.85 to 5.15 V to its own `E-` (calculated). Switch off, put
   the 100 Ω from `E+` to `E-` of CH1, and switch on: 50 mA more from the supply, and all four still read
   4.85 V or more. That is about the load of four 350 Ω cells. Then switch off and take the 100 Ω off.
   - Wrong at all four: R9, R10, R11 or U3. **Above 5.3 V: put no cell on it, and the ADC is at its limit.**
     Wrong at one: that terminal.

## USB and 12 V together

5. Switch off, and put the Nano in, its USB socket over the word "USB". Load the test sketch, the 12 V still
   off: +5V reads 4.3 to 5.0 V. The LED is red, and lines come.
   - Less, or something warm: USB out, back to step 2. LED dark: check D1.
6. 12 V limit 0.3 A. Oscilloscope on +5V, single shot, trigger at 5.3 V. Switch the 12 V on with USB in: the
   peak stays under 5.5 V, and +5V then reads 4.9 to 5.1 V. This once: normally the 12 V comes first. Switch
   the 12 V off, wait 10 s, and repeat with the trigger halfway between the two readings of +5V: it must
   fire, or the first result proves nothing. Take the oscilloscope off.
   - Above 5.5 V: check R19 and R20, and until then never have USB and 12 V on together.

## Functions and e-stop

From here on: 12 V on first, then USB. If the 12 V came later or was gone for a moment, press the Nano's
reset button: the ADC needs its start sequence with both supplies up. Without it the lines can look right
and be wrong. On USB alone the readings mean nothing. An open channel reads anything.

7. **The test bridge** takes the place of a load cell and cannot be broken: `E+` – 1 kΩ – `A+` – 4.7 Ω –
   `A-` – 1 kΩ – `E-`. Put it on CH1, everything off. Switch on, `1`: 58.5 to 61.5 % at a gain of 128,
   whatever the exact +5 V, and `h`: 29 to 31 % at 64. `f` again. `s`: 80 lines a second instead of 10, the
   same value.
   - The same with the sign turned: `A+` and `A-` are swapped. 100 %: a wire of the bridge is off. Half or
     double: the gain pins.
   - `NO DATA`: press the Nano's reset button once. If it stays, check R14, R15 and R18, and U2's soldering.
   - Switch off, move it to CH2, and send `2`. Then CH3 and CH4. Each reads the same within 0.5 %. The
     channels beside it do not follow, or the channel pins are wrong.
8. **Zero.** On the last channel, switched off, a wire in place of the 4.7 Ω: −0.5 to 0.5 %. Then switch
   off, and take the test bridge off.
9. **E-stop.** The LED is still red. The stop lead, closed, from `E+` of CH2 to J1 pin 6 ("ESTOP"), touching
   no other pin: `E+` is 5 V and sits on a screw. Switch on: green, D2 HIGH. Open it: red, D2 LOW, and the
   readings go on.
   - Always red: J1 pin 6 should read about 5 V. Check R16, U4 and R21. Always green: U4, R17.
   - In both cases switch off, and take the stop lead and the 12 V supply's wires off.
10. **In the Loaf.** Seat the Slice with the Loaf off, no other Slice in it, and its stop pressed. Loaf on,
    then USB: red. Release the stop: green. Each `E+` still reads 4.85 to 5.15 V. Then USB out first, and
    the Loaf off.
11. **A load cell, last.** With the meter and its datasheet find its four wires: the excitation pair has the
    resistance that the sheet gives. Everything off, then `E+`, `E-`, `A+`, `A-` by their labels, and its
    shield to `SH`. Loaf on, USB. At rest it reads well inside ±100 %. Load it by hand, lightly: the reading
    moves one way and comes back.
    - It falls under load: swap `A+` and `A-`, everything off. It stays at ±100 %: a wire is off or in the
      wrong place, or the cell gives more than 3.9 mV/V. Use `h`.
    - Then switch off, and add the others one at a time. All together take under 100 mA from `E+`: four of
      350 Ω are fine, of 120 Ω two at most.

**A board that passes this page is still not ready for** weighing: each channel needs a calibration with a
known load, with the cable that stays on. Also not tested: noise, drift with temperature, INT, SYNC, I2C and
four cells for hours in a closed case.

## Results

| What (step first) | Expected | Read | Date |
| --- | --- | --- | --- |
| Board number, sketch, instruments | | | |
| 3: +5V comes, reads, goes | 7.1 to 8.1 V, 4.9 to 5.1 V, 6.1 to 7.4 V | | |
| 4: `E+` of CH1 to CH4, empty / with 100 Ω | 4.85 to 5.15 V / 4.85 V or more | | |
| 6: peak on +5V | under 5.5 V | | |
| 7: test bridge on CH1 to CH4, gain 128 | 58.5 to 61.5 % | | |
| 7: gain 64 | 29 to 31 % | | |
| 8: zero | −0.5 to 0.5 % | | |
| 11: cell at rest, and its type | inside ±100 % | | |
| 9 and 10: as written | yes | | |
