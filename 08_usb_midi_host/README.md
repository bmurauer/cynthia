# #08: USB MIDI Host

Lets one class-compliant USB-only MIDI controller drive the synth. A Pico (on a carrier PCB, as in the #05 conductor)
runs a USB host port on PIO and passes every incoming message unchanged to a 3.5mm TRS MIDI output (Type A). That
output is patched into one of the conductor's inputs. The module powers the controller from the case's +5V rail (up
to 500mA VBUS, current-limited), so bus-powered controllers like the BeatStep Pro need no extra power supply.

Rev 1 is deliberately minimal: one device, no hub, no message processing, and no MIDI back to the controller.

Target controllers: Akai MPK mini mk2 (USB only) and Arturia BeatStep Pro (has TRS out, but needs USB for power).

Status: breadboard done, PCB layout in progress. See `STATUS.md`.

## I/O Specification

Fill in the "Design" columns before building; fill in the "As-Built" columns after assembly and bench testing.

### Inputs

| Ref | Label | Signal Type (Design) | Expected Behavior / Range (Design) | Measured Behavior / Range (As-Built) | Notes |
|-----|-------|-----------------------|--------------------------------------|-----------------------------------------|-------|
| J1 | USB | USB-A host port, MIDI in from one device | Full-speed USB MIDI (class-compliant). Supplies VBUS 4.75V to 5.25V, up to 500mA | | Front panel. VBUS switched and current-limited by U2, 120µF (C2) + 100nF (C3) on VBUS, ESD protection by U1 |

### Outputs

| Ref | Label | Signal Type (Design) | Expected Behavior / Range (Design) | Measured Behavior / Range (As-Built) | Notes |
|-----|-------|-----------------------|--------------------------------------|-----------------------------------------|-------|
| J3 | MIDI OUT | 3.5mm TRS MIDI, Type A | 31.25 kbaud, 5V current loop, 220R per line, about 6mA into the conductor's input | | Every message from the USB device, unchanged. The conductor accepts both TRS types |

### Indicators

| Ref | Label | Design behavior | Notes |
|-----|-------|-----------------|-------|
| D2 | MIDI | Flashes on outgoing MIDI traffic, except clock and active sensing | GPIO2, 2.2k (R8), dimmer because it flashes a lot. D2/D3 roles are set in firmware |
| D3 | ERROR | Off in normal use. Blinks on a VBUS fault; on if a device is plugged in for 2s without being recognised as a MIDI device | GPIO3, 1k (R9), brighter so that a fault stands out |

## Circuit

### Pico and power

- **Pico, not Arduino Leonardo.** The Leonardo's ATmega32U4 is a USB *device* only and would need a MAX3421E host
  shield. The RP2040 runs the host port in software: `Pico-PIO-USB` with the MIDI host driver that is
  part of TinyUSB. The Pico's native USB stays free for flashing and a debug console. See "USB host input - considered,
  deferred" in the #05 README.
- **+5V only.** Everything runs from the bus +5V (the case's 5V rail is rated 1A). ±12V is not used, but the 16-pin
  header (J2) is needed because it carries +5V. Check what else in the case draws from +5V.
- **J2 pin numbering.** J2 uses the plain `PinHeader_2x08_P2.54mm_Vertical` footprint, numbered the same way as the
  project's own `Eurorack Header` footprint: −12V at pins 15/16 (marked `STRIPE` on the silkscreen), GND at
  9-14, +12V at 7/8, +5V at 5/6. The pin *names* in the 4ms symbol (`Eurorack_Power_16pin_Shrouded`) are wrong
  (pin 5 is called `+12V`, pins 13/14 `-12`/`-12V`). They are hidden on the schematic, but show up in the netlist.
  The pin numbers are what count, and those are wired correctly.
- **The Pico is powered through D1 (1N5819HW) into VSYS**, as the Pico datasheet recommends for external supplies.
  Feeding the case's +5V into VSYS directly, or into pin 40 (VBUS), would let a PC connected to the Pico's micro-USB
  power the case's +5V rail and everything on it. With D1 and the Pico's internal VBUS→VSYS diode, the two supplies
  form a diode OR: whichever is higher feeds the Pico, and neither feeds the other. A PC alone powers only the Pico,
  not U2, IC1 or the USB socket. Pin 40 stays unconnected. D1's drop doesn't matter, since VSYS feeds the Pico's own
  buck-boost regulator. C5 (100nF) decouples VSYS, and VSYS has its own `PWR_FLAG`.
- **No reverse-polarity protection.** A reversed 16-pin cable puts this module's GND pins (9-14) on the bus pins that
  carry +12V and +5V, so the module's ground plane shorts those two rails together. Nothing on the module's +5V line
  can prevent that, and this is true for any 16-pin module that ties its GND pins together. A series P-MOSFET would
  only protect this module's own parts, and would need a gate resistor and zener (it could see about 12V on its
  gate). A Schottky in series would drop 0.3V to 0.4V at 500mA and push VBUS below the 4.75V the USB spec requires.
  A shrouded, keyed header prevents the fault instead, so fit one on J2: the footprint itself has no shroud outline.
  The part most at risk is the controller plugged into J1, hence the bring-up order below.
- **C4 (22µF) bulk on +5V, plus C1 and C6 (100nF), one at U2's IN pin and one at IC1's VCC pin.**
- **ERC fix on the Pico symbol.** The `RaspberryPi_Pico` symbol marks pin 3 (GND) as `power_out`, unlike its other
  GND pins (`passive`). That clashes with the GND `PWR_FLAG`. Pin 3 was changed to `passive`. "Update symbols from
  library" would undo this change. Pin 40 (VBUS) is also `power_out` in the symbol, which is another reason to leave
  it unconnected.

### USB host port

- **D+ on GPIO0, D− on GPIO1.** Pico-PIO-USB uses the D+ pin you give it and D+ + 1 for D− by default.
- **22R in series** on each line (R2, R3), close to the Pico.
- **U1 (USBLC6-2SC6) ESD protection** at the socket, between the resistors and J1. Pins 1/6 carry D+, pins 3/4 carry
  D−, and pin 2 is GND. Pin 5 is on the always-present +5V rather than the switched VBUS, which is fine.
- **R5, R6 (15k host pull-downs) are DNP.** The USB spec requires them on the host side, but Pico-PIO-USB uses the
  RP2040's internal pull-downs, which work on the usual reference boards. Fit them if a device isn't detected.
- **USB shield on GND.** Eurorack has no chassis ground to tie it to separately.
- **U2 (TPS2051CDBV) switches VBUS and limits its current.** It protects the case's 5V rail from a shorted cable or
  device and limits inrush. A polyfuse would react far more slowly. EN is active-high on GPIO5 (USB_EN), with R1
  (100k) to GND so VBUS stays off while the Pico boots or sits in BOOTSEL. The firmware turns VBUS on. The open-drain
  ~FLT pin goes to GPIO6 (USB_FLT) with R4 (10k) up to 3.3V, and drives the error LED's fault blink.
- **VBUS bulk:** C2 (120µF, the minimum the USB spec asks for on a host port) plus C3 (100nF).
- **USB current limits.** A device may draw 100mA before it is configured and 500mA (high-power) after. 500mA is the
  maximum for a USB 2.0 port. The draw of the MPK mini and BeatStep Pro was not measured: both ran on the breadboard
  from the Pico's VBUS pin, i.e. from the same PC USB port that powered the Pico. VBUS under load is checked at bring-up.

### MIDI output

```
+5V ──[R11 220R]────────────────── Ring   (current source, DIN pin 4)
GPIO4 (UART1 TX) ─┬─ IC1 74HCT1G126 ──[R10 220R]─ Tip    (current sink, DIN pin 5)
                  └─[R7 10k]─ 3V3       (OE tied to +5V = always enabled)
GND ────────────────────────────── Sleeve (DIN pin 2)
```

- **5V loop, not 3.3V.** The conductor's TLP2662 needs up to 5mA worst case. The loop is R11 + R10 + the conductor's 100R
  = 540R, which gives about (5V - 1.7V) / 540R = 6.1mA. The 3.3V MIDI variant (33R + 10R, no IC1) would also work with
  the conductor (about 9mA), but gives only about 5mA into a standard 220R receiver, and it puts a Pico pin behind just
  10R at a front panel jack.
- **IC1 is needed because the ring is fed from 5V.** With the GPIO on the tip directly, a high would only reach 3.3V and
  leave 1.7V across the loop. That is about the opto LED's forward voltage, so it might not turn off fully.
- **Non-inverting buffer on 5V.** When the UART is idle (high), the tip sits at 5V and no current flows. When it
  sends a 0 (low), the tip goes to 0V and current flows through the receiver's opto. The 74HCT accepts the Pico's
  3.3V as a valid high. This is the same approach as the conductor's SN74HCT125.
- **IC1 is a '126, so its OE is active-high and tied to +5V.** On a '125 it would be active-low and tied to GND.
  Mixing the two up leaves the output permanently high-impedance and the jack silent.
- **R7 (10k boot pull-up) on TX.** RP2040 pins come out of reset with their internal pull-downs (about 50k) on.
  Without R7, the buffer would drive the tip low during boot, and the conductor would read a long break and possibly
  a garbage byte.
- GPIO0/1 (UART0's default pins) are used for USB, so MIDI uses UART1 TX on GPIO4. The debug console runs over the
  Pico's native USB.

### Test points

| Ref | Net |
|-----|-----|
| TP1 | switched VBUS (USB_POW) |
| TP2 | +5V |

## Firmware Notes

The firmware is in `firmware/` (PlatformIO, same Pico core as the #05 conductor). Build and flash it with
`pio run -t upload`.

- **Structure.** Core 1 runs the USB host and turns USB packets into MIDI messages (`usb_midi_decoder.h`). Core 0
  sends them to the UART and handles the LEDs, the VBUS switch and the console.
- **The Pico runs at 192MHz**, within the RP2040's official 200MHz maximum. Pico-PIO-USB needs a multiple of 12MHz.
  At 120MHz the MPK mini mk2 often stopped answering while it was being detected (3 of 4 starts failed with a delayed
  host start). At 192MHz, 12 of 12 starts worked in the same test. The library versions are pinned in
  `platformio.ini`: Pico-PIO-USB to a commit after release 0.7.3, which failed at 120MHz and was not tested faster.
- **Debug console** on the Pico's native USB (`pio device monitor`): `status` shows the connected device and message
  counters, `monitor` prints outgoing MIDI as hex, `vbus on` / `vbus off` switches the USB socket's power.
- **Virtual cables.** A device with several virtual USB MIDI ports has them all merged into the one output, one
  complete message at a time. `status` counts the messages of each port.
- **SysEx** is collected and sent as one block, up to 256 bytes. Longer messages are dropped and counted.
- **Bandwidth.** TRS MIDI carries about 1000 three-byte messages per second. USB is faster, so the firmware queues
  messages for the UART. One controller is far below the limit. With several controllers on one jack, bursts of CCs,
  aftertouch and clock could overflow, so a multi-device rev2 should have one TRS output per device.
- **BeatStep Pro clock.** The BSP sends clock over USB as well. The conductor only honours clock from its designated
  jack, so patch this module there if the BSP should be the clock master.
- **Ground paths.** If the BSP is connected over USB and its own TRS output at the same time, there are two ground
  paths. That is harmless because MIDI is isolated at the receiver, but it's worth remembering when debugging noise.

## Mechanics

**Decision: the PCB sits at 90 degrees to the panel.** The USB-A socket can't be bolted to the panel like a jack, and a
PCB parallel to the panel would need at least 6HP, because the Pico is 21mm wide. At 90 degrees the module fits in 4HP
or less. The cost is a layout unlike the other modules and a different jack footprint.

- The PCB is 32 x 100mm, with its long side along the panel height and 32mm of depth behind the panel. J1, J3 and the
  LEDs (bent leads) sit at the panel edge. The USB socket extends slightly past the PCB edge, into the panel cutout.
- The PCB is held by J3's nut and by one M3 screw (H1) into a flange on the back of the printed panel. Print the panel
  on its back so the flange is printed flat.
- **Still open: 4HP or 2HP.** This is decided with the real board, by trying a vertical and a right-angle header on J2
  (both use the same holes). 2HP is only about 10mm in total, so it also needs C2 and C4 lying flat and the Pico
  soldered flat to the PCB, without pin headers.

## Breadboarding Plan

- **USB host block, breadboard it.** `Pico-PIO-USB` and TinyUSB's MIDI host driver are new to this project. A bare
  Pico, a USB-A breakout and two 22R resistors are enough to check that the MPK mini and the BeatStep Pro are
  detected and send messages, and to measure their current draw with a USB inline meter. With the Pico plugged into a PC,
  the breakout's VBUS can come from the Pico's pin 40, and the console's `monitor` command shows the messages without
  any MIDI output circuit.
  **Result (2026-12-30):** the MPK mini mk2 and the BeatStep Pro both work, with the firmware at 192MHz and 2x 10R in
  series per data line instead of 22R. Current draw deliberately not measured, see "USB current limits" above.
- **TPS2051C VBUS switch, skip.** A datasheet circuit.
- **MIDI output, tested with a transistor instead of IC1.** No THT version of the 74HCT1G126 was in stock, so one NPN
  stood in for it (emitter on GPIO4, base to 3.3V through 4.7k, collector to R10).
  **Result (2027-01-01):** works, patched into the built #05 conductor. IC1 itself is not tested, but it is the same
  approach as the conductor's output buffer.

  ![Breadboard MIDI output](drawings/tikz/breadboard_midi_out.svg)

## Bring-up

1. Before the first power-on, check the power cable's orientation at both ends (red stripe at the −12V mark,
   pins 15/16).
2. With no USB device plugged in, measure +5V at TP2 and +3.3V at Pico pin 36. TP1 (VBUS) should read 0V while the firmware
   holds USB_EN low.
3. Let the firmware enable VBUS and check TP1 for 4.75V to 5.25V. Check that the error LED stays off.
4. Only then plug in a controller. Start with the MPK mini, then the BeatStep Pro, and check VBUS under load.
5. Patch MIDI OUT into the conductor and check that notes arrive. Reset the Pico while patched and check that the
   conductor doesn't receive a garbage byte (R7).

## Rev 2 Ideas

- Hub support with one TRS output per device.
- MIDI back to the controller (pad LEDs, etc.), which would need a TRS input stage.
