#pragma once
// The pedals and rack units that can be inserted, removed and reordered. Same rules as Dsp.h: plain C++, no allocation after prepare().
#include "Dsp.h"

namespace dsp {
// Knobs arrive as 0-1 and glide; coefficients are refreshed every 16 samples.
struct FxBase {
    double fs = 48000; std::array<Smooth, 6> k; std::array<double, 6> v {}; int tick = 0;
    virtual ~FxBase() = default;
    void prepare(double f) { fs = f; allocate(); reset(); }
    void reset() { for (auto& s : k) s.prepare(fs / 16, 25); tick = 0; clear(); }
    void set(int i, double x) { k[(size_t) i].set(x); }
    bool wetOnly = false; // echoes and reverbs return the wet part, so repeats ring out after bypass
protected:
    virtual void allocate() {}
    virtual void clear() {}
    virtual void refresh() {}
    void step() { if (tick-- <= 0) { tick = 15; for (size_t i = 0; i < k.size(); ++i) v[i] = k[i].next(); refresh(); } }
};
struct PedalFx : FxBase { virtual double run(double x) = 0; double process(double x) { step(); return run(x); } };
struct RackFx : FxBase { std::array<int, 2> mode {}; double meter = 0; virtual void run(double& l, double& r) = 0; void process(double& l, double& r) { step(); run(l, r); } };

inline double volume(double knob) { return dB((knob - .5) * 36); }
inline double sine(double ph) { return std::sin(2 * pi * ph); }
struct Lfo { double ph = 0; double next(double hz, double fs) { ph += hz / fs; if (ph >= 1) ph -= 1; return ph; } };
struct Svf { // state variable filter that stays stable while it is swept
    double a = 0, b = 0, g = .1, r = 1, lp = 0, bp = 0, hp = 0;
    void set(double fs, double f, double q) { g = std::tan(pi * std::min(f, fs * .45) / fs); r = 1 / q; }
    void process(double x) { hp = (x - (g + r) * a - b) / (1 + g * (g + r)); bp = g * hp + a; a = g * hp + bp; lp = g * bp + b; b = g * bp + lp; }
    void reset() { a = b = 0; }
};
struct AllPass { double z = 0, c = 0; void set(double fs, double f) { const double t = std::tan(pi * std::min(f, fs * .45) / fs); c = (t - 1) / (t + 1); } double process(double x) { const double y = c * x + z; z = x - c * y; return y; } };
// Two overlapping tape heads reading at another speed. Good for detune and fixed intervals.
struct Shifter {
    DelayLine d; double ph = 0, win = 2000; void prepare(double fs, double ms) { win = fs * ms * .001; d.prepare(int(win) + 8); ph = 0; }
    double process(double x, double ratio) { d.push(x); ph += (1 - ratio) / win; ph -= std::floor(ph); const double q = ph < .5 ? ph + .5 : ph - .5, s = std::sin(pi * ph); return d.read(2 + ph * win) * s * s + d.read(2 + q * win) * (1 - s * s); }
};

// ---------------------------------------------------------------- pedals
struct Distortion final : PedalFx { // op-amp into hard diodes, then a treble-cut filter
    OnePole hp, dc, slew, tone; double g = 1, out = 0;
    void clear() override { hp.set(fs, 110); dc.set(fs, 15); slew.set(fs, 7500); for (auto* f : { &hp, &dc, &slew, &tone }) f->reset(); }
    void refresh() override { g = 6 * std::pow(90.0, v[0]); tone.set(fs, 700 * std::pow(16.0, v[1])); out = volume(v[2]) * .24; }
    double run(double x) override { const double y = slew.lp((hp.hp(x) + .3 * x) * g); return tone.lp(dc.hp(y / std::pow(1 + std::pow(std::abs(y), 3.5), 1 / 3.5))) * out; }
};
struct Fuzz final : PedalFx { // two cascaded clipping stages and a scooped tone blend
    OnePole hp, l1, l2, dc, lo, hi; double g = 1, out = 0;
    void clear() override { hp.set(fs, 60); l1.set(fs, 5200); l2.set(fs, 6200); dc.set(fs, 18); lo.set(fs, 420); hi.set(fs, 1300); for (auto* f : { &hp, &l1, &l2, &dc, &lo, &hi }) f->reset(); }
    void refresh() override { g = 8 * std::pow(45.0, v[0]); out = volume(v[2]) * .27; }
    double run(double x) override { const double a = l1.lp(std::tanh(hp.hp(x) * g)), b = dc.hp(l2.lp(std::tanh(a * 5 + .35) - .336)); return (lo.lp(b) * 1.5 * (1 - v[1]) + hi.hp(b) * 1.5 * v[1]) * out; }
};
struct Metal final : PedalFx { // tight pre-emphasis, stacked clipping, active EQ after it
    OnePole hp, dc, mid1; Biquad pre, low, mid, high, lp; double g = 1, out = 0;
    void clear() override { hp.set(fs, 170); dc.set(fs, 20); mid1.set(fs, 6000); pre.peak(fs, 950, .7, 8); low.peak(fs, 110, .8, 5); lp.pass(fs, 6800, .7, false); hp.reset(); dc.reset(); mid1.reset(); for (auto* f : { &pre, &low, &mid, &high, &lp }) f->reset(); }
    void refresh() override { g = 8 * std::pow(40.0, v[0]); mid.peak(fs, 680, .75, (v[1] - .5) * 28); high.shelf(fs, 2600, (v[2] - .5) * 22, true); out = volume(v[3]) * .2; }
    double run(double x) override { const double a = mid1.lp(std::tanh(pre.process(hp.hp(x)) * g)); return lp.process(high.process(mid.process(low.process(dc.hp(std::tanh(a * 3)))))) * out; }
};
struct Wah final : PedalFx { // picks open the filter; SENS at 0 leaves a parked wah that FREQ can automate
    Svf f; double env = 0, q = 3;
    void clear() override { env = 0; f.reset(); }
    void refresh() override { q = 1.6 + 6.5 * v[2]; f.set(fs, 320 * std::pow(8.5, clamp(v[0] * .8 + env * v[1] * 5, 0, 1)), q); }
    double run(double x) override { const double a = std::abs(x); env += (a - env) * (a > env ? 1 / (fs * .006) : 1 / (fs * .13)); f.process(x); return (f.bp * f.r * 1.9 * (.7 + .1 * q) + f.lp * .25); }
};
struct Octaver final : PedalFx { // analogue style: a flip-flop halves the note, a rectifier doubles it
    Biquad in, out1; OnePole up, dc, sm; double env = 0, st = 1, tgt = 1; bool hi = false;
    void clear() override { in.pass(fs, 260, .8, false); out1.pass(fs, 330, .7, false); up.set(fs, 300); dc.set(fs, 30); sm.set(fs, 1200); in.reset(); out1.reset(); up.reset(); dc.reset(); sm.reset(); env = 0; st = tgt = 1; hi = false; }
    double run(double x) override {
        const double y = in.process(x), a = std::abs(y); env += (a - env) * (a > env ? 1 / (fs * .002) : 1 / (fs * .06)); const double th = env * .25;
        if (! hi && y > th + 1e-7) { hi = true; tgt = -tgt; } else if (hi && y < -th) hi = false;
        const double sub = out1.process(y * sm.lp(tgt)) * 1.8, u = up.hp(dc.hp(std::abs(x))) * 1.6; return x * v[2] * 1.25 + sub * v[0] * 1.6 + u * v[1] * 1.6;
    }
};
struct PhaseCore { std::array<AllPass, 8> a; double fb = 0; void reset() { for (auto& s : a) s.z = 0; fb = 0; } double process(double x, int n, double regen) { double y = x + fb * regen; for (int i = 0; i < n; ++i) y = a[(size_t) i].process(y); fb = y; return y; } };
struct Phaser final : PedalFx {
    PhaseCore c; Lfo l; void clear() override { c.reset(); }
    void refresh() override { const double p = l.next(.06 * std::pow(110.0, v[0]) * 16, fs), t = 1 - std::abs(2 * p - 1), f = 260 * std::pow(9.0, .5 + (t - .5) * v[1]); for (int i = 0; i < 4; ++i) c.a[(size_t) i].set(fs, f); }
    double run(double x) override { return .72 * (x + c.process(x, 4, v[2] * .75)); }
};
struct Flanger final : PedalFx {
    DelayLine d; Lfo l; OnePole lp; double fb = 0;
    void allocate() override { d.prepare(int(fs * .02)); } void clear() override { std::fill(d.d.begin(), d.d.end(), 0.f); lp.set(fs, 9000); lp.reset(); fb = 0; }
    double run(double x) override { const double p = l.next(.05 * std::pow(100.0, v[0]), fs), t = 1 - std::abs(2 * p - 1), ms = .35 + (.3 + 6 * v[2] * v[2]) * (1 - v[1] * .93 * t); d.push(x + std::tanh(fb * v[3] * .88)); fb = lp.lp(d.read(ms * .001 * fs)); return .75 * (x + fb); }
};
struct Vibe final : PedalFx { // four unequal stages driven by a slow lamp
    std::array<AllPass, 4> a; Lfo l; double lamp = 0; void clear() override { for (auto& s : a) s.z = 0; lamp = .5; }
    void refresh() override { const double s = .5 + .5 * sine(l.next(.5 * std::pow(18.0, v[0]) * 16, fs)), on = s * s; lamp += (on - lamp) * (on > lamp ? 1 - std::exp(-16 / (fs * .018)) : 1 - std::exp(-16 / (fs * .06))); static const double b[] = { 95, 320, 780, 1900 }; const double m = std::pow(7.0, (lamp - .35) * v[1] * 1.3); for (int i = 0; i < 4; ++i) a[(size_t) i].set(fs, b[i] * m); }
    double run(double x) override { double y = x; for (auto& s : a) y = s.process(y); return (x * (1 - .5 * v[2]) + y * v[2]) * (1 - .22 * v[1] * v[2] * (1 - lamp)); }
};
struct Tremolo final : PedalFx {
    Lfo l; OnePole sm; void clear() override { sm.set(fs, 90); sm.z = 1; }
    double run(double x) override { const double w = 1 + 9 * v[2] * v[2], s = std::tanh(sine(l.next(.8 * std::pow(14.0, v[0]), fs)) * w) / std::tanh(w); return x * sm.lp(1 - v[1] * (.5 - .5 * s)) * (1 + .3 * v[1]); }
};
struct AnalogChorus final : PedalFx {
    DelayLine d; Lfo l; OnePole lp, hp; void allocate() override { d.prepare(int(fs * .03)); } void clear() override { std::fill(d.d.begin(), d.d.end(), 0.f); lp.set(fs, 5200); hp.set(fs, 90); lp.reset(); hp.reset(); }
    double run(double x) override { d.push(x); const double w = lp.lp(hp.hp(d.read((7.5 + sine(l.next(.12 * std::pow(45.0, v[0]), fs)) * (.2 + 3.2 * v[1])) * .001 * fs))); return x * (1 - .35 * v[2]) + w * v[2]; }
};
struct AnalogEcho final : PedalFx { // dark repeats that grind when pushed
    DelayLine d; Smooth t; OnePole l1, l2, hp; double fb = 0; AnalogEcho() { wetOnly = true; }
    void allocate() override { d.prepare(int(fs * .85)); } void clear() override { std::fill(d.d.begin(), d.d.end(), 0.f); t.prepare(fs, 120); l1.set(fs, 2600); l2.set(fs, 3400); hp.set(fs, 120); for (auto* f : { &l1, &l2, &hp }) f->reset(); fb = 0; }
    void refresh() override { t.set(40 * std::pow(20.0, v[0]) * .001 * fs); }
    double run(double x) override { d.push(std::tanh((x + fb * v[1] * 1.02) * 1.2) / 1.2); fb = hp.hp(l2.lp(l1.lp(d.read(t.next())))); return fb * v[2] * 1.3; }
};
struct Spring final : PedalFx { // two dispersive springs
    struct Coil { DelayLine d; std::array<std::array<float, 64>, 14> z {}; int w = 0, m = 5; OnePole damp, lo; double len = 1; double process(double x, double g) { double y = x + lo.hp(damp.lp(d.read(len))) * g; for (auto& s : z) { const double o = -.62 * y + s[(size_t) ((w - m) & 63)]; s[(size_t) w] = (float) (y + .62 * o); y = o; } w = (w + 1) & 63; d.push(y); return y; } } c[2];
    OnePole in; double g = 0; Spring() { wetOnly = true; }
    void allocate() override { for (auto& s : c) s.d.prepare(int(fs * .06)); }
    void clear() override { for (int i = 0; i < 2; ++i) { auto& s = c[i]; std::fill(s.d.d.begin(), s.d.d.end(), 0.f); for (auto& q : s.z) q.fill(0); s.w = 0; s.m = std::min(60, std::max(1, int(fs / 9000))); s.len = fs * (i ? .0413 : .0337); s.lo.set(fs, 130); s.lo.reset(); s.damp.reset(); } in.set(fs, 5000); in.reset(); }
    void refresh() override { g = .55 + .37 * v[0]; for (auto& s : c) s.damp.set(fs, 1500 * std::pow(4.0, v[1])); }
    double run(double x) override { const double y = in.lp(x) * .5; return (c[0].process(y, -g) + c[1].process(y, -g * .97)) * v[2] * 1.1; }
};
struct Shape final : PedalFx {
    Biquad l, m, h; double g = 1; void clear() override { l.reset(); m.reset(); h.reset(); }
    void refresh() override { l.shelf(fs, 160, (v[0] - .5) * 28, false); m.peak(fs, 750, .7, (v[1] - .5) * 28); h.shelf(fs, 2800, (v[2] - .5) * 28, true); g = dB((v[3] - .5) * 30); }
    double run(double x) override { return h.process(m.process(l.process(x))) * g; }
};

// ---------------------------------------------------------------- rack units
struct BusComp final : RackFx {
    double env = 0, red = 0; void clear() override { env = red = 0; }
    void run(double& l, double& r) override {
        const double p = .5 * (l * l + r * r); env += (p - env) / (fs * .004); const double lv = 10 * std::log10(env + 1e-10), th = -6 - 36 * v[0], ra = 1.4 * std::pow(9.0, v[1]), o = lv - th, kn = o <= -4 ? 0 : o >= 4 ? o : (o + 4) * (o + 4) / 16, want = kn * (1 - 1 / ra);
        red += (want - red) * (1 - std::exp(-1 / (fs * (want > red ? .0003 * std::pow(120.0, v[2]) : .04 * std::pow(20.0, v[3]))))); meter = red; const double g = 1 - v[5] + v[5] * dB(v[4] * 20 - red); l *= g; r *= g;
    }
};
struct MicroPitch final : RackFx {
    Shifter a, b; DelayLine da, db; OnePole lp[2]; void allocate() override { a.prepare(fs, 32); b.prepare(fs, 37); da.prepare(int(fs * .06)); db.prepare(int(fs * .06)); } void clear() override { for (auto* d : { &a.d, &b.d, &da, &db }) std::fill(d->d.begin(), d->d.end(), 0.f); for (auto& f : lp) { f.set(fs, 9000); f.reset(); } }
    void run(double& l, double& r) override { const double c = (2 + 22 * v[0]) / 1200, t = v[1] * 40; da.push(a.process(l, std::pow(2.0, c))); db.push(b.process(r, std::pow(2.0, -c))); const double wl = lp[0].lp(da.read((1 + t) * .001 * fs)), wr = lp[1].lp(db.read((1 + t * 1.27) * .001 * fs)), m = v[2]; l = l * (1 - .3 * m) + wl * m * .95; r = r * (1 - .3 * m) + wr * m * .95; }
};
struct Harmonizer final : RackFx { // set(0/1) in semitones
    Shifter a, b; OnePole lp[2]; double ra = 1, rb = 1; void allocate() override { a.prepare(fs, 46); b.prepare(fs, 41); } void clear() override { std::fill(a.d.d.begin(), a.d.d.end(), 0.f); std::fill(b.d.d.begin(), b.d.d.end(), 0.f); for (auto& f : lp) { f.set(fs, 7500); f.reset(); } }
    void refresh() override { ra = std::pow(2.0, k[0].t / 12); rb = std::pow(2.0, k[1].t / 12); }
    void run(double& l, double& r) override { const double x = .5 * (l + r), p = lp[0].lp(a.process(x, ra)) * v[2] * 1.5, q = lp[1].lp(b.process(x, rb)) * v[3] * 1.5, m = v[4], d = 1 - .4 * m; l = l * d + m * (p + .35 * q); r = r * d + m * (q + .35 * p); }
};
struct StereoPhaser final : RackFx {
    PhaseCore c[2]; Lfo l; void clear() override { c[0].reset(); c[1].reset(); }
    void refresh() override { const double p = l.next(.04 * std::pow(110.0, v[0]) * 16, fs); meter = p; for (int s = 0; s < 2; ++s) { const double f = 380 * std::pow(10.0, .5 * sine(p + s * .25) * v[1]); for (int i = 0; i < 8; ++i) c[s].a[(size_t) i].set(fs, f * (1 + .12 * i)); } }
    void run(double& a, double& b) override { const double m = v[3], g = v[2] * .7; a = a * (1 - .5 * m) + c[0].process(a, 8, g) * .5 * m; b = b * (1 - .5 * m) + c[1].process(b, 8, g) * .5 * m; a *= 1 + .35 * m; b *= 1 + .35 * m; }
};
struct AutoPan final : RackFx {
    Lfo l; OnePole s[2]; void clear() override { for (auto& q : s) { q.set(fs, 80); q.z = 1; } }
    void run(double& a, double& b) override { const double p = l.next(.08 * std::pow(110.0, v[0]), fs), w = 1 + 9 * v[2] * v[2], x = std::tanh(sine(p) * w) / std::tanh(w), d = v[1]; meter = x; const double gl = 1 - d * (.5 - .5 * x), gr = mode[0] == 0 ? 1 - d * (.5 + .5 * x) : gl; a *= s[0].lp(gl) * (1 + .25 * d); b *= s[1].lp(gr) * (1 + .25 * d); }
};
struct Rotary final : RackFx {
    DelayLine d; OnePole x1, x2, dc, lp; double ph = 0, pd = .3, sh = .8, sd = .7; void allocate() override { d.prepare(int(fs * .01)); } void clear() override { std::fill(d.d.begin(), d.d.end(), 0.f); x1.set(fs, 800); x2.set(fs, 800); dc.set(fs, 20); lp.set(fs, 6500); for (auto* f : { &x1, &x2, &dc, &lp }) f->reset(); }
    void refresh() override { sh += ((mode[0] ? 6.7 : .8) - sh) * (1 - std::exp(-16 / (fs * .55))); sd += ((mode[0] ? 5.8 : .68) - sd) * (1 - std::exp(-16 / (fs * 1.8))); }
    void run(double& l, double& r) override {
        const double g = 1 + 9 * v[0] * v[0], in = .5 * (l + r), x = dc.hp(std::tanh(in * g + .1 * v[0]) / std::sqrt(g)), lo = x2.lp(x1.lp(x)), hi = lp.lp(x - lo); d.push(hi); ph += sh / fs; if (ph >= 1) ph -= 1; pd += sd / fs; if (pd >= 1) pd -= 1; meter = ph;
        const double c = std::cos(2 * pi * ph), s = sine(ph), hl = d.read((1.2 + .42 * s) * .001 * fs) * (.68 + .32 * c), hr = d.read((1.2 - .42 * s) * .001 * fs) * (.68 - .32 * c), dl = lo * (.84 + .16 * sine(pd)), dr = lo * (.84 - .16 * sine(pd)), h = 2 * v[1], q = 2 - h, m = v[2]; l = l * (1 - m) + (hl * h * 1.25 + dl * q) * m; r = r * (1 - m) + (hr * h * 1.25 + dr * q) * m;
    }
};
struct TapeEcho final : RackFx {
    DelayLine d; Smooth t; OnePole hp, l1, l2, wl; Lfo w1, w2; double fb = 0, nz = 0; unsigned seed = 7; TapeEcho() { wetOnly = true; }
    void allocate() override { d.prepare(int(fs * 1.15)); } void clear() override { std::fill(d.d.begin(), d.d.end(), 0.f); t.prepare(fs, 160); hp.set(fs, 130); wl.set(fs, 3); for (auto* f : { &hp, &l1, &l2, &wl }) f->reset(); fb = 0; }
    void refresh() override { t.set(80 * std::pow(12.0, v[0]) * .001 * fs); l1.set(fs, 1500 * std::pow(5.0, v[3])); l2.set(fs, 2400 * std::pow(5.0, v[3])); seed = seed * 1664525u + 1013904223u; nz = seed / 4294967296.0 - .5; }
    void run(double& l, double& r) override {
        const double x = .5 * (l + r), wob = (sine(w1.next(.7, fs)) * .0011 + sine(w2.next(6.3, fs)) * .00012 + wl.lp(nz) * .01) * v[2] * v[2] * fs, T = t.next(); d.push(std::tanh((x + fb * v[1] * 1.03) * 1.3) / 1.3);
        const double h2 = d.read(std::max(4.0, T + wob)), h1 = mode[0] == 0 ? 0 : d.read(std::max(4.0, T * .5 + wob)), h3 = mode[0] == 2 ? d.read(std::max(4.0, T * .75 + wob)) : 0; const double sum = h2 + (mode[0] == 1 ? .8 * h1 : mode[0] == 2 ? .6 * h1 + .6 * h3 : 0);
        fb = l2.lp(l1.lp(hp.hp(mode[0] ? sum * .6 : sum))); const double m = v[4] * 1.3, sp = (h1 - h3) * .25; l = (fb + sp) * m; r = (fb - sp) * m; meter += .001 * (std::abs(fb) - meter);
    }
};
struct Shimmer final : RackFx {
    Reverb rv; Shifter up; OnePole a, b; double wet = 0; Shimmer() { wetOnly = true; }
    void allocate() override { rv.prepare(fs); up.prepare(fs, 85); } void clear() override { rv.prepare(fs); std::fill(up.d.d.begin(), up.d.d.end(), 0.f); a.set(fs, 5200); b.set(fs, 250); a.reset(); b.reset(); rv.preT.set(25); wet = 0; }
    void refresh() override { rv.set(1, .35 + .6 * v[0], v[2], .35); }
    void run(double& l, double& r) override { const double s = a.lp(up.process(std::tanh(.5 * (l + r) + wet * .16 * v[1]), 2)); double x = l * (1 - .4 * v[1]) + b.hp(s) * v[1] * 1.1, y = r * (1 - .4 * v[1]) + b.hp(s) * v[1] * 1.1; const double x0 = x, y0 = y; rv.process(x, y, 1); x -= x0; y -= y0; wet = .5 * (x + y); l = x * v[3]; r = y * v[3]; meter = rv.lvl; }
};
struct Enhancer final : RackFx { // the amp is mono, so WIDTH also builds a side signal from a short diffused copy
    Biquad lo[2]; OnePole hp[2], sh; DelayLine d, e; void allocate() override { d.prepare(int(fs * .03)); e.prepare(int(fs * .02)); } void clear() override { std::fill(d.d.begin(), d.d.end(), 0.f); std::fill(e.d.begin(), e.d.end(), 0.f); for (auto& f : lo) f.reset(); for (auto& f : hp) { f.set(fs, 3800); f.reset(); } sh.set(fs, 250); sh.reset(); }
    void refresh() override { for (auto& f : lo) f.peak(fs, 85, .7, v[0] * 9); }
    void run(double& l, double& r) override {
        l = lo[0].process(l); r = lo[1].process(r); for (auto* c : { &l, &r }) { const double h = hp[c == &r].hp(*c), q = h * 6 * v[1]; *c += (q / (1 + std::abs(q)) * .12 + h * .5) * v[1]; }
        const double m = .5 * (l + r), s = .5 * (l - r); d.push(m); const double x = d.read(.0113 * fs), z = e.read(.0071 * fs), y = z - .5 * x; e.push(x + .5 * y); const double w = v[2], side = s * 2 * w + sh.hp(y) * std::max(0.0, w - .5) * 1.1; l = m + side; r = m - side; meter = w;
    }
};
} // namespace dsp
