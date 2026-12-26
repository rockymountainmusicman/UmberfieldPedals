// Checks the Free Range Hen's circuit against hand calculation and against Umberto's captures of the real pedal, without a plugin host.
#include "../hen/HenDsp.h"
#include <cstdio>
#include <ctime>
#include <random>
using namespace pedal; using V = std::vector<double>;
static int bad = 0;
static void check (bool ok, const char* what, double v) { std::printf ("%s  %-84s %.4g\n", ok ? "ok  " : "FAIL", what, v); if (! ok) ++bad; }
static double db (double r) { return 20.0 * std::log10 (std::max (r, 1.0e-12)); }
static V sine (double sr, double f, double a, double secs) { V x ((size_t) (sr * secs)); for (size_t i = 0; i < x.size(); ++i) x[i] = a * std::sin (2 * pi * f * (double) i / sr); return x; }
static V run (V y, const Settings& s, double sr = 48000) { Engine<hen::Circuit> e; e.prepare (sr, s); for (size_t i = 0; i < y.size(); i += 256) { double* c[1] = { y.data() + i }; e.process (c, 1, (int) std::min<size_t> (256, y.size() - i), s); } return y; }
static double tone (const V& y, double f, double sr = 48000) { std::complex<double> s; double w = 0; const size_t n = (size_t) (sr * 0.4), o = y.size() - n; for (size_t i = 0; i < n; ++i) { const double p = 2 * pi * (double) i / (double) n, h = 0.35875 - 0.48829 * std::cos (p) + 0.14128 * std::cos (2 * p) - 0.01168 * std::cos (3 * p); s += h * y[o + i] * std::polar (1.0, -2 * pi * f * (double) i / sr); w += h; } return 2 * std::abs (s) / w; }
static double gain (const Settings& s, double f, double sr = 48000, double a = 1.0e-4) { return db (tone (run (sine (sr, f, a, 0.7), s, sr), f, sr) / a); }
static double volts (double energy, double heat) { hen::Circuit c; c.prepare (192000); c.set ({ energy, 0.5, 1, heat, 0 }); c.reset(); return c.collector(); }

int main()
{
    check (std::abs (volts (1, 1) - 7.1) < 0.35, "transistor rests at, Energy full up, volts (Umberto likes about 7.5)", volts (1, 1));
    check (volts (0.2, 1) < 0.6, "starved with Energy low, volts", volts (0.2, 1));
    check (volts (0.8, 0) > volts (0.8, 1) && volts (0.8, 1) > volts (0.8, 2) + 0.3, "heat pulls the volts down, cold to hot", volts (0.8, 0) - volts (0.8, 2));
    {   // the captures, read off at a quiet level: rise from 250 Hz, dB. Emitter and tone resistance as fitted to each.
        struct Seen { const char* name; double tone, emitter; std::array<double, 5> at; };      // 120, 500, 1000, 2000, 8000 Hz against 250 Hz
        const Seen seen[] = { { "Tone 001", 107.7e3, 1185, { -2.6, 3.6, 8.2, 12.7, 16.5 } }, { "Tone 005", 74.0e3, 2028, { -0.4, 2.4, 6.3, 10.5, 14.7 } }, { "Tone 007", 43.7e3, 868, { -0.8, 1.0, 3.3, 6.8, 10.9 } }, { "Tone 010", 60, 1018, { -3.7, 1.5, 2.1, 1.8, 3.2 } } };
        for (auto& q : seen)
        {
            auto rise = [&] (double f) { hen::Circuit c; c.part.Rdriver = 70; c.prepare (192000); c.setParts (q.tone, q.emitter, 0, false); c.reset(); V y = sine (192000, f, 5.0e-4, 1.0); for (auto& v : y) v = c.process (v); return db (tone (y, f, 192000)); };
            const double ref = rise (250); double sum = 0; int k = 0; for (double f : { 120.0, 500.0, 1000.0, 2000.0, 8000.0 }) sum += std::pow (rise (f) - ref - q.at[(size_t) k++], 2); check (std::sqrt (sum / 5) < 1.8, q.name, std::sqrt (sum / 5));
        }
    }
    check (gain ({ 0.8, 1, 1, 1, 1 }, 110) - gain ({ 0.8, 0, 1, 1, 1 }, 110) > 15, "Tone from thin to thick, dB at the low strings", gain ({ 0.8, 1, 1, 1, 1 }, 110) - gain ({ 0.8, 0, 1, 1, 1 }, 110));
    { const V y = run (sine (48000, 220, 0.2, 0.8), { 0.8, 0.5, 1, 1, 0 }); check (db (tone (y, 440) / tone (y, 220)) > -30, "second harmonic: lopsided, as germanium should be, dB", db (tone (y, 440) / tone (y, 220))); }
    { double w = 0; for (double sr : { 44100.0, 96000.0, 192000.0 }) for (double f : { 82.0, 400.0, 2000.0, 8000.0 }) for (double b : { 0.0, 1.0 }) w = std::max (w, std::abs (gain ({ 0.8, 0.5, 1, 1, b }, f, sr) - gain ({ 0.8, 0.5, 1, 1, b }, f))); check (w < 0.6, "same response at 44.1, 96 and 192 kHz, worst dB off", w); }
    {   const double sr = 48000, f = 1318.5; double worst = -200; for (double e : { 0.5, 0.8 }) for (double b : { 0.0, 1.0 }) { const V y = run (sine (sr, f, 0.3, 0.9), { e, 0.5, 1, 1, b }); double alias = 0; for (int h = 19; h < 500; ++h) { double g = std::fmod (h * f, sr); if (g > sr / 2) g = sr - g; if (g > 60 && g < 16000 && std::abs (g / f - std::round (g / f)) * f > 30) alias = std::max (alias, tone (y, g)); if (h > 150) h += 6; } worst = std::max (worst, db (alias / tone (y, f))); }
        check (worst < -60, "loud top E: worst aliasing, dB", worst); }
    {   std::mt19937 rng (4); std::uniform_real_distribution<double> r (-1, 1); Engine<hen::Circuit> e; Settings s { 0.5, 0.5, 1, 1, 0 }; e.prepare (48000, s); double top = 0, tail = 0; bool ok = true;
        for (int b = 0; b < 2600; ++b) { V x (64); if (b < 700) { if (b % 20 == 0) for (int k = 0; k < 3; ++k) s[(size_t) k] = 0.5 + 0.5 * r (rng); if (b % 50 == 0) { s[3] = (double) (b / 50 % 3); s[4] = (double) (b / 50 % 2); } } for (int i = 0; i < 64; ++i) x[(size_t) i] = b > 700 ? 0.0 : b % 3 == 0 ? 20 * r (rng) : b % 3 == 1 ? (i / 16 % 2 ? 8.0 : -8.0) : r (rng); if (b == 30) x[5] = NAN; double* c[1] = { x.data() }; e.process (c, 1, 64, s); for (double v : x) { ok = ok && std::isfinite (v); (b > 2500 ? tail : top) = std::max (b > 2500 ? tail : top, std::abs (v)); } }
        check (ok && top < 40, "torture: finite, and never above, volts", top); check (tail < 5.0e-3, "silence after it, volts", tail); }
    { V z (48000, 0.0); const V y = run (z, { 0.8, 0.5, 1, 1, 0 }); double m = 0; for (double v : y) m = std::max (m, std::abs (v)); check (m < 1.0e-6, "no thump when it starts, volts", m); }
    { V a = sine (48000, 220, 0.2, 0.5), b = a; for (size_t i = 9000; i < b.size(); ++i) b[i] *= 0.5; const V ra = run (a, { 0.8, 0.5, 1, 1, 0 }), rb = run (b, { 0.8, 0.5, 1, 1, 0 }); Engine<hen::Circuit> e; const Settings s { 0.8, 0.5, 1, 1, 0 }; e.prepare (48000, s); double* c[2] = { a.data(), b.data() }; e.process (c, 2, (int) a.size(), s); double d = 0; for (size_t i = 0; i < a.size(); ++i) d = std::max ({ d, std::abs (a[i] - ra[i]), std::abs (b[i] - rb[i]) }); check (d < 1.0e-9, "stereo equals two monos, volts off", d); }
    const V x = sine (48000, 196, 0.3, 5); const auto t0 = std::clock(); run (x, { 0.7, 0.5, 0.5, 1, 0 }); std::printf ("      one channel uses %.2f %% of this machine's core\n", (double) (std::clock() - t0) / CLOCKS_PER_SEC * 20);
    std::printf (bad ? "\n%d checks failed\n" : "\nAll checks passed\n", bad); return bad ? 1 : 0;
}
