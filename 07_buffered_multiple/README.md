# #07: Buffered Multiple

Copies signals without loading their source: two inputs, each copied to four buffered outputs. Input 2 is normalled to
input 1, so with only input 1 patched, all eight outputs carry input 1. Every output has its own op-amp, so a short
or a heavy load on one output doesn't affect the others or the source. There are no panel controls.

The module passes anything from -10V to +10V without clipping or phase reversal. That covers every signal in the
current system: audio (±5V, #01), 1V/oct pitch (0 to 6.2V, #05), envelopes (up to ±9.1V, #02) and gates (0/+5V, and
#02's EOC at about +10V).

Status: rev 1 PCB (19 x 100mm, fits a 4HP panel) ordered on 2026-12-29. See `STATUS.md`.

## I/O Specification

Fill in the "Design" columns before building; fill in the "As-Built" columns after assembly and bench testing.

### Inputs

| Ref | Label | Signal Type (Design) | Expected Behavior / Range (Design) | Measured Behavior / Range (As-Built) | Notes |
|-----|-------|-----------------------|--------------------------------------|-----------------------------------------|-------|
| J1 | INPUT_1 | audio, CV or gate | -10V to +10V, DC-coupled | | Grounded when unplugged. R1 (1M) pulls the input to GND when a cable is plugged in with its other end open. Feeds U1 and U2 and, while J2 is unpatched, U3 and U4. |
| J2 | INPUT_2 | audio, CV or gate | -10V to +10V, DC-coupled | | Normalled to INPUT_1. R2 (1M) pulldown, as on J1. Feeds U3 and U4. |

### Outputs

| Ref | Label | Signal Type (Design) | Expected Behavior / Range (Design) | Measured Behavior / Range (As-Built) | Notes |
|-----|-------|-----------------------|--------------------------------------|-----------------------------------------|-------|
| J3 | OUTPUT_1 | copy of INPUT_1 | unity gain, -10V to +10V | | U1A, R3 |
| J4 | OUTPUT_2 | copy of INPUT_1 | unity gain, -10V to +10V | | U1B, R4 |
| J5 | OUTPUT_3 | copy of INPUT_1 | unity gain, -10V to +10V | | U2A, R5 |
| J6 | OUTPUT_4 | copy of INPUT_1 | unity gain, -10V to +10V | | U2B, R6 |
| J7 | OUTPUT_5 | copy of INPUT_2 | unity gain, -10V to +10V | | U3A, R7 |
| J8 | OUTPUT_6 | copy of INPUT_2 | unity gain, -10V to +10V | | U3B, R8 |
| J9 | OUTPUT_7 | copy of INPUT_2 | unity gain, -10V to +10V | | U4A, R9 |
| J10 | OUTPUT_8 | copy of INPUT_2 | unity gain, -10V to +10V | | U4B, R10 |

## Circuit

Each output is half of a TL072H wired as a unity-gain follower. The four dual op-amps
(U1 to U4) fit a 4HP board better than two quads. Each follower drives its jack through a 1k resistor, and the
feedback is taken from the **jack side** of that resistor:

- **Exact copies for 1V/oct.** With the 1k outside the loop, a typical 100k input would see about 1% less voltage,
  which is about 12 cents per octave. Inside the loop, the op-amp makes up for the drop, so the output reads the input
  voltage at any load. What's left is the TL072H's offset (±4mV max, about 5 cents). That's a constant shift that the
  VCO's tune knob absorbs, not a scaling error.
- **Short protection still works.** If the jack is shorted to GND, the op-amp saturates and the 1k limits the current
  to about 11mA, well under the TL072H's 26mA short-circuit limit. The same goes for two outputs patched together
  (at least 2k in series). The 1k then dissipates about 120mW, close to the 125mW rating of an 0805, so a short left
  in place for a long time is the one case that stresses it.
- **The cost is stability with long cables.** Because the 1k is inside the loop, it forms a lag with the cable
  capacitance (roughly 100pF per metre) and eats into the op-amp's phase margin. A simple TL072H model estimates
  about 12° at 100pF and 6° at 300pF, so the outputs may ring. This is not measured yet. If the ringing check at
  bring-up shows a problem, the fix is **1nF (C0G, 0805) soldered on top of each 1k** (R3 to R10), which raises the
  estimate to about 46° and 37°. It needs no PCB change and leaves the DC accuracy and short protection as they are.

The TL072H is the reason for the ±10V range. On the real rails of about ±11.6V, its input range reaches from about
-10.1V to +11.6V, its output swings to within about 0.2V of the rails, and it doesn't reverse phase. The old TL072
die would be guaranteed only to about ±7.6V and could flip on large negative inputs, so the H must be in the BOM.

Power comes in through the usual 1N5819 reverse-polarity diodes and 22µF bulk caps (C1, C2), with a 100nF decoupling
cap per rail at each IC (C3 to C10). TP1 and TP3 give +12V and -12V. There is no GND test point; use the
sleeve pin of any jack.

## Why buffered

None of the current modules strictly need a buffer to share a signal. Their outputs have 1k or less in series (11k for
#05's gates), and their inputs are about 100k, so a passive multiple into four inputs costs about 4% of the level,
and gates stay well above the inputs' 1-2.5V thresholds. The buffered version is for pitch CV into several VCOs,
where it keeps the scaling exact, and for future modules whose impedances aren't known yet.

## Bring-up

1. Measure +12V at TP1 and -12V at TP3 (GND at a jack's sleeve pin), and at the op-amps furthest from the header
   (pins 8 and 4 of U1 and U4).
2. With nothing patched, all outputs should read 0V (within a few mV).
3. Patch a DC voltage into J1 and check that all eight outputs match it. Then patch a different voltage into J2 and
   check that only J7 to J10 follow it.
4. Check the range: feed about ±10V (or the largest signals the system has, e.g. #02's envelope at max LEVEL, both
   polarities) and check that no output clips or jumps.
5. **Ringing check:** feed a square wave (e.g. #01's SQUARE OUT), load one output with the longest patch cable in
   use, and look at the far end with the scope (probe on 10x, as a 1x probe adds about 100pF itself). Also check
   for oscillation with a steady DC input. Small overshoot that dies out quickly is fine. If it rings for many
   cycles or oscillates, solder 1nF (C0G, 0805) on top of R3 to R10 and repeat the check. Record the result here,
   and if the caps are needed, add them to the schematic as rev 1.1.
