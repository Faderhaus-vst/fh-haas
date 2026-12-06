#include "HaasDsp.h"

void HaasDsp::prepare (double sr, int, int)
{
    sampleRate = sr;
    const int needed = (int) std::ceil (maxMs * 0.001 * sr) + 8;
    const int size = juce::nextPowerOfTwo (needed);
    mask = size - 1;
    for (auto& l : line)
        l.assign ((size_t) size, 0.0f);

    delaySamples.reset (sr, 0.08);
    amountLeft.reset (sr, 0.03);
    amountRight.reset (sr, 0.03);
    reset();
}

void HaasDsp::reset()
{
    for (auto& l : line)
        std::fill (l.begin(), l.end(), 0.0f);
    writePos = 0;
    firstBlock = true;
    delaySamples.setCurrentAndTargetValue (delaySamples.getTargetValue());
    amountLeft.setCurrentAndTargetValue (amountLeft.getTargetValue());
    amountRight.setCurrentAndTargetValue (amountRight.getTargetValue());
}

float HaasDsp::readDelayed (int channel, float d) const noexcept
{
    // 4-Punkt-Hermite zwischen den Samples; d >= 1, damit der "Zukunfts"-Punkt schon geschrieben ist
    const auto& buf = line[channel];
    const int whole = (int) d;
    const float t = d - (float) whole;
    const int base = writePos - whole;
    const float xm1 = buf[(size_t) ((base + 1) & mask)];
    const float x0  = buf[(size_t) (base & mask)];
    const float x1  = buf[(size_t) ((base - 1) & mask)];
    const float x2  = buf[(size_t) ((base - 2) & mask)];
    const float c1 = 0.5f * (x1 - xm1);
    const float c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2;
    const float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
    return ((c3 * t + c2) * t + c1) * t + x0;
}

void HaasDsp::process (juce::AudioBuffer<float>& buffer, const Settings& s)
{
    const float mix = juce::jlimit (0.0f, 1.0f, s.mix);
    delaySamples.setTargetValue (juce::jlimit (minMs, maxMs, s.delayMs) * 0.001f * (float) sampleRate);
    amountLeft.setTargetValue (s.delayRight ? 0.0f : mix);
    amountRight.setTargetValue (s.delayRight ? mix : 0.0f);

    if (firstBlock)
    {
        firstBlock = false;
        for (auto* v : { &delaySamples, &amountLeft, &amountRight })
            v->setCurrentAndTargetValue (v->getTargetValue());
    }

    const int n = buffer.getNumSamples();

    if (buffer.getNumChannels() < 2)
    {
        delaySamples.skip (n);
        amountLeft.skip (n);
        amountRight.skip (n);
        return;
    }

    auto* l = buffer.getWritePointer (0);
    auto* r = buffer.getWritePointer (1);

    for (int i = 0; i < n; ++i)
    {
        line[0][(size_t) writePos] = l[i];
        line[1][(size_t) writePos] = r[i];

        const float d = juce::jmax (1.0f, delaySamples.getNextValue());
        const float aL = amountLeft.getNextValue(), aR = amountRight.getNextValue();

        // beide Kanäle lesen, damit der Seitenwechsel eine saubere Überblendung ist
        l[i] += aL * (readDelayed (0, d) - l[i]);
        r[i] += aR * (readDelayed (1, d) - r[i]);

        writePos = (writePos + 1) & mask;
    }
}
