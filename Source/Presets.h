#pragma once
#include <utility>
#include <vector>
struct FactoryPreset { const char* group; const char* name; std::vector<std::pair<const char*, float>> v; };
// Adds the device order: numbers are positions in layout::pedals / layout::racks, 1-based.
inline std::vector<std::pair<const char*, float>> rig(std::vector<int> pedals, std::vector<int> rack, std::vector<std::pair<const char*, float>> v) {
    static const char* const ids[2][6] = { { "pedal1", "pedal2", "pedal3", "pedal4", "pedal5", "pedal6" }, { "rack1", "rack2", "rack3", "rack4", "rack5", "rack6" } };
    for (size_t i = 0; i < 6; ++i) { v.push_back({ ids[0][i], i < pedals.size() ? (float) pedals[i] : 0.f }); v.push_back({ ids[1][i], i < rack.size() ? (float) rack[i] : 0.f }); } return v;
}
// Values not listed fall back to the parameter default. Knobs are 0-10 like the panel.
inline const std::vector<FactoryPreset>& factoryPresets() {
    static const std::vector<FactoryPreset> p {
    // --- LA / Nashville: big rack, Strat, stereo width, dotted-eighth repeats
    { "LA STUDIO", "LA Clean '88", {} },
    { "LA STUDIO", "Power Ballad Lead", { {"compOn",0},{"ampModel",5},{"gain",5.4f},{"bass",4},{"mid",6},{"treble",6},{"presence",5},{"master",4.6f},{"tight",5},{"harmonics",5},{"bright",0},{"cabType",3},{"micPos",4},{"micBOn",1},{"micBType",1},{"micBPos",4.5f},{"micBLvl",-3},{"cabRoom",2},{"hiCut",9500},{"choMode",0},{"choMix",3.2f},{"dlyTimeL",430},{"dlyTimeR",322},{"dlyFb",3.6f},{"dlyMix",3.2f},{"revType",1},{"revDecay",5.2f},{"revMix",2.6f} } },
    { "LA STUDIO", "Rack Crunch", { {"compOn",0},{"drvOn",1},{"drvDrive",2.2f},{"drvLevel",5.8f},{"ampModel",3},{"gain",4.4f},{"bass",5},{"mid",6},{"treble",6},{"presence",5.2f},{"tight",6.5f},{"harmonics",5},{"bright",0},{"cabType",3},{"micPos",3.8f},{"choMix",1.6f},{"choMode",0},{"dlyMix",1},{"revMix",1.3f},{"revDecay",3} } },
    { "LA STUDIO", "AOR Double Track", { {"compOn",0},{"ampModel",5},{"gain",4},{"bass",4.6f},{"mid",5},{"treble",6.2f},{"tight",7},{"harmonics",5},{"bright",0},{"cabType",3},{"micPos",3.4f},{"micBOn",1},{"micBType",3},{"micBPos",4.4f},{"micPan",-45},{"micBPan",45},{"micLvl",3},{"micBLvl",3},{"choMode",2},{"choMix",3.6f},{"dlyTimeL",24},{"dlyTimeR",37},{"dlyFb",0},{"dlyMix",3},{"dlyMod",3},{"revMix",1.2f},{"revDecay",3} } },
    { "LA STUDIO", "Nashville Edge", { {"compSustain",3.6f},{"drvOn",1},{"drvDrive",2.6f},{"drvTone",5.2f},{"drvLevel",5},{"ampModel",1},{"gain",4.6f},{"bass",4.4f},{"mid",5.4f},{"treble",5.8f},{"harmonics",4.5f},{"cabType",1},{"choOn",0},{"dlyTimeL",118},{"dlyTimeR",126},{"dlyFb",.8f},{"dlyMix",2.2f},{"revMix",1.6f},{"revDecay",2.8f} } },
    { "LA STUDIO", "Dotted Eighth Wash", { {"dlySync",1},{"dlyTimeL",375},{"dlyTimeR",500},{"dlyFb",5},{"dlyMix",5},{"dlyMod",4},{"cabType",5},{"choMode",3},{"choMix",5.4f},{"revType",1},{"revDecay",6.6f},{"revMix",3.8f} } },
    // --- Seoul: comp first, clean boost, a whisper of drive; open 10s; mic halfway from cap to edge
    { "SEOUL STUDIO", "Seoul Session Clean", { {"compSustain",4.4f},{"compAttack",5.5f},{"boostOn",1},{"boostGain",3},{"drvOn",1},{"drvDrive",.8f},{"drvTone",5},{"drvLevel",4.8f},{"gain",4.2f},{"bass",4.4f},{"mid",6},{"treble",5.8f},{"presence",4.6f},{"cabType",0},{"micPos",5},{"choOn",0},{"dlyTimeL",360},{"dlyTimeR",364},{"dlyFb",2.2f},{"dlyMix",1.7f},{"dlyTone",4},{"revType",0},{"revDecay",4.4f},{"revMix",2.2f} } },
    { "SEOUL STUDIO", "Ballad Arpeggio", { {"compSustain",5},{"compAttack",4.5f},{"boostOn",1},{"boostGain",2.4f},{"drvOn",1},{"drvDrive",.5f},{"gain",3.8f},{"mid",5.6f},{"cabType",0},{"micPos",5},{"micBOn",1},{"micBType",2},{"micBPos",4},{"micBDist",3},{"micBLvl",-5},{"choMode",0},{"choMix",2.6f},{"dlyTimeL",480},{"dlyTimeR",360},{"dlyFb",3.4f},{"dlyMix",2.8f},{"dlyTone",3.4f},{"revType",1},{"revDecay",5.8f},{"revMix",3.2f} } },
    { "SEOUL STUDIO", "Ballad Drive", { {"compSustain",3},{"drvOn",1},{"drvDrive",5.4f},{"drvTone",4.6f},{"drvLevel",3.8f},{"ampModel",4},{"gain",2.8f},{"bass",4.2f},{"mid",6.4f},{"treble",5.2f},{"bright",0},{"harmonics",5},{"cabType",4},{"micPos",5},{"choOn",0},{"dlyTimeL",420},{"dlyTimeR",426},{"dlyFb",3},{"dlyMix",2.6f},{"dlyTone",3.6f},{"revType",1},{"revDecay",5},{"revMix",2.6f} } },
    { "SEOUL STUDIO", "K-Pop Funk Cut", { {"compSustain",6},{"compAttack",7},{"compLevel",5.4f},{"boostOn",1},{"boostGain",1.6f},{"gain",3},{"bass",3.2f},{"mid",4.6f},{"treble",6.8f},{"tight",7},{"cabType",5},{"micPos",4},{"loCut",120},{"choOn",0},{"dlyOn",0},{"revType",2},{"revDecay",3.4f},{"revMix",1.6f} } },
    { "SEOUL STUDIO", "Seoul Rock Drive", { {"compOn",0},{"drvOn",1},{"drvDrive",2.4f},{"drvLevel",5},{"ampModel",2},{"gain",6.6f},{"bass",5},{"mid",6.2f},{"treble",5.6f},{"bright",0},{"tight",6},{"harmonics",5},{"cabType",2},{"micPos",5},{"choOn",0},{"dlyMix",1},{"revMix",1.2f},{"revDecay",3.2f} } },
    { "SEOUL STUDIO", "Singing Solo", { {"compSustain",2.6f},{"ampModel",4},{"gain",6.6f},{"bass",4.4f},{"mid",6.8f},{"treble",5.4f},{"bright",0},{"harmonics",5.5f},{"cabType",4},{"micPos",4.6f},{"micBOn",1},{"micBType",1},{"micBPos",5},{"micBLvl",-4},{"choOn",0},{"dlyTimeL",450},{"dlyTimeR",458},{"dlyFb",3.6f},{"dlyMix",3.2f},{"revType",1},{"revDecay",5.2f},{"revMix",2.8f} } },
    // --- one starting point per classic amp, dry enough to hear it
    { "CLASSIC AMPS", "Blackline Twin", { {"compOn",0},{"bright",0},{"choOn",0},{"dlyOn",0},{"revType",2},{"revDecay",3},{"revMix",1.2f},{"ampModel",0},{"cabType",5},{"micPos",4},{"gain",4.4f},{"bass",4.6f},{"mid",5},{"treble",6} } },
    { "CLASSIC AMPS", "Class A Chime", { {"compOn",0},{"bright",0},{"choOn",0},{"dlyOn",0},{"revType",2},{"revDecay",3},{"revMix",1.2f},{"ampModel",1},{"cabType",1},{"micPos",4},{"gain",5.4f},{"bass",4.6f},{"mid",5},{"treble",6} } },
    { "CLASSIC AMPS", "Plexi Open", { {"compOn",0},{"bright",0},{"choOn",0},{"dlyOn",0},{"revType",2},{"revDecay",3},{"revMix",1.2f},{"ampModel",2},{"cabType",2},{"micPos",4},{"gain",6},{"bass",5},{"mid",6},{"treble",6} } },
    { "CLASSIC AMPS", "Brit 800 Rhythm", { {"compOn",0},{"bright",0},{"choOn",0},{"dlyOn",0},{"revType",2},{"revDecay",3},{"revMix",1.2f},{"ampModel",3},{"cabType",6},{"micPos",4},{"gain",5.4f},{"bass",5},{"mid",6.4f},{"treble",5.8f},{"tight",6} } },
    { "CLASSIC AMPS", "Santa Cruz Overdrive", { {"compOn",0},{"bright",0},{"choOn",0},{"dlyOn",0},{"revType",2},{"revDecay",3},{"revMix",1.2f},{"ampModel",4},{"cabType",4},{"micPos",4},{"gain",5.6f},{"bass",4.6f},{"mid",6},{"treble",5.4f} } },
    { "CLASSIC AMPS", "Mark Tight Rhythm", { {"compOn",0},{"bright",0},{"choOn",0},{"dlyOn",0},{"revType",2},{"revDecay",3},{"revMix",1.2f},{"ampModel",5},{"cabType",3},{"micPos",4},{"gain",5},{"bass",3.6f},{"mid",5},{"treble",6.4f},{"tight",7} } },
    { "CLASSIC AMPS", "Rectify Wall", { {"compOn",0},{"bright",0},{"choOn",0},{"dlyOn",0},{"revType",2},{"revDecay",3},{"revMix",1.2f},{"ampModel",6},{"cabType",3},{"micPos",4},{"gain",5.4f},{"bass",5.4f},{"mid",4.6f},{"treble",5.8f},{"tight",7},{"depth",6},{"micBOn",1},{"micBType",3},{"micBLvl",-2} } },
    { "CLASSIC AMPS", "Block 51 Chug", { {"compOn",0},{"bright",0},{"choOn",0},{"dlyOn",0},{"revType",2},{"revDecay",3},{"revMix",1.2f},{"ampModel",7},{"cabType",3},{"micPos",4},{"gain",5},{"bass",5},{"mid",5},{"treble",5.8f},{"tight",7.5f},{"depth",6} } },
    // --- built around the pedals and rack units that can be swapped in
    { "PEDALBOARD", "Velvet Fuzz Lead", rig({ 5, 14 }, { 3 }, { {"fzGain",6.5f},{"fzTone",4.2f},{"fzLevel",4.4f},{"peTime",7.6f},{"peMix",3.4f},{"ampModel",2},{"gain",3.6f},{"bass",4.4f},{"mid",6.5f},{"treble",5.4f},{"bright",0},{"cabType",2},{"revType",0},{"revMix",1.8f} }) },
    { "PEDALBOARD", "Vibe Machine", rig({ 11, 3 }, { 3 }, { {"viRate",4.2f},{"viDepth",7},{"drvOn",1},{"drvDrive",3.4f},{"ampModel",2},{"gain",4.4f},{"bass",4.6f},{"mid",5.8f},{"treble",5.6f},{"bright",0},{"cabType",2},{"revMix",1.8f} }) },
    { "PEDALBOARD", "Funk Filter", rig({ 1, 7 }, { 3 }, { {"compSustain",5},{"whPos",2.4f},{"whSens",7},{"whRes",5},{"ampModel",0},{"gain",4.4f},{"cabType",5},{"revType",2},{"revMix",1.4f} }) },
    { "PEDALBOARD", "Surf Drip", rig({ 12, 15 }, {}, { {"trRate",4.6f},{"trDepth",5},{"spDecay",6},{"spMix",5.5f},{"spTone",6},{"ampModel",0},{"gain",4},{"treble",6.4f},{"cabType",0} }) },
    { "PEDALBOARD", "Gravel Crunch", rig({ 4, 16 }, { 3 }, { {"dsGain",4},{"dsTone",5.4f},{"dsLevel",4.2f},{"sqMid",6.2f},{"sqLow",4.6f},{"ampModel",1},{"gain",3.4f},{"bright",0},{"cabType",1},{"revType",2},{"revMix",1.4f} }) },
    { "PEDALBOARD", "Iron Core Tight", rig({ 6 }, { 4 }, { {"mtGain",4.6f},{"mtMid",4.2f},{"mtLevel",4},{"ampModel",0},{"gain",2.6f},{"bright",0},{"cabType",3},{"micBOn",1},{"micBType",3},{"micBLvl",-2},{"bcThr",3},{"bcMix",7} }) },
    { "RACK RIGS", "Shimmer Pad", rig({ 1, 13 }, { 2, 11 }, { {"compSustain",5.5f},{"pcMix",4},{"dlyTimeL",480},{"dlyTimeR",720},{"dlyFb",4.5f},{"dlyMix",3.6f},{"shDecay",7},{"shAmt",6},{"shMix",5.5f},{"gain",3.4f} }) },
    { "RACK RIGS", "Harmony Lead", rig({ 3 }, { 6, 2, 3 }, { {"hmA",-5},{"hmB",4},{"hmLvA",5},{"hmLvB",5},{"hmMix",4.4f},{"ampModel",5},{"gain",5.2f},{"mid",6},{"bright",0},{"cabType",3},{"dlyTimeL",430},{"dlyTimeR",322},{"dlyMix",2.6f},{"revType",1},{"revMix",2.2f} }) },
    { "RACK RIGS", "Rotary Soul", rig({ 1 }, { 9, 3 }, { {"compSustain",3.6f},{"roDrive",3.5f},{"roMix",9},{"ampModel",1},{"gain",3.6f},{"bright",0},{"cabType",1},{"revType",0},{"revMix",2 } }) },
    { "RACK RIGS", "Big 80s Rig", rig({ 1 }, { 4, 5, 1, 2, 3, 12 }, { {"bcThr",3.6f},{"bcGain",1},{"mpDet",4},{"mpMix",4.5f},{"choMix",3},{"dlyTimeL",400},{"dlyTimeR",300},{"dlyMix",2.4f},{"revMix",2.6f},{"enWide",7},{"enAir",3.5f},{"gain",3.4f} }) },
    { "RACK RIGS", "Tape Slapback", rig({ 3 }, { 10, 3 }, { {"drvOn",1},{"drvDrive",2.2f},{"teTime",1.6f},{"teFb",1.6f},{"teMix",4.4f},{"teWow",4},{"drvLevel",4},{"ampModel",1},{"gain",3.8f},{"cabType",7},{"revMix",1.2f} }) },
    { "RACK RIGS", "Phase Sweep Wash", rig({ 1 }, { 7, 8, 2, 3 }, { {"xpRate",1.6f},{"xpMix",7},{"apRate",3},{"apDepth",4},{"dlyTimeL",500},{"dlyTimeR",375},{"dlyFb",4},{"dlyMix",3.4f},{"revType",1},{"revDecay",6},{"revMix",3},{"gain",3.4f} }) },
    };
    return p;
}
