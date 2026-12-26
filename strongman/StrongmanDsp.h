#pragma once
// The Strongman: a three-transistor germanium fuzz after the Sola Sound Tone Bender Professional Mk II, solved whole: every capacitor, all
// six junctions, and the pickup it hangs on. The real one is PNP with its plus side grounded. Turning every sign round gives the same
// circuit with NPN transistors and an ordinary supply, so that is what is solved, with the signal turned round going in and coming out.
// See docs/circuits.md.
#include "../common/Circuit.h"
#include <cstdint>

namespace strongman
{
using namespace pedal;

struct Transistor { double Is, betaF, leak, Ccb, Cbe, tF, tR; }; // leak: collector to base at room temperature, amps. tF, tR: how long charge takes to cross, and to clear out after a hard clip
struct Set { Transistor q[3]; double Rbase, Rsecond, Rthird, Rbias = 0.0, Rsag = 0.0, hiss = 0.0; };  // the three transistors, and the resistors picked to suit them. Rbias: supply to the first base, 0 for none. Rsag: a tired battery. hiss: volts per root hertz at the first base

// Leakage and gain decide how this circuit behaves, so each set has its own resistors, the way a builder picks them.
inline const Set& kit (int which)
{
    static const Set sets[] = {
        // Telefunken AC105, the long glass one with a cooling fin: a small radio's output transistor. A bigger crystal, so more leakage and capacitance, and modest gain
        { { { 22.0e-6, 40, 5.5e-6, 55e-12, 300e-12, 180e-9, 1.6e-6 }, { 22.0e-6, 45, 4.5e-6, 55e-12, 300e-12, 180e-9, 1.6e-6 }, { 22.0e-6, 65, 5.0e-6, 55e-12, 300e-12, 180e-9, 1.6e-6 } }, 6.8e3, 47.0e3, 8.2e3 },
        // AC180, French, by COSEM: a radio's output transistor, 1.5 amps, 60 pF and 1 MHz. The largest crystal here, so it takes the smallest resistors. Its gain at these small currents and its leakage are estimated
        { { { 45.0e-6, 70, 7.0e-6, 60e-12, 400e-12, 160e-9, 1.8e-6 }, { 45.0e-6, 75, 6.0e-6, 60e-12, 400e-12, 160e-9, 1.8e-6 }, { 45.0e-6, 100, 6.5e-6, 60e-12, 400e-12, 160e-9, 1.8e-6 } }, 1.8e3, 22.0e3, 8.2e3 },
        // Mullard OC71: the everyday audio transistor of 1954 on. Low gain and slow, 30 pF, 0.3 MHz at least. Its leakage is estimated
        { { { 12.0e-6, 45, 4.5e-6, 30e-12, 180e-12, 320e-9, 1.8e-6 }, { 12.0e-6, 48, 3.8e-6, 30e-12, 180e-12, 320e-9, 1.8e-6 }, { 12.0e-6, 62, 4.2e-6, 30e-12, 180e-12, 320e-9, 1.8e-6 } }, 10.0e3, 47.0e3, 8.2e3 },
        // Mullard OC75: what most of the originals had
        { { { 14.0e-6, 65, 4.0e-6, 40e-12, 200e-12, 180e-9, 1.4e-6 }, { 14.0e-6, 70, 3.0e-6, 40e-12, 200e-12, 180e-9, 1.4e-6 }, { 14.0e-6, 110, 3.5e-6, 40e-12, 200e-12, 180e-9, 1.4e-6 } }, 10.0e3, 47.0e3, 8.2e3 },
        // OC76: a switching transistor, less gain and as much leakage
        { { { 18.0e-6, 45, 4.5e-6, 45e-12, 200e-12, 180e-9, 1.4e-6 }, { 18.0e-6, 50, 3.5e-6, 45e-12, 200e-12, 180e-9, 1.4e-6 }, { 18.0e-6, 75, 4.0e-6, 45e-12, 200e-12, 180e-9, 1.4e-6 } }, 10.0e3, 47.0e3, 8.2e3 },
        // Soviet MP42B, the metal can with a wide brim: a small switching transistor, rated for a gain of 45 to 100. Everything here is fitted to a capture of Umberto's own Mark II, which has them. See docs/circuits.md
        { { { 27.0e-6, 55, 4.1e-6, 45e-12, 212e-12, 25e-9, 0.41e-6 }, { 27.0e-6, 80, 2.4e-6, 45e-12, 212e-12, 25e-9, 0.41e-6 }, { 27.0e-6, 74, 3.2e-6, 45e-12, 212e-12, 25e-9, 0.41e-6 } }, 6.5e3, 43.0e3, 8.2e3 },
        // Texas Instruments 2N1304: a computer's switching transistor, NPN, gain 40 to 200, at most 6 microamps of leakage, 5 MHz. A real pedal with it has an ordinary supply; here every set is solved that way round already
        { { { 8.0e-6, 85, 2.0e-6, 14e-12, 90e-12, 30e-9, 0.35e-6 }, { 8.0e-6, 90, 1.7e-6, 14e-12, 90e-12, 30e-9, 0.35e-6 }, { 8.0e-6, 110, 2.0e-6, 14e-12, 90e-12, 30e-9, 0.35e-6 } }, 33.0e3, 56.0e3, 8.2e3 },
        // Motorola 2N652A: an audio transistor sorted for high gain. Stock is offered at 110 to 150, and 2 MHz. Its leakage and capacitance are estimated
        { { { 11.0e-6, 110, 2.2e-6, 20e-12, 130e-12, 80e-9, 0.9e-6 }, { 11.0e-6, 118, 1.9e-6, 20e-12, 130e-12, 80e-9, 0.9e-6 }, { 11.0e-6, 145, 2.2e-6, 20e-12, 130e-12, 80e-9, 0.9e-6 } }, 22.0e3, 56.0e3, 8.2e3 },
        // Texas Instruments 2N1372, PNP: rated for a gain of 30 to 90, 45 typical, at most 7 microamps of leakage and 1.5 MHz. Its capacitance is estimated
        { { { 13.0e-6, 42, 3.5e-6, 30e-12, 160e-12, 106e-9, 1.2e-6 }, { 13.0e-6, 45, 3.0e-6, 30e-12, 160e-12, 106e-9, 1.2e-6 }, { 13.0e-6, 60, 3.5e-6, 30e-12, 160e-12, 106e-9, 1.2e-6 } }, 15.0e3, 62.0e3, 8.2e3 },
        // Texas Instruments 2N656: early silicon, NPN. It hardly leaks, so nothing here would switch it on: a resistor from the supply does. Umberto: "you're going to have to make it
        // sag a little bit to get it to work", so its battery is a tired one. Rated for a gain of 30 to 90, and a gain of 6 at 2 MHz. Its capacitance is estimated
        { { { 2.0e-14, 38, 1.0e-9, 25e-12, 90e-12, 13e-9, 0.5e-6 }, { 2.0e-14, 40, 1.0e-9, 25e-12, 90e-12, 13e-9, 0.5e-6 }, { 2.0e-14, 48, 1.0e-9, 25e-12, 90e-12, 13e-9, 0.5e-6 } }, 100.0e3, 82.0e3, 4.7e3, 910.0e3, 2.2e3 },
        // Texas Instruments 2N117: grown-junction silicon, NPN. A gain of 9 to 20, 7 pF, 4 MHz, and a noise figure of 20 dB, which is loud: ten times the hiss of the 1k it was measured from
        { { { 3.0e-15, 12, 1.0e-9, 7e-12, 40e-12, 40e-9, 1.0e-6 }, { 3.0e-15, 13, 1.0e-9, 7e-12, 40e-12, 40e-9, 1.0e-6 }, { 3.0e-15, 17, 1.0e-9, 7e-12, 40e-12, 40e-9, 1.0e-6 } }, 100.0e3, 68.0e3, 3.9e3, 560.0e3, 1.5e3, 40.0e-9 },
        // Mullard OC81D, PNP: made to drive a radio's output pair, and found in some Vox and Rotosound Mk IIs. No datasheet could be read, so everything here is estimated. Last, so that saved songs keep their sets
        { { { 20.0e-6, 60, 3.8e-6, 45e-12, 220e-12, 140e-9, 1.3e-6 }, { 20.0e-6, 65, 3.0e-6, 45e-12, 220e-12, 140e-9, 1.3e-6 }, { 20.0e-6, 90, 3.5e-6, 45e-12, 220e-12, 140e-9, 1.3e-6 } }, 9.0e3, 47.0e3, 8.2e3 } };
    return sets[(size_t) std::clamp (which, 0, 11)];
}

struct Parts
{
    double Cshunt = 10.0e-9, Cin = 4.7e-6, Cmid = 100.0e-9, Cattack = 4.7e-6, Cout = 10.0e-9, Rfirst = 10.0e3, Rfeedback = 100.0e3, Rout = 470.0, Rattack = 1.0e3, Rvolume = 100.0e3, supply = 9.0, Crail = 100.0e-6;     // a smaller Crail lets a tired battery motorboat: the pedal hums by itself
   
    double Rpickup = 7.0e3, Lpickup = 2.6, Ccable = 550.0e-12, Rknobs = 110.0e3, Rdriver = 1.0e3;   // a single coil, the guitar's own knobs and its lead, or a pedal in front
};

class Circuit
{
public:
    Parts part; Set set_ = kit (0);
    void prepare (double r) { rate = r; out.set (1.0 / (2 * pi * part.Rvolume * part.Cout), r); }
    // attack, gate, volume, transistors, what drives it (0 a guitar, 1 another pedal), and whether a hissy transistor may hiss
    void set (const Settings& s)
    {
        set_ = kit ((int) std::lround (s[3])); attack = std::clamp (s[0], 0.0, 1.0); pickup = s[4] < 0.5; gate = std::clamp (s[1], 0.0, 1.0);
        level = audioTaper (s[2]); hissing = s[5] > 0.5; refresh();
    }
    double attack = 1.0, gate = 0.5, level = 1.0; bool pickup = true, hissing = false;
    void refresh()
    {
        for (int k = 0; k < 3; ++k) { const auto& q = set_.q[k]; Is[k] = q.Is; IbF[k] = q.Is / q.betaF; IbR[k] = std::max (q.leak - q.Is / (q.betaF + 1.0), q.leak * 0.2); QF[k] = q.Is * q.tF * rate; QR[k] = q.Is * q.tR * rate; }
        build (2.0 * rate, net);
    }
    void reset()
    {
        out.reset(); hist = {}; iL = hL = grain = 0.0; u = { 0.05, -8.0, 0.08, -0.1, 0.06, -8.0 }; was = u; Net rest; build (1.0e-6, rest); rail = part.supply; solve (rest, 0.0, 400);
        if (set_.Rsag > 0.0) for (int k = 0; k < 40; ++k) { rail += 0.5 * (part.supply - set_.Rsag * drawn() - rail); solve (rest, 0.0, 100); }
        for (int k = 0; k < kCaps; ++k) hist[(size_t) k] = farads (k) * 2.0 * rate * across (k);
        iL = -v[In] / part.Rpickup; hL = pickup ? iL * (1.0 - part.Rpickup * net.gl) : 0.0; restC = v[C3]; was = u;
    }
    double process (double x)
    {
        x = -x; const auto last = u; for (size_t k = 0; k < 6; ++k) u[k] += std::clamp (u[k] - was[k], -0.01, 0.01); was = last;
        if (set_.Rsag > 0.0) rail += (part.supply - set_.Rsag * drawn() - rail) / (set_.Rsag * part.Crail * rate); else rail = part.supply;   // it dips while the last transistor pulls hard
        if (hissing && set_.hiss > 0.0) { seed = seed * 1664525u + 1013904223u; grain = set_.hiss * std::sqrt (rate * 1.5) * ((double) seed / 2147483648.0 - 1.0); } else grain = 0.0;   // even noise: a third of its peak squared is its power
        solve (net, x, 16);
        for (int k = 0; k < kCaps; ++k) { auto& h = hist[(size_t) k]; h = 2.0 * net.gc[(size_t) k] * (across (k) - (k == Cable ? x : 0.0)) - h; }
        if (pickup) { const double d = x - v[In]; iL = net.gl * d + hL; hL = iL + net.gl * (d - 2.0 * part.Rpickup * iL); }   // the coil: L di/dt = x - v - R i
        return -level * out.process ((v[C3] - restC) * part.Rout / (part.Rout + set_.Rthird));
    }
    double volts (int transistor) const { return v[(size_t) (transistor == 0 ? C1 : transistor == 1 ? C2 : C3)]; }
    double base (int transistor) const { return v[(size_t) (transistor == 0 ? B1 : transistor == 1 ? B2 : C2)]; }
    double emitter() const { return v[E3]; }
    double battery() const { return rail; }

private:
    enum { In, B1, C1, B2, C2, E3, W, C3, kNodes };
    enum { Shunt, Input, Mid, Attack, M1, M2, M3, D1, D2, D3, Cable, kCaps };
    static constexpr int from[kCaps] = { In, In, C1, W, C1, C2, C3, B1, B2, C2, In }, to[kCaps] = { -1, B1, B2, -1, B1, B2, C2, -1, -1, E3, -1 };
    static constexpr int nb[3] = { B1, B2, C2 }, nc[3] = { C1, C2, C3 }, ne[3] = { -1, -1, E3 };
    struct Net { std::array<std::array<double, kNodes>, kNodes> Z; std::array<double, kCaps> gc; double gl, gs, charge; std::array<std::array<double, 6>, 6> K; };

    double farads (int k) const
    {
        switch (k) { case Shunt: return part.Cshunt; case Input: return part.Cin; case Mid: return part.Cmid; case Attack: return part.Cattack; case Cable: return pickup ? part.Ccable : 0.0; default: break; }
        return k <= M3 ? set_.q[k - M1].Ccb : set_.q[k - D1].Cbe;
    }
    double across (int k) const { return v[(size_t) from[k]] - (to[k] < 0 ? 0.0 : v[(size_t) to[k]]); }
    double drawn() const { return (rail - v[C1]) / part.Rfirst + (rail - v[C2]) / second() + (rail - v[C3]) / (part.Rout + set_.Rthird); }
    double bias() const { return set_.Rbias * std::exp2 (0.9 * (gate - 0.5)); }   // silicon has no leakage for Gate to work against, so there it starves the first transistor instead
    double second() const { return set_.Rsecond * std::exp2 ((gate > 0.5 ? 3.2 : 2.0) * (gate - 0.5)); }

    void build (double w, Net& n)
    {
        std::array<std::array<double, 2 * kNodes>, kNodes> m {};
        auto put = [&] (int a, int b, double y) { m[(size_t) a][(size_t) a] += y; if (b >= 0) { m[(size_t) b][(size_t) b] += y; m[(size_t) a][(size_t) b] -= y; m[(size_t) b][(size_t) a] -= y; } };
        for (int k = 0; k < kCaps; ++k) { n.gc[(size_t) k] = farads (k) * w; put (from[k], to[k], n.gc[(size_t) k]); }
        n.charge = w > 1.0 ? 1.0 : 0.0; n.gl = pickup ? 1.0 / (part.Rpickup + part.Lpickup * w) : 0.0; n.gs = 1.0 / (pickup ? part.Rknobs : part.Rdriver); put (In, -1, n.gl + n.gs);
        put (B1, -1, 1.0 / set_.Rbase + (set_.Rbias > 0.0 ? 1.0 / bias() : 0.0)); put (C1, -1, 1.0 / part.Rfirst); put (C2, -1, 1.0 / second()); put (C3, -1, 1.0 / (part.Rout + set_.Rthird));
        put (B2, E3, 1.0 / part.Rfeedback); put (E3, W, 1.0 / (part.Rattack * (1.0 - attack) + 3.0)); put (W, -1, 1.0 / (part.Rattack * attack + 3.0));
        for (int r = 0; r < kNodes; ++r) m[(size_t) r][(size_t) (kNodes + r)] = 1.0;
        for (int p = 0; p < kNodes; ++p)                                          // symmetric and well fed: no pivoting needed
        {
            auto& a = m[(size_t) p]; const double d = 1.0 / a[(size_t) p]; for (auto& q : a) q *= d;
            for (int r = 0; r < kNodes; ++r) if (r != p) { auto& b = m[(size_t) r]; const double f = b[(size_t) p]; for (int c = 0; c < 2 * kNodes; ++c) b[(size_t) c] -= f * a[(size_t) c]; }
        }
        for (int r = 0; r < kNodes; ++r) for (int c = 0; c < kNodes; ++c) n.Z[(size_t) r][(size_t) c] = m[(size_t) r][(size_t) (kNodes + c)];
        // what each junction's voltage loses to each current: base to emitter (even) and collector to emitter (odd)
        auto z = [&] (int a, int b) { return a < 0 || b < 0 ? 0.0 : n.Z[(size_t) a][(size_t) b]; };
        for (int j = 0; j < 6; ++j) for (int i = 0; i < 6; ++i)
        {
            const int a = nb[j / 2], b = j % 2 ? nc[j / 2] : ne[j / 2], p = i % 2 ? nc[i / 2] : nb[i / 2], q = ne[i / 2];
            n.K[(size_t) j][(size_t) i] = z (a, p) - z (b, p) - z (a, q) + z (b, q);
        }
    }

    // Transport model for all three at once, by damped Newton on the six junction voltages
    void solve (const Net& n, double x, int most)
    {
        std::array<double, kNodes> i {}, p; const double Vs = rail;
        for (int k = 0; k < kCaps; ++k) { const double h = hist[(size_t) k] + (k == Cable ? n.gc[(size_t) k] * x : 0.0); i[(size_t) from[k]] += h; if (to[k] >= 0) i[(size_t) to[k]] -= h; }
        i[In] += (n.gl + n.gs) * x + (pickup ? hL : 0.0); i[C1] += Vs / part.Rfirst; if (set_.Rbias > 0.0) i[B1] += Vs / bias(); i[C2] += Vs / second(); i[C3] += Vs / (part.Rout + set_.Rthird);
        for (size_t r = 0; r < kNodes; ++r) { double s = 0; for (size_t c = 0; c < kNodes; ++c) s += n.Z[r][c] * i[c]; p[r] = s; }
        std::array<double, 6> want, I {}; double F[3] {}, R[3] {}; for (size_t j = 0; j < 6; ++j) { const int b = j % 2 ? nc[j / 2] : ne[j / 2]; want[j] = p[(size_t) nb[j / 2]] - (b < 0 ? 0.0 : p[(size_t) b]); }
        want[0] += grain; want[1] += grain;
        for (int it = 0; it < most; ++it)
        {
            double A[6][7], g[3][4];
            for (size_t q = 0; q < 3; ++q)
            {
                const double ef = std::exp (u[2 * q] / Vt), er = std::exp (u[2 * q + 1] / Vt);
                const double kf = IbF[q] + n.charge * QF[q], kr = IbR[q] + n.charge * QR[q], back = IbR[q] * (er - 1.0) + n.charge * QR[q] * (er - qr[q]);   // the charge in the base, by backward Euler
                F[q] = ef; R[q] = er; I[2 * q] = IbF[q] * (ef - 1.0) + n.charge * QF[q] * (ef - qf[q]) + back; I[2 * q + 1] = Is[q] * (ef - er) - back;
                g[q][0] = kf * ef / Vt; g[q][1] = kr * er / Vt; g[q][2] = Is[q] * ef / Vt; g[q][3] = -(Is[q] + kr) * er / Vt;
            }
            for (size_t j = 0; j < 6; ++j)
            {
                const auto& K = n.K[j]; double f = u[j] - want[j]; for (size_t k = 0; k < 6; ++k) f += K[k] * I[k];
                for (size_t q = 0; q < 3; ++q) { A[j][2 * q] = K[2 * q] * g[q][0] + K[2 * q + 1] * g[q][2]; A[j][2 * q + 1] = K[2 * q] * g[q][1] + K[2 * q + 1] * g[q][3]; }
                A[j][j] += 1.0; A[j][6] = f;
            }
            for (int c = 0; c < 6; ++c)
            {
                int best = c; for (int r = c + 1; r < 6; ++r) if (std::abs (A[r][c]) > std::abs (A[best][c])) best = r;
                if (best != c) for (int k = c; k < 7; ++k) std::swap (A[c][k], A[best][k]);
                const double d = 1.0 / A[c][c]; for (int r = c + 1; r < 6; ++r) { const double f = A[r][c] * d; for (int k = c + 1; k < 7; ++k) A[r][k] -= f * A[c][k]; }
            }
            double s[6], far = 0; for (int r = 5; r >= 0; --r) { double t = A[r][6]; for (int k = r + 1; k < 6; ++k) t -= A[r][k] * s[k]; s[r] = t / A[r][r]; }
            double step[6]; bool whole = true;
            for (size_t j = 0; j < 6; ++j) { const double now = limit (u[j], u[j] - s[j]); step[j] = now - u[j]; whole = whole && std::abs (step[j] + s[j]) < 1.0e-12; far = std::max (far, std::abs (step[j]) * (j % 2 && now < -0.2 ? 0.02 : 1.0)); u[j] = now; }
            // the currents that go with the step. Close to the answer they are the answer, and no more exponentials are needed
            for (size_t q = 0; q < 3; ++q) { I[2 * q] += g[q][0] * step[2 * q] + g[q][1] * step[2 * q + 1]; I[2 * q + 1] += g[q][2] * step[2 * q] + g[q][3] * step[2 * q + 1]; F[q] *= 1.0 + step[2 * q] / Vt; R[q] *= 1.0 + step[2 * q + 1] / Vt; }
            if (whole && far < 1.5e-4) break;
        }
        for (size_t q = 0; q < 3; ++q) { qf[q] = F[q]; qr[q] = R[q]; }
        for (size_t r = 0; r < kNodes; ++r) { double s = p[r]; for (size_t q = 0; q < 3; ++q) { const double e = ne[q] < 0 ? 0.0 : n.Z[r][(size_t) ne[q]]; s -= I[2 * q] * (n.Z[r][(size_t) nb[q]] - e) + I[2 * q + 1] * (n.Z[r][(size_t) nc[q]] - e); } v[r] = s; }
    }
    double limit (double old, double now) const                                    // a junction may not run away upwards in one step
    {
        const double crit = 0.2; if (now <= crit || std::abs (now - old) <= 2.0 * Vt) return now;
        return old > 0.0 ? (now > old ? old + Vt * std::log1p ((now - old) / Vt) : now) : Vt * std::log1p (now / Vt);
    }

    static constexpr double Vt = 8.617e-5 * 296.0;
    double rate = 192000.0, iL = 0.0, hL = 0.0, restC = 8.5, rail = 9.0, grain = 0.0, Is[3] {}, IbF[3] {}, IbR[3] {}, QF[3] {}, QR[3] {}, qf[3] {}, qr[3] {};
    std::uint32_t seed = 2117; Net net {}; std::array<double, 6> u {}, was {}; std::array<double, kNodes> v {}; std::array<double, kCaps> hist {}; HighPass out;
};
}
