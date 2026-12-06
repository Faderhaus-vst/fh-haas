#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <vector>

/** DSP von FH Haas: verzögert einen Kanal um wenige Millisekunden (Haas-Effekt), Mix mit dem Original.
    Keine Latenz: der andere Kanal läuft unverzögert durch. Verzögerung und Seite wechseln ohne Knackser
    (Seite: Überblendung, Zeit: geglättete, interpolierte Leseposition). Mono-Bus: unverändert. */
class HaasDsp
{
public:
    static constexpr float minMs = 1.0f, maxMs = 40.0f;

    struct Settings
    {
        bool delayRight = true;   // false: links verzögern
        float delayMs = 12.0f;    // 1..40 ms
        float mix = 1.0f;         // 0..1
    };

    void prepare (double sampleRate, int maxBlockSize, int numChannels);
    void reset();

    void process (juce::AudioBuffer<float>&, const Settings&);

private:
    float readDelayed (int channel, float delaySamples) const noexcept;

    double sampleRate = 44100.0;
    std::vector<float> line[2];
    int mask = 0, writePos = 0;
    bool firstBlock = true;   // nach prepare/reset: Einstellungen sofort übernehmen statt hinzugleiten
    juce::SmoothedValue<float> delaySamples { 0.0f }, amountLeft { 0.0f }, amountRight { 1.0f };
};
