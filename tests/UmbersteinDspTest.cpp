// Checks Umberstein's sound engine without a plugin host: the shelves against their textbook curves, and the grown harmonics.
#include "../umberstein/UmbersteinDsp.h"
#include <cstdio>
#include <ctime>
#include <random>
using namespace umberstein; using V = std::vector<float>;
static int bad = 0;
static void check (bool ok, const char* what, double v) { std::printf ("%s  %-92s %.4g\n", ok ? "ok  " : "FAIL", what, v); if (! ok) ++bad; }
static double db (double r) { return 20.0 * std::log10 (std::max (r, 1.0e-12)); }
static V sine (double rate, double f, double a, double secs) { V x ((size_t) (rate * secs)); for (size_t i = 0; i < x.size(); ++i) x[i] = (float) (a * std::sin (2 * pi * f * (double) i / rate)); return x; }
static V run (V y, const Settings& s, double rate = 48000, bool only = false, bool off = false) { Engine e; e.outside (only, 1, off); e.prepare (rate, s); for (size_t i = 0; i < y.size(); i += 256) { float* c[1] = { y.data() + i }; e.process (c, 1, (int) std::min<size_t> (256, y.size() - i), s); } return y; }
static double tone (const V& y, double f, double rate = 48000) { std::complex<double> s; double w = 0; const size_t n = (size_t) (rate * 0.4), o = y.size() - n; for (size_t i = 0; i < n; ++i) { const double p = 2 * pi * (double) i / (double) n, h = 0.42 - 0.5 * std::cos (p) + 0.08 * std::cos (2 * p); s += h * (double) y[o + i] * std::polar (1.0, -2 * pi * f * (double) i / rate); w += h; } return 2 * std::abs (s) / w; }
static double power (const V& y, size_t a, size_t b) { double s = 0; for (size_t i = a; i < b; ++i) s += (double) y[i] * y[i]; return s / (double) (b - a); }
static V noise (double secs, double a, unsigned seed = 3) { std::mt19937 g (seed); std::normal_distribution<double> d; V x ((size_t) (48000 * secs)); for (auto& v : x) v = (float) (a * d (g)); return x; }
static Settings knobs (double focus, double clarity, double graft, double life, int from = 0, int shape = 1, int air = 0) { Settings s; s.focus = focus; s.clarity = clarity; s.graft = graft; s.life = life; s.from = from; s.shape = shape; s.air = air; return s; }

int main()
{
    {   double worst = 0; const auto x = noise (0.5, 0.2);                       // both boosts down, and switched off: nothing but the reported delay
        for (double rate : { 44100.0, 48000.0, 96000.0, 192000.0 }) for (bool off : { false, true }) { const auto y = run (x, off ? knobs (1, 1, 1, 1) : knobs (0, 0, 1, 1), rate, false, off); const auto d = (size_t) Channel::latency (rate); for (size_t i = d; i < x.size(); ++i) worst = std::max (worst, (double) std::abs (y[i] - x[i - d])); }
        check (worst <= 0.0, "with both boosts at 0, or switched off, the sound is untouched to the last bit", worst); }
    {   double worst = 0;                                                        // every shelf against 1 + g s / (s + w), at every rate
        for (double rate : { 44100.0, 48000.0, 96000.0, 192000.0 }) for (int k = 0; k < 6; ++k) for (double f : { 200.0, 1000.0, 5000.0, 12000.0, 16000.0 })
        {
            const auto s = k < 2 ? knobs (0.8, 0, 0, 0, k) : knobs (0, 0.8, 0, 0, 0, 1, k - 2); const double hz = k < 2 ? focusHz[(size_t) k] : airHz[(size_t) k - 2], g = mostGain * pedal::audioTaper (0.8);
            const std::complex<double> j (0, f / hz); worst = std::max (worst, std::abs (db (tone (run (sine (rate, f, 0.1, 0.6), s, rate), f, rate) / 0.1) - db (std::abs (1.0 + g * j / (1.0 + j)))));
        }
        check (worst < 0.35, "all six shelves follow their one-capacitor curves up to 16 kHz at every rate, dB off", worst); }
    {   double top = -99; for (double f : { 3000.0, 5000.0, 8000.0 }) top = std::max (top, db (tone (run (sine (48000, f, 0.1, 0.6), knobs (1, 0, 0, 0)), f) / 0.1)); check (top > 14 && top < 15.5, "the most boost, dB", top); }
    {   const double a = db (tone (run (sine (48000, 16000, 0.1, 0.6), knobs (1, 0, 0, 0, 0, 0)), 16000) / tone (run (sine (48000, 16000, 0.1, 0.6), knobs (1, 0, 0, 0, 0, 1)), 16000)); check (a < -2.5, "Tight falls away at the top, Diffuse does not: 16 kHz, dB", a); }
    {   double worst = 0; const auto x = noise (4, 0.05);                         // what is grown must not cancel the recording: how far any copy of the input falls
        for (int from : { 0, 1 }) for (int air : { 0, 1, 2, 3 }) { const auto y = run (x, knobs (0, 0.8, 1, 0.6, from, 1, air)); const auto d = (size_t) Channel::latency (48000);
            for (double f : { 1000.0, 1500.0, 2500.0, 3500.0, 5000.0 })
            { std::complex<double> xy; double xx = 0; const size_t n = 1920; for (size_t o = 24000; o + n + d < x.size(); o += n / 2) { std::complex<double> a, b; for (size_t i = 0; i < n; ++i) { const auto e = std::polar (0.5 - 0.5 * std::cos (2 * pi * (double) i / (double) n), -2 * pi * f * (double) i / 48000); a += e * (double) x[o + i]; b += e * (double) y[o + i + d]; } xy += b * std::conj (a); xx += std::norm (a); }
              worst = std::min (worst, db (std::abs (xy) / xx)); } }
        check (worst > -1.5, "grown treble digs no hole in the recording between 1 and 5 kHz, dB", worst); }
    {   const auto y = run (sine (48000, 2000, 0.2, 1), knobs (0, 1, 1, 0.5), 48000, true); const double h = db ((tone (y, 4000) + tone (y, 6000)) / tone (y, 2000)); check (h > 15, "grown treble is new harmonics, not the note that went in: dB above it", h); }
    {   double worst = 0; for (double life : { 0.0, 0.5, 1.0 }) { double r[2]; for (int k = 0; k < 2; ++k) { const double a = k ? 0.1 : 0.025; const auto y = run (sine (48000, 2000, a, 1), knobs (0, 1, 1, life), 48000, true); r[k] = db (tone (y, 4000) / a); } worst = std::max (worst, std::abs (r[1] - r[0])); }
        check (worst < 3, "below the soft ceiling, playing 12 dB softer sparks nearly as much, dB of difference", worst); }
    {   double fade[2]; for (int k = 0; k < 2; ++k) { auto x = sine (48000, 1800, 0.05, 0.8); std::fill (x.begin(), x.begin() + 9600, 0.0f); const auto y = run (x, knobs (0, 1, 1, k), 48000, true); fade[k] = 10 * std::log10 (power (y, 9600, 10080) / power (y, 28800, 33600)); }
        check (fade[0] > 6, "Life at 0 twitches: the start of a note against the rest of it, dB", fade[0]); check (std::abs (fade[1]) < 3, "Life at 10 stays alive through the note, dB", fade[1]); }
    {   double worst = -99; for (double f : { 2000.0, 3100.0, 4300.0, 5200.0 }) for (double life : { 0.0, 0.5, 1.0 })                 // false notes below 18 kHz
        { const auto y = run (sine (48000, f, 0.3, 0.8), knobs (0, 1, 1, life, 1), 48000, true); double real = 0, wrong = 0; for (double h = 2 * f; h < 18000; h += f) real += std::pow (tone (y, h), 2); for (double h = 150; h < 18000; h += 137) if (std::abs (h / f - std::round (h / f)) * f > 60) wrong = std::max (wrong, tone (y, h)); worst = std::max (worst, db (wrong / std::sqrt (real))); }
        check (worst < -45, "loudest false note against the harmonics, dB", worst); }
    {   Engine e; auto s = knobs (1, 1, 1, 1); e.prepare (48000, s); auto x = sine (48000, 900, 0.3, 2); double top = 0; std::mt19937 g (5);
        for (size_t i = 0; i + 64 <= x.size(); i += 64) { s = knobs (0.1 * (double) (g() % 11), 0.1 * (double) (g() % 11), 0.1 * (double) (g() % 11), 0.1 * (double) (g() % 11), (int) (g() % 2), (int) (g() % 2), (int) (g() % 4)); float* c[1] = { x.data() + i }; e.process (c, 1, 64, s); for (size_t k = 0; k < 64; ++k) top = std::max (top, (double) std::abs (x[i + k])); }
        check (std::isfinite (top) && top < 4, "thrown about, every knob and switch at once, it stays under control: peak", top);
        x.assign (48000, 0.0f); x[5] = std::nanf (""); x[9] = INFINITY; float* c[1] = { x.data() }; e.process (c, 1, 48000, s); check (std::isfinite (x[47999]) && std::abs (x[47999]) < 1e-4f, "and it comes back to silence after garbage", x[47999]); }
    {   auto x = noise (10, 0.1); auto z = noise (10, 0.1, 8); Engine e; const auto s = knobs (0.7, 0.7, 0.5, 0.5); e.prepare (48000, s); float* c[2] = { x.data(), z.data() }; const auto t = std::clock(); e.process (c, 2, (int) x.size(), s); std::printf ("      stereo at 48 kHz: %.1f %% of one core\n", 10.0 * (double) (std::clock() - t) / CLOCKS_PER_SEC); }
    std::printf (bad ? "%d checks failed\n" : "All checks passed\n", bad); return bad ? 1 : 0;
}
