# From the circuits to the code

Signals are in volts. Full scale in the host is 1 V, about the hottest peak of a guitar straight into an interface. The three pedals run at
about 192 kHz inside (4x at 44.1 and 48 kHz), through half-band filters that add 5 samples of delay, which is reported to the host.
`tests/DspTest.cpp` checks the numbers below.

## The Usher
After the Boss BD-2. Part values from the published parts list of a clone (PedalPCB Cobalt Drive) and a published bench analysis of it (Chuck D. Bones, forum.pedalpcb.com).

- Two discrete amplifiers with ganged gain. First: 1.5k and 150n to ground, 22k plus the 250k pot with 47p. Second: 2.2k and 1u, 33k plus the pot with 100p. Finite open-loop gain holds each near 40 dB, as measured on the bench.
- Between them a fixed Fender-style tone stack (100k, 220p, 100n, 47n, 330k, 1M, 15k: treble 0, middle 6, bass 10), solved as a network.
- After them: a 6 dB treble cut (5.6k, 5.6n, 5.6n), the tone control, and a 6 dB bump at 120 Hz.
- The bench found the clipping diodes make no audible difference, so they are left out. The distortion is the amplifiers running out of supply.

Approximated, because the schematic drawing itself was not available: the tone control's exact wiring (a shelf either way, flat at noon), the width of the 120 Hz bump, how softly each side of the amplifiers gives in, and one fixed loss of 7.5 dB that brings the total to the 52 dB measured on the bench. "Fat" follows the published description of the Waza version's Custom mode in direction, not in exact values.

## Burnt Umber
After the Ibanez TS808. Values from ElectroSmash's analysis.

- 4.7k and 47n to ground, 51k plus a 500k pot in the feedback with 51p and two silicon diodes. The diode voltage is solved at every step (BDF2 and Newton).
- Tone: 1k and 0.22u, then a 20k pot, 220 ohms and 0.22u around the second amplifier, as one exact transfer function.
- "More Lows" makes the 47n a 220n, a common modification.

## The Ulysses
After the ProCo RAT. Values from ElectroSmash's analysis.

- LM308 with 30 pF: 0.3 V per microsecond and about 0.9 MHz, solved together with its feedback network (100k pot, 100p, 47 ohms with 2.2u, 560 ohms with 4.7u).
- 1k into a pair of diodes to ground: silicon (1N914), germanium or red LEDs. Then 1.5k plus the 100k filter pot into 3.3n.

## The Bulbs Two
The engine and the layout of The Bulbs, with six other tubes: 12AY7, 6SL7, EF86, EL84, 6L6 and 6550. Like the first six these are voicings of how each tube tends to behave, not circuit models. "Pentode" wiring on the 12AY7 and 6SL7, which are triodes, is a sound choice and not something the real tube can do.

## Free Range Hen
Umberto's own pedal, wired as the D*A*M Red Rooster stripboard layout (a Rangemaster with an NPN transistor), with the part values Umberto gave. The whole circuit is solved at once, about 192,000 times a second. `tests/HenDspTest.cpp` checks it.

- Input: 4.7n (the "5n" orange drop) straight to the base, and 2.2u through the 100k linear Tone pot. 470k and 68k set the base; the 1M only stops the switch from popping.
- Mullard OC139, a germanium NPN, as an Ebers-Moll transistor with its leakage and capacitances. The emitter goes to ground through Energy (a 5k audio pot) with 22u across it.
- The 10k audio Volume pot is the collector load, and its wiper feeds the output through 10n. 9 V supply. With Energy up the collector rests near 7 V.
- The transistor's gain (78), saturation current and capacitances were fitted to nine of Umberto's NAM captures of a real one, with one set of values for all nine and only the knobs free. The remaining error is 2 to 5 % of the signal's energy, averaged over quiet, normal and loud playing.
- "Cold" and "Hot" are 14 degrees C below and 16 above room temperature. Leakage doubles every 9 degrees. The captures were all made at one temperature, so this part comes from textbook germanium behaviour, not from a measured Hen.
- "Guitar" puts a single coil's inductance, its lead and the guitar's own pots between the recording and the circuit, because the Hen loads a pickup heavily. These are typical Telecaster values, not measured ones. "Another Pedal" drives it from 1k.

## The Strongman
After the Sola Sound Tone Bender Professional Mk II (1966). The whole circuit, three transistors and all, is solved at once about 192,000 times a second. `tests/StrongmanDspTest.cpp` checks it.

- 10n to ground and 4.7u into the first transistor (10k collector resistor), 100n into a pair with 100k feedback, 1k Attack pot with 4.7u, then 470 ohms and 8.2k at the last collector, and 10n into the 100k audio Level pot. Values from published parts lists (Aion FX Deimos, pedalparts.co.uk, vero-p2p).
- The real pedal is PNP with its plus side grounded, so it needs its supply turned round to share a normal one. Here every sign is turned round instead, which is the same circuit.
- Nothing but its own leakage turns the first transistor on. That is why the pedal shuts by itself when a note gets quiet. The gate you hear is the circuit, not an added noise gate.
- With OC75s and Gate at 5 the collectors rest at 8.5, 0.12 and 8.3 V. Vintage ones are reported at 8.5, 0.13 to 0.32 and 7.5 to 8.5 V.
- Gate is the second transistor's collector resistor, a trimmer in many builds. 5 is the normal value. The original has only Attack and Level.
- AC105 is the set Umberto asked for: Telefunken's small output transistor of about 1959, in long glass with a cooling fin. No datasheet could be read, so its gain (40, 45 and 65), leakage and capacitance are estimates for a small germanium output transistor. It succeeded the OC602 spez, which is listed as a stand-in for the OC76.
- MP42 stands for the Soviet MP42B, a small metal can with a wide brim. Umberto confirmed from photos that this is the type in their pedals. The whole set is fitted to a NAM capture of Umberto's own Mark II ("MK II Tone Bender Handwired With Love", June 2026), keeping the gain within the rated 45 to 100 and the resting voltages within the vintage range. On Telecaster playing at loud, normal and quiet levels, what is left over is 2 to 4% of the energy; 3% on playing it was not fitted to. The fit puts Attack at 4.6, which is the preset "Umberto's Mark II". Umberto's second capture ("Germanium Fuzz Monster") does not fit this circuit: 29% was left over, so it was not used.
- AC180 is a French output transistor by COSEM: 1.5 A, 60 pF, 1 MHz (Electronics Notes). Its crystal is the largest here, so it takes smaller resistors, 1.8k and 22k, to rest at about the same voltages. Its gain at these small currents and its leakage are estimates.
- OC71 is Mullard's everyday audio transistor: a gain of at least 30, 30 pF and 0.3 MHz or more. 2N1304 is an NPN computer transistor by Texas Instruments: gain 40 to 200, at most 6 uA of leakage, 5 MHz. 2N1372 is PNP, also by Texas Instruments: gain 30 to 90 and typically 45, at most 7 uA, 1.5 MHz. 2N652A is by Motorola; its gain of 110 to 150 and its 2 MHz come from what shops offer. Leakage and capacitance not named here are estimates.
- 2N656 and 2N117 are early silicon by Texas Instruments and hardly leak, so an added resistor from the supply (910k and 560k) wakes the first transistor. The last collector resistor is smaller (4.7k and 3.9k), and a tired battery (2.2k and 1.5k in series, 100u across it) brings the supply down to about 7.2 V, a little less on a hard note. With 22u there the 2N656 hums by itself. 2N656 is rated for a gain of 30 to 90, and a gain of 6 at 2 MHz. 2N117 is rated for a gain of 9 to 20, 7 pF and 4 MHz.
- With silicon, Gate also starves the added resistor, because there is no leakage for it to work against.
- 2N117 Hiss: its rated noise figure is 20 dB, taken as 40 nV per root hertz at the first base. The button takes it away. The other sets add no noise.
- With Bookends on, the booster stands between the guitar and the fuzz, so the pickup is no longer loaded, whatever "Plugged Into" says.

Approximated: apart from the MP42 set, no real pedal was measured. Gain, leakage, capacitance and speed are rated or typical values for each type, chosen so the resting voltages match. "Guitar" uses the Free Range Hen's typical Telecaster pickup. Room temperature only. The hardest notes at the top of the neck leave false tones about 43 dB down with the 2N652A and 44 or more with the others.

## Umberstein
Umberto's idea: "rip apart the circuitry of the Clariphonic and the Aphex and try to make a Frankenstein out of those." An independent design from published descriptions, not a copy of either circuit board, and not affiliated with Kush Audio or Aphex. `tests/UmbersteinDspTest.cpp` checks it.

From the Clariphonic (Kush Audio's manual and Sound on Sound's review):
- The untouched signal always goes through, and boosts are added beside it. Here it is not filtered or resampled at all, only delayed to line up. With Focus and Clarity at 0 the output is the input, bit for bit.
- Focus from about 800 Hz (Lift) or 3 kHz (Open), Tight (eases off above 14 kHz) or Diffuse. Clarity from about 5, 9, 19 or 39 kHz (Presence, Sheen, Shimmer, Silk). The slopes are not published; one capacitor each is assumed. The most boost is 15 dB for each, where the maker says 14 to 16.

From the Aphex (US patents 4,150,253 and 5,424,488, both listed as expired):
- The two-pole Butterworth high-pass that feeds the harmonics. Its corner is wherever Focus is set. Umberto's five Aphex captures fit a two-pole high-pass between 808 and 2860 Hz, close to Lift and Open.
- The 1993 diode circuit: a diode charges 0.1 uF through 4.7k and a 270k resistor empties it, so new notes pass and held ones shut themselves out. It compares the sound with itself, so soft playing sparks nearly as much as hard, up to the soft ceiling below. Life turns the 270k down to 390 ohms, where the diode clips one side of the wave all the time, as the 1977 circuit did.

New here:
- Graft. Clarity's shelf can be fed the recording's own treble, treble grown from the Focus range, or a mix. An equalizer alone can only raise what was recorded, hiss included.
- The part of the diode's output that is only a copy of its input is taken out. The filters turn that copy's phase, and beside the untouched signal it digs a dip. The real unit has a small one; here at high settings it would have been about 10 dB.
- Loudness is evened out, so Life and Lift or Open do not act as volume knobs, and grown treble is about as loud as the recording's own. Measured on Umberto's guitar tracks and mixes.

Grown treble bends into a soft ceiling at 0.35, so a loud mix does not come out full of spikes.

Approximated: the diode is a smooth corner about 3 mV wide. Nothing was matched to a Clariphonic. The added part runs at about 192 kHz. The delay is 59 samples at 44.1 and 48 kHz, 51 at 88.2 and 96, none above, and is reported to the host.
