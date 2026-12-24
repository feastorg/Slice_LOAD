# Not for this board

**Do not upload these sketches to a Slice_LOAD with the ADS1234** (the board in
[`hardware/`](../../hardware)). They are SparkFun's HX711 examples, for the older
board in [`hardware-old/`](../../hardware-old).

All four drive D2 as the HX711's clock output and read D3 as its data. On the
ADS1234 board:

- D2 is the e-stop input. It connects through R16 (1 kΩ) to bus pin 6, the stop
  line that every slice in the Loaf shares.
  - The sketches hold D2 LOW most of the time. That pulls a running line down: to
    about 0.5 V against a 10 kΩ pull-up, which is a stop, but only to about 2.4 V
    against a chain fed through 1 kΩ, where a slice may read either level.
  - `SparkFun_HX711_PowerTest` also holds D2 HIGH for 5 s at a time. While the stop
    chain is open, that lifts the line above 4 V with up to about 20 slices, so the
    other slices read run instead of stop.
- D3 is bus INT, not an HX711's data.

They read no load cell here. There is no firmware for the ADS1234 board yet.
