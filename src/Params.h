// Every Brokeboy knob. IDs are saved in FL projects: NEVER rename or reorder choices.
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "dsp/DelayTime.h"

namespace ParamIDs
{
inline constexpr const char* masterOut = "master_out";
inline constexpr const char* delayOn = "delay_on";
inline constexpr const char* satOn = "sat_on";
inline constexpr const char* pitchOn = "pitch_on";
inline constexpr const char* crushOn = "crush_on";

inline constexpr const char* delayDiv = "delay_div";
inline constexpr const char* delayFeedback = "delay_feedback";
inline constexpr const char* delayDirt = "delay_dirt";
inline constexpr const char* delayMix = "delay_mix";
inline constexpr const char* delayFree = "delay_free";
inline constexpr const char* delayMs = "delay_ms";
inline constexpr const char* delayPingPong = "delay_pingpong";
inline constexpr const char* delayWobble = "delay_wobble";
inline constexpr const char* delayLowCut = "delay_lowcut";
inline constexpr const char* delayHighCut = "delay_highcut";
inline constexpr const char* delayDuck = "delay_duck";

inline constexpr const char* slotOn[] = { delayOn, satOn, pitchOn, crushOn };
}

inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;
    auto id = [] (const char* s) { return ParameterID { s, 1 }; };
    auto percent = [&] (const char* pid, const char* name, float def)
    {
        return std::make_unique<AudioParameterFloat> (id (pid), name, NormalisableRange<float> (0.0f, 100.0f, 0.1f), def,
            AudioParameterFloatAttributes().withLabel ("%")
                .withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v)) + "%"; }));
    };
    auto hz = [&] (const char* pid, const char* name, float lo, float hi, float def)
    {
        NormalisableRange<float> r (lo, hi);
        r.setSkewForCentre (std::sqrt (lo * hi));
        return std::make_unique<AudioParameterFloat> (id (pid), name, r, def,
            AudioParameterFloatAttributes().withLabel ("Hz").withStringFromValueFunction ([] (float v, int)
                { return v >= 1000.0f ? String (v / 1000.0f, 1) + " kHz" : String (roundToInt (v)) + " Hz"; }));
    };

    NormalisableRange<float> outRange (-24.0f, 12.0f, 0.1f);
    layout.add (std::make_unique<AudioParameterFloat> (id (ParamIDs::masterOut), "Output", outRange, 0.0f,
        AudioParameterFloatAttributes().withLabel ("dB")
            .withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " dB"; })));

    layout.add (std::make_unique<AudioParameterBool> (id (ParamIDs::delayOn), "Delay On", true));
    layout.add (std::make_unique<AudioParameterBool> (id (ParamIDs::satOn), "Saturate On", false));
    layout.add (std::make_unique<AudioParameterBool> (id (ParamIDs::pitchOn), "Pitch On", false));
    layout.add (std::make_unique<AudioParameterBool> (id (ParamIDs::crushOn), "Crush On", false));

    StringArray divs; for (auto* n : divisionNames) divs.add (n);
    layout.add (std::make_unique<AudioParameterChoice> (id (ParamIDs::delayDiv), "Delay Time", divs, (int) Division::d1_8D));
    layout.add (percent (ParamIDs::delayFeedback, "Delay Feedback", 45.0f));
    layout.add (percent (ParamIDs::delayDirt, "Delay Dirt", 35.0f));
    layout.add (percent (ParamIDs::delayMix, "Delay Mix", 30.0f));
    layout.add (std::make_unique<AudioParameterBool> (id (ParamIDs::delayFree), "Delay Free Time", false));
    NormalisableRange<float> ms (10.0f, 2000.0f, 0.1f); ms.setSkewForCentre (300.0f);
    layout.add (std::make_unique<AudioParameterFloat> (id (ParamIDs::delayMs), "Delay ms", ms, 375.0f,
        AudioParameterFloatAttributes().withLabel ("ms")
            .withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v)) + " ms"; })));
    layout.add (std::make_unique<AudioParameterBool> (id (ParamIDs::delayPingPong), "Delay Ping-Pong", false));
    layout.add (percent (ParamIDs::delayWobble, "Delay Wobble", 15.0f));
    layout.add (hz (ParamIDs::delayLowCut, "Delay Low Cut", 20.0f, 1000.0f, 120.0f));
    layout.add (hz (ParamIDs::delayHighCut, "Delay High Cut", 1000.0f, 20000.0f, 6000.0f));
    layout.add (percent (ParamIDs::delayDuck, "Delay Duck", 0.0f));
    return layout;
}
