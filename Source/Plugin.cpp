#include "PbPlugin.h"
#include "HaasDsp.h"

using namespace juce;

/** FH Haas: einen Kanal um wenige Millisekunden verzögern - breiter Klang ohne Hall. */
class HaasProcessor : public pb::Processor
{
public:
    HaasProcessor() : pb::Processor (createLayout()) {}

    static pb::Layout createLayout()
    {
        pb::Layout layout;
        layout.add (pb::choiceParam ("side", "param.side", { "choice.side.left", "choice.side.right" }, 1));
        layout.add (pb::msParam ("delay", "param.delay", HaasDsp::minMs, HaasDsp::maxMs, 12.0f));
        layout.add (pb::percentParam ("mix", "param.mix", 1.0f));
        return layout;
    }

    StringArray getEditorParameters() const override { return { "side", "delay", "mix" }; }
    Point<int> getEditorSize() const override { return { 460, 230 }; }   // Schema 7a: 460 x 230

    // Side: 0 links verzögert, 1 rechts verzögert
    std::vector<pb::Preset> getFactoryPresets() const override
    {
        return {
            { "Breite", "Dezent",                 { { "delay", 6 },  { "mix", 50 } } },
            { "Breite", "Klein",                  { { "delay", 5 } } },
            { "Breite", "Mittel",                 { { "delay", 15 }, { "side", 0 } } },
            { "Breite", "Weit getrennt",          { { "delay", 28 } } },
            { "Breite", "Extrem breit",            { { "delay", 40 }, { "side", 0 } } },
        };
    }

    void prepareDsp (double newSampleRate, int maxBlockSize, int numChannels) override
    {
        dsp.prepare (newSampleRate, maxBlockSize, numChannels);
    }

    void resetDsp() override { dsp.reset(); }

    void processDsp (AudioBuffer<float>& buffer) override
    {
        HaasDsp::Settings s;
        s.delayRight = param ("side") > 0.5f;
        s.delayMs = param ("delay");
        s.mix = param ("mix");
        dsp.process (buffer, s);
    }

private:
    HaasDsp dsp;
};

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new HaasProcessor(); }
