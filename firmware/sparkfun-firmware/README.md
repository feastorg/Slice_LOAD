# Not for this board

**Do not upload these sketches to a Slice_LOAD with the ADS1234** (the board in
[`hardware/`](../../hardware)). They are SparkFun's HX711 examples, for the older
board in [`hardware-old/`](../../hardware-old).

All four drive D2 as the HX711's clock output and read D3 as its data. On the
ADS1234 board:

- D2 is the e-stop input. It connects through R16 (1 kΩ) to bus pin 6, the stop
  line that every slice in the Loaf shares. While the stop chain is open, the
  slices' 100 kΩ pull-downs hold that line LOW, which means stop. A HIGH on D2
  lifts it above 4 V, so the other slices read run. A LOW on D2 pulls the line
  down and can stop them.
- D3 is bus INT, not an HX711's data.

They read no load cell here. There is no firmware for the ADS1234 board yet.
