// Offline helper: renders a DI through every preset, checks for NaN / clipping / CPU, and takes UI screenshots.
//   RackTool check   (undo, A/B, state and EQ behaviour)
//   RackTool audio <di.wav> <outdir>      RackTool shot <out.png> <presetIndex> <width> <scale> [di.wav] [page] [id=value,...]
#include "../Source/Processor.h"
#include "../Source/Editor.h"
#include <ctime>
#include <iostream>
#include <map>
using namespace juce;
static AudioBuffer<float> readWav(const File& f, double& sr) { AudioFormatManager m; m.registerBasicFormats(); std::unique_ptr<AudioFormatReader> r(m.createReaderFor(f)); AudioBuffer<float> b(1, (int) r->lengthInSamples); r->read(&b, 0, b.getNumSamples(), 0, true, false); sr = r->sampleRate; return b; }
static void run(RackProcessor& p, const AudioBuffer<float>& di, AudioBuffer<float>& out, int block) { MidiBuffer mb; AudioBuffer<float> b(2, block); for (int i = 0; i < out.getNumSamples(); i += block) { b.clear(); for (int c = 0; c < 2; ++c) { const int n = jmin(block, di.getNumSamples() - i); if (n > 0) b.copyFrom(c, 0, di, 0, i, n); } p.processBlock(b, mb); for (int c = 0; c < 2; ++c) out.copyFrom(c, i, b, c, 0, jmin(block, out.getNumSamples() - i)); } }
// CPU time of the whole process in seconds. On Windows clock() is wall time.
#if JUCE_WINDOWS
 #define NOMINMAX
 #include <windows.h>
 #undef near // windows.h defines these as macros
 #undef far
static double cpuSeconds() { FILETIME a, b, k, u; GetProcessTimes(GetCurrentProcess(), &a, &b, &k, &u); const auto t = [](FILETIME f) { return (double) (((unsigned long long) f.dwHighDateTime << 32) | f.dwLowDateTime) * 1.0e-7; }; return t(k) + t(u); }
#else
static double cpuSeconds() { return (double) clock() / CLOCKS_PER_SEC; }
#endif
int main(int argc, char** argv) {
    ScopedJuceInitialiser_GUI gui; const String cmd(argc > 1 ? argv[1] : "");
    if (cmd == "audio") {
        double sr; const auto di = readWav(File(argv[2]), sr); const File dir(argv[3]); dir.createDirectory(); int i = 0; bool bad = false;
        for (auto& pr : factoryPresets()) {
            RackProcessor p; p.setNonRealtime(true); p.loadFactory(i); p.setPlayConfigDetails(2, 2, sr, 128); p.prepareToPlay(sr, 128); Thread::sleep(120); AudioBuffer<float> warm(1, (int) sr / 2), wo(2, (int) sr / 2); warm.clear(); run(p, warm, wo, 128); Thread::sleep(80); run(p, warm, wo, 128);
            AudioBuffer<float> out(2, di.getNumSamples() + (int) sr * 2); const auto t0 = Time::getMillisecondCounterHiRes(); run(p, di, out, 128); const double cpu = (Time::getMillisecondCounterHiRes() - t0) / 10 / (out.getNumSamples() / sr);
            bool finite = true; double e = 0; for (int c = 0; c < 2; ++c) for (int n = 0; n < out.getNumSamples(); ++n) { const float v = out.getSample(c, n); finite &= std::isfinite(v); if (n < di.getNumSamples()) e += v * v; }
            const float pk = out.getMagnitude(0, out.getNumSamples()); bad |= ! finite || pk > 1; std::cout << String(pr.name).paddedRight(' ', 22) << " rms " << String(10 * std::log10(e / 2 / di.getNumSamples()), 1) << " dB  peak " << String(Decibels::gainToDecibels(pk), 1) << "  noise " << String(Decibels::gainToDecibels(wo.getMagnitude(0, wo.getNumSamples())), 0) << "  cpu " << String(cpu, 1) << "%  lat " << p.getLatencySamples() << (finite ? "" : "  NaN!") << std::endl;
            const File f = dir.getChildFile(String(i).paddedLeft('0', 2) + " " + pr.name + ".wav"); f.deleteFile(); WavAudioFormat w; if (auto s = f.createOutputStream()) { std::unique_ptr<AudioFormatWriter> wr(w.createWriterFor(s.release(), sr, 2, 24, {}, 0)); wr->writeFromAudioSampleBuffer(out, 0, out.getNumSamples()); } ++i;
        } return bad;
    }
    if (cmd == "check") {
        int fails = 0; const auto ok = [&](bool c, const char* what) { std::cout << (c ? "ok    " : "FAIL  ") << what << std::endl; fails += ! c; };
        const auto val = [](RackProcessor& p, const char* id) { return p.apvts.getRawParameterValue(id)->load(); }; const auto near = [](double a, double b, double e = .02) { return std::abs(a - b) < e; };
        const auto turn = [](RackProcessor& p, const char* id, float v) { auto* q = p.apvts.getParameter(id); q->beginChangeGesture(); q->setValueNotifyingHost(q->convertTo0to1(v)); q->endChangeGesture(); };
        { RackProcessor p; ok(! p.canUndo() && ! p.canRedo(), "fresh instance has no history"); turn(p, "gain", 7); turn(p, "bass", 2); p.undo(); ok(near(val(p, "bass"), 4) && near(val(p, "gain"), 7), "undo reverts only the last knob"); p.undo(); ok(near(val(p, "gain"), 3.6) && ! p.canUndo(), "second undo"); p.redo(); p.redo(); ok(near(val(p, "gain"), 7) && near(val(p, "bass"), 2) && ! p.canRedo(), "redo");
          p.undo(); turn(p, "mid", 9); ok(! p.canRedo(), "a new change clears redo"); p.loadFactory(17); ok(val(p, "ampModel") == 5, "factory preset loads"); p.undo(); ok(val(p, "ampModel") == 0 && near(val(p, "gain"), 7) && near(val(p, "mid"), 9) && p.presetName() == "LA Clean '88", "one undo reverts a whole preset and its name");
          turn(p, "treble", 1); turn(p, "treble", 2); turn(p, "treble", 3); p.undo(); ok(near(val(p, "treble"), 6.6), "quick wheel steps fold into one"); turn(p, "tuner", 1); const bool r = p.canRedo(); ok(r, "the tuner is not an undo step"); }
        { RackProcessor p; turn(p, "gain", 8); p.selectSlot(1); ok(near(val(p, "gain"), 8) && ! p.canUndo(), "B starts as a copy of A with its own history"); p.loadFactory(18); turn(p, "eq3", 5); p.selectSlot(0); ok(near(val(p, "gain"), 8) && val(p, "ampModel") == 0 && near(val(p, "eq3"), 0), "back to A"); p.undo(); ok(near(val(p, "gain"), 3.6), "A keeps its history"); p.redo();
          MemoryBlock m; p.getStateInformation(m); RackProcessor q; q.setStateInformation(m.getData(), (int) m.getSize()); ok(near(val(q, "gain"), 8) && q.activeSlot() == 0, "session restores A"); q.selectSlot(1); ok(val(q, "ampModel") == 6 && near(val(q, "eq3"), 5) && q.presetName() == "Rectify Wall", "session restores B"); MemoryBlock m2; q.getStateInformation(m2); RackProcessor s; s.setStateInformation(m2.getData(), (int) m2.getSize()); ok(s.activeSlot() == 1 && val(s, "ampModel") == 6, "active slot is remembered"); q.copyToOtherSlot(); q.selectSlot(0); ok(val(q, "ampModel") == 6, "copy to the other slot"); }
        { RackProcessor p; turn(p, "eqOn", 1); turn(p, "eq1", 6); turn(p, "gain", 9); const auto f = File::createTempFile("srpreset"); f.replaceWithText("<SessionRack preset=\"Old\"><PARAM id=\"ampModel\" value=\"3\"/><PARAM id=\"gain\" value=\"5\"/></SessionRack>"); ok(p.loadPreset(f) && val(p, "ampModel") == 3 && near(val(p, "gain"), 5) && val(p, "eqOn") < .5f && near(val(p, "eq1"), 0), "a 2.0 tone opens with the EQ flat"); p.undo(); ok(near(val(p, "gain"), 9) && near(val(p, "eq1"), 6), "loading a user tone can be undone");
          f.replaceWithText("not xml"); ok(! p.loadPreset(f), "a broken file is refused"); f.deleteFile(); }
        for (double sr : { 44100.0, 96000.0 }) for (int band = 0; band < ::dsp::eqBands; ++band) { ::dsp::GraphicEq e; e.prepare(sr); for (int i = 0; i < ::dsp::eqBands; ++i) e.g[(size_t) i].set(i == band ? 6 : 0); double in = 0, o = 0; for (int n = 0; n < (int) sr; ++n) { double l = std::sin(2 * ::dsp::pi * ::dsp::eqFreq[band] * n / sr), r = l; const double d = l; e.process(l, r); if (n > (int) sr / 2) { in += d * d; o += l * l; } } if (! near(10 * std::log10(o / in), 6, .1)) ok(false, "EQ band gain"); }
        { RackProcessor p; std::unique_ptr<AudioProcessorEditor> e(p.createEditor()); std::function<Slider*(Component&)> find = [&](Component& c) -> Slider* { if (c.getTitle() == "EQ 80 Hz") return dynamic_cast<Slider*>(&c); for (auto* k : c.getChildren()) if (auto* r = find(*k)) return r; return nullptr; };
          auto* s = find(*e); ok(s != nullptr && near(s->getPositionOfValue(0) - s->getPositionOfValue(6), 96, 1), "EQ handles follow the mouse one to one"); }
        ok(true, "EQ bands measured at 44.1 and 96 kHz"); return fails;
    }
    if (cmd == "perf") { // tab clicks and UI cost, in a real window:  RackTool perf
        RackProcessor p; p.setPlayConfigDetails(2, 2, 48000, 256); p.prepareToPlay(48000, 256); int fails = 0;
        auto t0 = Time::getMillisecondCounterHiRes(); std::unique_ptr<AudioProcessorEditor> e(p.createEditor()); std::cout << "open editor " << String(Time::getMillisecondCounterHiRes() - t0, 0) << " ms" << std::endl;
        e->setSize(1260, 792); e->addToDesktop(0); e->setVisible(true); const auto pump = [](int ms) { MessageManager::getInstance()->runDispatchLoopUntil(ms); }; pump(400);
        auto* view = e->getChildComponent(0); const char* names[] = { "PEDALS", "AMP", "CAB", "EQ", "RACK FX" }; std::map<String, Button*> tabs; for (auto* c : view->getChildren()) if (auto* b = dynamic_cast<Button*>(c)) tabs[b->getName()] = b;
        AudioBuffer<float> b(2, 256); MidiBuffer mb; Random r(1);
        for (auto* from : names) { t0 = Time::getMillisecondCounterHiRes(); tabs[from]->onClick(); pump(30); const double sw = Time::getMillisecondCounterHiRes() - t0 - 30; pump(300); const auto c0 = cpuSeconds();
            for (int i = 0; i < 60; ++i) { for (int c = 0; c < 2; ++c) for (int n = 0; n < 256; ++n) b.setSample(c, n, (r.nextFloat() - .5f) * .3f * (float) (i % 20) / 20); p.processBlock(b, mb); pump(33); } const double cpu = 100.0 * (cpuSeconds() - c0) / 2.0;
            String blocked; for (auto* to : names) if (view->getComponentAt(tabs[to]->getBounds().getCentre()) != tabs[to]) blocked << to << " "; fails += blocked.isNotEmpty(); std::cout << String(from).paddedRight(' ', 8) << " switch " << String(jmax(0.0, sw), 0) << " ms, UI load " << String(cpu, 1) << "% of a core" << (blocked.isEmpty() ? String() : ", BLOCKED TABS: " + blocked) << std::endl; }
        return fails;
    }
    if (cmd == "shot") {
        RackProcessor p; p.loadFactory(String(argv[3]).getIntValue()); p.setPlayConfigDetails(2, 2, 48000, 256); p.prepareToPlay(48000, 256); double sr; if (argc > 6) { const auto di = readWav(File(argv[6]), sr); AudioBuffer<float> o(2, (int) sr * 2); run(p, di, o, 256); } if (argc > 7) p.apvts.state.setProperty("page", String(argv[7]).getIntValue(), nullptr); if (argc > 8) p.edit([&] { for (auto& kv : StringArray::fromTokens(argv[8], ",", "")) { auto* q = p.apvts.getParameter(kv.upToFirstOccurrenceOf("=", false, false)); q->setValueNotifyingHost(q->convertTo0to1(kv.fromFirstOccurrenceOf("=", false, false).getFloatValue())); } });
        std::unique_ptr<RackEditor> e(static_cast<RackEditor*>(p.createEditor())); const int w = String(argv[4]).getIntValue(); e->setSize(w, w * 880 / 1400); const auto t0 = Time::getMillisecondCounterHiRes(); for (int i = 0; i < 40; ++i) e->tick(); auto im = e->createComponentSnapshot(e->getLocalBounds(), true, String(argv[5]).getFloatValue()); const auto t1 = Time::getMillisecondCounterHiRes(); im = e->createComponentSnapshot(e->getLocalBounds(), true, String(argv[5]).getFloatValue()); std::cout << "first paint " << t1 - t0 << " ms, full repaint " << Time::getMillisecondCounterHiRes() - t1 << " ms\n"; File f(argv[2]); f.deleteFile(); if (auto s = f.createOutputStream()) PNGImageFormat().writeImageToStream(im, *s); return 0;
    }
    return 1;
}
