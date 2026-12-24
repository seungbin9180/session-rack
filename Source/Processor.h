#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include <functional>
#include "Fx.h"
#include "Layout.h"
#include "Presets.h"

class RackProcessor final : public juce::AudioProcessor, private juce::Timer {
public:
    RackProcessor();
    ~RackProcessor() override { removeListener(&gestures); stopTimer(); }
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    using juce::AudioProcessor::processBlock;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Session Rack"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 6.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    // presets
    void loadFactory(int index);
    void stepPreset(int delta);
    static juce::File presetFolder();
    static juce::Array<juce::File> userPresets();
    // Runs a change made by the player as one undo step.
    void edit(const std::function<void()>&);
    void undo() { travel(false); }
    void redo() { travel(true); }
    bool canUndo() const { const juce::ScopedLock sl(toneLock); return ! history[slot].undo.empty(); }
    bool canRedo() const { const juce::ScopedLock sl(toneLock); return ! history[slot].redo.empty(); }
    int activeSlot() const { return slot; }
    void selectSlot(int);   // A/B compare: two complete tones, each with its own undo history
    void copyToOtherSlot();
    void closeGestures() { depth = 0; } // an editor closed mid-drag never sends its gesture end
    bool savePreset(const juce::File&);
    bool loadPreset(const juce::File&);
    juce::String presetName() const { return apvts.state.getProperty("preset", "LA Clean '88").toString(); }
    bool loadUserIR(const juce::File&);
    juce::String irName() const;
    juce::String irPath() const { const juce::ScopedLock sl(irLock); return userIrPath; }
    void setTapTempo(double ms);
    static const char* const eqIds[dsp::eqBands];

    // The pedalboard and the rack: ordered lists of devices (1-based index into layout::pedals / layout::racks).
    static constexpr int chainSlots = 6;
    std::vector<int> chain(bool rack) const;
    void setChain(bool rack, const std::vector<int>&);   // not an undo step by itself; wrap it in edit()
    static juce::String slotId(bool rack, int i) { return (rack ? "rack" : "pedal") + juce::String(i + 1); }

    struct Division { const char* name; double beats; };
    static const std::vector<Division>& divisions();
    static int nearestDivision(double ms, double bpm);

    juce::AudioProcessorValueTreeState apvts;
    struct Telemetry {
        std::atomic<float> in { 0 }, out { 0 }, gr { 0 }, heat { 0 }, lfo { 0 }, dly { 0 }, rev { 0 };
        std::array<std::atomic<float>, layout::numRacks + 1> unit {}; // what each rack unit's display follows
        std::atomic<double> bpm { 120 };
        std::array<std::atomic<float>, 8192> ring {}, post {}; std::atomic<int> pos { 0 }, postPos { 0 }; // input, and the signal after the EQ
    } tele;

private:
    struct Snapshot { std::vector<float> values; juce::String preset, ir; bool valid = false; };
    struct Edit { std::vector<std::tuple<int, float, float>> params; juce::String preset[2], ir[2]; juce::uint32 time = 0; };
    struct History { std::vector<Edit> undo, redo; };
    struct Gestures final : juce::AudioProcessorListener {
        explicit Gestures(RackProcessor& o) : p(o) {} RackProcessor& p;
        void audioProcessorParameterChanged(juce::AudioProcessor*, int, float) override {}
        void audioProcessorChanged(juce::AudioProcessor*, const ChangeDetails&) override {}
        void audioProcessorParameterChangeGestureBegin(juce::AudioProcessor*, int) override { if (juce::MessageManager::existsAndIsCurrentThread()) p.beginEdit(); }
        void audioProcessorParameterChangeGestureEnd(juce::AudioProcessor*, int) override { if (juce::MessageManager::existsAndIsCurrentThread()) p.endEdit(); }
    } gestures { *this };
    Snapshot take() const;
    void apply(const Snapshot&);
    void setIr(const juce::String& path);
    void beginEdit();
    void endEdit();
    void travel(bool forward);
    bool applyState(juce::XmlElement&);
    void resetHistory();
    juce::CriticalSection toneLock; // hosts may save and restore state off the message thread
    History history[2]; Snapshot before, slots[2]; int slot = 0, depth = 0;
    void timerCallback() override { refreshCab(false); }
    void refreshCab(bool force);
    void applyIR(const std::vector<float>& left, const std::vector<float>& right, double sr);
    float get(const char* id) const { return raw.find(std::string_view(id))->second->load(); /* no allocation on the audio thread */ }
    std::map<std::string, std::atomic<float>*, std::less<>> raw;
    juce::CriticalSection irLock;
    dsp::CabSpec loadedCab; bool cabLoaded = false; int loadedKind = -1; juce::String loadedPath;
    std::vector<float> userIr; void migrate(juce::XmlElement&) const; double userIrRate = 48000; juce::String userIrPath;

    double fs = 48000, tapBpm = 120;
    dsp::Gate gate; dsp::Amp amp; dsp::Chorus chorus; dsp::StereoDelay delay; dsp::Reverb reverb;
    dsp::GraphicEq eq; dsp::Biquad lo[2], hi[2]; dsp::OnePole outDcL, outDcR, loFirst;
    enum S { sIn, sOut, sGate, sCab, sEq, sChoMix, sDlyMix, sFb, sRev, sTuner, sCount };
    // Pedals ahead of the first distorting one run at the host rate, the rest inside the oversampled block, so there are two sets.
    struct PedalSet {
        double fs = 48000; dsp::Comp comp; dsp::Drive drive; std::array<std::unique_ptr<dsp::PedalFx>, layout::numPedals + 1> fx; std::array<dsp::Smooth, layout::numPedals + 1> on; std::array<bool, layout::numPedals + 1> idle {};
        void prepare(double); void reset(int);
    } pedals[2];
    std::array<std::unique_ptr<dsp::RackFx>, layout::numRacks + 1> units; std::array<dsp::Smooth, layout::numRacks + 1> unitOn; std::array<bool, layout::numRacks + 1> unitIdle {};
    void resetUnit(int);
    using Chain = std::array<int, chainSlots>;
    struct Order { Chain now {}; double duck = 1; int split = 0; } board, rack; // a new order is swapped in behind a very short fade
    Chain wanted(bool rack) const; void adopt(bool rack, const Chain&);
    template <typename T> void runPedals(T* x, int n, PedalSet& set, int from, int to, double& gr);
    struct Knobs { std::array<std::atomic<float>*, 6> knob {}; std::atomic<float>* on = nullptr; std::array<std::atomic<float>*, 2> mode {}; }; std::array<Knobs, layout::numPedals + 1> pedalKnobs; std::array<Knobs, layout::numRacks + 1> unitKnobs;
    std::atomic<float>* slotRaw[2][chainSlots] {};
    std::array<dsp::Smooth, sCount> sm;
    std::unique_ptr<juce::dsp::Oversampling<float>> os;
    juce::dsp::Convolution conv;
    juce::AudioBuffer<float> mono, wet; std::vector<double> hotBuf;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RackProcessor)
};
