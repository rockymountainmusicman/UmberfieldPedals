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
- MP42 stands for the Soviet MP42B, a small metal can with a wide brim. Its rated gain is 45 to 100 and most sold today measure 50 to 70, so 52, 58 and 72 are used. The rest is estimated. Umberto has yet to confirm that it is the type in their pedals.
- AC180 is a French output transistor by COSEM: 1.5 A, 60 pF, 1 MHz (Electronics Notes). Its crystal is the largest here, so it takes smaller resistors, 1.8k and 22k, to rest at about the same voltages. Its gain at these small currents and its leakage are estimates.
- With Bookends on, the booster stands between the guitar and the fuzz, so the pickup is no longer loaded, whatever "Plugged Into" says.

Approximated: no datasheet curves or measured parts were available for the five transistor types. Gain, leakage, capacitance and speed are typical values for each kind, chosen so the resting voltages match, and not measurements. "Guitar" uses the Free Range Hen's typical Telecaster pickup. Room temperature only. The hardest notes at the top of the neck leave false tones about 47 dB down.
