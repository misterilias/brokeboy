#include "TestKit.h"
#include "PluginProcessor.h"
#include "Params.h"
#include "PluginEditor.h"
#include <juce_audio_utils/juce_audio_utils.h>
#include <cmath>

static void setParam (BrokeboyProcessor& p, const char* id, float plainValue)
{
    auto* param = p.apvts.getParameter (id);
    param->setValueNotifyingHost (param->convertTo0to1 (plainValue));
}
static float getParam (BrokeboyProcessor& p, const char* id) { return p.apvts.getRawParameterValue (id)->load(); }

static void prepare (BrokeboyProcessor& p, double sr, int block, int ch = 2)
{
    p.setPlayConfigDetails (ch, ch, sr, block);
    p.prepareToPlay (sr, block);
}

static bool finite (const juce::AudioBuffer<float>& b)
{
    for (int c = 0; c < b.getNumChannels(); ++c)
        for (int i = 0; i < b.getNumSamples(); ++i)
            if (! std::isfinite (b.getSample (c, i))) return false;
    return true;
}

TEST(processorCreates)
{
    BrokeboyProcessor p;
    CHECK(p.getName() == "Brokeboy");
    CHECK(getParam (p, ParamIDs::delayOn) > 0.5f);
    CHECK(getParam (p, ParamIDs::satOn) < 0.5f);
}

TEST(stateRoundTrip)
{
    BrokeboyProcessor a;
    setParam (a, ParamIDs::delayFeedback, 80.0f);
    setParam (a, ParamIDs::delayPingPong, 1.0f);
    setParam (a, ParamIDs::masterOut, -6.0f);
    a.setOrder (ChainOrder::parse ("2,0,3,1"));
    juce::MemoryBlock state;
    a.getStateInformation (state);

    BrokeboyProcessor b;
    b.setStateInformation (state.getData(), (int) state.getSize());
    CHECK(std::abs (getParam (b, ParamIDs::delayFeedback) - 80.0f) < 0.01f);
    CHECK(getParam (b, ParamIDs::delayPingPong) > 0.5f);
    CHECK(std::abs (getParam (b, ParamIDs::masterOut) + 6.0f) < 0.01f);
    CHECK(b.getOrder().toString() == "2,0,3,1");
}

TEST(prepareAnyRate)
{
    juce::Random rng (3);
    for (double sr : { 44100.0, 48000.0, 96000.0 })
        for (int block : { 1, 64, 4096 })
        {
            BrokeboyProcessor p;
            prepare (p, sr, block);
            setParam (p, ParamIDs::delayFeedback, 100.0f);
            setParam (p, ParamIDs::delayDirt, 100.0f);
            juce::MidiBuffer midi;
            for (int run = 0; run < 20; ++run)
            {
                const int n = run == 5 ? block * 4 + 7 : block; // hosts sometimes send bigger blocks
                juce::AudioBuffer<float> buf (2, n);
                for (int c = 0; c < 2; ++c)
                    for (int i = 0; i < n; ++i) buf.setSample (c, i, rng.nextFloat() * 2.0f - 1.0f);
                p.processBlock (buf, midi);
                CHECK(finite (buf));
            }
        }
}

// Sine through the plugin; toggle delay and reorder while it plays.
TEST(toggleIsClickFree)
{
    BrokeboyProcessor p;
    const double sr = 48000.0; const int block = 256;
    prepare (p, sr, block);
    juce::MidiBuffer midi;
    float prev = 0.0f, worst = 0.0f; long t = 0;
    for (int b = 0; b < 400; ++b)
    {
        if (b == 100) setParam (p, ParamIDs::delayOn, 0.0f);
        if (b == 150) setParam (p, ParamIDs::delayOn, 1.0f);
        if (b == 200) p.setOrder (ChainOrder::parse ("3,2,1,0"));
        if (b == 250) setParam (p, ParamIDs::masterOut, -24.0f);
        juce::AudioBuffer<float> buf (2, block);
        for (int i = 0; i < block; ++i, ++t)
            buf.setSample (0, i, 0.5f * (float) std::sin (2.0 * juce::MathConstants<double>::pi * 220.0 * t / sr)),
            buf.setSample (1, i, buf.getSample (0, i));
        p.processBlock (buf, midi);
        for (int i = 0; i < block; ++i) { worst = std::max (worst, std::abs (buf.getSample (0, i) - prev)); prev = buf.getSample (0, i); }
    }
    CHECK(worst < 0.2f);
}

TEST(monoBusWorks)
{
    BrokeboyProcessor p;
    juce::AudioProcessor::BusesLayout mono;
    mono.inputBuses.add (juce::AudioChannelSet::mono());
    mono.outputBuses.add (juce::AudioChannelSet::mono());
    CHECK(p.setBusesLayout (mono));
    prepare (p, 48000.0, 512, 1);
    juce::AudioBuffer<float> buf (1, 512);
    juce::MidiBuffer midi;
    for (int r = 0; r < 50; ++r)
    {
        buf.clear(); buf.setSample (0, 0, 1.0f);
        p.processBlock (buf, midi);
        CHECK(finite (buf));
    }
}

static int countNonBackground (const juce::Image& img)
{
    int n = 0;
    for (int y = 0; y < img.getHeight(); y += 2)
        for (int x = 0; x < img.getWidth(); x += 2)
            if (img.getPixelAt (x, y).getBrightness() > 0.25f) ++n;
    return n;
}

static void savePng (const juce::Image& img, const char* name)
{
    juce::File f = juce::File (BROKEBOY_BUILD_DIR).getChildFile (name);
    f.deleteFile();
    juce::FileOutputStream out (f);
    juce::PNGImageFormat().writeImageToStream (img, out);
}

TEST(editorSnapshot)
{
    BrokeboyProcessor p;
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
    auto* editor = dynamic_cast<BrokeboyEditor*> (ed.get());
    CHECK(editor != nullptr);
    if (editor == nullptr) return;
    CHECK(editor->getWidth() == 820 && editor->getHeight() == 460);

    auto closed = editor->createComponentSnapshot (editor->getLocalBounds(), true, 2.0f);
    savePng (closed, "editor.png");
    CHECK(countNonBackground (closed) > 2000);

    editor->setAdvancedVisible (true);
    auto open = editor->createComponentSnapshot (editor->getLocalBounds(), true, 2.0f);
    savePng (open, "editor-advanced.png");
    CHECK(countNonBackground (open) > countNonBackground (closed));

    editor->selectSlot (SlotCrush);
    savePng (editor->createComponentSnapshot (editor->getLocalBounds(), true, 2.0f), "editor-crush.png");
}

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    return testkit::runAll();
}
