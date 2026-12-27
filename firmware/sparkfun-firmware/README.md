# Not for this board

**Do not upload these sketches to a Slice_LOAD with the ADS1234** (the board in
[`hardware/`](../../hardware)). They are SparkFun's HX711 examples, for the older
board in [`hardware-old/`](../../hardware-old).

All four drive D2 as the HX711's clock output and read D3 as its data. On the
ADS1234 board:

- D2 is the e-stop input. The buffer U4 keeps the sketches off the stop line that
  every slice in the Loaf shares. But a sketch that drives D2 blinds this Slice: it
  no longer sees a stop.
- D3 is bus INT, not an HX711's data.

They read no load cell here. The sketch for the ADS1234 board is `firmware/src/main.cpp`.
