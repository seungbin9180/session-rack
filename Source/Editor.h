#pragma once
#include "Processor.h"

class RackView;
class RackEditor final : public juce::AudioProcessorEditor {
public:
    explicit RackEditor(RackProcessor&);
    ~RackEditor() override;
    void paint(juce::Graphics& g) override { g.fillAll(juce::Colour(0xff060607)); }
    void resized() override;
    void tick(); // one animation frame (also used by the screenshot tool)
private:
    RackProcessor& proc;
    std::unique_ptr<RackView> view;
    juce::TooltipWindow tips { this, 900 };
};
