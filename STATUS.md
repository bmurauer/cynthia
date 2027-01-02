# Module Status

What is actually on my bench, as opposed to what is in KiCad. Update the table whenever a module moves to a new stage.
Only the eurorack modules are tracked here, not the KOSMO ones.

## Current State

| Module | Stage | Breadboard | Next step | Notes | Updated |
|--------|-------|------------|-----------|-------|---------|
| #00 Bus Board | 5 Ordered | Skipped: passive board (headers, screw terminals, capacitors), nothing to test | Bring-up when PCBs arrive: check all rails at every header before plugging in a module | Tagged `00-rev1`. 5x 16-pin shrouded headers, 100 x 50mm, +5V, +/-12V, gate and CV. DRC and parity clean, header pinout and keying checked against the 10-pin headers of the modules. Feed power through J1 or J6: with J8 and J9, some rails pass through single 0.5mm vias. No README yet | 2026-12-29 |
| #01 AS3340 VCO | 8 In use | Done | None | Tagged `01-rev1.1`: main board reworked to rev 1.1 (C14 1uF → 15nF, LFO was too slow), control board rev 1. First AS3340 replaced because of flux under the chip, see README "Build Notes". As-built: works; LFO mode goes from vibrato speed to about 20s per cycle (no CV), other values not recorded | 2026-12-13 |
| #02 Loop Env | 8 In use | Done (gate and loop mode) | None | Tagged `02-rev1.1`: main board reworked to rev 1.1 (R10 180k), control board rev 1. Slowest attack and release about 12s each (linear) after cleaning flux from the main board, 4s before, see README "Build Notes" | 2026-12-08 |
| #03 Quad VCA Mixer | 8 In use | Skipped: similar circuits proven in KOSMO modules, simple operation | None | Tagged `03-rev1`, built as drawn. As-built: works, no values recorded | 2026-12-08 |
| #04 Steiner-Parker VCF | 5 Ordered | Done: filter core, cutoff control, CV-controlled resonance VCA (Q2, U1B, U1C on the main board), LP/BP/HP modes (switched by wires). Skipped: the mode switch itself (same as the working KOSMO build, trivial), input stage (control board U2A) and power protection (trivial, used in every module) | Bring-up when PCBs arrive: calibrate RV1 and RV2, see README | Tagged `04-rev1`. Resonance is CV-controlled by a BCM847BS pair in #03 style, without trimmers. Breadboard values (main board refs since the split): R23 10k, R24 100R, R22 100k (CV feedthrough clicks about 10x lower than with the #03 divider), R19 560k. Self-oscillation from about 90% of RV6 (resonance offset), or from CV alone. Some clicking remains with audio-rate resonance CV, accepted. Split into main and control board (29 x 100mm each), both routed, DRC and parity clean, reviewed against the PCB notes. Breadboard results, circuit description and I/O table in its README | 2026-12-29 |
| #05 MIDI to CV | 8 In use | Done | None | One conductor, one drum velocity player and two melodic players built and tested in the 84HP Eowave case. Rev2 notes in its README | 2026-11-24 |
| #06 Output | 8 In use | Skipped: similar circuits proven in KOSMO modules, simple operation | None | Tagged `06-rev1`, built as drawn except U2: NJM4556AV (SSOP8) fitted to the SOIC-8 footprint, see README "Assembly note". As-built: headphones and line outs (both JP3 positions) work, no values recorded. Rails not measured separately: the op amps on both boards work, so both rails are present. Panel printed and fitted | 2026-12-13 |
| #07 Buffered Multiple | 5 Ordered | Skipped: simple operation. The one open risk, output ringing into a long cable (1k inside the feedback loop), is checked at bring-up, as it can be fixed without a new PCB | Bring-up when PCBs arrive: ringing check with a long cable, see README | Tagged `07-rev1`. 2 inputs (input 2 normalled to input 1), 4 buffered outputs each, -10V to +10V on four TL072H, 4HP. If outputs ring at bring-up: solder 1nF (C0G, 0805) on top of R3 to R10. Concept, I/O table and design notes in its README | 2026-12-29 |
| #08 USB MIDI Host | 4 PCB | Done: USB host block (bare Pico, USB-A breakout, 2x 10R in series per data line) with MPK mini mk2 and BeatStep Pro, and MIDI output into the built #05, with an NPN in place of IC1. Skipped: current draw of the controllers (both ran from the PC USB port that also powered the Pico), VBUS switch (TPS2051C, datasheet circuit), IC1 itself (same approach as the working #05 conductor output buffer) | Sync IC1's value to the PCB, export Gerbers and schematic PDF, then tag and order | One class-compliant USB device to TRS MIDI Type A, pass-through only. Pico with PIO USB host, VBUS from bus +5V via a current-limited switch. Breadboard results in its README | 2027-01-01 |

## Stages

Every module goes through these stages in order. A stage is done when its gate is met.

| # | Stage | Gate (done when...) |
|---|-------|---------------------|
| 1 | Concept | One paragraph on the functionality I expect from the module, and the controls and jacks needed to achieve it. The "Design" columns of the I/O table are filled in. The HP width is not fixed here: it follows from the number of controls during PCB layout. |
| 2 | Circuit | The schematic is based on a proven reference circuit where possible, and the netlist has been exported. Optionally simulated. |
| 3 | Breadboard | The breadboarded parts work with real parts on real ±12V, and key measurements are in the README. Anything not breadboarded has a recorded reason (see below). **No PCB layout before this gate.** |
| 4 | PCB | Layout passes DRC and schematic parity, it has been reviewed against the "PCB Design and Build Notes" in `README.md`, and the module README matches the netlist. |
| 5 | Ordered | Tagged `<module>-rev<N>` at the moment of ordering. From here on, collect notes for the next revision instead of redesigning. |
| 6 | Bring-up | Assembled, rails measured at the far end of every bus, trimmers calibrated. |
| 7 | Panel | Designed after the PCBs have arrived, then printed and fitted. |
| 8 | In use | The "As-Built" columns are filled in, and the module has been used to make music. Problems go into a list for the next revision, not straight into KiCad. |

## Breadboarding Rules

- A breadboard build doesn't have to cover the whole schematic. Decide which blocks are new or risky (e.g. a new core,
  an unusual topology, a part I haven't used before) and breadboard those. Proven blocks, such as power protection,
  input buffers and output stages already used elsewhere in the project, can be left out.
- Skipping a block, or the whole breadboard stage, is allowed only after discussing it. Write down the reason in the
  "Breadboard" column above, or in the module's README.
- Test the real part where possible. Breakout boards cover SMD ICs up to 20 pins (1.27mm and 0.65mm pitch). THT
  versions of many ICs (AS3340, TL074, LM13700, ...) are left over from the KOSMO build.
