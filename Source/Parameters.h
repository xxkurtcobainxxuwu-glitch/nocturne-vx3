#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

// Nocturne VX-3 "Space Finisher": COMP -> EQ -> SPACE
#define RM_PARAM_LIST(X) \
    X(peak,"peak") X(compGain,"comp_gain") X(tube,"tube") X(emphasis,"emphasis") X(compMix,"comp_mix") X(limit,"limit") \
    X(eq60,"eq60") X(eq150,"eq150") X(eq400,"eq400") X(eq1k,"eq1k") X(eq2k5,"eq2k5") X(eq6k,"eq6k") X(eq12k,"eq12k") X(color,"color") \
    X(type,"type") X(time,"time") X(predelay,"predelay") X(tone,"tone") X(revMix,"rev_mix") X(lowcut,"lowcut") X(width,"width") \
    X(duck,"duck") X(mode,"mode") X(outGain,"out_gain") X(power,"power")

namespace P
{
    enum Id
    {
#define X(name, str) name,
        RM_PARAM_LIST(X)
#undef X
        NumParams
    };
    inline const char* idStr (int id)
    {
        static const char* const ids[] = {
#define X(name, str) str,
            RM_PARAM_LIST(X)
#undef X
        };
        return ids[id];
    }
}

namespace Choices
{
    inline const juce::StringArray types { "HALL", "ROOM", "VOCAL", "PLATE", "EARLY", "GATE", "REVERSE" };
    inline const juce::StringArray modes { "VINTAGE", "CLEAN", "DIRTY" };
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
