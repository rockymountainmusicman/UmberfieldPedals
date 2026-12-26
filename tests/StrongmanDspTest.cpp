// Checks The Strongman's circuit against published measurements of vintage Mk II pedals and against itself, without a plugin host.
#include "../strongman/StrongmanDsp.h"
#include <cstdio>
#include <ctime>
#include <random>
using namespace pedal; using V = std::vector<double>;
static int bad = 0;
static void check (bool ok, const char* what, double v) { std::printf ("%s  %-88s %.4g\n", ok ? "ok  " : "FAIL", what, v); if (! ok) ++bad; }
static double db (double r) { return 20.0 * std::log10 (std::max (r, 1.0e-12)); }
static V sine (double sr, double f, double a, double secs) { V x ((size_t) (sr * secs)); for (size_t i = 0; i < x.size(); ++i) x[i] = a * std::sin (2 * pi * f * (double) i / sr); return x; }
static V run (V y, const Settings& s, double sr = 48000) { Engine<strongman::Circuit> e; e.prepare (sr, s); for (size_t i = 0; i < y.size(); i += 256) { double* c[1] = { y.data() + i }; e.process (c, 1, (int) std::min<size_t> (256, y.size() - i), s); } return y; }
static double tone (const V& y, double f, double sr = 48000) { std::complex<double> s; double w = 0; const size_t n = (size_t) (sr * 0.4), o = y.size() - n; for (size_t i = 0; i < n; ++i) { const double p = 2 * pi * (double) i / (double) n, h = 0.35875 - 0.48829 * std::cos (p) + 0.14128 * std::cos (2 * p) - 0.01168 * std::cos (3 * p); s += h * y[o + i] * std::polar (1.0, -2 * pi * f * (double) i / sr); w += h; } return 2 * std::abs (s) / w; }
static double loud (const V& y) { double s = 0; const size_t n = y.size() / 2; for (size_t i = y.size() - n; i < y.size(); ++i) s += y[i] * y[i]; return db (std::sqrt (s / (double) n)); }
static strongman::Circuit resting (double set, double gate = 0.5) { strongman::Circuit c; c.prepare (192000); c.set ({ 1, gate, 1, set, 0 }); c.reset(); return c; }
// how many dB the fuzz drops when a dying note drops 12 dB, from 2 mV to half a millivolt: 12 is a plain amplifier, more is a gate
static double drop (double set, double gate, double attack = 1) { return loud (run (sine (48000, 196, 0.002, 0.6), { attack, gate, 1, set, 0 })) - loud (run (sine (48000, 196, 0.0005, 0.6), { attack, gate, 1, set, 0 })); }

int main()
{
    {   // published for vintage pedals, plus or minus a unit's own spread: Q1 8.5, Q2 0.13 to 0.32, Q3 7.5 to 8.5 V at the collectors, about 0.1 V at the last emitter
        const char* names[] = { "AC105: collectors where a vintage one rests, third volts", "AC180: collectors where a vintage one rests, third volts", "OC71: collectors where a vintage one rests, third volts", "OC75: collectors where a vintage one rests, third volts", "OC76: collectors where a vintage one rests, third volts", "MP42: collectors where a vintage one rests, third volts", "2N1304: collectors where a vintage one rests, third volts", "2N652A: collectors where a vintage one rests, third volts", "2N1372: collectors where a vintage one rests, third volts", "OC81D: collectors where a vintage one rests, third volts" };
        for (int k = 0; k < 10; ++k) { const auto c = resting (k < 9 ? k : 11); check (c.volts (0) > 8.2 && c.volts (0) < 8.7 && c.volts (1) > 0.10 && c.volts (1) < 0.33 && c.volts (2) > 7.5 && c.volts (2) < 8.6 && std::abs (c.emitter() - 0.1) < 0.04, names[k], c.volts (2)); }
    }
    {   // silicon needs 0.6 V to wake up: the added resistor has to do it, and the last collector should rest near half of a tired battery
        auto c = resting (9); check (c.volts (0) > 6.0 && c.volts (0) < c.battery() - 0.3 && std::abs (c.volts (2) - 0.5 * c.battery()) < 0.6, "2N656: the last collector rests near half the battery, volts", c.volts (2));
        const double rest = c.battery(); double low = rest; for (int i = 0; i < 96000; ++i) { c.process (0.3 * std::sin (2 * pi * 110 * i / 192000)); low = std::min (low, c.battery()); }
        check (rest > 6.5 && rest < 8.0 && low < rest - 0.05 && low > 5.0, "and its battery sags under a hard note, volts down", rest - low);
        check (loud (run (sine (48000, 196, 0.002, 0.6), { 1, 0.5, 1, 9, 0 })) > -20, "it plays a quiet note, dB", loud (run (sine (48000, 196, 0.002, 0.6), { 1, 0.5, 1, 9, 0 }))); }
    {   // the oldest silicon: hardly any gain, so it has to be pushed, and a hiss that can be turned off
        const auto c = resting (10); check (c.volts (0) > 6.0 && c.volts (0) < c.battery() - 0.3 && std::abs (c.volts (2) - 0.5 * c.battery()) < 0.6, "2N117: the last collector rests near half the battery, volts", c.volts (2));
        const V z (48000, 0.0); const double hiss = loud (run (z, { 1, 0.2, 1, 10, 0, 1 })), quiet = loud (run (z, { 1, 0.2, 1, 10, 0, 0 })); check (hiss > -85 && hiss < -45, "it hisses, dB", hiss); check (quiet < -130, "until its hiss is turned off, dB", quiet);
        check (loud (run (z, { 1, 0.5, 1, 7, 0, 1 })) < -130, "and the others stay quiet", loud (run (z, { 1, 0.5, 1, 7, 0, 1 }))); }
    for (double k : { 9.0, 10.0 }) { auto left = [&] (double gate) { return loud (run (sine (48000, 196, 0.002, 0.6), { 1, gate, 1, k, 0 })); }; check (left (0) > left (1) + 5, "Gate starves the silicon ones: a quiet note, dB from end to end", left (0) - left (1)); }
    check (drop (3, 0.5) > 13, "OC75 closes by itself as a note dies, dB for 12 dB", drop (3, 0.5));
    check (drop (0, 0.5) > 13, "and so does the AC105, dB for 12 dB", drop (0, 0.5));
    for (double k : { 0.0, 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0 }) { auto left = [&] (double gate) { return loud (run (sine (48000, 196, 0.0005, 0.6), { 1, gate, 1, k, 0 })); }; check (left (0) > left (0.5) + 2.5 && left (0.5) > left (1) + 3, "Gate shuts out more the further it is turned: a dying note, dB from end to end", left (0) - left (1)); }
    { const double a = loud (run (sine (48000, 196, 0.001, 0.6), { 1, 0.5, 1, 0, 0 })) - loud (run (sine (48000, 196, 0.001, 0.6), { 0, 0.5, 1, 0, 0 })); check (a > 8, "Attack from end to end, dB on a quiet note", a); }
    { const V y = run (sine (48000, 220, 0.2, 0.8), { 1, 0.5, 1, 0, 0 }); check (db (tone (y, 660) / tone (y, 220)) > -16, "a fuzz: third harmonic, dB", db (tone (y, 660) / tone (y, 220))); check (db (tone (y, 440) / tone (y, 220)) > -40, "and lopsided: second harmonic, dB", db (tone (y, 440) / tone (y, 220))); }
    { double w = 0; for (double sr : { 44100.0, 96000.0, 192000.0 }) for (double f : { 82.0, 400.0, 2000.0, 6000.0 }) for (double b : { 0.0, 1.0 }) { auto g = [&] (double r) { return db (tone (run (sine (r, f, 1.0e-5, 0.9), { 1, 0.5, 1, 0, b }, r), f, r)); }; w = std::max (w, std::abs (g (sr) - g (48000))); } check (w < 0.6, "same response at 44.1, 96 and 192 kHz, worst dB off", w); }
    {   const double sr = 48000, f = 1318.5; double worst = -200; for (double k : { 0.0, 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0, 10.0, 11.0 }) { const V y = run (sine (sr, f, 0.3, 0.9), { 1, 0.5, 1, k, 0 }); double alias = 0; for (int h = 19; h < 500; ++h) { double g = std::fmod (h * f, sr); if (g > sr / 2) g = sr - g; if (g > 60 && g < 16000 && std::abs (g / f - std::round (g / f)) * f > 30) alias = std::max (alias, tone (y, g)); if (h > 150) h += 6; } worst = std::max (worst, db (alias / tone (y, f))); }
        check (worst < -42, "loud top E: worst aliasing, dB", worst); }
    {   std::mt19937 rng (4); std::uniform_real_distribution<double> r (-1, 1); Engine<strongman::Circuit> e; Settings s { 0.5, 0.5, 1, 0, 0 }; e.prepare (48000, s); double top = 0, tail = 0; bool ok = true;
        for (int b = 0; b < 3400; ++b) { V x (64); if (b < 700) { if (b % 20 == 0) for (int k = 0; k < 3; ++k) s[(size_t) k] = 0.5 + 0.5 * r (rng); if (b % 50 == 0) { s[3] = (double) (b / 50 % 12); s[4] = (double) (b / 50 % 2); } } for (int i = 0; i < 64; ++i) x[(size_t) i] = b > 700 ? 0.0 : b % 3 == 0 ? 20 * r (rng) : b % 3 == 1 ? (i / 16 % 2 ? 8.0 : -8.0) : r (rng); if (b == 30) x[5] = NAN; double* c[1] = { x.data() }; e.process (c, 1, 64, s); for (double v : x) { ok = ok && std::isfinite (v); (b > 3300 ? tail : top) = std::max (b > 3300 ? tail : top, std::abs (v)); } }
        check (ok && top < 10, "torture: finite, and never above, volts", top); check (tail < 5.0e-3, "silence after it, volts", tail); }
    { double worst = -300; for (double k = 0; k < 12; ++k) for (double gate : { 0.0, 0.5, 1.0 }) for (double attack : { 0.0, 1.0 }) { V y = sine (48000, 110, 0.1, 1.5); std::fill (y.begin() + 24000, y.end(), 0.0); y = run (y, { attack, gate, 1, k, 0 }); double s = 0; for (size_t i = 60000; i < y.size(); ++i) s += y[i] * y[i]; worst = std::max (worst, db (std::sqrt (s / 12000.0))); }
        check (worst < -90, "no set goes on by itself after a note, dB", worst); }
    { V z (48000, 0.0); const V y = run (z, { 1, 0.5, 1, 0, 0 }); double m = 0; for (double v : y) m = std::max (m, std::abs (v)); check (m < 1.0e-5, "no thump when it starts, volts", m); }
    { V a = sine (48000, 220, 0.2, 0.5), b = a; for (size_t i = 9000; i < b.size(); ++i) b[i] *= 0.5; const Settings s { 1, 0.5, 1, 0, 0 }; const V ra = run (a, s), rb = run (b, s); Engine<strongman::Circuit> e; e.prepare (48000, s); double* c[2] = { a.data(), b.data() }; e.process (c, 2, (int) a.size(), s); double d = 0; for (size_t i = 0; i < a.size(); ++i) d = std::max ({ d, std::abs (a[i] - ra[i]), std::abs (b[i] - rb[i]) }); check (d < 1.0e-9, "stereo equals two monos, volts off", d); }
    const V x = sine (48000, 196, 0.3, 5); const auto t0 = std::clock(); run (x, { 1, 0.5, 0.5, 0, 0 }); std::printf ("      one channel uses %.2f %% of this machine's core\n", (double) (std::clock() - t0) / CLOCKS_PER_SEC * 20);
    std::printf (bad ? "\n%d checks failed\n" : "\nAll checks passed\n", bad); return bad ? 1 : 0;
}
