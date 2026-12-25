#include "TestKit.h"
#include "PluginProcessor.h"
#include <juce_audio_utils/juce_audio_utils.h>

TEST(processorCreates)
{
    BrokeboyProcessor p;
    CHECK(p.getName() == "Brokeboy");
}

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    return testkit::runAll();
}
