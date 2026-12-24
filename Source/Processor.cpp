#include "Processor.h"
#include "Editor.h"
#include "Layout.h"
using APVTS = juce::AudioProcessorValueTreeState;

const char* const RackProcessor::eqIds[dsp::eqBands] = { "eq1", "eq2", "eq3", "eq4", "eq5", "eq6", "eq7", "eq8" };
static const auto& eqIds = RackProcessor::eqIds;

static APVTS::ParameterLayout makeLayout() {
    APVTS::ParameterLayout l;
    auto knob = [&](const char* id, const char* name, float def) {
        l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { id, 1 }, name, juce::NormalisableRange<float>(0, 10, .01f), def,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) { return juce::String(v, 1); })));
    };
    auto unit = [&](const char* id, const char* name, float lo, float hi, float centre, float def, const char* suffix, int dec) {
        juce::NormalisableRange<float> r(lo, hi, dec ? .1f : 1.f); r.setSkewForCentre(centre); const juce::String sfx(suffix);
        l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { id, 1 }, name, r, def,
            juce::AudioParameterFloatAttributes().withLabel(sfx.trim()).withStringFromValueFunction([dec, sfx](float v, int) { return juce::String(v, dec) + sfx; })));
    };
    auto sw = [&](const char* id, const char* name, bool def) { l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { id, 1 }, name, def)); };
    auto choice = [&](const char* id, const char* name, juce::StringArray o, int def) { l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID { id, 1 }, name, o, def)); };
    unit("inGain", "Input", -24, 24, 0, 0, " dB", 1); unit("outGain", "Output", -24, 24, 0, 0, " dB", 1); sw("tuner", "Tuner", false);
    sw("gateOn", "Gate On", false); unit("gateThr", "Gate Threshold", -90, -30, -60, -66, " dB", 1);
    sw("compOn", "Comp On", true); knob("compSustain", "Comp Sustain", 4.6f); knob("compAttack", "Comp Attack", 4.5f); knob("compLevel", "Comp Level", 5);
    sw("boostOn", "Boost On", false); knob("boostGain", "Boost Gain", 3);
    sw("drvOn", "Drive On", false); knob("drvDrive", "Drive", 4); knob("drvTone", "Drive Spectrum", 5); knob("drvLevel", "Drive Level", 5);
    juce::StringArray ampNames, cabNames; for (auto& a : layout::amps) ampNames.add(a.name); for (auto& c : layout::cabs) cabNames.add(c.name); const juce::StringArray micNames { "Dynamic 57", "Ribbon 121", "Condenser 87", "Dynamic 421", "Condenser 184" };
    choice("ampModel", "Amp Model", ampNames, 0);
    knob("gain", "Amp Gain", 3.6f); knob("bass", "Amp Bass", 4); knob("mid", "Amp Middle", 4.6f); knob("treble", "Amp Treble", 6.6f); knob("presence", "Amp Presence", 5.4f); knob("master", "Amp Master", 4);
    sw("bright", "Amp Bright", true); sw("fat", "Amp Fat", false); knob("sag", "Power Sag", 2.5f); knob("tight", "Amp Tight", 5); knob("depth", "Amp Depth", 5); knob("harmonics", "Amp Harmonics", 4);
    sw("cabOn", "Cab On", true); choice("cabType", "Cabinet", cabNames, 1); choice("micType", "Mic A Type", micNames, 0);
    sw("micAOn", "Mic A On", true); knob("micPos", "Mic A Position", 4.2f); knob("micDist", "Mic A Distance", 1); unit("micLvl", "Mic A Level", -24, 12, -6, 0, " dB", 1); unit("micPan", "Mic A Pan", -100, 100, 0, 0, "", 0);
    sw("micBOn", "Mic B On", false); choice("micBType", "Mic B Type", micNames, 1); knob("micBPos", "Mic B Position", 5); knob("micBDist", "Mic B Distance", 1); unit("micBLvl", "Mic B Level", -24, 12, -6, 0, " dB", 1); unit("micBPan", "Mic B Pan", -100, 100, 0, 0, "", 0); sw("micBPhase", "Mic B Phase", false);
     knob("cabRoom", "Cab Room", 1.5f); sw("userIR", "User IR", false);
    unit("loCut", "Low Cut", 20, 400, 100, 80, " Hz", 0); unit("hiCut", "High Cut", 2000, 20000, 8000, 12000, " Hz", 0);
    sw("eqOn", "EQ On", false); for (int i = 0; i < dsp::eqBands; ++i) { const double f = dsp::eqFreq[i]; unit(eqIds[i], ("EQ " + (f < 1000 ? juce::String((int) f) + " Hz" : juce::String(f / 1000, f == 1250 ? 2 : f == 2500 ? 1 : 0) + " kHz")).toRawUTF8(), -12, 12, 0, 0, " dB", 1); }
    sw("choOn", "Chorus On", true); choice("choMode", "Chorus Mode", { "1", "2", "3", "4" }, 1); knob("choRate", "Chorus Rate", 3.4f); knob("choDepth", "Chorus Depth", 4.4f); knob("choMix", "Chorus Mix", 5);
    sw("dlyOn", "Delay On", true); sw("dlySync", "Delay Sync", false); unit("dlyTimeL", "Delay Time L", 10, 1500, 350, 380, " ms", 0); unit("dlyTimeR", "Delay Time R", 10, 1500, 350, 285, " ms", 0);
    knob("dlyFb", "Delay Feedback", 2.6f); knob("dlyMod", "Delay Mod", 2.4f); knob("dlyTone", "Delay Tone", 5); knob("dlyMix", "Delay Mix", 2.6f);
    sw("revOn", "Reverb On", true); choice("revType", "Reverb Type", { "Plate", "Hall", "Room" }, 0); unit("revPre", "Reverb Pre Delay", 0, 200, 50, 24, " ms", 0); knob("revDecay", "Reverb Decay", 5); knob("revLow", "Reverb Low Cut", 4.5f); knob("revTone", "Reverb Tone", 5.4f); knob("revMix", "Reverb Mix", 2.4f);
    // Everything that is not declared above comes from the device table.
    for (int rack = 0; rack < 2; ++rack) { juce::StringArray names { "Empty" }; const auto* list = rack ? layout::racks : layout::pedals; const int n = rack ? layout::numRacks : layout::numPedals;
        for (int d = 0; d < n; ++d) { const auto& dev = list[d]; const juce::String title(dev.name); names.add(title); if (d < 3) continue;
            sw(dev.on, (title + " On").toRawUTF8(), true);
            for (int i = 0; i < dev.numKnobs; ++i) { const auto& k = layout::fxKnobs[dev.knob + i]; const auto name = title + " " + k.label;
                if (k.unit == 's') l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { k.id, 1 }, name, juce::NormalisableRange<float>(-12, 12, 1), k.def, juce::AudioParameterFloatAttributes().withLabel("st").withStringFromValueFunction([](float v, int) { const int s = juce::roundToInt(v); return (s > 0 ? "+" : "") + juce::String(s) + " st"; })));
                else knob(k.id, name.toRawUTF8(), k.def); }
            for (int i = 1; i < dev.numButtons;) { const juce::String id(layout::fxButtons[dev.button + i].id); juce::StringArray o; for (; i < dev.numButtons && id == layout::fxButtons[dev.button + i].id; ++i) o.add(layout::fxButtons[dev.button + i].label); choice(id.toRawUTF8(), (title + " Mode").toRawUTF8(), o, 0); } }
        for (int i = 0; i < RackProcessor::chainSlots; ++i) choice(RackProcessor::slotId(rack, i).toRawUTF8(), ((rack ? "Rack Slot " : "Pedal Slot ") + juce::String(i + 1)).toRawUTF8(), names, i < 3 ? i + 1 : 0); }
    return l;
}

RackProcessor::RackProcessor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo()).withOutput("Output", juce::AudioChannelSet::stereo())),
      apvts(*this, nullptr, "SessionRack", makeLayout()) {
    for (auto* p : getParameters()) if (auto* q = dynamic_cast<juce::AudioProcessorParameterWithID*>(p)) raw[q->paramID.toStdString()] = apvts.getRawParameterValue(q->paramID);
    for (int rack = 0; rack < 2; ++rack) {
        for (int i = 0; i < chainSlots; ++i) slotRaw[rack][i] = apvts.getRawParameterValue(slotId(rack, i));
        for (int d = 0; d < (rack ? layout::numRacks : layout::numPedals); ++d) { const auto& dev = (rack ? layout::racks : layout::pedals)[d]; auto& k = rack ? unitKnobs[(size_t) d + 1] : pedalKnobs[(size_t) d + 1]; k.on = apvts.getRawParameterValue(dev.on); for (int i = 0; i < dev.numKnobs; ++i) k.knob[(size_t) i] = apvts.getRawParameterValue(layout::fxKnobs[dev.knob + i].id); if (dev.numButtons > 1) k.mode[0] = apvts.getRawParameterValue(layout::fxButtons[dev.button + 1].id); }
    }
    { using namespace dsp; units[4] = std::make_unique<BusComp>(); units[5] = std::make_unique<MicroPitch>(); units[6] = std::make_unique<Harmonizer>(); units[7] = std::make_unique<StereoPhaser>(); units[8] = std::make_unique<AutoPan>(); units[9] = std::make_unique<Rotary>(); units[10] = std::make_unique<TapeEcho>(); units[11] = std::make_unique<Shimmer>(); units[12] = std::make_unique<Enhancer>();
      for (auto& s : pedals) { s.fx[4] = std::make_unique<Distortion>(); s.fx[5] = std::make_unique<Fuzz>(); s.fx[6] = std::make_unique<Metal>(); s.fx[7] = std::make_unique<Wah>(); s.fx[8] = std::make_unique<Octaver>(); s.fx[9] = std::make_unique<Phaser>(); s.fx[10] = std::make_unique<Flanger>(); s.fx[11] = std::make_unique<Vibe>(); s.fx[12] = std::make_unique<Tremolo>(); s.fx[13] = std::make_unique<AnalogChorus>(); s.fx[14] = std::make_unique<AnalogEcho>(); s.fx[15] = std::make_unique<Spring>(); s.fx[16] = std::make_unique<Shape>(); } }
    static_assert(layout::numPedals == 16 && layout::numRacks == 12, "every device in Art/layout.py needs its DSP here");
    addListener(&gestures); startTimerHz(20);
}

bool RackProcessor::isBusesLayoutSupported(const BusesLayout& l) const {
    const auto i = l.getMainInputChannelSet(), o = l.getMainOutputChannelSet(); const auto m = juce::AudioChannelSet::mono(), s = juce::AudioChannelSet::stereo();
    return (i == m || i == s) && (o == s || (o == m && i == m));
}

void RackProcessor::prepareToPlay(double rate, int block) {
    fs = rate; block = juce::jmax(block, 16);
    const size_t order = fs > 100000 ? 1 : fs > 50000 ? 1 : 2; // 4x at 44.1/48k, 2x above
    os = std::make_unique<juce::dsp::Oversampling<float>>(1, order, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true);
    os->initProcessing((size_t) block); const double fo = fs * (double) (1 << order);
    gate.prepare(fs); pedals[0].prepare(fs); pedals[1].prepare(fo); for (int i = 4; i <= layout::numRacks; ++i) units[(size_t) i]->prepare(fs); for (int i = 1; i <= layout::numRacks; ++i) { unitOn[(size_t) i].prepare(fs, 18); unitIdle[(size_t) i] = false; } board = {}; rack = {}; adopt(false, wanted(false)); adopt(true, wanted(true)); amp.prepare(fo); eq.prepare(fs); chorus.prepare(fs); delay.prepare(fs); reverb.prepare(fs);
    for (int c = 0; c < 2; ++c) { lo[c].reset(); hi[c].reset(); } loFirst.reset(); outDcL.set(fs, 8); outDcR.set(fs, 8); outDcL.reset(); outDcR.reset();
    for (int i = 0; i < sCount; ++i) sm[(size_t) i].prepare(fs, i == sGate || i == sTuner ? 8 : 18);
    mono.setSize(1, block); hotBuf.assign((size_t) block << order, 0.0); wet.setSize(2, block);
    conv.prepare({ fs, (juce::uint32) block, 2 });
    refreshCab(true);
    setLatencySamples(juce::roundToInt(os->getLatencyInSamples()));
}

// ---- device chains
void RackProcessor::PedalSet::prepare(double f) { fs = f; comp.prepare(f); drive.prepare(f); for (auto& e : fx) if (e != nullptr) e->prepare(f); for (auto& s : on) s.prepare(f, 18); idle.fill(false); }
void RackProcessor::PedalSet::reset(int i) { if (i == 1) comp.prepare(fs); else if (i == 3) drive.prepare(fs); else if (fx[(size_t) i] != nullptr) fx[(size_t) i]->reset(); }
void RackProcessor::resetUnit(int i) { // no allocation: these only clear memory
    const auto wipe = [](dsp::DelayLine& d) { std::fill(d.d.begin(), d.d.end(), 0.f); };
    if (i == 1) { wipe(chorus.a); wipe(chorus.b); } else if (i == 2) { wipe(delay.a); wipe(delay.b); } else if (i == 3) { for (auto& l : reverb.line) wipe(l); for (auto& l : reverb.ap) wipe(l); wipe(reverb.pre); } else if (units[(size_t) i] != nullptr) units[(size_t) i]->reset();
}
RackProcessor::Chain RackProcessor::wanted(bool r) const {
    Chain c {}; int n = 0; for (auto* p : slotRaw[r]) { const int d = juce::roundToInt(p->load()); if (d > 0 && std::find(c.begin(), c.begin() + n, d) == c.begin() + n) c[(size_t) n++] = d; } return c;
}
void RackProcessor::adopt(bool r, const Chain& c) {
    auto& o = r ? rack : board; const auto old = o.now; const int oldSplit = o.split; o.now = c;
    if (r) { for (int d : c) if (d > 0 && std::find(old.begin(), old.end(), d) == old.end()) { resetUnit(d); unitOn[(size_t) d].prepare(fs, 18); } return; }
    static constexpr bool dirty[] = { false, false, true, true, true, true, true, false, true, false, false, false, false, false, false, false, false };
    o.split = 0; while (o.split < chainSlots && c[(size_t) o.split] > 0 && ! dirty[c[(size_t) o.split]]) ++o.split;
    for (int i = 0; i < chainSlots; ++i) if (const int d = c[(size_t) i]; d > 0) { const auto at = std::find(old.begin(), old.end(), d) - old.begin(); const bool hot = i >= o.split; if (at == chainSlots || (at >= oldSplit) != hot) { pedals[hot].reset(d); pedals[hot].on[(size_t) d].prepare(pedals[hot].fs, 18); } }
}
std::vector<int> RackProcessor::chain(bool r) const { std::vector<int> v; for (int d : wanted(r)) if (d > 0) v.push_back(d); return v; }
void RackProcessor::setChain(bool r, const std::vector<int>& v) { for (int i = 0; i < chainSlots; ++i) { auto* p = apvts.getParameter(slotId(r, i)); const float x = p->convertTo0to1(i < (int) v.size() ? (float) v[(size_t) i] : 0.f); if (! juce::exactlyEqual(p->getValue(), x)) p->setValueNotifyingHost(x); } }

template <typename T> void RackProcessor::runPedals(T* x, int n, PedalSet& set, int from, int to, double& gr) {
    for (int s = from; s < to; ++s) {
        const int d = board.now[(size_t) s]; if (d == 0) break; const auto i = (size_t) d; auto& on = set.on[i]; const auto& k = pedalKnobs[i]; const auto kn = [&k](int j) { return k.knob[(size_t) j]->load() * .1; };
        on.set(k.on->load() > .5f ? 1 : 0); const bool trails = set.fx[i] != nullptr && set.fx[i]->wetOnly;
        if (! trails && on.t < .5 && on.y < 1e-6) { set.idle[i] = true; continue; }
        if (set.idle[i]) { set.idle[i] = false; set.reset(d); }
        if (d == 1) { const double cs = kn(0), ca = kn(1), cl = kn(2); for (int j = 0; j < n; ++j) { const double v = x[j], c = on.next(), y = set.comp.process(v, cs, ca, cl); x[j] = (T) (v + c * (y - v)); gr = std::max(gr, c * set.comp.gr); } }
        else if (d == 2) { const double g = dsp::dB(k.knob[0]->load() * 1.8); for (int j = 0; j < n; ++j) x[j] = (T) (x[j] * (1 + on.next() * (g - 1))); }
        else if (d == 3) { set.drive.tone(kn(1)); const double dd = kn(0), dl = kn(2); for (int j = 0; j < n; ++j) { const double v = x[j], c = on.next(), y = set.drive.process(v, dd, dl); x[j] = (T) (v + c * (y - v)); } }
        else { auto& e = *set.fx[i]; for (int j = 0; j < 6; ++j) if (k.knob[(size_t) j] != nullptr) e.set(j, kn(j));
            if (trails) for (int j = 0; j < n; ++j) { const double v = x[j]; x[j] = (T) (v + e.process(v * on.next())); }
            else for (int j = 0; j < n; ++j) { const double v = x[j], c = on.next(), y = e.process(v); x[j] = (T) (v + c * (y - v)); } }
    }
}

const std::vector<RackProcessor::Division>& RackProcessor::divisions() {
    static const std::vector<Division> d { { "1/32", .125 }, { "1/16T", 1. / 6 }, { "1/16", .25 }, { "1/8T", 1. / 3 }, { "1/16D", .375 }, { "1/8", .5 }, { "1/4T", 2. / 3 }, { "1/8D", .75 }, { "1/4", 1 }, { "1/2T", 4. / 3 }, { "1/4D", 1.5 }, { "1/2", 2 }, { "1/2D", 3 }, { "1/1", 4 } };
    return d;
}
int RackProcessor::nearestDivision(double ms, double bpm) {
    int best = 0; double e = 1e9; const auto& d = divisions();
    for (int i = 0; i < (int) d.size(); ++i) { const double t = d[(size_t) i].beats * 60000 / bpm; if (t > 2000) continue; const double q = std::abs(std::log(ms / t)); if (q < e) { e = q; best = i; } }
    return best;
}

void RackProcessor::processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer&) {
    juce::ScopedNoDenormals nd; const int total = buf.getNumSamples(); if (total == 0 || os == nullptr) return;
    if (isNonRealtime()) refreshCab(false);
    double bpm = tapBpm; if (auto* ph = getPlayHead()) if (auto p = ph->getPosition()) if (auto b = p->getBpm()) if (*b > 20) bpm = *b; tele.bpm = bpm;

    dsp::AmpParams ap; ap.model = (int) get("ampModel"); ap.tight = get("tight") * .1; ap.depth = get("depth") * .1; ap.harm = get("harmonics") * .1; ap.gain = get("gain") * .1; ap.bass = get("bass") * .1; ap.mid = get("mid") * .1; ap.treble = get("treble") * .1; ap.presence = get("presence") * .1; ap.master = get("master") * .1; ap.sag = get("sag") * .1; ap.bright = get("bright") > .5f; ap.fat = get("fat") > .5f;
    amp.set(ap);
    for (int r = 0; r < 2; ++r) { auto& o = r ? rack : board; const auto w = wanted(r); if (w != o.now && o.duck < .002) adopt(r, w); }
    const double duckB = wanted(false) == board.now ? 1 : 0, duckR = wanted(true) == rack.now ? 1 : 0, duckStep = 1 / (fs * .004); const auto glide = [duckStep](double& d, double t) { d += juce::jlimit(-duckStep, duckStep, t - d); return d; };
    for (int c = 0; c < 2; ++c) { lo[c].pass(fs, get("loCut"), .707, true); hi[c].pass(fs, get("hiCut"), .707, false); }
    const auto s = [this](S i, double v) { sm[(size_t) i].set(v); }; const auto on = [this](const char* id) { return get(id) > .5f ? 1.0 : 0.0; };
    s(sIn, dsp::dB(get("inGain"))); s(sOut, dsp::dB(get("outGain"))); s(sGate, on("gateOn")); s(sCab, on("cabOn"));
    s(sEq, on("eqOn")); for (int i = 0; i < dsp::eqBands; ++i) eq.g[(size_t) i].set(get(eqIds[i]));
    s(sChoMix, get("choMix") * .1); s(sDlyMix, std::pow(get("dlyMix") * .1, 1.3)); s(sFb, get("dlyFb") * .095); s(sRev, on("revOn") * std::pow(get("revMix") * .1, 1.4) * 1.3); s(sTuner, on("tuner"));
    double tl = get("dlyTimeL"), tr = get("dlyTimeR");
    if (get("dlySync") > .5f) { tl = divisions()[(size_t) nearestDivision(tl, bpm)].beats * 60000 / bpm; tr = divisions()[(size_t) nearestDivision(tr, bpm)].beats * 60000 / bpm; }
    delay.tL.set(std::min(tl, 2000.0)); delay.tR.set(std::min(tr, 2000.0)); delay.tone(get("dlyTone") * .1); reverb.preT.set(get("revPre")); reverb.set((int) get("revType"), get("revDecay") * .1, get("revTone") * .1, get("revLow") * .1);
    const double thr = get("gateThr");
    for (int d : rack.now) if (d > 0) { const auto& k = unitKnobs[(size_t) d]; unitOn[(size_t) d].set(k.on->load() > .5f ? 1 : 0); if (d > 3) { auto& u = *units[(size_t) d]; for (int j = 0; j < 6; ++j) if (k.knob[(size_t) j] != nullptr) u.set(j, d == 6 && j < 2 ? k.knob[(size_t) j]->load() : k.knob[(size_t) j]->load() * .1); if (k.mode[0] != nullptr) u.mode[0] = juce::roundToInt(k.mode[0]->load()); } }
    const int cm = (int) get("choMode"); const double cr = get("choRate") * .1, cd = get("choDepth") * .1, dm = get("dlyMod") * .1;

    const int nin = getMainBusNumInputChannels(), nout = getMainBusNumOutputChannels(), maxB = mono.getNumSamples(); float pin = 0, pout = 0; double gr = 0;
    for (int off = 0; off < total; off += maxB) {
        const int n = juce::jmin(maxB, total - off); float* x = mono.getWritePointer(0);
        const float* i0 = buf.getReadPointer(0, off); const float* i1 = nin > 1 ? buf.getReadPointer(1, off) : i0;
        double* hot = hotBuf.data(); int w = tele.pos.load(std::memory_order_relaxed), wp = tele.postPos.load(std::memory_order_relaxed);
        for (int i = 0; i < n; ++i) {
            double v = .5 * (i0[i] + i1[i]) * sm[sIn].next(); if (! std::isfinite(v)) v = 0; pin = std::max(pin, (float) std::abs(v));
            tele.ring[(size_t) w].store((float) v, std::memory_order_relaxed); w = (w + 1) & 8191;
            const double gt = sm[sGate].next(), gated = gate.process(v, thr); v += gt * (gated - v);
            hot[i] = v;
        }
        tele.pos.store(w, std::memory_order_release);
        runPedals(hot, n, pedals[0], 0, board.split, gr); if (board.duck < 1 || duckB < 1) for (int i = 0; i < n; ++i) hot[i] *= glide(board.duck, duckB); for (int i = 0; i < n; ++i) x[i] = (float) hot[i];
        juce::dsp::AudioBlock<float> block(mono.getArrayOfWritePointers(), 1, (size_t) n);
        auto up = os->processSamplesUp(block); float* u = up.getChannelPointer(0);
        const int nu = (int) up.getNumSamples(); for (int i = 0; i < nu; ++i) hot[i] = u[i];
        runPedals(hot, nu, pedals[1], board.split, chainSlots, gr); for (int i = 0; i < nu; ++i) u[i] = (float) amp.process(hot[i]);
        os->processSamplesDown(block);
        for (int c = 0; c < 2; ++c) wet.copyFrom(c, 0, mono, 0, 0, n); juce::dsp::AudioBlock<float> wb(wet.getArrayOfWritePointers(), 2, (size_t) n); conv.process(juce::dsp::ProcessContextReplacing<float>(wb));
        const float *wl = wet.getReadPointer(0), *wr = wet.getReadPointer(1); float* o0 = buf.getWritePointer(0, off); float* o1 = nout > 1 ? buf.getWritePointer(1, off) : nullptr;
        for (int i = 0; i < n; ++i) {
            const double c = sm[sCab].next(), fl = hi[0].process(lo[0].process(wl[i])), fr = hi[1].process(lo[1].process(wr[i])); double L = x[i] + c * (fl - x[i]), R = x[i] + c * (fr - x[i]);
            const double e = sm[sEq].next(); if (e > 1e-6) { double el = L, er = R; eq.process(el, er); L += e * (el - L); R += e * (er - R); } else if (! eq.stale) eq.reset();
            tele.post[(size_t) wp].store((float) (.5 * (L + R)), std::memory_order_relaxed); wp = (wp + 1) & 8191;
            if (rack.duck < 1 || duckR < 1) glide(rack.duck, duckR);
            const double cm0 = sm[sChoMix].next(), fb0 = sm[sFb].next(), dm0 = sm[sDlyMix].next(), rv0 = sm[sRev].next(), dryL = L, dryR = R;
            for (int d : rack.now) { if (d == 0) break; auto& o = unitOn[(size_t) d]; const double c1 = o.next();
                if (d == 1) { if (c1 > 1e-6) chorus.process(L, R, cm, cr, cd, c1 * cm0); }
                else if (d == 2) { double dL = L * c1, dR = R * c1; const double sL = dL, sR = dR; delay.process(dL, dR, fb0, dm, dm0); L += dL - sL; R += dR - sR; }
                else if (d == 3) reverb.process(L, R, rv0);
                else { auto& u = *units[(size_t) d]; if (u.wetOnly) { double a = L * c1, b = R * c1; u.process(a, b); L += a; R += b; } else if (c1 > 1e-6) { if (unitIdle[(size_t) d]) { u.reset(); unitIdle[(size_t) d] = false; } double a = L, b = R; u.process(a, b); L += c1 * (a - L); R += c1 * (b - R); } else unitIdle[(size_t) d] = true; } }
            if (rack.duck < 1) { L = dryL + rack.duck * (L - dryL); R = dryR + rack.duck * (R - dryR); }
            const double g = sm[sOut].next() * (1 - sm[sTuner].next()); L = outDcL.hp(L) * g; R = outDcR.hp(R) * g;
            // soft ceiling: untouched below -1.4 dBFS, never above 0
            auto ceil = [](double v) { const double a = std::abs(v), t = .85; return a <= t ? v : std::copysign(t + (1 - t) * std::tanh((a - t) / (1 - t)), v); }; L = ceil(L); R = ceil(R);
            if (o1) { o0[i] = (float) L; o1[i] = (float) R; } else o0[i] = (float) (.5 * (L + R)); pout = std::max(pout, (float) std::max(std::abs(L), std::abs(R)));
        }
        tele.postPos.store(wp, std::memory_order_release);
    }
    for (int c = nout; c < buf.getNumChannels(); ++c) buf.clear(c, 0, total);
    auto hold = [total, this](std::atomic<float>& a, float v) { a = std::max(v, a.load() * (float) std::exp(-total / (fs * .25))); };
    hold(tele.in, pin); hold(tele.out, pout); hold(tele.gr, (float) gr); hold(tele.dly, (float) delay.lvl); hold(tele.rev, (float) reverb.lvl); tele.heat = (float) amp.heat; tele.lfo = (float) chorus.lfo; for (int d : rack.now) if (d > 3) tele.unit[(size_t) d] = (float) units[(size_t) d]->meter;
}

void RackProcessor::applyIR(const std::vector<float>& l, const std::vector<float>& r, double sr) {
    juce::AudioBuffer<float> b(2, (int) l.size()); b.copyFrom(0, 0, l.data(), (int) l.size()); b.copyFrom(1, 0, r.data(), (int) r.size());
    conv.loadImpulseResponse(std::move(b), sr, juce::dsp::Convolution::Stereo::yes, juce::dsp::Convolution::Trim::no, juce::dsp::Convolution::Normalise::no);
}
void RackProcessor::refreshCab(bool force) {
    const juce::ScopedLock sl(irLock);
    if (! cabLoaded && ! force) return; // not prepared yet
    const bool user = get("userIR") > .5f && ! userIr.empty();
    dsp::CabSpec s; s.cab = (int) get("cabType"); s.room = get("cabRoom") * .1;
    s.mic[0] = { get("micAOn") > .5f, (int) get("micType"), get("micPos") * .1, get("micDist") * .1, get("micLvl"), get("micPan") * .01, false };
    s.mic[1] = { get("micBOn") > .5f, (int) get("micBType"), get("micBPos") * .1, get("micBDist") * .1, get("micBLvl"), get("micBPan") * .01, get("micBPhase") > .5f };
    if (! force && loadedKind == (int) user && (user ? loadedPath == userIrPath : s == loadedCab)) return;
    if (user) applyIR(userIr, userIr, userIrRate); else { const auto h = dsp::makeCab(s, fs); applyIR(h[0], h[1], fs); }
    loadedKind = user; loadedCab = s; loadedPath = userIrPath; cabLoaded = true;
}
bool RackProcessor::loadUserIR(const juce::File& f) {
    juce::AudioFormatManager m; m.registerBasicFormats(); std::unique_ptr<juce::AudioFormatReader> r(m.createReaderFor(f)); if (r == nullptr || r->lengthInSamples < 8) return false;
    const int n = (int) juce::jmin((double) r->lengthInSamples, r->sampleRate * .5); juce::AudioBuffer<float> b((int) r->numChannels, n); r->read(&b, 0, n, 0, true, true);
    double e = 0; const float* d = b.getReadPointer(0); for (int i = 0; i < n; ++i) e += d[i] * d[i]; if (e < 1e-12) return false; b.applyGain((float) (.9 / std::sqrt(e)));
    { const juce::ScopedLock sl(irLock); userIr.assign(d, d + n); userIrRate = r->sampleRate; userIrPath = f.getFullPathName(); }
    apvts.state.setProperty("irPath", f.getFullPathName(), nullptr); return true;
}
juce::String RackProcessor::irName() const { const juce::ScopedLock sl(irLock); return userIr.empty() ? juce::String() : juce::File(userIrPath).getFileNameWithoutExtension(); }
void RackProcessor::setTapTempo(double ms) {
    tapBpm = juce::jlimit(30.0, 300.0, 60000 / ms);
    auto put = [this](const char* id, double v) { auto* p = apvts.getParameter(id); p->beginChangeGesture(); p->setValueNotifyingHost(p->convertTo0to1((float) v)); p->endChangeGesture(); };
    edit([&] { put("dlyTimeL", ms); put("dlyTimeR", ms * .75); });
}

void RackProcessor::loadFactory(int index) {
    beginEdit();
    const auto& all = factoryPresets(); const auto& p = all[(size_t) juce::jlimit(0, (int) all.size() - 1, index)];
    for (auto* q : getParameters()) if (auto* r = dynamic_cast<juce::RangedAudioParameter*>(q)) {
        if (r->paramID == "inGain" || r->paramID == "outGain" || r->paramID == "tuner" || r->paramID == "userIR" || r->paramID == "gateThr" || r->paramID == "gateOn") continue; // stay as the player set them
        float v = r->getDefaultValue(); for (auto& kv : p.v) if (r->paramID == kv.first) v = r->convertTo0to1(kv.second);
        r->setValueNotifyingHost(v);
    }
    apvts.state.setProperty("preset", p.name, nullptr); endEdit();
}
void RackProcessor::stepPreset(int delta) {
    juce::StringArray names; for (auto& p : factoryPresets()) names.add(p.name); const int nf = names.size(); const auto files = userPresets(); for (auto& f : files) names.add(f.getFileNameWithoutExtension());
    int i = names.indexOf(presetName()); i = i < 0 ? 0 : (i + delta + names.size()) % names.size(); if (i < nf) loadFactory(i); else loadPreset(files[i - nf]);
}
juce::File RackProcessor::presetFolder() { return juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("Session Rack Presets"); }
juce::Array<juce::File> RackProcessor::userPresets() { auto a = presetFolder().findChildFiles(juce::File::findFiles, false, "*.srpreset"); a.sort(); return a; }
bool RackProcessor::savePreset(const juce::File& f) { f.getParentDirectory().createDirectory(); apvts.state.setProperty("preset", f.getFileNameWithoutExtension(), nullptr); if (auto x = apvts.copyState().createXml()) return x->writeTo(f); return false; }
bool RackProcessor::loadPreset(const juce::File& f) {
    auto x = juce::parseXML(f); if (x == nullptr || ! x->hasTagName(apvts.state.getType())) return false;
    for (auto* view : { "page", "width" }) if (apvts.state.hasProperty(view)) x->setAttribute(view, apvts.state[view].toString()); // a tone should not move the window
    edit([&] { applyState(*x); apvts.state.setProperty("preset", f.getFileNameWithoutExtension(), nullptr); }); return true;
}
void RackProcessor::getStateInformation(juce::MemoryBlock& m) {
    auto x = apvts.copyState().createXml(); if (x == nullptr) return;
    Snapshot o; int active; { const juce::ScopedLock sl(toneLock); o = slots[1 - slot]; active = slot; }
    if (o.valid) { // the tone waiting in the other A/B slot
        auto* e = x->createNewChildElement("OTHER_SLOT"); e->setAttribute("active", active); e->setAttribute("preset", o.preset); e->setAttribute("irPath", o.ir); const auto& ps = getParameters();
        for (int i = 0; i < ps.size(); ++i) if (auto* q = dynamic_cast<juce::RangedAudioParameter*>(ps[i])) { auto* c = e->createNewChildElement("P"); c->setAttribute("id", q->paramID); c->setAttribute("value", q->convertFrom0to1(o.values[(size_t) i])); }
    }
    copyXmlToBinary(*x, m);
}
// 1.0 had three channels instead of amp models: map them onto the closest amp.
void RackProcessor::migrate(juce::XmlElement& x) const {
    if (x.getChildByAttribute("id", "ampModel") != nullptr) return;
    if (auto* c = x.getChildByAttribute("id", "channel")) { const int old = juce::roundToInt(c->getDoubleAttribute("value")); auto* n = x.createNewChildElement(c->getTagName()); n->setAttribute("id", "ampModel"); n->setAttribute("value", old == 0 ? 0 : old == 1 ? 3 : 5); }
}
bool RackProcessor::applyState(juce::XmlElement& x) {
    if (! x.hasTagName(apvts.state.getType())) return false;
    migrate(x);
    // JUCE leaves a parameter alone when the file does not mention it, so tones from older versions would inherit whatever is dialled in now.
    for (auto* q : getParameters()) if (auto* r = dynamic_cast<juce::RangedAudioParameter*>(q)) if (x.getChildByAttribute("id", r->paramID) == nullptr) { auto* c = x.createNewChildElement("PARAM"); c->setAttribute("id", r->paramID); c->setAttribute("value", r->convertFrom0to1(r->getDefaultValue())); }
    apvts.replaceState(juce::ValueTree::fromXml(x)); setIr(apvts.state.getProperty("irPath").toString()); return true;
}
void RackProcessor::setStateInformation(const void* d, int n) {
    auto x = getXmlFromBinary(d, n); if (x == nullptr || ! x->hasTagName(apvts.state.getType())) return;
    Snapshot other; int active = 0;
    if (auto* e = x->getChildByName("OTHER_SLOT")) {
        active = juce::jlimit(0, 1, e->getIntAttribute("active")); other.preset = e->getStringAttribute("preset"); other.ir = e->getStringAttribute("irPath"); other.valid = true;
        for (auto* q : getParameters()) { auto* r = dynamic_cast<juce::RangedAudioParameter*>(q); auto* c = r != nullptr ? e->getChildByAttribute("id", r->paramID) : nullptr; other.values.push_back(c != nullptr ? r->convertTo0to1((float) c->getDoubleAttribute("value")) : q->getDefaultValue()); }
        x->removeChildElement(e, true);
    }
    applyState(*x); const juce::ScopedLock sl(toneLock); slot = active; slots[1 - slot] = other; resetHistory();
}

// ---- undo and A/B compare (message thread)
RackProcessor::Snapshot RackProcessor::take() const { Snapshot s; for (auto* p : getParameters()) s.values.push_back(p->getValue()); s.preset = presetName(); s.ir = apvts.state.getProperty("irPath").toString(); s.valid = true; return s; }
void RackProcessor::setIr(const juce::String& path) {
    if (path == irPath()) return;
    if (path.isNotEmpty() && juce::File::isAbsolutePath(path)) loadUserIR(juce::File(path));
}
void RackProcessor::apply(const Snapshot& s) {
    const auto& ps = getParameters(); const int tuner = apvts.getParameter("tuner")->getParameterIndex();
    for (int i = 0; i < ps.size(); ++i) if (i != tuner && ! juce::exactlyEqual(ps[i]->getValue(), s.values[(size_t) i])) ps[i]->setValueNotifyingHost(s.values[(size_t) i]);
    apvts.state.setProperty("preset", s.preset, nullptr); setIr(s.ir);
}
void RackProcessor::beginEdit() { if (depth++ == 0) before = take(); }
void RackProcessor::endEdit() {
    if (depth == 0 || --depth > 0) return;
    const auto now = take(); Edit e; e.preset[0] = before.preset; e.preset[1] = now.preset; e.ir[0] = before.ir; e.ir[1] = now.ir; e.time = juce::Time::getMillisecondCounter();
    const int tuner = apvts.getParameter("tuner")->getParameterIndex();
    for (int i = 0; i < (int) now.values.size(); ++i) if (i != tuner && ! juce::exactlyEqual(before.values[(size_t) i], now.values[(size_t) i])) e.params.emplace_back(i, before.values[(size_t) i], now.values[(size_t) i]);
    if (e.params.empty() && e.preset[0] == e.preset[1] && e.ir[0] == e.ir[1]) return;
    const juce::ScopedLock sl(toneLock); auto& h = history[slot]; h.redo.clear();
    // Wheel clicks on one knob arrive as separate gestures: fold them into one step.
    if (! h.undo.empty() && e.params.size() == 1 && e.preset[0] == e.preset[1] && e.ir[0] == e.ir[1]) {
        auto& l = h.undo.back(); if (l.params.size() == 1 && l.preset[0] == l.preset[1] && l.ir[0] == l.ir[1] && std::get<0>(l.params[0]) == std::get<0>(e.params[0]) && e.time - l.time < 500) { std::get<2>(l.params[0]) = std::get<2>(e.params[0]); l.time = e.time; return; }
    }
    h.undo.push_back(std::move(e)); if (h.undo.size() > 100) h.undo.erase(h.undo.begin());
}
void RackProcessor::edit(const std::function<void()>& f) { beginEdit(); f(); endEdit(); }
void RackProcessor::travel(bool forward) {
    if (depth > 0) return; Edit e;
    { const juce::ScopedLock sl(toneLock); auto& h = history[slot]; auto &from = forward ? h.redo : h.undo, &to = forward ? h.undo : h.redo; if (from.empty()) return; e = std::move(from.back()); from.pop_back(); e.time = 0; to.push_back(e); }
    const auto& ps = getParameters();
    for (auto& [i, a, b] : e.params) ps[i]->setValueNotifyingHost(forward ? b : a);
    apvts.state.setProperty("preset", e.preset[forward], nullptr); setIr(e.ir[forward]);
}
void RackProcessor::selectSlot(int s) {
    if (s == slot || depth > 0) return;
    const auto now = take(); Snapshot next; { const juce::ScopedLock sl(toneLock); slots[slot] = now; slot = s; next = slots[slot]; } if (next.valid) apply(next); // an empty slot starts as a copy of the current tone
}
void RackProcessor::copyToOtherSlot() { const auto now = take(); const juce::ScopedLock sl(toneLock); slots[1 - slot] = now; history[1 - slot] = {}; }
void RackProcessor::resetHistory() { history[0] = history[1] = {}; depth = 0; }

juce::AudioProcessorEditor* RackProcessor::createEditor() { closeGestures(); return new RackEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new RackProcessor(); }
