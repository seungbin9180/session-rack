#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include "Dsp.h"
#include "Presets.h"

class RackProcessor final : public juce::AudioProcessor, private juce::Timer {
public:
    RackProcessor();
    ~RackProcessor() override { stopTimer(); }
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
    bool savePreset(const juce::File&);
    bool loadPreset(const juce::File&);
    juce::String presetName() const { return apvts.state.getProperty("preset", "LA Clean '88").toString(); }
    bool loadUserIR(const juce::File&);
    juce::String irName() const;
    void setTapTempo(double ms);

    struct Division { const char* name; double beats; };
    static const std::vector<Division>& divisions();
    static int nearestDivision(double ms, double bpm);

    juce::AudioProcessorValueTreeState apvts;
    struct Telemetry {
        std::atomic<float> in { 0 }, out { 0 }, gr { 0 }, heat { 0 }, lfo { 0 }, dly { 0 }, rev { 0 };
        std::atomic<double> bpm { 120 };
        std::array<std::atomic<float>, 8192> ring {}; std::atomic<int> pos { 0 };
    } tele;

private:
    void timerCallback() override { refreshCab(false); }
    void refreshCab(bool force);
    void applyIR(const std::vector<float>& left, const std::vector<float>& right, double sr);
    float get(const char* id) const { return raw.find(std::string_view(id))->second->load(); /* no allocation on the audio thread */ }
    std::map<std::string, std::atomic<float>*, std::less<>> raw;
    juce::CriticalSection irLock;
    dsp::CabSpec loadedCab; bool cabLoaded = false; int loadedKind = -1; juce::String loadedPath;
    std::vector<float> userIr; void migrate(juce::XmlElement&) const; double userIrRate = 48000; juce::String userIrPath;

    double fs = 48000, tapBpm = 120;
    dsp::Gate gate; dsp::Comp comp; dsp::Drive drive; dsp::Amp amp; dsp::Chorus chorus; dsp::StereoDelay delay; dsp::Reverb reverb;
    dsp::Biquad lo[2], hi[2]; dsp::OnePole outDcL, outDcR, loFirst;
    enum S { sIn, sOut, sGate, sComp, sBoost, sBoostG, sDrv, sCab, sCho, sChoMix, sDly, sDlyMix, sFb, sRev, sTuner, sCount };
    std::array<dsp::Smooth, sCount> sm;
    std::unique_ptr<juce::dsp::Oversampling<float>> os;
    juce::dsp::Convolution conv;
    juce::AudioBuffer<float> mono, wet;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RackProcessor)
};
