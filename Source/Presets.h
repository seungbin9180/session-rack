#pragma once
#include <utility>
#include <vector>
struct FactoryPreset { const char* group; const char* name; std::vector<std::pair<const char*, float>> v; };
// Values not listed fall back to the parameter default. Knobs are 0-10 like the panel.
inline const std::vector<FactoryPreset>& factoryPresets() {
    static const std::vector<FactoryPreset> p {
    // --- LA / Nashville: big rack, Strat, stereo width, dotted-eighth repeats
    { "LA STUDIO", "LA Clean '88", {} },
    { "LA STUDIO", "Power Ballad Lead", { {"compOn",0},{"drvOn",0},{"channel",2},{"gain",6.2f},{"bass",4.6f},{"mid",6.6f},{"treble",5.6f},{"presence",5},{"master",4.6f},{"cabType",3},{"micPos",4},{"cabRoom",2},{"loCut",85},{"hiCut",9500},{"choMode",0},{"choMix",3.2f},{"dlyTimeL",430},{"dlyTimeR",322},{"dlyFb",3.6f},{"dlyMix",3.6f},{"revType",1},{"revDecay",5.2f},{"revMix",2.8f} } },
    { "LA STUDIO", "Rack Crunch", { {"compOn",0},{"drvOn",1},{"drvDrive",2.2f},{"drvLevel",6.4f},{"channel",1},{"gain",5.4f},{"bass",4.8f},{"mid",6},{"treble",6},{"presence",5.5f},{"master",4.8f},{"cabType",3},{"micPos",3.8f},{"choMix",2},{"choMode",0},{"dlyMix",1.2f},{"revMix",1.4f},{"revDecay",3} } },
    { "LA STUDIO", "AOR Double Track", { {"compOn",0},{"channel",2},{"gain",4.4f},{"bass",5},{"mid",5.4f},{"treble",6},{"cabType",3},{"micPos",3.4f},{"choMode",2},{"choMix",4.6f},{"dlyTimeL",24},{"dlyTimeR",37},{"dlyFb",0},{"dlyMix",3.4f},{"dlyMod",3},{"revMix",1.2f},{"revDecay",3} } },
    { "LA STUDIO", "Nashville Edge", { {"compSustain",3.6f},{"drvOn",1},{"drvDrive",3.4f},{"drvTone",5.4f},{"drvLevel",5.4f},{"channel",0},{"gain",5.8f},{"bass",4.4f},{"mid",5.8f},{"treble",6.2f},{"cabType",1},{"choOn",0},{"dlyTimeL",118},{"dlyTimeR",126},{"dlyFb",.8f},{"dlyMix",2.4f},{"revMix",1.6f},{"revDecay",2.8f} } },
    { "LA STUDIO", "Dotted Eighth Wash", { {"dlySync",1},{"dlyTimeL",375},{"dlyTimeR",500},{"dlyFb",5},{"dlyMix",5},{"dlyMod",4},{"choMode",3},{"choMix",5.4f},{"revType",1},{"revDecay",6.6f},{"revMix",3.8f} } },
    // --- Seoul: comp first, clean boost, a whisper of drive; 10" open back; mic halfway from cap to edge
    { "SEOUL STUDIO", "Seoul Session Clean", { {"compSustain",4.4f},{"compAttack",5.5f},{"boostOn",1},{"boostGain",3},{"drvOn",1},{"drvDrive",.8f},{"drvTone",5},{"drvLevel",4.8f},{"channel",0},{"gain",4.4f},{"bass",4.4f},{"mid",6},{"treble",5.8f},{"presence",4.6f},{"bright",1},{"cabType",0},{"micPos",5},{"choOn",0},{"dlyTimeL",360},{"dlyTimeR",364},{"dlyFb",2.2f},{"dlyMix",1.7f},{"dlyTone",4},{"revType",0},{"revDecay",4.4f},{"revMix",2.2f} } },
    { "SEOUL STUDIO", "Ballad Arpeggio", { {"compSustain",5},{"compAttack",4.5f},{"boostOn",1},{"boostGain",2.4f},{"drvOn",1},{"drvDrive",.5f},{"channel",0},{"gain",3.8f},{"mid",5.6f},{"cabType",0},{"micPos",5},{"choMode",0},{"choMix",2.6f},{"dlyTimeL",480},{"dlyTimeR",360},{"dlyFb",3.4f},{"dlyMix",2.8f},{"dlyTone",3.4f},{"revType",1},{"revDecay",5.8f},{"revMix",3.2f} } },
    { "SEOUL STUDIO", "Ballad Drive", { {"compOn",1},{"compSustain",3},{"drvOn",1},{"drvDrive",6},{"drvTone",4.6f},{"drvLevel",3.8f},{"channel",0},{"gain",5.2f},{"bass",4.2f},{"mid",6.6f},{"treble",5.2f},{"cabType",0},{"micPos",5},{"choOn",0},{"dlyTimeL",420},{"dlyTimeR",426},{"dlyFb",3},{"dlyMix",2.6f},{"dlyTone",3.6f},{"revType",1},{"revDecay",5},{"revMix",2.6f} } },
    { "SEOUL STUDIO", "K-Pop Funk Cut", { {"compSustain",6},{"compAttack",7},{"compLevel",5.4f},{"boostOn",1},{"boostGain",1.6f},{"channel",0},{"gain",3},{"bass",3.2f},{"mid",4.6f},{"treble",6.8f},{"bright",1},{"cabType",0},{"micPos",4},{"loCut",130},{"choOn",0},{"dlyOn",0},{"revType",2},{"revDecay",3.4f},{"revMix",1.6f} } },
    { "SEOUL STUDIO", "Seoul Rock Drive", { {"compOn",0},{"drvOn",1},{"drvDrive",3},{"drvLevel",6.2f},{"channel",1},{"gain",6.6f},{"bass",5},{"mid",6.2f},{"treble",5.6f},{"cabType",2},{"micPos",5},{"choOn",0},{"dlyMix",1},{"revMix",1.2f},{"revDecay",3.2f} } },
    { "SEOUL STUDIO", "Singing Solo", { {"compOn",1},{"compSustain",3},{"compLevel",5},{"drvOn",1},{"drvDrive",4},{"drvTone",5},{"drvLevel",6.4f},{"channel",1},{"gain",7},{"bass",4.4f},{"mid",7},{"treble",5.4f},{"cabType",2},{"micPos",5},{"choOn",0},{"dlyTimeL",450},{"dlyTimeR",458},{"dlyFb",3.6f},{"dlyMix",3.4f},{"revType",1},{"revDecay",5.2f},{"revMix",2.8f} } },
    };
    return p;
}
