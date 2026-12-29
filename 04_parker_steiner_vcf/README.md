# #04: Steiner-Parker VCF

A multimode filter (low-pass, band-pass, high-pass, all-pass) after Nyle Steiner's "Synthacon" diode filter
(`Steiner-improved-sch.gif`), with voltage-controlled resonance added. 2-pole (12dB/oct), self-oscillates at
high resonance.

Status: breadboarded, rev 1 PCBs (main board and control board) ordered on 2026-12-29, see `STATUS.md`.

## Controls

| Board | Ref | Label | Function |
|-------|-----|-------|----------|
| Control | RV4 | CUTOFF | Cutoff frequency, higher clockwise |
| Control | RV3 | CUTOFF CV | Attenuator for the cutoff CV (J5), full CV clockwise |
| Control | RV6 | RESONANCE | Resonance, self-oscillation from about 90% of the travel (breadboard) |
| Control | RV5 | RESONANCE CV | Attenuator for the resonance CV (J6), full CV clockwise |
| Control | SW1 | MODE | LP / BP / HP / AP |
| Main | RV1 | trimmer "cutoff cap" | Range of the cutoff control (attenuation at Q1's base) |
| Main | RV2 | trimmer "symmetry" | Balances the two halves of the diode string |

## Boards

The control board carries the jacks, pots, mode switch and input stage. Everything else is on the main board.
Both are 29 x 100mm, and stacked with three board-to-board connectors. The letters are printed on both boards.

| Connector | Main board | Control board | Pins |
|-----------|------------|---------------|------|
| A | J1 | J8 | LP, BP, HP, +12V, GND |
| B | J2 | J9 | -12V, CUTOFF_CV, CUTOFF_OFFSET, GND, AUDIO_OUT |
| C | J3 | J10 | +12V, RES_CV, RES_OFFSET, GND |

## Circuit

Values in this section are calculated from the netlist unless they say "measured". `drawings/tikz/filter_core.*`
predates the split and the CV resonance, and uses old reference designators.

1. **Input (control board):** U2A inverts the audio input (gain -1, R33/R34). R35 (47k) turns it into a current, and SW1
   sends it to one or two of the core's entry points (connector A). Each entry point is a low impedance of about 1k to AC
   ground, so R35 also attenuates the signal by about 48, into the few tens of mV the diodes handle cleanly:
   - **LP:** through C7 into the top node (R8 1k to C12, which is AC ground). R5 holds C7 at 0V while LP is not selected.
   - **BP:** through C6 into the node of the outer caps C5/C11 (R14 1k to U1C's output). R6 holds C6 at 0V.
   - **HP:** into the middle cap C8 (R9 1k to GND).
   - **AP:** LP and HP at the same time.
2. **Core (main board):** the diode string D3-D12 acts as current-controlled resistors (about 26mV / I per diode). The
   caps sit on taps after 3, 5 and 7 diodes: C5/C11 (1.5n C0G, first pole, mirrored on both halves) and C8 (1.5n C0G,
   second pole). The output is taken from the middle node through C9 (only DC blocking, corner about 0.1Hz with R13).
   R4/R12 (1.8k) feed both ends of the string from the top node (R7 390R and C12 filter +12V), RV2 balances them.
3. **Cutoff control:** the matched pair Q1 (BCM847BS) shares a tail current of about 2.8mA (R10 3k9, R11/C10 filter -12V).
   With equal base voltages, both ends of the string sit at the same voltage, and no current flows through it. Raising
   Q1's base above GND (B2) makes the string conduct: about 18mV more doubles the current, about 100mV
   moves almost all of the tail current to Q1. The CV (R1 220k) and the CUTOFF pot (R2 100k, via R32 47k from +12V) are divided
   down into R3 (220R) + RV1 (2k). The response is exponential-ish but does not track 1V/oct.
4. **Output:** U1A buffers the middle node with a gain of 3.1 (R15/R16), C13 blocks its offset, and U1D amplifies by
   -22 (R17/R18). R31 (1k, control board) is in series with the output jack.
5. **Resonance:** U1A's output is fed back into the BP entry point (C5/C11), through a VCA in the style of #03, without
   its trimmers:
   - **CV stage:** U1B sums RESONANCE (R19 560k) and the resonance CV (R20 220k), with R21 (330k) as feedback,
     and pulls the tail current of the pair Q2 (BCM847BS) through R22 (100k). D13 clamps the emitters for negative CVs.
   - **VCA:** R23/R24 (10k/100R) attenuate the signal by about 100 into Q2. U1C takes the difference of the collectors
     (R25/R26 20k), with a gain of 10 (R27-R30), and drives the BP node through R14 (1k). Its output impedance keeps the
     BP node at AC ground when resonance is off, so the RESONANCE knob does not change the filter's shape.
   - The loop gain reaches about 0.77 with RESONANCE fully up, and more with CV. U1B saturates at a loop gain of about
     1.2, so CV alone can push the filter into self-oscillation.

## Breadboard Results

Breadboarded on ±12V: the core, the cutoff control, LP/BP/HP (switched by wires) and the resonance VCA. Skipped: the
mode switch itself (same as the working KOSMO build) and the input stage (plain inverting op-amp stage). Designators below
are those of the current schematic.

- **Levels:** a 10V pp square wave at the input gives about 0.5V pp at U1A's output (pin 1), measured.
- **Resonance:** self-oscillation starts at about 90% of RESONANCE, and can be reached from the resonance CV alone (tested
  with the CV output of the LABOR board).
- **Tail resistor mix-up:** the first build had a 27k instead of 10k as the tail resistor of Q2 (tail current about
  0.17mA). The VCA's gain was about 5x too low, and resonance never built up. Fixed by fitting the right part.
- **CV feedthrough:** with the divider and tail values from #03 (100k/100R, tail 10k), U1C's DC output moved by about
  210mV across the RESONANCE range, which clicked when the resonance CV jumped. With a 10x larger input signal at Q2
  (R23 10k instead of 100k) and a 10x smaller tail current (R22 100k instead of 10k), the loop gain stays the same and
  the clicks became far less noticeable. Some clicking remains with audio-rate resonance CV, accepted.
- **Not measured:** cutoff range in Hz, CV scaling, AP mode.

## Calibration

Not tried yet, a proposal for bring-up:

1. **Symmetry (RV2):** no input, RESONANCE down. Patch a slow square wave into the cutoff CV and turn CUTOFF CV up. Adjust
   RV2 until the thump at the output, in LP mode, is smallest.
2. **Cutoff range (RV1):** adjust until CUTOFF sweeps from "closed" to the top of the audio range without long dead ends.

## Test Points

| Ref | Net | Expected |
|-----|-----|----------|
| TP1 | +12V | ~+12V (minus protection diode drop) |
| TP2 | GND | Loop for the scope ground clip |
| TP3 | -12V | ~-12V (minus protection diode drop) |
| TP4 | "I_tail", emitters of Q2 | About -0.6V while resonance is up. The tail current is (V_TP4 - V_U1B pin 7) / 100k, about 70µA with RESONANCE fully up |

## I/O Specification

All jacks are on the control board.

### Inputs

| Ref | Label | Signal Type (Design) | Expected Behavior / Range (Design) | Measured Behavior / Range (As-Built) | Notes |
|-----|-------|-----------------------|--------------------------------------|-----------------------------------------|-------|
| J4 | audio in | audio | ±5V nominal | Breadboard: 10V pp square clean at U1A | Normalled to GND |
| J5 | cutoff cv | CV | Positive CV raises the cutoff, not 1V/oct | | Normalled to GND. Attenuated by CUTOFF CV (RV3), added to CUTOFF |
| J6 | resonance cv | CV | Positive CV adds resonance, about +5V adds as much as the whole RESONANCE knob. Can reach self-oscillation alone. Negative CV reduces it | Breadboard: self-oscillation from CV alone | Normalled to GND. Attenuated by RESONANCE CV (RV5), added to RESONANCE |

### Outputs

| Ref | Label | Signal Type (Design) | Expected Behavior / Range (Design) | Measured Behavior / Range (As-Built) | Notes |
|-----|-------|-----------------------|--------------------------------------|-----------------------------------------|-------|
| J7 | audio out | audio | About 10V pp for a 10V pp input in the pass band (0.5V pp measured at U1A, times 22). Sine-like tone at the cutoff when self-oscillating | | 1k in series |
