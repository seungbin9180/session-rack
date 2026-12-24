// Offline helper: renders a DI through every preset, checks for NaN / clipping / CPU, and takes UI screenshots.
//   RackTool audio <di.wav> <outdir>      RackTool shot <out.png> <presetIndex> <width> <scale> [di.wav]
#include "../Source/Processor.h"
#include "../Source/Editor.h"
#include <iostream>
using namespace juce;
static AudioBuffer<float> readWav(const File& f, double& sr) { AudioFormatManager m; m.registerBasicFormats(); std::unique_ptr<AudioFormatReader> r(m.createReaderFor(f)); AudioBuffer<float> b(1, (int) r->lengthInSamples); r->read(&b, 0, b.getNumSamples(), 0, true, false); sr = r->sampleRate; return b; }
static void run(RackProcessor& p, const AudioBuffer<float>& di, AudioBuffer<float>& out, int block) { MidiBuffer mb; AudioBuffer<float> b(2, block); for (int i = 0; i < out.getNumSamples(); i += block) { b.clear(); for (int c = 0; c < 2; ++c) { const int n = jmin(block, di.getNumSamples() - i); if (n > 0) b.copyFrom(c, 0, di, 0, i, n); } p.processBlock(b, mb); for (int c = 0; c < 2; ++c) out.copyFrom(c, i, b, c, 0, jmin(block, out.getNumSamples() - i)); } }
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
    if (cmd == "shot") {
        RackProcessor p; p.loadFactory(String(argv[3]).getIntValue()); p.setPlayConfigDetails(2, 2, 48000, 256); p.prepareToPlay(48000, 256); double sr; if (argc > 6) { const auto di = readWav(File(argv[6]), sr); AudioBuffer<float> o(2, (int) sr * 2); run(p, di, o, 256); } if (argc > 7) p.apvts.state.setProperty("page", String(argv[7]).getIntValue(), nullptr); if (argc > 8) p.apvts.getParameter("tuner")->setValueNotifyingHost(1);
        std::unique_ptr<RackEditor> e(static_cast<RackEditor*>(p.createEditor())); const int w = String(argv[4]).getIntValue(); e->setSize(w, w * 880 / 1400); const auto t0 = Time::getMillisecondCounterHiRes(); for (int i = 0; i < 40; ++i) e->tick(); auto im = e->createComponentSnapshot(e->getLocalBounds(), true, String(argv[5]).getFloatValue()); const auto t1 = Time::getMillisecondCounterHiRes(); im = e->createComponentSnapshot(e->getLocalBounds(), true, String(argv[5]).getFloatValue()); std::cout << "first paint " << t1 - t0 << " ms, full repaint " << Time::getMillisecondCounterHiRes() - t1 << " ms\n"; File f(argv[2]); f.deleteFile(); if (auto s = f.createOutputStream()) PNGImageFormat().writeImageToStream(im, *s); return 0;
    }
    return 1;
}
