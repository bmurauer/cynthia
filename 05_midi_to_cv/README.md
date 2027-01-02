#05: MIDI to CV

This is a multi-board MIDI-to-CV system: one **conductor** module reads MIDI from
several TRS inputs and broadcasts it to a chain of **players**, each of which is an
independent module that turns the messages it cares about into CV/gate signals. The
number and type of players is flexible, so the system can be grown or reconfigured
after the initial build.

The guiding principle is that the conductor is deliberately dumb. It does not know
what players exist, does not track which one handles what, and holds no state about
them. It parses MIDI and passes it on; every player decides for itself whether a
message is its business.

## The Conductor

- RP2040, in the form of a **Pico module soldered onto a carrier PCB** via its
  castellated edges (see Component Notes for why not a bare chip).
- 3-4 **3.5mm TRS** MIDI inputs, each on its own optically isolated input stage
  (see below); some wired to hardware UARTs, some read via software serial.
- Parses every input. Clock, start and stop messages are **handled locally** and are
  not forwarded; everything else is broadcast onto the player bus.
- Clock/start/stop are only honoured from **one designated input jack**, so a second
  device sending clock cannot fight the first.
- Exposes a USB REPL CLI for diagnostics (the Pico module brings its own USB
  connector). This is no longer used to provision players - they configure
  themselves.

### Two boards: conductor_main + conductor_controls

The conductor is built as two separate PCBs rather than one, to save 2HP of
module width: **conductor_controls** carries the TRS MIDI input stages and the
CLOCK/RUN/RESET output jacks (everything that has to sit directly behind the
front panel), and **conductor_main** carries the Pico, the 12V-to-5V-to-3.3V
regulation, and the SN74HCT125 buffer that level-shifts CLOCK/RUN/RESET from
3.3V logic up to the 0/+5V eurorack standard before they cross to the controls
board.

The two boards are linked by two headers:

- An 8-pin bus carrying +3.3V, GND, RUN, RESET, CLOCK and the three raw MIDI_n
  UART lines (this is board-to-board wiring only, distinct from the
  `MIDI_TX`/"Midi Fast Bus" header described below that broadcasts to players).
- A second, 4-pin header wired to GND on both ends, added purely for
  mechanical stability between the two boards rather than to carry any signal.
  Since both boards already share a single ground plane/reference through the
  8-pin bus's own GND pin, this is not expected to cause any issues - it adds a
  second, low-impedance ground return between the boards rather than a
  meaningful loop. This would only be worth revisiting if a high-frequency or
  otherwise sensitive signal ever needed to cross between the boards, which
  isn't the case here.

### MIDI input stage: TRS, polarity-agnostic

Inputs are 3.5mm TRS rather than DIN-5. The decision is driven by panel economics:

| | DIN-5 | 3.5mm TRS |
|---|---|---|
| Panel cutout | ~14-16mm | 6mm |
| Practical column width | ~4HP (6HP to mount comfortably) | 2HP |
| Vertical pitch | ~22mm | ~12-15mm |
| Depth behind panel | 15-25mm | ~10mm |

Four DIN jacks fill a full-height column on their own, pushing the clock/run/reset
outputs into a second column and the module to 8-10HP; four TRS jacks take 60mm of
one 2HP column and leave room for those outputs in the same column, landing around
4HP. A full-height DIN column would also put the PCB at ~110mm, through the <=100mm
cost cliff. DIN-5 cables are additionally stiff and heavy in a dense case.

The tradeoff is honest: DIN would need fewer adapters *today* for the current
controller collection. But an adapter is a one-time purchase that then lives on the
end of that cable permanently, whereas panel width is paid forever.

**Both TRS wiring conventions are accepted.** TRS MIDI exists in two incompatible
polarities - Type A (the MMA standard) and Type B (Arturia, Novation, IK) - which
differ by swapping tip and ring, i.e. by reversing the direction of the current
loop. The input stage handles either, so cable type never has to be checked:

```
MIDI_TIP  ------+--------------------,
                |                    |
              [LED1 >|]          [|< LED2]      <- inverse-parallel, inside U1
                |                    |
MIDI_RING --R1--+--------------------'
```

A **TLP2662** (Toshiba, 2-channel, open-collector, 10 MBd, 2.7-5.5V) provides both
LEDs and both output transistors in one 8-pin package. The two input LEDs are wired
inverse-parallel across tip and ring, so whichever way loop current flows, one of
them conducts. The two open-collector outputs are wired-OR onto a single pull-up,
so the node goes low when either channel is lit.

Why this part suits the design:

- **Open-collector outputs** - required, since the two outputs are tied together.
  A totem-pole part would short two drivers against each other here.
- **2.7-5.5V supply** - runs directly on the conductor's 3.3V rail. The part also
  works at 5V, but there's no reason to: the datasheet shows ICCH/ICCL, VOL and
  propagation delay are essentially unchanged between 3.3V and 5V operation, and the
  open-collector output feeds an RP2040 UART RX pin directly - RP2040 GPIOs are not
  5V-tolerant, so the safe choice is to keep the whole thing on 3.3V rather than
  pull the output up to 5V and rely on getting the pull-up wiring right every time.
- **10 MBd** against MIDI's 31.25 kbaud is ~300x headroom. The classic 6N138 is
  genuinely marginal for MIDI edge rates; this is not.
- **Inverting output is correct, not a problem.** MIDI is current-on = logic 0, so
  idle = no current = LED off = pull-up holds the line high = UART idle high. The
  output feeds an MCU RX pin directly with no software inversion.
- **No reverse-protection diode needed.** The classic circuit needs a 1N4148 across
  the LED; here each LED's antiparallel partner clamps reverse voltage to ~1.4V,
  well inside the LED reverse rating.
- Gull-wing SO-8-style package, hand-solderable, stocked at LCSC (C5381897).

Design notes for layout:

- **I_FHL margin - checked against the datasheet, sufficient.** A standard 5V sender
  has 2x 220R, and the receiver adds 100R (R1 to R3 on conductor_controls). The loop
  delivers about (5V - 1.7V) / (440R + 100R) = 6.1mA, against a part
  characterised at I_F = 10mA for the quoted propagation delays. The Recommended
  Operating Conditions table gives the actually relevant numbers: input on-state
  current 6-15mA, and worst-case guaranteed threshold current (I_FHL, max) 5.0mA.
  The loop's 6.1mA sits just inside the recommended range and clears the worst-case
  threshold with ~20% margin. Keep the receiver-side resistors at 100R: the usual
  220R would leave only about 5mA.
- **Pull-up**: 2.2k-4.7k rather than 10k. At MIDI rates 10k is harmless (~300ns
  rise against a 32us bit) but it is a high-impedance node in a case full of
  switching supplies.
- **Leave the sleeve unconnected.** Both types use sleeve = MIDI pin 2 (shield),
  which per spec is bonded at the source end only. Tying it to module ground
  creates a ground loop and partly defeats the isolation.
- **Decoupling**: 100nF ceramic right at the supply pins, optionally with a bulk
  1uF alongside.
- One TLP2662 per input - both channels are consumed by the bidirectional trick, so
  3-4 inputs means 3-4 parts.

Because every input jack now looks identical, the designated clock/start/stop jack
needs a panel label or its own LED. A mixed DIN/TRS layout would have made it
self-evident; this does not.

### USB host input - considered, deferred

The RP2040 can act as a USB MIDI *host*, which would let a USB-only controller plug
straight into the conductor and remove an external conversion box from the setup.
This is proven rather than speculative: `Pico-PIO-USB` bit-bangs a full-speed host
port on two GPIOs using PIO0 and core 1, `rppicomidi/usb_midi_host` provides the
TinyUSB MIDI host driver, and the Pico's *native* USB stays free for the REPL
because TinyUSB can run the device stack on native USB and the host stack on PIO
simultaneously. Wiring is a USB-A jack to two GPIOs with 22R series resistors.

Deferred for now. The blocking issue is VBUS power: USB allows up to 500mA, and a
12V->5V LDO would dissipate far too much at that current, so it needs a buck
converter plus a polyfuse against a shorted device. That plus the firmware surface
is real added complexity immediately after a deliberate simplification pass. Worth
revisiting as a v2; a footprint could be laid out now and left unpopulated.

## Players

Each player is a self-contained module with its own MCU, its own panel and its own
outputs. It receives the whole broadcast stream and filters it down to the
channel and notes it has learned. Player types identified so far:

- **Melodic voice**: gate, 1V/oct, velocity.
- **Percussion with velocity**: 2 gates, 2 velocity CVs, each output answering
  its own note on one shared MIDI channel. Originally planned as a 4-channel card;
  built as 2 channels because the PCB was already cramped at 2, and going to 4
  would have meant a daughter board. It was also first drawn with one learn button
  per output, but that was dropped in favour of a single button plus a panel LED,
  learning both notes in sequence (see below), since the board was already full.
- **Percussion without velocity**: 4 gates only (no DAC needed).

Everything is local: note handling, gate timing, velocity scaling, and 1V/oct
calibration all happen on the player's own MCU. Each player carries:

- An **STM32G0** MCU (see Component Notes).
- A DAC on a short private SPI bus, plus an op-amp output stage to scale into the
  final CV range. Percussion-without-velocity players skip the DAC entirely.
- A single **MIDI learn button** and a **panel LED** for configuration, even on
  the 2-output percussion player, which learns its notes in sequence.
- Local ±12V-to-3.3V regulation - only raw ±12V is distributed over the bus.
- A small **SWD header** for firmware updates.

Each player has its own eurorack panel, keeping individual PCBs within the <=100mm
height constraint.

### Configuration by MIDI learn

Players are configured in place, with no config bus and no central provisioning.
Press the learn button and the player captures what it needs from the next
note-on(s): the MIDI channel, plus note numbers where the outputs are per-note. The
result is written to a dedicated page of the STM32G0's internal flash. Pressing
learn again while armed cancels and keeps the previous settings.

The melodic player learns only the channel - the note number means nothing for a
pitch output. Until it has learned one, it listens on all channels. While armed,
its panel LED (D1, on MCU pin 16) blinks and the gate stays closed. Firmware is in
`player_melodic/firmware`.

The percussion-with-velocity player learns one channel and two notes with its
single button:

1. Press learn: the LED single-blinks, and the player listens on all channels.
2. The first note-on sets the shared MIDI channel and output 1's note. The LED
   switches to a double blink.
3. The next note-on **on that same channel** sets output 2's note, and both are
   saved; the LED lights solidly for half a second to confirm. Note-offs (including
   the first note's own) are ignored while learning, and both steps may learn the
   same note, so one pad can fire both outputs.

Nothing is saved until both notes are in, and re-aiming one output means learning
both again - acceptable for now, and the hardware leaves room for a different
scheme in firmware if it isn't. Until it has learned anything, the player listens
on all channels for the General MIDI kick (36) and snare (38).

Its gates don't simply follow the note as the melodic gate does: each is held open
for at least 10ms, since pads and sequencers often send the note-off within a
millisecond or two, and a note-on while the gate is still open drops it for 1ms
first, so the connected module retriggers during fast rolls. Firmware is in
`player_drum_velocity/firmware`.

Flash erase granularity on the G0 is 2KB, which is coarse, but configuration writes
happen a handful of times in a module's life so wear is a non-issue. One reserved
page is plenty.

This replaces the previous scheme entirely - there is no EEPROM, no I2C bus, no
solder-jumper addressing, and therefore no possibility of the bus order and the
address order disagreeing.

## The Bus

The conductor and players are connected by a ribbon cable carrying power and a
single one-way serial line:

- Power: `+12V`, `-12V` (regulated locally on each player)
- `MIDI_TX`: conductor transmit, fanned out to every player's UART RX

That is the whole bus. Because it is a **one-way broadcast** - one driver, many
high-impedance receivers - there is no arbitration, no addressing, no bus
enumeration and no termination scheme to get wrong. A player is electrically just
another listener; adding one changes nothing for the others.

Suggested pinout on a 2x4 keyed, shrouded 2.54mm IDC box header, with grounds
interleaved between signals and two pins left reserved so the connector does not
have to change if a clock line or a back-channel is ever wanted:

```
+12V, GND, -12V, GND, MIDI_TX, GND, [reserved], [reserved]
```

Keying still matters: a reversed connector would put ±12V onto a logic pin.

Since every signal is now genuinely common to all players, there are two equally
valid wiring styles: two headers per player (in and out, straight through) chained
with short cables between adjacent panels, or a single header per player with one
multi-drop ribbon carrying several IDC connectors crimped along its length - the
same arrangement as a eurorack power bus board. The latter is simpler and was not
possible under the old design, where the data line had to pass *through* each card
rather than past it.

### Merging inputs: expand running status

This is the one piece of conductor firmware that is easy to get subtly wrong.

MIDI uses **running status**: after a status byte, a run of same-type messages may
omit it and send only data bytes. That is fine on a single point-to-point link, but
the conductor is merging 3-4 independent streams onto one wire. If it forwards
bytes verbatim, a running-status run from input A will be interrupted by messages
from input B, and the receiving players will interpret A's orphaned data bytes
against B's status byte. The stream silently corrupts under exactly the conditions
you would want it to work - several controllers playing at once.

Two rules for the conductor:

1. **Re-insert the status byte on every forwarded message.** Never propagate
   running status across the merge.
2. **Forward whole messages atomically.** Buffer per input and serialise complete
   messages; never interleave the bytes of two messages.

### Baud rate

Keep the MIDI *protocol* on the bus so that stock MIDI parsing libraries work
unchanged on the players, but do **not** keep MIDI's 31250 baud.

Worst case, four inputs receiving simultaneously produce 4 x 31250 = 125000 baud of
aggregate traffic, which a single 31250 baud output cannot carry - the conductor's
queues would grow without bound and notes would arrive late under heavy load.

Recommended: **250000 baud**, which is exactly 8x 31250 (so clock division stays
clean) and leaves 2x headroom over the worst-case aggregate.

## Workflow

1. On startup each player loads its learned channel/note configuration from its own
   flash. The conductor does nothing - it has no table to build and no bus to scan.
2. The conductor reads all MIDI inputs. Clock, start and stop from the designated
   jack are handled locally and consumed.
3. Every other message is re-serialised with an explicit status byte and broadcast
   on `MIDI_TX`.
4. Every player receives every message. Each independently decides whether the
   message matches its learned channel/note, and if so updates its own gate, 1V/oct
   and velocity outputs directly. Gate timing is local, so a note-off is handled by
   the player that owns the note without the conductor being involved.

## Component Notes

**Conductor MCU**: RP2040 as a **Pico module**, not a bare chip. The bare RP2040 is
QFN-56 at 0.4mm pitch and needs external QSPI flash, a crystal and careful
decoupling - widely considered a poor first SMD part, needing a stencil plus hot air
or a hotplate. Soldering a Pico down by its castellated edges is trivial by
comparison, and brings flash, crystal and a USB connector with it. The cost is board
area and vertical space behind the panel.

**Conductor power**: the Eurorack power header on this board carries only +12V,
-12V and GND - no +5V, unlike the full 16-pin spec. -12V is pass-through only,
wired straight to the player bus header; nothing on the conductor consumes it
locally. +12V feeds a local linear regulator, **NCP1117ST50T3G** (SOT-223, fixed
5.0V, 800mA), into the Pico's `VSYS` pin - a named-brand part rather than a generic
"AMS1117" clone, and a forgiving first SMD regulator to hand-solder (big gull-wing
pins) before moving on to the finer-pitch parts. At an estimated ~150mA (Pico plus
3-4 TLP2662s, reflected through the Pico's own onboard regulator) and a 7V drop,
that's roughly 1W of dissipation - near the top of what a bare SOT-223 shrugs off,
so give the tab a copper pour with thermal vias rather than a bare pad. The Pico's
own onboard regulator then supplies 3.3V, which is reused directly for the
TLP2662(s) rather than adding a second 3.3V regulator.

**MIDI input optocoupler**: **TLP2662**, one per input - full selection reasoning,
wiring and the two things to verify before layout are under "MIDI input stage"
above.

**Player MCU**: **STM32G030F6P6** in TSSOP-20 (6.4 x 4.4mm) is the candidate -
hand-solderable, around $1.50 in ones, 64MHz Cortex-M0+, 32KB flash, 8KB SRAM. Pin
budget is comfortable for both player types:

| Player type | UART RX | SPI | Gates | Learn button | LED | Total GPIO |
|---|---|---|---|---|---|---|
| Melodic voice | 1 | 3 | 1 | 1 | 1 | 7 |
| Percussion w/ velocity | 1 | 3 | 2 | 1 | 1 | 8 |

TSSOP-20 leaves roughly 14 usable pins after power, SWD and NRST, so both fit with
room to spare. Larger packages (LQFP-32, UFQFPN-28) exist in the same family if a
future player type needs more.

**DACs - the selection constraint is gone.** The previous design needed the unusual
and expensive class of DAC with a genuine hardware cascade (`SDO`) pin, because the
cards were passive and shared one chain. Each player now drives its own DAC over a
short private SPI bus, so an ordinary per-chip chip-select part is fine and the
whole market is available.

Default recommendation: **MCP4822** - 8-pin SOIC, cheap, dual 12-bit, internal
2.048V reference. There is already working code for this part family in
`kosmo/kosmo_modular_midi_2_cv/code/src/10_modular_midi_2_cv.cpp`, but its command
words do **not** carry over: `0x1000`/`0x9000` leave the `~GA` bit (bit 13) clear,
which selects the DAC's **2x** gain (0-4.096V). That needs a supply above 4.096V
and clips on the players' 3.3V rail. At 3.3V only 1x gain is usable (0-2.0475V,
0.5mV per LSB), i.e. command words `0x3000` (channel A) / `0xB000` (channel B), with
the op-amp stage scaling up to 1V/oct. The kosmo `NOTE_SF` scaling does not carry
over either, since it assumes 1mV per LSB.

On the melodic player that stage is U1A, non-inverting, with gain
1 + (R7 + RV1) / R3 = 1 + (18k + 0-5k) / 10k = 2.8-3.3x. The firmware scales for
RV1 at mid-travel (3.05x), leaving about ±8% trim - enough for the MCP4822's gain
error plus resistor tolerance. Full scale is about 6.2V, i.e. 75 notes (C1-D7).
The obvious shortcut of making RV1 span the whole 1x-3x range was rejected: one
cent is ~0.06% of gain, which a single-turn trimmer covering 1x-3x cannot resolve.

**Calibration** is done by hand with RV1, one trimmer per note output. Central
calibration died with the core, and a player has no way to measure its own output, so
software calibration in flash was ruled out. This is confirmed on rev1: there is no
offset trim (MIDI note 24 is code 0, 0V, and any small offset is absorbed by the VCO's
tune knob), so only the scale needs adjusting:

1. Measure the note output with a multimeter, on a range that resolves 1mV at ~6V.
2. Adjust RV1 until **MIDI note 96 minus MIDI note 36 reads 5.000V** (about 6.0V and
   1.0V). Measuring the difference cancels the DAC and op-amp offsets, and the
   5-octave span gives about 0.25 cent per octave of resolution per mV.
3. Use MIDI note numbers, not note names. This firmware counts MIDI 24 as C1, while
   many DAWs call MIDI 48 "C2". Avoid note 24 (the DAC's zero-scale error sits there)
   and anything above note 98 (clamped to full scale).
4. Calibrate the player first, then tune the VCO's own scale trimmers against it, so
   that the player is an exact 1V/oct reference for every VCO.

Rev1 result: 1.000V at note 36 and 5.997V at note 96, under 1 cent per octave.

One tradeoff worth knowing: reference tempco shows up as a gain error on 1V/oct and
scales with output voltage. At 0.833mV per cent, a 20°C warm-up gives roughly 6
cents of drift at 50ppm/°C versus about 0.25 cents at 2ppm/°C. A trimmer corrects
static error but not drift. If pitch stability turns out to matter, the cheap fix is
an external-reference part such as the **MCP4922** plus a precision reference
(REF3025, LM4040) - far cheaper than a precision DAC, and now perfectly allowed
since nothing has to daisy-chain.

**Logic rail**: 3.3V. The STM32G0 runs 1.7-3.6V and the MCP4822 2.7-5.5V, so both
are happy, and the whole digital side matches the Pico natively with no level
shifting on the bus.

Gates therefore emerge at 0-3.3V and need one small output stage to reach the gate
standard, fixed at **0/+5V** (more common in commercial modules than the 0/+10V used
in `kosmo_poly_midi_2_cv`). Either a **74HCT244 on a 5V rail** (TTL thresholds accept
3.3V input directly, non-inverting, 8 gates per chip) or **one 2N7002 plus a 5V
pull-up per gate** (no extra rail, but inverting, so firmware flips the bit).

Suggested rails, cascading rather than dropping 12V straight to 3.3V:

```
+12V ---> 5V LDO ---> 3.3V LDO ---> STM32G0, DAC
             `----------------------> 74HCT244 gate buffer (if used)
±12V ------------------------------> op-amp output stages
```

The 3.3V regulator then drops only 1.7V instead of 8.7V. A direct 12V->3.3V LDO at
~25mA burns over 200mW and runs warm in a small package - avoidable for the cost of
one extra regulator.

**Firmware updates**: because the bus is one-way and broadcast, the STM32 ROM
bootloader cannot be aimed at a single player - every player would answer at once.
Give each player a small SWD header and use a cheap ST-Link. The conductor updates
over its Pico USB connector as usual.

## Latency and Bandwidth

A 3-byte MIDI message takes ~0.96ms to arrive over a 31.25kbit/s MIDI cable (the
wire protocol is the same whether the connector is TRS or DIN). That inbound time
dominates everything downstream:

| Stage | Time |
|---|---|
| Inbound MIDI message (3 bytes @ 31250) | ~0.96ms |
| Conductor parse and re-serialise | microseconds |
| Broadcast on bus (3 bytes @ 250000) | ~0.12ms |
| Player parse + DAC write | microseconds |

Total added latency over a direct MIDI connection is well under a fifth of the time
the message spent on the input cable. Bus bandwidth is not a constraint at any
player count this system will reach; the 250000 baud recommendation exists to
absorb *aggregate* load from several simultaneously active inputs, not to reduce
per-message latency.

## Revision 2

Rev1 is the version ordered on 2026-09-30, tagged `05-rev1`. All four boards work.

**Rev2 is in progress and not ordered.** The KiCad files on `main` are the rev2
working state: they collect the fixes for everything that came up on rev1, but none
of it is pressing enough to order new PCBs for, so there is no rev2 order planned
yet. Rev2 stays open until it is ordered and tagged `05-rev2`; new issues go on the
list below until then. The firmware supports both revisions.

### Fixed in the rev2 design files

- **Velocity outputs: 0-5V instead of 0-2V.** The velocity op-amps (both halves of
  U1 on the drum velocity player, U1B on the melodic player) are unity followers in
  rev1, so the velocity outputs top out at the DAC's ~2.03V. In rev2 each is a
  non-inverting stage with a gain of 2.5x (Rf = 15k, Rg = 10k), and the firmware
  maps velocity 127 to DAC code 4000 instead of `velocity << 5`. That gives exactly
  2.000V x 2.5 = 5.000V at full velocity. Both players' firmware already does this
  (on rev1 boards it now tops out at 2.000V instead of 2.03V).
- **Brighter panel LEDs.** The 4.7k LED resistor (R9 on the drum velocity player,
  R8 on the melodic player) makes the LED too dim on the rev1 modules. Rev2 uses
  2.2k, roughly doubling the current to ~0.6mA at 3.3V.
- **Same TL072 orientation on both players.** On rev1, the drum velocity player's
  TL072 is rotated 180° compared to the melodic player's.
- **Hand-solder footprints.** The MCP4822s sat on the wide 208-mil SOIC-8 footprint
  in rev1. All SOICs now use the extended-pad footprints from the `cynthia` library
  (SOIC-8 on the players, SOIC-14 for the SN74HCT125 on conductor_main), and the
  TLP2662s use `cynthia:SMDIP-8_W7.62mm_hand_solder`.
- **Board label and revision on the silkscreen** of all four boards, and in each
  schematic's title block.

### Still open

- **Align the bus headers.** The player bus header is still at a different height on
  each board, measured from the top edge of the PCB: 69.25mm on the drum velocity
  player (J1), 78.4mm on the melodic player (J2) and 85mm on conductor_main (J2). Put
  them at the same vertical position, so the ribbon cable runs straight.

## Superseded Design

An earlier version of this module used a smart core plus **passive** expansion
cards: the core applied all calibration and drove a daisy-chained SPI bus of DACs
and 74HC595 shift registers, with a second I2C bus of per-card EEPROMs holding
configuration. It was abandoned on cost and complexity grounds. Recorded here so
the idea is not re-proposed:

- The SPI chain required DACs with a genuine cascade `SDO` pin - an expensive part
  class, and it specifically excluded cheap commodity parts like the MCP4822.
- Because every chip latched simultaneously, each message had to carry the full
  state of every gate and CV channel on the entire bus; partial updates were
  impossible.
- It produced a string of subtle hazards: `LDAC`-versus-`RCLK` commit ordering, a
  DAC-to-595 clock-edge hold-time race that no amount of slowing the bus could fix,
  I2C pull-up loading across 8 cards, the 24Cxx capacity/address-pin trap, and a
  requirement that physical card order match EEPROM address order with no way to
  detect a mismatch.
- The bus needed 16 conductors; the replacement needs 6.

The full reasoning is in git history (see `d6e827c` and earlier) if any of it is
ever needed again.

## Open Questions

- **Polyphony / voice allocation - the main open design question.** Central
  allocation disappeared along with the smart core. Players now filter
  independently, so two melodic players sharing a MIDI channel both play the *same*
  note in unison rather than dividing polyphony between them. Options:
  - **(a) One MIDI channel per melodic player** - simplest, recommended. Voice
    allocation becomes the sequencer's or DAW's job, which is what they are good at.
  - **(b) Deterministic distributed allocation** - every player runs identical
    allocation logic over the identical broadcast stream, and each knows its own
    index N of M, so they reach the same answer without communicating. Elegant and
    free, but desyncs if a player resets or is added mid-performance.
  - **(c) Conductor rewrites channels before broadcasting** - works, but puts state
    back into the conductor, which is what this overhaul removed.
- **Designated clock jack marking**: all TRS inputs look alike, so the clock/start/
  stop jack needs a label or dedicated LED. Decide which when the panel is laid out.
