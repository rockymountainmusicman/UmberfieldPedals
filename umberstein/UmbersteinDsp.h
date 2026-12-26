#pragma once
// Umberstein: two treble machines cut apart and sewn together. JUCE-free. docs/circuits.md says which part came from which.
//   the untouched signal ------------------------------------------------------------------------------+
//   Focus:   a one-capacitor shelf from 800 Hz or 3 kHz up, added beside it --------------------------+--> out
//   Clarity: a one-capacitor shelf from 5, 9, 19 or 39 kHz up, added beside it -----------------------+
//            what goes into it is, by Graft, the recording's own treble or treble grown by the diode circuit from the Focus range
#include "../common/Circuit.h"
#include <utility>

namespace umberstein
{
using pedal::pi;

struct Settings
{
    double focus = 0, clarity = 0, graft = 0, life = 0;                       // knobs, 0 to 1
    int from = 0, shape = 0, air = 0;                                         // Lift or Open; Tight or Diffuse; Presence, Sheen, Shimmer, Silk
};
constexpr std::array<double, 2> focusHz { 800.0, 3000.0 };
constexpr std::array<double, 4> airHz { 5000.0, 9000.0, 19000.0, 39000.0 };
constexpr double roof = 0.35;                                                 // grown treble is spiky: this keeps a loud mix's peaks in hand
constexpr double tightHz = 14000.0, mostGain = 4.62;                          // 4.62 beside the untouched 1 is +15 dB

// Doubles or halves the rate with a symmetrical filter, which delays every frequency alike. The untouched signal can then skip the
// whole trip and only be delayed, and the two still line up. Half = number of taps on one side that are not zero.
template <int Half> class LinearHalf
{
public:
    static constexpr int delay = 2 * Half - 1;                                // samples at the higher rate, each way
    LinearHalf()
    {
        double sum = 0.0;                                                     // Kaiser window, about 80 dB
        for (int i = 0; i < Half; ++i)
        {
            const double n = 2 * i + 1, r = n / (2.0 * Half); k[(size_t) i] = std::sin (0.5 * pi * n) / (pi * n) * bessel (8.0 * std::sqrt (1.0 - r * r)) / bessel (8.0);
            sum += k[(size_t) i];
        }
        for (auto& c : k) c *= 0.25 / sum;
        reset();
    }
    void reset() { for (auto* l : { &in, &odd, &even }) l->clear(); }
    void up (double x, double& first, double& second) { in.push (x); first = 2.0 * across (in); second = in[Half - 1]; }
    double down (double first, double second) { even.push (first); const double y = 0.5 * odd[Half - 1] + across (even); odd.push (second); return y; }
private:
    static double bessel (double x) { double s = 1, t = 1; for (int i = 1; i < 40; ++i) { t *= 0.25 * x * x / (i * i); s += t; } return s; }
    struct Line                                                               // newest first; written twice so reading never wraps
    {
        std::array<double, 4 * Half> v {}; int at = 0;
        void clear() { v = {}; at = 0; }
        void push (double x) { at = at == 0 ? 2 * Half - 1 : at - 1; v[(size_t) at] = v[(size_t) (at + 2 * Half)] = x; }
        double operator[] (int i) const { return v[(size_t) (at + i)]; }
    };
    double across (const Line& l) const { double s = 0; for (int i = 0; i < Half; ++i) s += k[(size_t) i] * (l[Half - 1 - i] + l[Half + i]); return s; }
    std::array<double, Half> k {}; Line in, odd, even;
};

// The 1993 harmonics circuit: a diode charging a capacitor that a resistor empties again. The diode only passes what stands above
// the charge, so a new note goes through and a held one shuts itself out. It compares the sound with itself, not with a fixed level,
// so soft playing sparks as much as hard. Life is the resistor: 270k as built (a twitch at each new note) down to 390 ohms, where the capacitor
// never fills and the diode clips one side of the wave all the time, which is what the 1977 circuit did.
struct Spark
{
    static constexpr double C = 0.1e-6, series = 4700.0, feedback = 10000.0, knee = 0.003;
    double before = 0, areaBefore = 0.25 * knee * knee * std::log (knee), charge = 0, empty = 0, fill = 0, lift = 1, last = 0, slow = 0, both = 0, self = 0;
    void set (double life, double hz, double rate)
    {
        const double R = 270000.0 * std::pow (390.0 / 270000.0, life);
        empty = 1.0 - std::exp (-1.0 / (2.0 * R * C * rate)); fill = 1.0 - std::exp (-1.0 / (2.0 * series * C * rate));
        slow = 1.0 - std::exp (-1.0 / (0.02 * rate)); lift = feedback / series * makeup (life, hz);
    }
    double process (double x) { const double half = tick (0.5 * (x + last)), y = 0.5 * (half + tick (x)); last = x; return y; }
    double tick (double x)                                                   // twice for each sample: the pulses are very short
    {
        // the diode, with a soft corner, averaged between one sample and the next so its sharp edge does not fold back as false notes
        const double u = x - charge, r = std::sqrt (u * u + knee * knee), area = 0.25 * (u * u + u * r + knee * knee * std::log ((u + r) > 1e-9 ? u + r : 0.5 * knee * knee / std::abs (u))), d = u - before;
        const double i = std::abs (d) > 1.0e-6 ? (area - areaBefore) / d : 0.5 * (u + r); before = u; areaBefore = area;
        charge += fill * i - empty * charge;
        // Take out what is only a copy of the sound going in. That copy arrives turned in phase by the filters and would dig a dip
        // beside the untouched signal, as the real unit does. What is left is new.
        both += slow * (i * x - both); self += slow * (x * x - self); return lift * (i - both / (self + 1.0e-10) * x);
    }
    void reset() { charge = both = self = before = last = 0; areaBefore = 0.25 * knee * knee * std::log (knee); }
    // keeps Life and Lift or Open from being volume knobs, and grown treble about as loud as the recording's own: measured on Umberto's guitar tracks and mixes
    static double makeup (double life, double hz) { return std::pow (10.0, (10.8 + 5.5 * std::log (hz / 800.0) / std::log (3.75) - life * (15.3 - 9.0 * life)) / 20.0); }
};

struct Circuit
{
    pedal::HighPass focus, air; pedal::LowPass tight; pedal::Biquad source, top; Spark spark;
    double rate = 192000, gF = 0, gC = 0, graft = 0, shape = 0, hzF = 800, hzA = 5000;
    void prepare (double r) { rate = r; }
    void set (const Settings& s, bool jump)
    {
        const double k = jump ? 1.0 : 0.15; auto to = [k] (double& v, double goal) { v += k * (goal - v); };
        to (gF, mostGain * pedal::audioTaper (s.focus)); to (gC, mostGain * pedal::audioTaper (s.clarity)); to (graft, s.graft); to (shape, s.shape == 0 ? 1.0 : 0.0);
        auto slide = [k] (double& v, double goal) { v *= std::pow (goal / v, k); };          // a switch slides to its new frequency, so it does not click
        slide (hzF, focusHz[(size_t) s.from]); slide (hzA, airHz[(size_t) s.air]);
        focus.set (hzF, rate); air.set (rate / pi * std::atan (std::tan (pi * std::min (hzA, 10000.0) / rate) * std::max (1.0, hzA / 10000.0)), rate);   // exact at 10 kHz, where it can be heard
        tight.set (tightHz, rate); spark.set (s.life, hzF, rate);
        const double w = 2.0 * rate * std::tan (pi * hzF / rate); source.set ({ 0, 0, 1 }, { w * w, std::sqrt (2.0) * w, 1 }, rate);   // the exciter's own two-pole Butterworth
        const double t = 2.0 * rate * std::tan (pi * 9000.0 / rate); top.set ({ t * t, 0, 0 }, { t * t, std::sqrt (2.0) * t, 1 }, rate);           // above this, new harmonics would be too high to hear
    }
    void reset() { focus.reset(); air.reset(); tight.reset(); source.reset(); top.reset(); spark.reset(); }
    double process (double x)
    {
        const double f = focus.process (x), t = tight.process (f), grown = roof * std::tanh (spark.process (top.process (source.process (x))) / roof);
        return gF * (f + shape * (t - f)) + gC * air.process (x + graft * (grown - x));
    }
};

// One channel: what is added, and the untouched signal beside it, only delayed
class Channel
{
public:
    void prepare (double rate) { stages = rate < 60000.0 ? 2 : rate < 120000.0 ? 1 : 0; circuit.prepare (rate * (1 << stages)); }
    static int latency (double rate) { return rate < 60000.0 ? Outer::delay + (Inner::delay + 1) / 2 : rate < 120000.0 ? Outer::delay : 0; }
    void reset() { circuit.reset(); outerUp.reset(); outerDown.reset(); innerUp.reset(); innerDown.reset(); late = 0; }
    double process (double x)
    {
        if (stages == 0) return circuit.process (x);
        double a, b; outerUp.up (x, a, b);
        for (double* v : { &a, &b })
        {
            if (stages == 1) { *v = circuit.process (*v); continue; }
            double p, q; innerUp.up (*v, p, q); p = circuit.process (p); q = circuit.process (q);
            const double y = innerDown.down (p, q); *v = late; late = y;                      // one more, which makes the whole trip an even number of samples
        }
        return outerDown.down (a, b);
    }
    Circuit circuit;
private:
    using Outer = LinearHalf<26>; using Inner = LinearHalf<8>;
    Outer outerUp, outerDown; Inner innerUp, innerDown; double late = 0; int stages = 2;
};

class Engine
{
public:
    void prepare (double rate, const Settings& s) { delay = Channel::latency (rate); step = std::max (1, (int) std::lround (rate / 1500.0)); for (auto& c : ch) c.prepare (rate); now = s; reset(); }
    void reset() { for (auto& c : ch) { c.circuit.set (now, true); c.reset(); } for (auto& p : past) p.fill (0.0f); at = left = 0; full = fullTo; loud = loudTo; on = onTo; }
    int latency() const { return delay; }
    // only: just what is added, without the untouched signal. gain: the output. off: the untouched signal, delayed as reported and nothing else
    void outside (bool only, double gain, bool off) { fullTo = only ? 0.0 : 1.0; loudTo = gain; onTo = off ? 0.0 : 1.0; }
    float added = 0.0f;                                                                      // the highest of it, for the picture
    void process (float* const* x, int channels, int n, const Settings& s)
    {
        now = s;
        for (int i = 0; i < n; ++i)
        {
            if (left-- == 0) { left = step - 1; for (int c = 0; c < channels; ++c) ch[(size_t) c].circuit.set (now, false); }
            for (auto [v, goal] : { std::pair<double*, double> { &full, fullTo }, { &loud, loudTo }, { &on, onTo } }) { *v += (goal - *v) * 0.004; if (std::abs (goal - *v) < 1.0e-6) *v = goal; }
            for (int c = 0; c < channels; ++c)
            {
                auto& line = past[(size_t) c]; const float in = std::isfinite (x[c][i]) ? std::clamp (x[c][i], -30.0f, 30.0f) : 0.0f;
                line[(size_t) at] = in; const float dry = line[(size_t) ((at - delay) & 127)]; const float w = (float) ch[(size_t) c].process (in);
                added = std::max (added, std::abs (w)); x[c][i] = on <= 0.0 ? dry : (float) (dry + on * ((dry * full + w) * loud - dry));
            }
            at = (at + 1) & 127;
        }
    }
private:
    std::array<Channel, 2> ch; std::array<std::array<float, 128>, 2> past {}; Settings now; int delay = 0, step = 32, at = 0, left = 0; double full = 1, fullTo = 1, loud = 1, loudTo = 1, on = 1, onTo = 1;
};
}
