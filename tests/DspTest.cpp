// Checks the three circuits against their published numbers, without a plugin host. Returns 1 if anything is wrong.
#include "../ulysses/UlyssesDsp.h"
#include "../umber/UmberDsp.h"
#include "../usher/UsherDsp.h"
#include <chrono>
#include <cstdio>
#include <random>
using namespace pedal;
using V = std::vector<double>;
static int bad = 0;
static void check (bool ok, const char* what, double v) { std::printf ("%s  %-78s %.4g\n", ok ? "ok  " : "FAIL", what, v); if (! ok) ++bad; }
static double db (double r) { return 20.0 * std::log10 (std::max (r, 1.0e-12)); }
static V sine (double sr, double f, double a, double secs) { V x ((size_t) (sr * secs)); for (size_t i = 0; i < x.size(); ++i) x[i] = a * std::sin (2 * pi * f * (double) i / sr); return x; }
template <class C> static V run (V y, const Settings& s, double sr, size_t block = 256) { Engine<C> e; e.prepare (sr, s); for (size_t i = 0; i < y.size(); i += block) { double* c[1] = { y.data() + i }; e.process (c, 1, (int) std::min (block, y.size() - i), s); } return y; }
static double tone (const V& y, double f, double sr) { std::complex<double> s; double w = 0; const size_t n = (size_t) (sr * 0.4), o = y.size() - n; for (size_t i = 0; i < n; ++i) { const double p = 2 * pi * (double) i / (double) n, h = 0.35875 - 0.48829 * std::cos (p) + 0.14128 * std::cos (2 * p) - 0.01168 * std::cos (3 * p); s += h * y[o + i] * std::polar (1.0, -2 * pi * f * (double) i / sr); w += h; } return 2 * std::abs (s) / w; }
template <class C> static double gain (const Settings& s, double f, double sr = 48000, double a = 1.0e-5) { return db (tone (run<C> (sine (sr, f, a, 0.7), s, sr), f, sr) / a); }

template <class C> static void general (const char* name)
{
    std::printf ("\n%s\n", name);
    {   // the same sound at every sample rate
        double worst = 0; for (double sr : { 44100.0, 96000.0, 192000.0 }) for (double f : { 82.0, 400.0, 2000.0, 8000.0 }) for (double k : { 0.1, 0.8 }) worst = std::max (worst, std::abs (gain<C> ({ k, 0.5, 1, 0 }, f, sr) - gain<C> ({ k, 0.5, 1, 0 }, f)));
        check (worst < 0.6, "same response at 44.1, 96 and 192 kHz, worst dB off", worst);
    }
    {   // whatever is not a harmonic of a loud top E is aliasing
        const double sr = 48000, f = 1318.5; double worst = -200;
        for (double sw : { 0.0, 1.0 }) for (double k : { 0.5, 1.0 }) { const V y = run<C> (sine (sr, f, 0.3, 0.9), { k, 0.6, 1, sw }, sr); double alias = 0; for (int h = 19; h < 500; ++h) { double g = std::fmod (h * f, sr); if (g > sr / 2) g = sr - g; const double off = std::abs (g / f - std::round (g / f)) * f; if (g > 60 && g < 16000 && off > 30) alias = std::max (alias, tone (y, g, sr)); if (h > 150) h += 6; } worst = std::max (worst, db (alias / tone (y, f, sr))); }
        check (worst < -60, "loud top E at half and full drive: worst aliasing, dB", worst);
    }
    {   // noise, square waves, silence, wild inputs and moving knobs: finite, bounded, and quiet afterwards
        std::mt19937 rng (4); std::uniform_real_distribution<double> r (-1, 1); Engine<C> e; Settings s { 0.5, 0.5, 1, 0 }; e.prepare (48000, s); double top = 0, tail = 0; bool ok = true;
        for (int b = 0; b < 1200; ++b) { V x (64); if (b % 20 == 0) for (int k = 0; k < 3; ++k) s[(size_t) k] = 0.5 + 0.5 * r (rng); if (b % 50 == 0) s[3] = (double) (b / 50 % 3); for (int i = 0; i < 64; ++i) x[(size_t) i] = b > 700 ? 0.0 : b % 3 == 0 ? 20 * r (rng) : b % 3 == 1 ? (i / 16 % 2 ? 8.0 : -8.0) : r (rng); if (b == 30) x[5] = NAN; double* c[1] = { x.data() }; e.process (c, 1, 64, s); for (double v : x) { ok = ok && std::isfinite (v); (b > 1100 ? tail : top) = std::max (b > 1100 ? tail : top, std::abs (v)); } }
        check (ok && top < 40, "torture: finite, and never above, volts", top); check (tail < 2.0e-3, "silence after it, volts", tail);
    }
    {   // stereo: twin channels are shared, different ones are not, and splitting makes no jump
        V a = sine (48000, 220, 0.2, 0.5), b = a, m = a; for (size_t i = 9000; i < b.size(); ++i) b[i] *= 0.5; const V bb = b;
        Engine<C> e; const Settings s { 0.6, 0.5, 1, 0 }; e.prepare (48000, s); for (size_t i = 0; i < a.size(); i += 100) { double* c[2] = { a.data() + i, b.data() + i }; e.process (c, 2, (int) std::min<size_t> (100, a.size() - i), s); }
        const V ra = run<C> (m, s, 48000), rb = run<C> (bb, s, 48000); double d = 0; for (size_t i = 0; i < a.size(); ++i) d = std::max ({ d, std::abs (a[i] - ra[i]), std::abs (b[i] - rb[i]) }); check (d < 1.0e-9, "stereo equals two monos, volts off", d);
    }
    {   // latency as reported, from the phase of a low note through the oversampler alone
        struct Wire { void prepare (double) {} void set (const Settings&) {} void reset() {} double process (double x) { return x; } };
        Engine<Wire> e; e.prepare (48000, {}); V y = sine (48000, 500, 1, 0.5); const V x = y; double* c[1] = { y.data() }; e.process (c, 1, (int) y.size(), {});
        double best = 1e9; int at = -1; for (int d = 0; d < 20; ++d) { double q = 0; for (size_t i = 5000; i < 20000; ++i) q += std::pow (y[i] - x[i - (size_t) d], 2); if (q < best) { best = q; at = d; } }
        check (at == e.latency(), "delay in samples is what it says", at);
    }
    const V x = sine (48000, 196, 0.3, 10); const auto t0 = std::chrono::steady_clock::now(); run<C> (x, { 0.7, 0.5, 0.5, 0 }, 48000); std::printf ("      one channel uses %.2f %% of this machine's core\n", std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() * 10);
}

int main()
{
    {
        std::printf ("The Usher\n"); using C = usher::Circuit; const Settings full { 1, 0.5, 1, 0 };
        double top = -99, at = 0; for (double f = 500; f < 12000; f *= 1.1) { const double g = gain<C> (full, f); if (g > top) { top = g; at = f; } }
        for (double k : { 0.0, 0.5, 1.0 }) { std::printf ("      drive %3.0f %%:", k * 100); for (double f : { 60.0, 120.0, 250.0, 500.0, 1000.0, 2500.0, 5000.0, 10000.0 }) std::printf (" %5.1f", gain<C> ({ k, 0.5, 1, 0 }, f)); std::printf ("  dB at 60 120 250 500 1k 2.5k 5k 10k\n"); }
        check (std::abs (top - 52) < 4, "most gain, end to end, dB (bench: 52)", top); std::printf ("      at %.0f Hz\n", at); const double low = gain<C> ({ 0.3, 0.5, 1, 0 }, 120) - gain<C> ({ 0.3, 0.5, 1, 0 }, 30); check (low > 6, "the 120 Hz bump stands over 30 Hz by, dB", low);
        const double lo = gain<C> ({ 0.5, 0, 1, 0 }, 5000), hi = gain<C> ({ 0.5, 1, 1, 0 }, 5000); check (hi - lo > 12, "tone control's reach at 5 kHz, dB", hi - lo);
        const V y = run<C> (sine (48000, 220, 0.2, 0.8), { 0.6, 0.5, 1, 0 }, 48000); check (db (tone (y, 440, 48000) / tone (y, 220, 48000)) > -40, "second harmonic is there: lopsided, like a tube amp, dB", db (tone (y, 440, 48000) / tone (y, 220, 48000)));
        general<C> ("The Usher, in general");
    }
    {
        std::printf ("\nBurnt Umber\n"); using C = umber::Circuit;
        // the tone network alone is a known shape, so the gain stage is checked as ratio between drive settings
        for (double k : { 0.0, 0.5, 1.0 }) { std::printf ("      drive %3.0f %%:", k * 100); for (double f : { 60.0, 120.0, 250.0, 500.0, 1000.0, 2500.0, 5000.0, 10000.0 }) std::printf (" %5.1f", gain<C> ({ k, 0.5, 1, 0 }, f)); std::printf ("\n"); }
        auto expect = [] (double Rf, double f) { const std::complex<double> s (0, 2 * pi * f); return db (std::abs (1.0 + Rf / (1.0 + s * Rf * 51.0e-12) / (4.7e3 + 1.0 / (s * 0.047e-6)))); };
        double worst = 0; const double leak = 2 * 2.52e-9 / (1.752 * 0.02585);
        for (double f : { 120.0, 720.0, 2000.0, 6000.0 }) worst = std::max (worst, std::abs (gain<C> ({ 1, 0.5, 1, 0 }, f) - gain<C> ({ 0, 0.5, 1, 0 }, f) - expect (1.0 / (1.0 / 551.0e3 + leak), f) + expect (1.0 / (1.0 / 51.0e3 + leak), f)));
        check (worst < 0.4, "gain at full drive over least drive, against the circuit's formula, dB off", worst);
        double top = 0, at = 0; for (double f = 80; f < 8000; f *= 1.08) { const double g = gain<C> ({ 0.5, 0.5, 1, 0 }, f); if (g > top) { top = g; at = f; } } check (at > 500 && at < 1300, "the famous middle hump, Hz", at);
        const V y = run<C> (sine (48000, 800, 0.2, 0.8), { 0.6, 0.5, 1, 0 }, 48000); check (tone (y, 1600, 48000) / tone (y, 800, 48000) < 1e-3, "even harmonics: none, the diodes match", tone (y, 1600, 48000) / tone (y, 800, 48000));
        check (gain<C> ({ 0.5, 1, 1, 0 }, 4000) - gain<C> ({ 0.5, 0, 1, 0 }, 4000) > 12, "tone control's reach at 4 kHz, dB", gain<C> ({ 0.5, 1, 1, 0 }, 4000) - gain<C> ({ 0.5, 0, 1, 0 }, 4000));
        // LEDs: more of the picking comes through, soft playing stays clean, and the switch does not jump in loudness
        auto rms = [] (const V& v) { double e = 0; for (size_t i = v.size() / 2; i < v.size(); ++i) e += v[i] * v[i]; return db (std::sqrt (e / (double) (v.size() / 2))); };
        auto kept = [&] (double led) { return rms (run<C> (sine (48000, 220, 0.4, 0.5), { 0.4, 0.5, 0.7, 0, led }, 48000)) - rms (run<C> (sine (48000, 220, 0.025, 0.5), { 0.4, 0.5, 0.7, 0, led }, 48000)); };
        check (kept (1) > kept (0) + 3, "LEDs keep more of 24 dB of picking than silicon, dB more", kept (1) - kept (0));
        const V soft = run<C> (sine (48000, 220, 0.06, 0.8), { 0.4, 0.5, 0.7, 0, 1 }, 48000); check (tone (soft, 660, 48000) / tone (soft, 220, 48000) < 0.01, "LEDs on a softly played note: third harmonic", tone (soft, 660, 48000) / tone (soft, 220, 48000));
        general<C> ("Burnt Umber, in general");
    }
    {
        std::printf ("\nThe Ulysses\n"); using C = ulysses::Circuit;
        for (double k : { 0.0, 0.5, 1.0 }) { std::printf ("      dist  %3.0f %%:", k * 100); for (double f : { 60.0, 120.0, 250.0, 500.0, 1000.0, 2500.0, 5000.0, 10000.0 }) std::printf (" %5.1f", gain<C> ({ k, 0, 1, 0 }, f, 48000, 1.0e-6)); std::printf ("\n"); }
        // small signals, half way: the feedback formula with a 0.92 MHz amplifier
        auto expect = [] (double Rd, double f) { const std::complex<double> s (0, 2 * pi * f), Yf = 1.0 / Rd + s * 100.0e-12, Yg = 1.0 / (47.0 + 1.0 / (s * 2.2e-6)) + 1.0 / (560.0 + 1.0 / (s * 4.7e-6)), b = Yf / (Yf + Yg), A = 0.3e6 / 0.0517 / s; return db (std::abs (A / (1.0 + A * b))); };
        double worst = 0; for (double k : { 0.2, 0.6, 1.0 }) for (double f : { 200.0, 1000.0, 3000.0 }) worst = std::max (worst, std::abs (gain<C> ({ k, 0, 1, 0 }, f, 48000, 1.0e-6) - expect (10 + 100.0e3 * audioTaper (k), f)));
        check (worst < 0.7, "small-signal gain against the circuit's formula, dB off", worst);
        for (int d = 0; d < 3; ++d) { const double p = pi / 4 * tone (run<C> (sine (48000, 300, 0.2, 0.8), { 0.8, 0, 1, (double) d }, 48000), 300, 48000); const double want[3] { 0.62, 0.32, 1.65 }; check (std::abs (p / want[d] - 1) < 0.3, d == 0 ? "silicon clips at, volts (about 0.6)" : d == 1 ? "germanium (about 0.3)" : "LEDs (about 1.7)", p); }
        check (gain<C> ({ 0.3, 0, 1, 0 }, 8000) - gain<C> ({ 0.3, 1, 1, 0 }, 8000) > 18, "the filter closes as it is turned up, dB at 8 kHz", gain<C> ({ 0.3, 0, 1, 0 }, 8000) - gain<C> ({ 0.3, 1, 1, 0 }, 8000));
        general<C> ("The Ulysses, in general");
    }
    std::printf (bad ? "\n%d checks failed\n" : "\nAll checks passed\n", bad); return bad ? 1 : 0;
}
