# Umberfield Audio pedals

Seven plugins (VST3, Audio Unit and standalone), built with JUCE 8. Each has its own installer.

| | |
|---|---|
| **The Usher** | A two-stage blues overdrive. Two amplifiers run out of volts one after the other, with a tone stack between them. Regular and Fat voices. |
| **Burnt Umber** | A warm, mid-forward overdrive that keeps the clean guitar underneath. Classic or More Lows. |
| **The Ulysses** | A hard distortion with a slow, smooth-topped amplifier. Clips on silicon, germanium or LEDs. |
| **Free Range Hen** | Umberto's own germanium treble booster, 126 of them built by hand from 2012. Tone, Energy and Volume, a cold or hot transistor, and the guitar's pickup in the circuit. |
| **The Strongman** | A three-transistor germanium fuzz after the Mk II Tone Bender. Attack, Gate and Level, and a selector with eleven sets of transistors: AC105, AC180, OC71, OC75, OC76, MP42, 2N1304, 2N652A, 2N1372, and the silicon 2N656 and 2N117. |
| **Umberstein** | Not a pedal: a treble maker for guitars, voices and whole mixes. A parallel shelf equalizer after the Clariphonic, with a harmonics circuit after the Aphex Aural Exciter sewn into its top band. Focus, Clarity, Graft and Life. |
| **The Bulbs Two** | The Bulbs with six more tubes: 12AY7, 6SL7, EF86, EL84, 6L6, 6550. Its panel is a 1940s table radio; the plain one it began with is kept in `bulbstwo/plain` (`-DBULBS_TWO_PLAIN_PANEL=ON`). |

How the circuits were modelled, and what is approximated: [docs/circuits.md](docs/circuits.md). These are independent designs and are not affiliated with or endorsed by the makers of any pedal or tube named there.

## Installing
Every push builds the installers on GitHub. Open the newest run under **Actions** and download from its artifacts:

- **Pedals-Windows** (from *Build*): run the `-Setup.exe` of the pedal you want. The plugin goes to `C:\Program Files\Common Files\VST3\Umberfield Audio`.
- **Pedals-Mac** (from *Build Mac*): open the `.pkg`. It is not signed, so the first time open *System Settings > Privacy & Security* and click *Open Anyway*.
- **Pedals-Linux** (from *Build*): unpack the `.tar.gz` and run `./install.sh`.

## Building
```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel 4
ctest --test-dir build -C Release --output-on-failure
```
`cmake --build build --target TheUsherCheck` (or `BurntUmberCheck`, `TheUlyssesCheck`, `TheBulbsTwoCheck`, `FreeRangeHenCheck`, `TheStrongmanCheck`, `UmbersteinCheck`) makes a program that checks the plugin and draws its panel to a picture.

The fonts are under the SIL Open Font License; each licence is in `assets/fonts`.

## Bookends

The strip along the bottom puts the two amplifiers of Umberto's hand-built pedal around the whole plugin: a MOSFET booster with a
fixed 5k resistor in front and a Fetzer Valve JFET stage behind, with a volume knob ahead of the JFET. It is off by default and then a plain wire, so songs
saved before it sound the same. **Volume** at 0 dB is as loud as without Bookends; higher is louder and warmer. Switched on, the
two stages add about one sample of delay (0.02 ms), which is not reported to the host. Factory presets leave the strip as it is.
