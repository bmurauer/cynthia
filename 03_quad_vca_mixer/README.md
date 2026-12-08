# #03: Quad VCA Mixer

Four VCAs with their own outputs, and a mixer with a master level. Without any CV patched, it is a plain
four-channel mixer.

Status: rev 1 (tag `03-rev1`) built as drawn and in use, see `STATUS.md`.

## Functionality

- **LEVEL (one pot per channel)** attenuates the channel's CV. Without a cable in the CV jack, the pot gets a fixed
  voltage (VREF, about 5.4V) instead and works as a manual level control.
- **MASTER (RV1)** sets the level of the mix output.
- **Signal in 1 is normalled to all other signal inputs.** One signal in channel 1 can be sent through all four VCAs
  with different CVs. A cable in another signal input replaces it for that channel only.
- **Each channel has its own output.** Plugging a cable into it removes the channel from the mix.

## Circuit

All voltages and gains in this section are calculated from the netlist, not measured.

The four channels are identical:

| Channel | Signal in | CV in | Out | LEVEL | CV Scale | CV Bleed | Pair | Op-amp | I_tail test point |
|---------|-----------|-------|-----|-------|----------|----------|------|--------|-------------------|
| 1 | J1 | J2 | J10 | RV2 | RV3 | RV4 | Q1 | U2 | TP3 |
| 2 | J3 | J4 | J11 | RV5 | RV6 | RV7 | Q2 | U3 | TP4 |
| 3 | J5 | J6 | J12 | RV8 | RV9 | RV10 | Q3 | U4 | TP5 |
| 4 | J7 | J8 | J13 | RV11 | RV12 | RV13 | Q4 | U5 | TP6 |

The references below are those of channel 1.

1. **CV stage:** U2A inverts the CV from the LEVEL pot and amplifies it by 1.5 to 1.95, set by the CV Scale trimmer (RV3).
   Its output pulls the tail current of the transistor pair through R13 (10k), about 0.76mA to 1mA at VREF.
   D3 protects the pair from negative CVs, which just mute the channel.
2. **VCA:** R14/R15 attenuate the signal by 1000, so that the differential pair Q1 stays in its linear range. Its gain is
   proportional to the tail current. Q1 is a matched pair (**BCM847BS**), not the unmatched BC847BS.
   The CV Bleed trimmer (RV4) adds up to ±12mV at the other base to cancel the remaining offset.
3. **Output:** U2B takes the difference of both collectors and amplifies it by 10 (R20-R23). The total gain at VREF
   is about 1.0 to 1.3, depending on CV Scale.

The mixer (U1A) sums the channels with a gain of 0.47 each. MASTER follows, and U1B makes up for the loss with a gain of 2.14.
U1C buffers VREF (R6/R7), and U1D is unused.

Things to know when patching:
- The CV needs about 0.3 to 0.4V at LEVEL fully up before the VCA opens, as the pair needs its base-emitter voltage first.
- The gain stops rising at a CV of about 6 to 7.7V (depending on CV Scale) with LEVEL fully up, because U2A reaches the
  negative rail. The 10V envelope of #02 gets a flat top there. Turn down LEVEL here or on #02 to avoid it.
- With MASTER fully up, the mix output clips when the sum of the channels exceeds about ±11V, so four loud ±5V signals
  can clip. Turning down MASTER helps.

## Calibration

Do this for every channel, with the module warmed up. Use the channel's own output.

1. **CV Bleed:** leave all signal inputs unpatched, so that signal in 1 connects all of them to GND. Patch an audio-rate
   signal or a fast LFO into the CV input, and turn LEVEL fully up. Adjust CV Bleed until the output is as quiet as possible.
2. **CV Scale:** remove the CV cable, leave LEVEL fully up, and patch a ±5V signal into the signal input. Adjust CV Scale
   until the output is as large as the input.
3. Check CV Bleed again.

## Test Points

| Ref | Net | Expected |
|-----|-----|----------|
| TP1 | +12V | ~+12V (minus protection diode drop) |
| TP2 | -12V | ~-12V (minus protection diode drop) |
| TP3-TP6 | "I_tail", emitters of Q1-Q4 | About -0.6V while the VCA is open. The tail current is the voltage across R13 / R27 / R41 / R55 (10k), divided by 10k |

## I/O Specification

All jacks were checked on the finished rev 1 module, but no values were written down.

### Inputs

| Ref | Label | Signal Type (Design) | Expected Behavior / Range (Design) | Measured Behavior / Range (As-Built) | Notes |
|-----|-------|-----------------------|--------------------------------------|-----------------------------------------|-------|
| J1 | signal in 1 | audio or CV | +/-5V nominal, DC-coupled | Works as designed (no values recorded) | Normalled to GND |
| J3 | signal in 2 | audio or CV | +/-5V nominal, DC-coupled | Works as designed (no values recorded) | Normalled to signal in 1 (J1) |
| J5 | signal in 3 | audio or CV | +/-5V nominal, DC-coupled | Works as designed (no values recorded) | Normalled to signal in 1 (J1) |
| J7 | signal in 4 | audio or CV | +/-5V nominal, DC-coupled | Works as designed (no values recorded) | Normalled to signal in 1 (J1) |
| J2 | CV in 1 | CV | 0V: silent, about +5V: unity gain with LEVEL fully up. Negative CV: silent | Works as designed (no values recorded) | Normalled to VREF. Attenuated by LEVEL (RV2) |
| J4 | CV in 2 | CV | 0V: silent, about +5V: unity gain with LEVEL fully up. Negative CV: silent | Works as designed (no values recorded) | Normalled to VREF. Attenuated by LEVEL (RV5) |
| J6 | CV in 3 | CV | 0V: silent, about +5V: unity gain with LEVEL fully up. Negative CV: silent | Works as designed (no values recorded) | Normalled to VREF. Attenuated by LEVEL (RV8) |
| J8 | CV in 4 | CV | 0V: silent, about +5V: unity gain with LEVEL fully up. Negative CV: silent | Works as designed (no values recorded) | Normalled to VREF. Attenuated by LEVEL (RV11) |

### Outputs

| Ref | Label | Signal Type (Design) | Expected Behavior / Range (Design) | Measured Behavior / Range (As-Built) | Notes |
|-----|-------|-----------------------|--------------------------------------|-----------------------------------------|-------|
| J9 | Signal out | audio or CV | Sum of all channels that have no cable in their own output. Unity gain per channel with MASTER fully up | Works as designed (no values recorded) | Not inverted. 1k in series |
| J10 | OUT (channel 1) | audio or CV | Channel 1 after its VCA, not affected by MASTER | Works as designed (no values recorded) | Not inverted. Plugging in removes the channel from the mix. 1k in series |
| J11 | OUT (channel 2) | audio or CV | Channel 2 after its VCA, not affected by MASTER | Works as designed (no values recorded) | Not inverted. Plugging in removes the channel from the mix. 1k in series |
| J12 | OUT (channel 3) | audio or CV | Channel 3 after its VCA, not affected by MASTER | Works as designed (no values recorded) | Not inverted. Plugging in removes the channel from the mix. 1k in series |
| J13 | OUT (channel 4) | audio or CV | Channel 4 after its VCA, not affected by MASTER | Works as designed (no values recorded) | Not inverted. Plugging in removes the channel from the mix. 1k in series |
