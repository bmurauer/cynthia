# #02: Loop Envelope

## Hard Requirements
- attack, release  controls via potentiometer (sustain and decay are optional required)
- swtich between gate/looping mode
- switch between linear/exponential curve
- slowest attack/release around 5 seconds 
- fastest attack inaudibly fast (I'm not sure how fast that should be)

## Nice-to-have
- CV for attack, release
- sustain, decay
- even slower attack/release
- gate-to-trigger for plucking modes

## What I already have tried
in my KOSMO build, I have several modules that tick all hard requirements except for the linear mode and the looping mode. I know how to implement the looping mode, but the linear mode has given me several headaches. The current state of the #02 module is a experiment, but linear stage is very finnicky and doesn't work correctly on the breadboard. In an earlier chat, we have determined that the architecture is suboptimal for this purpose. 

## Chips that I have available
I have two Electric Druid ENVGEN8 chips, in DIP format. The datasheet is in the module directory. 
I'm hesitating to use them, as they are THT only, and cost ~5€ per chip. 

I have several LM13700 chips, both in THT and SMD variants. I don't fully understand how it can be used, but it should be suitable for the needs that I have.


## Other design requirements 
I want to keep this part analog, and not rely on a MCU to perform fancy things. 

## Design (rev 2): LM13700 slew core

Status: designed, simulated (behavioural OTA model) and fully breadboarded (gate and loop mode); rev 1 PCBs built, in bring-up (tag `02-rev1`, see [Rev 1 bring-up](#rev-1-bring-up)). See `STATUS.md`.
Replaces the rev 1 experiment (RC timing with switched transistor current sources for linear mode).

### Principle
An LM13700 outputs a current `I_out = I_ABC * tanh(V_diff / 52mV)` that charges the timing cap C_T.
The OTA input sees the difference between a *target* voltage and the cap voltage:

- large input difference → OTA saturates → constant current → **linear** ramp
- small input difference (heavily attenuated) → current proportional to the error → **exponential** (RC-like) curve

So the curve shape is set by a single resistor between the two OTA inputs (the shape pot), and lin ↔ exp morphs continuously.
The cap is always charged by the same current source; nothing is switched in or out.
Times are set by I_ABC via an exponential converter, so linear time pots give a log feel and CV is just a summing resistor.

![block diagram](drawings/tikz/overview.svg)

The cap runs at 0..~4.5V (LM13700 output cannot swing to 10V on real ±12V rails); the output stage scales it by 1..2 (LEVEL).

### Circuit
The module is split into two boards, each its own KiCad project:
- `main_board/`: Eurorack header, protection, all of the timing, core and logic SMD parts.
- `control_board/`: pots, jacks, switches, LEDs, and the output stage; clamps to the front panel.

They connect via two 8-pin rows (control J4/J5 ↔ main J2/J1, same pin numbers; `tools/netlist.py 02 --connectors`).
Reference designators are per board, so the drawings show main-board parts in black and control-board parts in blue.

Schematics drawn from `main_board.net` / `control_board.net` with circuitikz (sources in [`drawings/tikz/`](drawings/tikz/),
render with `tools/render_tikz.sh 02_loop_env/drawings/tikz`). The KiCad schematics are the reference for values;
the notes below explain the non-obvious choices.

ICs: main U1 LM13700 (one half used, second half spare, e.g. for a VCA later), main U2–U4 TL072, control U1 TL072
(all op-amp sections used). Rails: ±12V nominal; the control board gets them from the main board after the protection diodes.

#### Time channels
![attack time channel](drawings/tikz/time_channel.svg)

- Inverting summer (pot + CV + offset) drives one side of a matched PNP pair with a fixed tail current
  (the exponential converter used in Befaco's Rampage): I_ABC = I_tail / (1 + exp(V_BASE / V_T)).
  Exponential over the useful range, and it can never exceed I_tail (~1.45mA; LM13700 max is 2mA), whatever the CV does.
- Q2/Q3 must be **BCM857BS** (matched dual PNP, SOT-363), not the unmatched BC857BS.
  Matching comes from the shared die, so no reference transistor or op-amp is needed.
- The time pots RV1/RV2 are **linear** (B10k): the expo converter already makes every 10% of travel ~2.6× slower.
  A log pot would crowd even more of the travel into the fast end.
- R8/R9 (2.2k, control board) sit between the pots' CCW end and GND. Without them, the first half of the travel
  only covers 0.4..32ms, which all looks instant; with them, mid-travel is ~90ms and the slow end is unchanged.
- The shape pot RV3 is **log** (A5k). With a linear pot, the whole lin ↔ exp morph happens in the first quarter of its travel.

#### Stage enables
![stage enables](drawings/tikz/enables.svg)

- Lifting a BASE node by ≳0.4V switches that channel's current off; every extra 0.1V cuts its leakage ~50×.
- R16 is smaller than R15 because S̄ is pulled up through R13 (weak source), while S comes straight from an op-amp.

#### Core
![core](drawings/tikz/core.svg)

- C11 must be **film or C0G**, not X7R (voltage coefficient bends the linear ramp).
- D6 must be **low-leakage** (BAS416): at the slowest setting C11 is charged with only ~27nA.
- U4A + D6 form an ideal diode that holds C11 at ≥0V, so the release can aim below zero (crisp end, robust to OTA offset)
  while the output still rests at exactly 0V.
- Leave the LM13700 diode-bias pins (2, 15) open; the design uses the bare differential input.

#### Output
![output stage](drawings/tikz/output.svg)

- RV4's wiper is tied to the U1 pin-2 end (control board), so a lifted wiper fails safe at maximum gain (2.0) instead of opening the feedback loop.
- Gain 1.0..2.0: gate-mode hold 5.1..10.1V; inverted output 0..−10.1V (TL072H; with non-H op-amps the hold was 4.6..9.1V).

#### Logic
![logic](drawings/tikz/logic.svg)

- R5 gives U2B hysteresis so slow or noisy gate edges cannot retrigger.
- U2A's lower threshold is the difference of two nearly equal currents (R6 from +12V, R10 from U2A's low output),
  so it depends on how close U2A swings to −12V. It must stay above 0V, because the clamp never lets the cap go below 0V.
  R10 is **180k** since rev 1.1 (rev 1: 150k, see [Revisions](#revisions)). With 150k and a TL072H (output ≈0.2V from the rails), the threshold sits at
  ≈ −130mV (measured) and loop mode stalls after one cycle; the breadboard used a non-H TL072 (≈1.6–2.2V headroom) and hid this.
- D3 makes the gate forcing one-way: without it, a low gate would drag U2A(−) below the lower threshold and fire EOC at the start of the release.
- Pluck (gate-to-trigger) would be a modification of the gate input, not of the core.

### Simulated performance
Simulation files are in [`sim/`](sim/) (`python3 sim/verify.py`, needs ngspice + numpy + matplotlib).
The LM13700 is a behavioural model (tanh law + input bias + offset); TL072 swing is idealised: default 0.2V from the rails (TL072H, as on the PCB).

| | linear (shape CW) | exponential (shape CCW) |
|---|---|---|
| fastest attack / release (pot CCW) | 1.1 ms | 2.2 ms |
| pot at 50% | 88 ms | 181 ms |
| pot at 80% | 1.7 s | 3.6 s |
| slowest (pot CW) | 14.5 s | ~30 s |

- CV: +1V ≈ 2.8× faster; ±5V spans 0.8ms .. 16s at pot 50%
- CV overdrive (+12V CV, pot CCW, rails 11-12V): I_ABC stays ≤1.55mA
- Gate mode: rests at exactly 0V, holds at ≈10.1V (9.7..10.6V over rails 11..12V) while gate is high (LEVEL at max; all output voltages in this section are at max LEVEL)
- Loop mode: ≈0.45-1.2V .. 7.2-8.6V; never stalled over 96 corners of OTA offset (±4mV, datasheet max), rails (11.0-12.0V) and op-amp headroom (0.2/0.5V TL072H, 1.6/2.2V non-H)

![shape pot sweep](sim/shapes.png)

![timing diagram](sim/timing.png)

### Known trade-offs
- At the same knob position, exponential mode is ~2.1× slower than linear.
- Fully exponential curves start with a slight shoulder (the OTA's tanh) before the exponential tail.
- Gate-mode hold (~10.1V at max LEVEL) is deliberately above the loop peak (≤8.6V): the gap absorbs worst-case OTA offset so loop mode cannot stall.
- Loop mode does not reach exactly 0V at the bottom.
- BCM857BS is SOT-363 (0.65mm pitch): needs a breakout adapter on the breadboard. Two loose BC857/BC557 work for a breadboard test, but their I_S mismatch shifts the whole time range and they drift with temperature.

### Rev 1 bring-up
Built 2026-12-04, PCB U2–U4 and control U1 are TL072H (the breadboard used non-H TL072).

| Observation | Cause | Fix |
|---|---|---|
| Loop mode stalls: one cycle, then output 0V. U2 pin 3 at −130mV | U2A lower threshold below 0V with the TL072H's near-rail swing (see Logic) | R10 150k → 180k (rev 1.1). Loop mode verified at both SHAPE ends and with #05 |
| Gate mode, time pots fast: rests at 0V, holds 5.1V (LEVEL CCW) / 10.4V (LEVEL CW) at both SHAPE ends | as designed (sim: 5.1 / 10.1V) | |
| Gate mode, attack CW: after ~5s of gate 4.4V (linear) / 2.3V (exp) at LEVEL CCW, i.e. still ramping. Earlier "longest time ≈2s" was a pot-direction mix-up | slow end looks ~3× faster than sim (14.5s to 8V at LEVEL CW), not yet timed on the scope | measure, then decide (hard requirement is ~5s) |

### Revisions
Major revisions are new PCBs (new Gerbers, silkscreen revision). Minor revisions only change parts or values on
the same PCB; existing boards are reworked and marked by hand. See "Releasing a board revision" in the top-level README.

| Rev | Tag | Boards | Changes | Existing boards |
|---|---|---|---|---|
| 1 | `02-rev1` | main, control | first PCBs, ordered 2026-11-24 | |
| 1.1 | `02-rev1.1` | main (control stays rev 1), same Gerbers as rev 1 | R10 150k → 180k (loop mode stalled with TL072H) | rework: replace R10, write "1.1" next to the silkscreen revision |

Rev 2 notes (collect here, change nothing in KiCad until a new PCB is needed):
- Slowest attack/release: decide after timing it on the scope (see bring-up table).

### Breadboard plan
1. **Core with a fixed I_ABC:** a toggle stands in for S, a resistor from GND sets I_ABC (attack = release speed, slew-limiter behaviour).
   Check linear vs exponential ramps with the shape pot, the 0V rest level (clamp) and the slope (I = C·dV/dt, 100µA ≈ 1V/ms).

   ![breadboard step 1](drawings/tikz/breadboard_step1.svg)
2. **One time channel** instead of the resistor (no kill paths needed): pot range ~1ms..15s, CV, DC checks
   (U3 output ≈ +1.0..+8.8V, common emitters ≈ +0.6V, BASE ≈ +0.03..+0.29V over the pot).
3. **Second channel, enables and gate/Schmitt logic:** the full envelope. DC checks: the switched-off channel's
   BASE sits at ≈ +0.55..+0.85V (attack while the gate is low, release while it is high). A BASE that stays below
   ≈ +0.1V gives an instant ramp; on the breadboard, that was a matched pair wired the wrong way round.

Things to check on the way:
- Slowest times (leakage of clamp diode, OTA output, cap)
- Loop mode at both ends of the shape pot
