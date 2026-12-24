#pragma once
// Session Rack signal path building blocks. Plain C++ so they can be measured on their own.
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <tuple>
#include <vector>

namespace dsp {
constexpr double pi = 3.14159265358979323846;
inline double dB(double x) { return std::pow(10.0, x / 20.0); }
inline double clamp(double x, double a, double b) { return std::min(b, std::max(a, x)); }

constexpr int eqBands = 8;
constexpr double eqFreq[eqBands] = { 80, 160, 320, 640, 1250, 2500, 5000, 10000 }, eqQ = 1.2;

struct Smooth { // one-pole parameter smoother
    double y = 0, t = 0, a = 0.001; bool first = true;
    void prepare(double fs, double ms = 20) { a = 1 - std::exp(-1.0 / (fs * ms * 0.001)); first = true; }
    void set(double v) { t = v; if (first) { y = v; first = false; } }
    double next() { return y += a * (t - y); }
};

struct OnePole { // y = low-pass; hp() = high-pass
    double z = 0, a = 1;
    void set(double fs, double f) { a = 1 - std::exp(-2 * pi * std::min(f, fs * 0.49) / fs); }
    double lp(double x) { return z += a * (x - z); }
    double hp(double x) { return x - lp(x); }
    void reset() { z = 0; }
};

struct Biquad {
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    double process(double x) { double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
    void reset() { z1 = z2 = 0; }
    void norm(double B0, double B1, double B2, double A0, double A1, double A2) { b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0; }
    void peak(double fs, double f, double q, double g) {
        double A = std::pow(10, g / 40), w = 2 * pi * std::min(f, fs * .45) / fs, al = std::sin(w) / (2 * q), c = std::cos(w);
        norm(1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A);
    }
    double magnitude(double fs, double f) const { const auto z = std::polar(1.0, -2 * pi * f / fs); return std::abs((b0 + z * (b1 + z * b2)) / (1.0 + z * (a1 + z * a2))); }
    void shelf(double fs, double f, double g, bool high) {
        double A = std::pow(10, g / 40), w = 2 * pi * std::min(f, fs * .45) / fs, s = std::sin(w) / 2 * std::sqrt(2.0), c = std::cos(w) * (high ? -1 : 1), k = 2 * std::sqrt(A) * s, h = high ? -1 : 1;
        norm(A * ((A + 1) - (A - 1) * c + k), h * 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - k),
             (A + 1) + (A - 1) * c + k, h * -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - k);
    }
    void pass(double fs, double f, double q, bool high) {
        double w = 2 * pi * std::min(f, fs * .45) / fs, al = std::sin(w) / (2 * q), c = std::cos(w);
        if (high) norm((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al);
        else norm((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al);
    }
};

// Passive Fender/Marshall "FMV" tone stack, solved from the circuit (Yeh 2006) and bilinear transformed.
struct ToneStack {
    struct Parts { double R1, R2, R3, R4, C1, C2, C3; };
    static Parts american() { return { 250e3, 250e3, 10e3, 100e3, 250e-12, 100e-9, 47e-9 }; }
    static Parts british() { return { 220e3, 1e6, 25e3, 33e3, 470e-12, 22e-9, 22e-9 }; }
    static Parts lead() { return { 250e3, 1e6, 25e3, 47e3, 500e-12, 22e-9, 22e-9 }; }
    static Parts classA() { return { 1e6, 1e6, 10e3, 100e3, 56e-12, 22e-9, 22e-9 }; }
    static Parts boutique() { return { 250e3, 250e3, 25e3, 100e3, 330e-12, 100e-9, 47e-9 }; }
    static Parts modern() { return { 250e3, 1e6, 25e3, 39e3, 500e-12, 20e-9, 20e-9 }; }
    double b[4] { 1, 0, 0, 0 }, a[4] { 1, 0, 0, 0 }, z[3] {};
    static void analog(const Parts& p, double l, double m, double t, double* B, double* A) {
        auto [R1, R2, R3, R4, C1, C2, C3] = p; const double c12 = C1 * C2, c13 = C1 * C3, c23 = C2 * C3, c123 = c12 * C3;
        B[0] = 0;
        B[1] = t * C1 * R1 + m * C3 * R3 + l * (C1 * R2 + C2 * R2) + (C1 * R3 + C2 * R3);
        B[2] = t * (c12 * R1 * R4 + c13 * R1 * R4) - m * m * (c13 * R3 * R3 + c23 * R3 * R3) + m * (c13 * R1 * R3 + c13 * R3 * R3 + c23 * R3 * R3)
             + l * (c12 * R1 * R2 + c12 * R2 * R4 + c13 * R2 * R4) + l * m * (c13 * R2 * R3 + c23 * R2 * R3) + (c12 * R1 * R3 + c12 * R3 * R4 + c13 * R3 * R4);
        B[3] = l * m * c123 * (R1 * R2 * R3 + R2 * R3 * R4) - m * m * c123 * (R1 * R3 * R3 + R3 * R3 * R4) + m * c123 * (R1 * R3 * R3 + R3 * R3 * R4)
             + t * c123 * R1 * R3 * R4 - t * m * c123 * R1 * R3 * R4 + t * l * c123 * R1 * R2 * R4;
        A[0] = 1;
        A[1] = (C1 * R1 + C1 * R3 + C2 * R3 + C2 * R4 + C3 * R4) + m * C3 * R3 + l * (C1 * R2 + C2 * R2);
        A[2] = m * (c13 * R1 * R3 - c23 * R3 * R4 + c13 * R3 * R3 + c23 * R3 * R3) + l * m * (c13 * R2 * R3 + c23 * R2 * R3) - m * m * (c13 * R3 * R3 + c23 * R3 * R3)
             + l * (c12 * R2 * R4 + c12 * R1 * R2 + c13 * R2 * R4 + c23 * R2 * R4) + (c12 * R1 * R4 + c13 * R1 * R4 + c12 * R3 * R4 + c12 * R1 * R3 + c13 * R3 * R4 + c23 * R3 * R4);
        A[3] = l * m * c123 * (R1 * R2 * R3 + R2 * R3 * R4) - m * m * c123 * (R1 * R3 * R3 + R3 * R3 * R4) + m * c123 * (R3 * R3 * R4 + R1 * R3 * R3 - R1 * R3 * R4)
             + l * c123 * R1 * R2 * R4 + c123 * R1 * R3 * R4;
    }
    void set(double fs, const Parts& p, double bass, double mid, double treble) {
        double B[4], A[4]; const double l = std::exp((clamp(bass, 0.001, 1) - 1) * 3.4); // log-taper bass pot
        analog(p, l, clamp(mid, 0.001, 1), clamp(treble, 0.001, 1), B, A);
        const double c = 2 * fs, c2 = c * c, c3 = c2 * c;
        auto conv = [&](const double* s, double* d) {
            d[0] = -s[0] - s[1] * c - s[2] * c2 - s[3] * c3; d[1] = -3 * s[0] - s[1] * c + s[2] * c2 + 3 * s[3] * c3;
            d[2] = -3 * s[0] + s[1] * c + s[2] * c2 - 3 * s[3] * c3; d[3] = -s[0] + s[1] * c - s[2] * c2 + s[3] * c3; };
        double bz[4], az[4]; conv(B, bz); conv(A, az);
        for (int i = 0; i < 4; ++i) { b[i] = bz[i] / az[0]; a[i] = az[i] / az[0]; }
    }
    double process(double x) { double y = b[0] * x + z[0]; z[0] = b[1] * x - a[1] * y + z[1]; z[1] = b[2] * x - a[2] * y + z[2]; z[2] = b[3] * x - a[3] * y; return y; }
    void reset() { z[0] = z[1] = z[2] = 0; }
};

// 12AX7-style stage: grid conduction on one side, plate cut-off on the other, bias that walks under load.
struct Triode {
    double env = 0, ea = 0, er = 0, k = .62; OnePole dc, miller;
    void prepare(double fs, double couplingHz, double millerHz) { ea = 1 - std::exp(-1 / (fs * .004)); er = 1 - std::exp(-1 / (fs * .060)); dc.set(fs, couplingHz); miller.set(fs, millerHz); reset(); }
    void reset() { env = 0; dc.reset(); miller.reset(); }
    static double curve(double x, double k) { return x >= 0 ? 1 - std::exp(-x) : -(1 - std::exp(x * k)) / k; }
    double process(double x, double bias = 0) {
        const double g = std::max(0.0, x); env += (g > env ? ea : er) * (std::min(g, 4.0) - env);
        const double q = bias - .16 * env;
        return dc.hp(miller.lp(curve(x + q, k) - curve(q, k)));
    }
};

struct Gate {
    double env = 0, g = 0, fs = 48000; int hold = 0; bool open = false;
    void prepare(double f) { fs = f; env = g = 0; }
    double process(double x, double thrDb) {
        const double a = std::abs(x); env += (a > env ? 1 - std::exp(-1 / (fs * .0004)) : 1 - std::exp(-1 / (fs * .030))) * (a - env);
        const double t = dB(thrDb);
        if (env > t) { open = true; hold = int(fs * .06); } else if (env < t * .5 && --hold <= 0) open = false;
        g += (open ? 1 - std::exp(-1 / (fs * .0008)) : 1 - std::exp(-1 / (fs * .07))) * ((open ? 1.0 : 0.0) - g);
        return x * g;
    }
};

// OTA-style sustainer: feedback-ish soft knee, quick recovery, slight top-end lift like the compact pedals.
struct Comp {
    double env = 0, fs = 48000, gr = 0; Biquad air; OnePole sc;
    void prepare(double f) { fs = f; env = 0; air.shelf(fs, 3800, 1.3, true); air.reset(); sc.set(fs, 120); sc.reset(); }
    double process(double x, double sustain, double attack, double level) {
        const double d = std::abs(sc.hp(x));
        const double at = 0.0012 + 0.030 * attack * attack; // knob up = more pick through
        env += (d > env ? 1 - std::exp(-1 / (fs * at)) : 1 - std::exp(-1 / (fs * .16))) * (d - env);
        const double thr = -20 - 24 * sustain, over = 20 * std::log10(env + 1e-9) - thr, knee = 10;
        const double o = over <= -knee / 2 ? 0 : over >= knee / 2 ? over : (over + knee / 2) * (over + knee / 2) / (2 * knee);
        gr = o * (.55 + .27 * sustain);
        const double mk = (3 + 13 * sustain) + (level - .5) * 24;
        return air.process(x) * dB(mk - gr);
    }
};

// Transparent mid-forward overdrive (runs oversampled).
struct Drive {
    OnePole hp, dc; Biquad pre, lowS, hiS, lp; double fs = 0;
    void prepare(double f) { fs = f; hp.set(f, 90); dc.set(f, 12); pre.peak(f, 720, .6, 4); lp.pass(f, 6800, .6, false); for (auto* q : { &pre, &lowS, &hiS, &lp }) q->reset(); hp.reset(); dc.reset(); }
    void tone(double t) { lowS.shelf(fs, 220, (t - .5) * -4 + 2.0, false); hiS.shelf(fs, 1900, (t - .5) * 14, true); }
    double process(double x, double drive, double level) {
        const double g = 1.4 * std::pow(60.0, drive), y = pre.process(hp.hp(x) + .25 * x) * g;
        const double c = y >= 0 ? std::tanh(y) : 1.15 * std::tanh(y / 1.15 * .96);
        const double clean = .45 * (1 - drive) * x;
        return hiS.process(lowS.process(lp.process(dc.hp(c) * .22))) * dB((level - .5) * 36) * 1.25 + clean * dB((level - .5) * 24);
    }
};

struct GraphicEq { // stereo octave EQ after the cabinet; gains glide so moving a fader never clicks
    std::array<Smooth, eqBands> g; Biquad f[2][eqBands]; double fs = 48000, cur[eqBands] {}; int count = 0; bool stale = true;
    void prepare(double r) { fs = r; for (auto& s : g) s.prepare(fs / 16, 25); reset(); }
    void reset() { for (auto& c : f) for (auto& b : c) b.reset(); count = 0; stale = true; }
    void process(double& l, double& r) {
        if (count-- <= 0) { count = 15; for (int i = 0; i < eqBands; ++i) { const double v = g[(size_t) i].next(); if (! stale && std::abs(v - cur[i]) < 1e-4) continue; cur[i] = v; for (auto& c : f) c[i].peak(fs, eqFreq[i], eqQ, v); } stale = false; }
        for (int i = 0; i < eqBands; ++i) { l = f[0][i].process(l); r = f[1][i].process(r); }
    }
};

struct AmpParams { int model = 0; double gain = .5, bass = .5, mid = .5, treble = .5, presence = .5, master = .5, sag = .3, tight = .5, depth = .5, harm = .4; bool bright = false, fat = false; };

// One row per amplifier. Stages run in order; `stackAt` says after which stage the passive tone stack sits
// (American circuits put it before the gain control, British ones after the last stage).
struct AmpModel {
    ToneStack::Parts (*parts)(); int stages, stackAt; double tightLo, tightHi; double preF, preQ, preDb; double in; double gLo, gHi; double sg[4]; double bias[4]; double hp[4]; double lp;
    double voiceF, voiceQ, voiceDb, stackGain; double power, depthF, depthDb, presF, crossover, trim; };
inline const AmpModel& ampModel(int i) {
    static const AmpModel m[] = {
    //  stack                 st at  tight Hz   pre-EQ          in   gain range   per-stage gain           bias                      coupling Hz        lp     voice            sg    pwr  depth      pres  xo   trim
    { ToneStack::american,  2, 1,  25,  90,  500, .7, 0.0,  2.2, .15, 4.6,  { 1, 1, 1, 1 },         { .00, .08, 0, 0 },       { 18, 28, 0, 0 },  13000, 420, .5, 4.5,   6.0, .20,  95, 1.5,  3000, .02, .95 },
    { ToneStack::classA,    2, 1,  35, 120,  900, .6, 2.0,  2.8, .22, 9.0,  { 1, 1, 1, 1 },         { .05, .18, 0, 0 },       { 25, 40, 0, 0 },  12000, 700, .5, 3.0,   4.2, .42, 100, 1.0,  2600, .00, .40 },
    { ToneStack::british,   3, 3,  45, 170,  750, .5, 2.5,  3.6, .25, 11.0, { 1, 1, 1.7, 1 },       { .04, -.14, .12, 0 },    { 20, 45, 45, 0 }, 11500, 650, .6, 2.5,   3.1, .32, 100, 2.0,  2900, .02, .20 },
    { ToneStack::british,   3, 3,  60, 230,  800, .5, 4.0,  4.4, .50, 20.0, { 1, 1, 2.2, 1 },       { .04, -.28, .16, 0 },    { 25, 80, 60, 0 }, 11000, 720, .6, 3.5,   3.1, .28, 105, 2.5,  3000, .03, .155 },
    { ToneStack::boutique,  4, 1,  45, 150,  620, .5, 3.0,  2.6, .60, 22.0, { 1, 1, 1.9, 1.3 },     { .02, .20, .14, -.06 },  { 20, 60, 70, 40}, 7800,  560, .6, 4.0,   5.0, .22,  95, 2.0,  2700, .02, .30 },
    { ToneStack::lead,      4, 1,  75, 260,  850, .5, 4.5,  3.4, 1.1, 60.0, { 1, 1, 2.6, 1.8 },     { .04, -.12, .22, -.20 }, { 40, 120, 110,70},9500,  750, .6, 3.5,   5.2, .20,  88, 4.0,  3200, .03, .19 },
    { ToneStack::modern,    4, 4,  70, 240,  700, .5, 3.0,  5.2, .75, 42.0, { 1, 1, 3.2, 2.0 },     { .05, -.10, .30, -.32 }, { 30, 110, 90, 60},9800,  600, .7, 1.5,   3.0, .18,  82, 5.0,  3300, .04, .155 },
    { ToneStack::modern,    4, 4,  85, 290,  900, .5, 5.0,  5.6, .95, 56.0, { 1, 1, 3.0, 2.3 },     { .04, -.16, .24, -.24 }, { 45, 130, 120,80},10000, 800, .6, 3.0,   3.0, .18,  92, 4.5,  3100, .03, .135 } };
    return m[i < 0 || i > 7 ? 0 : i];
}

// Adds 2nd and 3rd harmonics that follow the playing level (Chebyshev shaping of the mid band), so clean notes
// get tube colour too and a hard-driven tone gains bite rather than fizz.
struct Harmonics {
    OnePole hp, lp, out, top; double env = 0, ea = 0, er = 0;
    void prepare(double fs) { hp.set(fs, 240); lp.set(fs, 2600); out.set(fs, 420); top.set(fs, 7200); ea = 1 - std::exp(-1 / (fs * .002)); er = 1 - std::exp(-1 / (fs * .050)); hp.reset(); lp.reset(); out.reset(); top.reset(); env = 0; }
    double process(double x, double amount) {
        const double b = lp.lp(hp.hp(x)), d = std::abs(b); env += (d > env ? ea : er) * (d - env);
        const double u = clamp(b / (env * 1.25 + 1e-6), -1, 1);
        return x + amount * top.lp(out.hp(env * (.80 * (2 * u * u - 1) + .55 * (4 * u * u * u - 3 * u))));
    }
};

struct Amp {
    double fs = 0; std::array<Triode, 4> v; ToneStack ts; OnePole brightHp, lpOut, dcP, loSplit; Biquad tight, fat, pre, voice, pres, depth, chug; Harmonics harm; Smooth g, m, h; double sagEnv = 0, fast = 0, slow = 0, fade = 1, heat = 0; int last = -1;
    AmpParams p; const AmpModel* a = &ampModel(0);
    void prepare(double f) {
        fs = f; for (auto* s : { &g, &m, &h }) s->prepare(f, 15); lpOut.set(f, 15000); dcP.set(f, 14); loSplit.set(f, 170); harm.prepare(f); last = -1; clear();
    }
    void clear() { ts.reset(); for (auto* q : { &tight, &fat, &pre, &voice, &pres, &depth, &chug }) q->reset(); for (auto& s : v) s.reset(); brightHp.reset(); loSplit.reset(); sagEnv = fast = slow = 0; }
    void set(const AmpParams& n) {
        p = n; a = &ampModel(n.model);
        if (n.model != last) { last = n.model; fade = 0; for (int i = 0; i < 4; ++i) v[(size_t) i].prepare(fs, std::max(12.0, a->hp[i]), a->lp); clear(); }
        ts.set(fs, a->parts(), p.bass, p.mid, p.treble); g.set(p.gain); m.set(p.master); h.set(p.harm);
        tight.pass(fs, a->tightLo * std::pow(a->tightHi / a->tightLo, p.tight), .75, true); pre.peak(fs, a->preF, a->preQ, a->preDb); fat.peak(fs, 420, .55, p.fat ? 5.5 : 0);
        voice.peak(fs, a->voiceF, a->voiceQ, a->voiceDb); brightHp.set(fs, 1600);
        pres.shelf(fs, a->presF, (p.presence - .35) * 11, true); depth.peak(fs, a->depthF * 1.45, .55, a->depthDb + 1.8 + (p.depth - .5) * 13); chug.peak(fs, 1700, .8, .2 + 1.6 * p.tight);
    }
    double process(double x) {
        const double G = g.next(), M = m.next(), H = h.next(); fade += (1 - fade) * (1 / (fs * .012));
        double y = v[0].process(pre.process(tight.process(fat.process(x))) * a->in, a->bias[0]);
        const double drv = a->gLo * std::pow(a->gHi / a->gLo, G); if (p.bright) y += brightHp.hp(y) * .55 * (1 - .6 * G);
        for (int i = 1; i < a->stages; ++i) {
            if (a->stackAt == i) y = voice.process(ts.process(y)) * a->stackGain;
            y = v[(size_t) i].process(y * (i == 1 ? drv : a->sg[i]), a->bias[i]);
        }
        if (a->stackAt >= a->stages) y = voice.process(ts.process(y)) * a->stackGain;
        // Damping: when a note's attack is over, let the low band fall back a little so palm mutes stop dead.
        const double lo = loSplit.lp(y), al = std::abs(x); fast += (al - fast) * (al > fast ? 1 / (fs * .002) : 1 / (fs * .035)); slow += (fast - slow) * (fast > slow ? 1 / (fs * .004) : 1 / (fs * .45));
        const double ratio = clamp(1.25 * fast / (slow + 1e-6), .25, 1.0); y += lo * p.tight * (a->stages == 2 ? .5 : 1.0) * (ratio - 1);
        // Push-pull power stage. Negative feedback makes the knee firm; presence and depth live in that loop.
        const double drive = a->power * .55 * std::pow(9.0, M); double u = depth.process(pres.process(chug.process(y))) * drive;
        sagEnv += (std::abs(u) > sagEnv ? 1 / (fs * .018) : 1 / (fs * .11)) * (std::abs(u) - sagEnv);
        const double rail = 1 / (1 + p.sag * .55 * std::min(sagEnv, 1.5)); heat = std::min(1.0, sagEnv);
        const double z = u / rail, xo = a->crossover * std::exp(-z * z * 90) * z; // slight class-AB notch
        const double k = z - xo, s = k / std::pow(1 + std::pow(std::abs(k), 2.6), 1 / 2.6) * rail;
        const double w = dcP.hp(s + .05 * s * s);
        return lpOut.lp(harm.process(w, H * .55)) * fade * a->trim / std::sqrt(.35 + drive);
    }
};

struct DelayLine {
    std::vector<float> d; int w = 0, mask = 0;
    void prepare(int n) { int s = 1; while (s < n + 8) s <<= 1; d.assign((size_t) s, 0.f); mask = s - 1; w = 0; }
    void push(double x) { d[(size_t) w] = (float) x; w = (w + 1) & mask; }
    double at(int n) const { return d[(size_t) ((w - 1 - n) & mask)]; }
    double read(double t) const { // cubic Hermite
        const int i = (int) t; const double f = t - i, a = at(i - 1 < 0 ? 0 : i - 1), b = at(i), c = at(i + 1), e = at(i + 2);
        return b + .5 * f * (c - a + f * (2 * a - 5 * b + 4 * c - e + f * (3 * (b - c) + e - a)));
    }
};

// Dimension-type chorus: two anti-phase bucket brigades, cross-fed with inverted polarity. No obvious "wobble".
struct Chorus {
    DelayLine a, b; double fs = 48000, ph = 0; OnePole hL, hR, lL, lR; double lfo = 0;
    void prepare(double f) { fs = f; a.prepare(int(f * .06)); b.prepare(int(f * .06)); hL.set(f, 160); hR.set(f, 160); lL.set(f, 8500); lR.set(f, 8500); }
    void process(double& L, double& R, int mode, double rate, double depth, double mix) {
        a.push(L); b.push(R);
        static const double md[] = { .45, .75, 1.0, 1.5 }, mr[] = { .5, .5, 1.0, 1.0 }, mb[] = { 6.5, 8, 9, 12 };
        ph += (.12 * std::pow(20.0, rate)) * mr[mode] / fs; if (ph >= 1) ph -= 1;
        const double tri = 4 * std::abs(ph - .5) - 1; lfo = tri; const double s = tri * (1.5 - .5 * tri * tri), dep = .3 + 2.6 * depth * md[mode];
        const double wl = lL.lp(hL.hp(a.read((mb[mode] + s * dep) * .001 * fs))), wr = lR.lp(hR.hp(b.read((mb[mode] * 1.13 - s * dep) * .001 * fs)));
        const double g = mix * 1.15, dry = 1 - .25 * mix; L = L * dry + g * (wl - .38 * wr); R = R * dry + g * (wr - .38 * wl);
    }
};

struct StereoDelay {
    DelayLine a, b; double fs = 48000, ph = 0; Smooth tL, tR; OnePole lL, lR, hL, hR, l2L, l2R; double lvl = 0;
    void prepare(double f) { fs = f; a.prepare(int(f * 2.2)); b.prepare(int(f * 2.2)); tL.prepare(f, 90); tR.prepare(f, 90); hL.set(f, 110); hR.set(f, 110); }
    void tone(double t) { const double fc = 1200 * std::pow(10.0, t); lL.set(fs, fc); lR.set(fs, fc); l2L.set(fs, fc * 1.6); l2R.set(fs, fc * 1.6); }
    void process(double& L, double& R, double fb, double mod, double mix) {
        ph += .55 / fs; if (ph >= 1) ph -= 1; const double s = std::sin(2 * pi * ph) * mod * mod * .0032 * fs;
        const double dl = a.read(std::max(2.0, tL.next() * .001 * fs + s + mod * .0032 * fs)), dr = b.read(std::max(2.0, tR.next() * .001 * fs - s + mod * .0032 * fs));
        const double fl = l2L.lp(lL.lp(hL.hp(dl))), fr = l2R.lp(lR.lp(hR.hp(dr)));
        a.push(std::tanh((L + fl * fb) * .8) * 1.25); b.push(std::tanh((R + fr * fb) * .8) * 1.25);
        L += fl * mix; R += fr * mix; lvl += .001 * (std::abs(fl) + std::abs(fr) - lvl);
    }
};

// 8-line modulated feedback delay network with input diffusion.
struct Reverb {
    static constexpr int N = 8; std::array<DelayLine, N> line; std::array<OnePole, N> damp, low; std::array<DelayLine, 4> ap; DelayLine pre; Smooth preT; std::array<double, N> len {}, g {}; double fs = 48000, ph = 0; int type = -1; double lastDecay = -1, lvl = 0; OnePole outLoL, outLoR;
    void prepare(double f) { fs = f; for (auto& l : line) l.prepare(int(f * .16)); for (auto& a : ap) a.prepare(int(f * .03)); pre.prepare(int(f * .26)); preT.prepare(f, 60); type = -1; }
    double seconds(double d) const { return type == 0 ? .5 * std::pow(9.0, d) : type == 1 ? .8 * std::pow(11.0, d) : .18 * std::pow(6.0, d); }
    void set(int t, double decay, double tone, double lowCut) {
        static const double base[3][N] = { { 29.7, 33.1, 37.3, 41.9, 45.1, 49.9, 54.7, 59.3 }, { 53.3, 61.1, 67.9, 73.1, 82.7, 91.3, 101.9, 113.7 }, { 11.3, 13.9, 16.7, 19.1, 22.3, 25.1, 28.7, 31.9 } };
        if (t != type || decay != lastDecay) { type = t; lastDecay = decay; const double rt = seconds(decay); for (int i = 0; i < N; ++i) { len[(size_t) i] = base[t][i] * .001 * fs; g[(size_t) i] = std::pow(10.0, -3 * base[t][i] * .001 / rt); } }
        const double fc = (t == 1 ? 2200 : 3000) * std::pow(4.5, tone); for (auto& d : damp) d.set(fs, fc); for (auto& l : low) l.set(fs, 40);
        const double lc = 60 * std::pow(10.0, lowCut); outLoL.set(fs, lc); outLoR.set(fs, lc);
    }
    void process(double& L, double& R, double mix) {
        pre.push(.5 * (L + R)); double x = pre.read(std::max(1.0, preT.next() * .001 * fs)); const double side = .25 * (L - R);
        static const double at[] = { 4.77, 3.59, 12.73, 9.31 };
        for (int i = 0; i < 4; ++i) { auto& a = ap[(size_t) i]; const double d = a.read(at[i] * .001 * fs), v = x + (i < 2 ? .7 : .6) * d; a.push(v); x = d - (i < 2 ? .7 : .6) * v; }
        ph += .7 / fs; if (ph >= 1) ph -= 1; double o[N], sum = 0;
        for (int i = 0; i < N; ++i) { const auto k = (size_t) i; const double md = std::sin(2 * pi * (ph + i * .125)) * .00016 * fs * (type == 2 ? .4 : 1); o[i] = low[k].hp(damp[k].lp(line[k].read(len[k] + md))) * g[k]; sum += o[i]; }
        sum *= -2.0 / N; for (int i = 0; i < N; ++i) line[(size_t) i].push(o[i] + sum + x * .5 + (i & 1 ? -side : side)); // Householder feedback
        const double wl = outLoL.hp(o[0] - o[1] + o[2] - o[3] + .6 * (o[4] + o[6])), wr = outLoR.hp(o[4] - o[5] + o[6] - o[7] + .6 * (o[1] + o[3]));
        L += wl * mix; R += wr * mix; lvl += .0006 * (std::abs(wl) + std::abs(wr) - lvl);
    }
};

inline void fft(std::vector<std::complex<double>>& a, bool inv) {
    const size_t n = a.size(); for (size_t i = 1, j = 0; i < n; ++i) { size_t b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap(a[i], a[j]); }
    for (size_t l = 2; l <= n; l <<= 1) { const double an = 2 * pi / (double) l * (inv ? 1 : -1); const std::complex<double> wl(std::cos(an), std::sin(an));
        for (size_t i = 0; i < n; i += l) { std::complex<double> w(1); for (size_t k = 0; k < l / 2; ++k) { auto u = a[i + k], v = a[i + k + l / 2] * w; a[i + k] = u + v; a[i + k + l / 2] = u - v; w *= wl; } } }
    if (inv) for (auto& v : a) v /= (double) n;
}

// Speaker + microphone response -> minimum-phase impulse. pos 0 = dust cap, 1 = surround edge.
struct MicSpec { bool on = true; int type = 0; double pos = .4, dist = .1, level = 0, pan = 0; bool flip = false; auto tie() const { return std::tie(on, type, pos, dist, level, pan, flip); } bool operator==(const MicSpec& o) const { return tie() == o.tie(); } };
struct CabSpec { int cab = 0; double room = .15; MicSpec mic[2]; bool operator==(const CabSpec& o) const { return std::tie(cab, room, mic[0], mic[1]) == std::tie(o.cab, o.room, o.mic[0], o.mic[1]); } };
inline double cabMagDb(int cab, const MicSpec& s, double f) {
    auto pk = [f](double fc, double oct, double g) { const double x = std::log2(f / fc) / oct; return g * std::exp(-x * x * 1.4); };
    auto hp = [f](double fc, double n) { return -10 * std::log10(1 + std::pow(fc / f, 2 * n)); };
    auto lp = [f](double fc, double n) { return -10 * std::log10(1 + std::pow(f / fc, 2 * n)); };
    double r = 0;
    switch (cab) {
        case 0: r = hp(84, 2.0) + lp(5600, 3.6) + pk(125, .5, 2) + pk(420, .8, -3) + pk(2500, .5, 3) + pk(3900, .3, 3) + pk(1100, .5, -1); break;            // open 4x10: airy
        case 1: r = hp(88, 2.0) + lp(5300, 3.8) + pk(135, .5, 2) + pk(560, .6, -2) + pk(2100, .45, 3.5) + pk(3500, .3, 4) + pk(1300, .3, -1.5); break;       // alnico chime
        case 2: r = hp(82, 2.6) + lp(4700, 4.0) + pk(115, .45, 3.5) + pk(400, .7, -3) + pk(1500, .6, 3) + pk(2700, .4, 4.5) + pk(3900, .22, 2); break;       // 25 W greens: woody mids
        case 3: r = hp(70, 3.0) + lp(5000, 4.6) + pk(98, .4, 5) + pk(450, .8, -4.5) + pk(1900, .5, 3) + pk(2900, .4, 5.5) + pk(4200, .2, 3); break;           // oversized V30
        case 4: r = hp(76, 2.2) + lp(5900, 3.4) + pk(105, .6, 3.5) + pk(350, .8, -1) + pk(1400, .7, 1.5) + pk(3100, .5, 3.5); break;                          // EV 12": big, even, hi-fi
        case 5: r = hp(86, 1.8) + lp(5800, 3.6) + pk(120, .5, 2) + pk(480, .8, -3.5) + pk(2300, .4, 3) + pk(4100, .3, 4.5); break;                              // 2x12 twin: glass
        case 6: r = hp(78, 2.6) + lp(5400, 4.2) + pk(110, .45, 4) + pk(520, .8, -5) + pk(1700, .5, 1.5) + pk(3600, .4, 5.5); break;                             // T75: scooped, crisp
        default: r = hp(100, 1.8) + lp(4600, 3.2) + pk(150, .6, 3) + pk(750, .7, 1.5) + pk(1800, .5, 2.5) + pk(3000, .3, 2); break;                            // tweed: warm, midrangy
    }
    static const double modes[] = { 610, 830, 1180, 1640, 2230, 2980, 3420, 4350, 5200, 6400 }; // cone break-up ripple
    for (int i = 0; i < 10; ++i) r += pk(modes[i] * (1 + .045 * (cab % 5)), .07, ((i * 7 + cab * 3) % 5 - 2) * .9 * (.5 + s.pos));
    r += -11 * (s.pos - .35) * (1 / (1 + std::pow(2400 / f, 2.2))) + pk(3200, .5, 2.5 * (1 - s.pos)) + pk(240, .8, 2.2 * s.pos); // beaming: the cone edge is darker
    const double prox = 1 - s.dist;
    switch (s.type) {
        case 0: r += hp(110, .8) + pk(5200, .55, 2.8) + pk(190, .8, 2.5 * prox) + pk(420, .5, -1); break;
        case 1: r += pk(110, 1, 4 * prox) - 5 / (1 + std::pow(4200 / f, 2.4)) + pk(1300, .8, 1); break;
        case 2: r += pk(9000, .7, 4) + pk(130, 1, 2 * prox) + pk(3000, .8, -1); break;
        case 3: r += hp(70, .8) + pk(130, .9, 3 * prox) + pk(420, .6, -2) + pk(4300, .6, 3.5) + pk(2200, .5, 1); break;
        default: r += pk(8000, .8, 3) + pk(140, 1, 1.5 * prox) + pk(350, .8, -1) + pk(4500, .7, 1); break;
    }
    return std::max(r - 1.5 * s.dist * std::min(1.0, 200 / f), -72.0);
}
inline std::vector<float> micImpulse(const CabSpec& c, const MicSpec& s, double fs, double delay) { // delay in samples, fractional
    const size_t n = 16384; std::vector<std::complex<double>> z(n);
    for (size_t i = 0; i <= n / 2; ++i) { const double v = cabMagDb(c.cab, s, std::max(12.0, (double) i * fs / (double) n)) * std::log(10.0) / 20; z[i] = v; if (i && i < n / 2) z[n - i] = v; }
    fft(z, true); for (size_t i = 1; i < n / 2; ++i) z[i] *= 2; for (size_t i = n / 2 + 1; i < n; ++i) z[i] = 0;
    fft(z, false); for (size_t i = 0; i < n; ++i) { const double w = 2 * pi * (double) (i <= n / 2 ? (double) i : (double) i - (double) n) / (double) n; z[i] = std::exp(z[i]) * (i == n / 2 ? std::complex<double>(1) : std::polar(1.0, -w * delay)); } fft(z, true);
    const size_t len = (size_t) (fs * (.045 + .09 * c.room)); std::vector<float> h(len, 0.f);
    const size_t core = std::min(len, (size_t) (fs * .040)); for (size_t i = 0; i < core; ++i) { const double w = i < core * 3 / 4 ? 1 : .5 + .5 * std::cos(pi * (double) (i - core * 3 / 4) / (double) (core / 4)); h[i] = (float) (z[i].real() * w); }
    const std::vector<float> dry(h.begin(), h.begin() + (long) core); const double refl[][2] = { { 3.1, .30 }, { 5.7, -.22 }, { 8.9, .20 }, { 13.3, .15 }, { 19.7, -.12 }, { 27.1, .09 } };
    const double amt = c.room * .9 + s.dist * .35;
    for (auto& q : refl) { const size_t d = (size_t) (q[0] * .001 * (1 + s.dist) * fs); double y = 0; for (size_t i = 0; i < core && i + d < len; ++i) { y += .35 * (dry[i] - y); h[i + d] += (float) (y * q[1] * amt); } }
    unsigned rng = 77u + (unsigned) s.type * 131u; double y = 0; for (size_t i = (size_t) (fs * .012); i < len; ++i) { rng = rng * 1664525u + 1013904223u; const double w = (double) rng / 4294967296.0 * 2 - 1; y += .22 * (w - y); h[i] += (float) (y * .05 * c.room * std::exp(-(double) i / (fs * .032)) * std::min(1.0, ((double) (len - i)) / (fs * .01))); }
    double e = 0; for (auto v : dry) e += v * v; const float k = (float) (.9 / std::sqrt(e)); for (auto& v : h) v *= k; return h;
}
// Both microphones folded into one stereo impulse: level, pan, polarity and time of flight included.
inline std::array<std::vector<float>, 2> makeCab(const CabSpec& c, double fs) {
    std::array<std::vector<float>, 2> o; const double air = .29 / 343 * fs, base = std::min(c.mic[0].on ? c.mic[0].dist : 9, c.mic[1].on ? c.mic[1].dist : 9); const bool both = c.mic[0].on && c.mic[1].on;
    for (auto& s : c.mic) if (s.on) { auto h = micImpulse(c, s, fs, (s.dist - base) * air); if (o[0].empty()) for (auto& v : o) v.assign(h.size(), 0.f);
        const double g = dB(s.level) * (both ? .56 : 1) * (s.flip ? -1 : 1), gl = g * std::min(1.0, 1 - s.pan), gr = g * std::min(1.0, 1 + s.pan); for (size_t i = 0; i < h.size(); ++i) { o[0][i] += (float) (h[i] * gl); o[1][i] += (float) (h[i] * gr); } }
    if (o[0].empty()) for (auto& v : o) v.assign(64, 0.f); // both microphones off = silence
    return o;
}
} // namespace dsp
