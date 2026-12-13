# #06: Output

Stereo output module: takes two eurorack-level signals and provides impedance-balanced 6.35mm line outputs and a
3.5mm headphone output with a volume control.

Status: rev 1 (tag `06-rev1`) built, panel fitted, in use. Built as drawn except U2, see
[Assembly note](#assembly-note-u2-in-ssop8). See `STATUS.md`.

## I/O Specification

Fill in the "Design" columns before building; fill in the "As-Built" columns after assembly and bench testing.

### Inputs

| Ref | Label | Signal Type (Design) | Expected Behavior / Range (Design) | Measured Behavior / Range (As-Built) | Notes |
|-----|-------|-----------------------|--------------------------------------|-----------------------------------------|-------|
| J1 | Input Left | | | Works as designed (no values recorded) | Front board. Grounded when unplugged. AC-coupled, 100k input impedance. |
| J3 | Input Right | | | Works as designed (no values recorded) | Front board. Normalled to J1, so a plug in J1 alone feeds both channels. AC-coupled, 100k input impedance. |

### Outputs

| Ref | Label | Signal Type (Design) | Expected Behavior / Range (Design) | Measured Behavior / Range (As-Built) | Notes |
|-----|-------|-----------------------|--------------------------------------|-----------------------------------------|-------|
| J2 | Line Out Left | | | Works as designed (no values recorded) | Back board. 6.35mm TRS, impedance-balanced. Level fixed or set by RV1, selected by JP3. |
| J5 | Line Out Right | | | Works as designed (no values recorded) | Back board. 6.35mm TRS, impedance-balanced. Level fixed or set by RV1, selected by JP3. |
| J4 | Headphones Out | | | Works as designed (no values recorded) | Front board. 3.5mm TRS, tip = left, ring = right. Level set by RV1. |

## Circuit

Each channel runs through the same stages. Left is shown, with right in brackets:

1. **Input:** C3 (C10) and R11 (R12) AC-couple the input. With 1µF and 100k, the corner is about 1.6Hz. U1 buffers the
   result and sends it across both boards as `LEFT_FULL` (`RIGHT_FULL`).
2. **Headphone output:** R15 (R14), 100k, feeds one gang of the 50k log pot RV1, so the maximum level is 1/3, or about
   -9.5dB. U2 (NJM4556A) buffers the wiper and drives the jack through R2 (R1), 10R. U2's output also goes across both
   boards as `LEFT_ATT` (`RIGHT_ATT`).
3. **Line output:** JP3 selects the source of the line outputs (see [Line output mode](#line-output-mode)). Either
   way, the signal is attenuated to about 0.9Vpp for a 10Vpp input and buffered by U3.
    - The tip is driven through R6 (R9), 100R.
    - The ring goes to GND through R5 (R10), 100R. Both legs therefore see the same impedance, which is what a balanced
      input needs to reject common-mode noise. A TS plug simply grounds the ring, which is harmless.

RV1's signal goes to pins 3 and 6 and its GND to pins 1 and 4, so that clockwise turns the volume up. This is the same
as the other level pots in the project. The mounting tabs are deliberately left unconnected (see `TODO.md`), so the
pot's frame floats; the printed panel doesn't ground it either.

### Line output mode

JP3 is a 2x3 pin header on the rear of the back board. It takes two jumpers, one per channel (rows marked `L` and
`R`). Both jumpers must be on the same side:

| Jumpers | Source | Divider into U3 | Level for 10Vpp in |
|---------|--------|-----------------|--------------------|
| `FULL` side | `LEFT_FULL` (U1, before the pot) | R3 / R4 (R7 / R8): 47k / 4.7k, about 1/11 | about 0.9Vpp, fixed |
| `VOL` side | `LEFT_ATT` (U2, after the pot) | R13 / R4 (R16 / R8): 12k / 4.7k, about 1/3.6 | about 0.9Vpp at full volume, set by RV1 |

The 12k resistors make up for the 1/3 maximum of the volume stage, so both modes give the same level with RV1 fully
up. Use `FULL` when a mixer or interface follows, and `VOL` when the line outs go straight to speakers or an amp.
With no jumpers, R4 (R8) holds U3's input at GND, so the line outputs are silent. Don't fit a jumper across the rows:
that ties both channels together and makes the line outputs mono.

## Boards

The module is split into two boards, each its own KiCad project, because the 6.35mm jacks are much taller than the
other panel parts:

- `front_board/` (19 x 63mm): J1, J3, J4, RV1 on the panel side; U1, U2 and their parts on the rear side.
- `back_board/` (19 x 100mm): power header and protection, J2, J5, JP3, U3 and their parts.

Both boards are aligned at their top and left edges. They connect through two headers: pin headers on the rear of the
front board, sockets on the front of the back board.

| Pin | Header A (top) | Header B (bottom) |
|-----|----------------|-------------------|
| 1 | GND | +12V |
| 2 | LEFT_FULL | LEFT_ATT |
| 3 | GND | GND |
| 4 | RIGHT_FULL | RIGHT_ATT |
| 5 | GND | -12V |

Only the back board has reverse-polarity protection and bulk capacitors. The front board gets its power through
header B, so the rails should also be measured there during bring-up. The back board has test points for bring-up
next to U3: TP1 (+12V), TP3 (-12V) and the loop TP2 (GND) for the scope's ground clip.

### Assembly note: U2 in SSOP8

U2's footprint is SOIC-8 with a 1.27mm pitch, which fits the NJM4556AM (DMP8). The first build accidentally used the
NJM4556AV (SSOP8, 0.65mm pitch). It was fitted this way and works:

1. Bend up the four outer legs (pins 1, 4, 5 and 8).
2. Solder the four inner legs (pins 2, 3, 6 and 7) straight onto their pads. They only just reach, but they give
   good joints.
3. Bridge each bent-up leg to its pad with a short piece of wire.

The pinout is the same in both packages. Pins 4 (V-) and 8 (V+) are both on bridged legs, so check them for
continuity and for shorts to their neighbours before powering up. For future builds, order the NJM4556AM.

## Mechanics

Heights are measured from the PCB surface to where each part meets the back of the panel:

| Part | Height | Notes |
|------|--------|-------|
| J4 (stereo jack) | 12mm | Sets the panel height for the front board |
| J1, J3 (Thonkiconn) | 10mm + 2mm spacer | Printed spacer; the pins stick out less on the other side |
| RV1 (Alpha RV112BF-40E1) | 7.5mm | The thread ends at 12.5mm, so there is no room for a nut |
| J2, J5 (6.35mm jacks) | about 26mm | Seated on the shoulders of their pins |

**Board spacing:** 26mm - 12mm - 1.6mm PCB = 12.4mm. A standard socket and header stack is about 11mm, so the header
pins sit about 1.4mm short of fully seated. This also gives the stack some room to adjust when the jack nuts are tightened.

**Pot mounting:** RV1 is held only by the PCB, so solder the tabs fully. Plans for the panel:

- Pot hole of 9.5mm, because the bushing reaches 0.5mm into the panel.
- A sleeve of about 4.2mm around that hole on the back of the panel, with a bore of about 9.2mm. It supports the
  bushing sideways and stops the pot from lifting when a knob is pulled.
- RV1 has a D-shaft, so the knob can't be re-indexed. Its pins face downwards so that the knob pointer lines up.
