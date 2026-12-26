#pragma once
// Free Range Hen: Umberto's own germanium treble booster, 126 of them built by hand from 2012. One NPN germanium transistor (Mullard OC139),
// solved whole: every capacitor, both junctions, and the pickup it hangs on. See docs/circuits.md.
#include "../common/Circuit.h"

namespace hen
{
using namespace pedal;

struct Parts
{
    double Cthin = 4.7e-9, Cfat = 2.2e-6, Rtone = 100.0e3, Rtop = 470.0e3, Rbottom = 68.0e3, Renergy = 5.0e3, Cemitter = 22.0e-6, Rvolume = 10.0e3, Cout = 10.0e-9, supply = 9.0;
    double Is = 3.3e-5, betaF = 78.0, betaR = 27.0, Ccb = 65.0e-12, Cbe = 250.0e-12;     // the transistor, at room temperature
    double Rpickup = 7.0e3, Lpickup = 2.6, Ccable = 550.0e-12, Rknobs = 110.0e3, Rdriver = 1.0e3;   // a single coil, the guitar's own knobs and its lead, or a pedal in front
};

class Circuit
{
public:
    Parts part;
    void prepare (double r) { rate = r; out.set (1.0 / (2 * pi * 1.0e6 * part.Cout), r); }
    // energy, tone, volume, temperature (0 cold, 1 room, 2 hot), and what drives it (0 a guitar, 1 another pedal)
    void set (const Settings& s)
    {
        // Energy is an audio-taper pot in the emitter. The last few ohms never quite go.
        const double t = std::clamp (s[1], 0.0, 1.0), warm = s[3] > 1.5 ? 16.0 : s[3] > 0.5 ? 0.0 : -14.0;
        setParts (part.Rtone * (1.0 - t) + 60.0, 60.0 + part.Renergy * audioTaper (s[0]), warm, s[4] < 0.5);
        level = audioTaper (s[2]);
    }
    void setParts (double tone, double emitter, double warmer, bool guitar)
    {
        Rt = tone; Re = emitter; pickup = guitar; Vt = 8.617e-5 * (296.0 + warmer); Is = part.Is * std::exp2 (warmer / 9.0);
        build (2.0 * rate, net);
    }
    double level = 1.0;
    void reset()
    {
        // where everything rests with no signal: the same circuit with its capacitors all but gone
        out.reset(); hist = {}; iL = hL = 0.0; vbe = 0.1; vbc = -6.0; Net rest; build (1.0e-6, rest); solve (rest, 0.0, 200);
        for (int k = 0; k < kCaps; ++k) hist[(size_t) k] = g (k, 2.0 * rate) * across (k);
        iL = v[In] / -part.Rpickup; hL = pickup ? iL * (1.0 - part.Rpickup * net.gl) : 0.0;
        restC = v[C];
    }
    double process (double x)
    {
        solve (net, x, 12);
        for (int k = 0; k < kCaps; ++k) { auto& h = hist[(size_t) k]; h = 2.0 * net.gc[(size_t) k] * (across (k) - (k == Cable ? x : 0.0)) - h; }
        if (pickup)
        {   // the coil: L di/dt = x - v - R i
            const double u = x - v[In]; iL = net.gl * u + hL; hL = iL + net.gl * (u - 2.0 * part.Rpickup * iL);
        }
        return level * out.process (v[C] - restC);
    }
    double collector() const { return v[C]; }
    double current() const { return (part.supply - v[C]) / part.Rvolume; }

private:
    enum { In, X, B, E, C, kNodes };
    enum { Thin, Fat, Bypass, Miller, Base, Cable, kCaps };
    static constexpr int from[kCaps] = { In, X, E, C, B, In }, to[kCaps] = { B, B, -1, B, E, -1 };
    struct Net { std::array<std::array<double, kNodes>, kNodes> Z; std::array<double, kCaps> gc; double gl, gs, k11, k12, k21, k22, gv; };

    double farads (int k) const { return k == Thin ? part.Cthin : k == Fat ? part.Cfat : k == Bypass ? part.Cemitter : k == Miller ? part.Ccb : k == Base ? part.Cbe : pickup ? part.Ccable : 0.0; }
    double g (int k, double w) const { return farads (k) * w; }
    double gL (double w) const { return 1.0 / (part.Rpickup + part.Lpickup * w); }
    double across (int k) const { return v[(size_t) from[k]] - (to[k] < 0 ? 0.0 : v[(size_t) to[k]]); }

    void build (double w, Net& n)
    {
        std::array<std::array<double, 2 * kNodes>, kNodes> m {};
        auto put = [&] (int a, int b, double y) { m[(size_t) a][(size_t) a] += y; if (b >= 0) { m[(size_t) b][(size_t) b] += y; m[(size_t) a][(size_t) b] -= y; m[(size_t) b][(size_t) a] -= y; } };
        for (int k = 0; k < kCaps; ++k) { n.gc[(size_t) k] = g (k, w); put (from[k], to[k], n.gc[(size_t) k]); }
        n.gl = pickup ? gL (w) : 0.0; n.gs = 1.0 / (pickup ? part.Rknobs : part.Rdriver); n.gv = 1.0 / part.Rvolume;
        put (In, -1, n.gl + n.gs); put (In, X, 1.0 / Rt); put (X, -1, 1.0e-6);
        put (B, -1, 1.0 / part.Rtop + 1.0 / part.Rbottom); put (E, -1, 1.0 / Re); put (C, -1, n.gv);
        for (int r = 0; r < kNodes; ++r) m[(size_t) r][(size_t) (kNodes + r)] = 1.0;
        for (int p = 0; p < kNodes; ++p)                                          // symmetric and well fed: no pivoting needed
        {
            auto& a = m[(size_t) p]; const double d = 1.0 / a[(size_t) p]; for (auto& q : a) q *= d;
            for (int r = 0; r < kNodes; ++r) if (r != p) { auto& b = m[(size_t) r]; const double f = b[(size_t) p]; for (int c = 0; c < 2 * kNodes; ++c) b[(size_t) c] -= f * a[(size_t) c]; }
        }
        for (int r = 0; r < kNodes; ++r) for (int c = 0; c < kNodes; ++c) n.Z[(size_t) r][(size_t) c] = m[(size_t) r][(size_t) (kNodes + c)];
        // Two junction currents, Ie into the emitter node from the base-emitter side and Ic out of the collector node; Vbe and Vbc in terms of them
        const auto& Z = n.Z;
        auto dv = [&] (int a, int b, int p, int q) { return (Z[(size_t) a][(size_t) p] - Z[(size_t) b][(size_t) p]) - (Z[(size_t) a][(size_t) q] - Z[(size_t) b][(size_t) q]); };
        n.k11 = dv (B, E, B, E); n.k12 = dv (B, E, C, E); n.k21 = dv (B, C, B, E); n.k22 = dv (B, C, C, E);   // base current B to E, collector current C to E
    }

    // Transport model: Ib flows base to emitter, Ic collector to emitter. Damped Newton on Vbe and Vbc.
    void solve (const Net& n, double x, int most)
    {
        std::array<double, kNodes> i {}; const double Vs = part.supply;
        for (int k = 0; k < kCaps; ++k) { double h = hist[(size_t) k] + (k == Cable ? n.gc[(size_t) k] * x : 0.0); i[(size_t) from[k]] += h; if (to[k] >= 0) i[(size_t) to[k]] -= h; }
        i[In] += (n.gl + n.gs) * x + hL * (n.gl > 0.0 ? 1.0 : 0.0); i[B] += Vs / part.Rtop; i[C] += Vs * n.gv;
        std::array<double, kNodes> p; for (int r = 0; r < kNodes; ++r) { double s = 0; for (int c = 0; c < kNodes; ++c) s += n.Z[(size_t) r][(size_t) c] * i[(size_t) c]; p[(size_t) r] = s; }
        const double pe = p[B] - p[E], pc = p[B] - p[C], IbF = Is / part.betaF, IbR = Is / part.betaR; double ib = 0, ic = 0;
        for (int it = 0; it < most; ++it)
        {
            const double ef = std::exp (vbe / Vt), er = std::exp (vbc / Vt);
            ib = IbF * (ef - 1.0) + IbR * (er - 1.0); ic = Is * (ef - er) - IbR * (er - 1.0);
            const double bf = IbF * ef / Vt, br = IbR * er / Vt, cf = Is * ef / Vt, cr = -(Is + IbR) * er / Vt;
            const double f1 = vbe - pe + n.k11 * ib + n.k12 * ic, f2 = vbc - pc + n.k21 * ib + n.k22 * ic;
            const double a = 1.0 + n.k11 * bf + n.k12 * cf, b = n.k11 * br + n.k12 * cr, c = n.k21 * bf + n.k22 * cf, d = 1.0 + n.k21 * br + n.k22 * cr, q = 1.0 / (a * d - b * c);
            const double s1 = (d * f1 - b * f2) * q, s2 = (a * f2 - c * f1) * q; vbe = limit (vbe, vbe - s1); vbc = limit (vbc, vbc - s2);
            if (std::abs (s1) + std::abs (s2) < 1.0e-6) break;
        }
        for (int r = 0; r < kNodes; ++r) { const auto& z = n.Z[(size_t) r]; v[(size_t) r] = p[(size_t) r] - ib * (z[B] - z[E]) - ic * (z[C] - z[E]); }
    }
    double limit (double was, double now) const                                   // a junction may not run away upwards in one step
    {
        const double crit = 0.25; if (now <= crit || std::abs (now - was) <= 2.0 * Vt) return now;
        return was > 0.0 ? (now > was ? was + Vt * std::log1p ((now - was) / Vt) : now) : Vt * std::log1p (now / Vt);
    }

    double rate = 192000.0, Rt = 50.0e3, Re = 2.0e3, Vt = 0.0255, Is = 1.0e-6, vbe = 0.1, vbc = -6.0, iL = 0.0, hL = 0.0, restC = 7.0; bool pickup = true;
    Net net {}; std::array<double, kNodes> v {}; std::array<double, kCaps> hist {}; HighPass out;
};
}
