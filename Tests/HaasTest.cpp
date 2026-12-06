// Messprogramm für FH Haas - läuft im Release-CI, Release nur wenn alles grün ist.
#include "HaasDsp.h"
#include "PbTest.h"

using namespace pbtest;

namespace
{
    constexpr double sr = 48000.0;

    void processInBlocks (HaasDsp& dsp, Buffer& x, const std::function<HaasDsp::Settings (int block)>& settings, int blockSize = 256)
    {
        for (int start = 0, block = 0; start < x.getNumSamples(); start += blockSize, ++block)
        {
            juce::AudioBuffer<float> view (x.getArrayOfWritePointers(), x.getNumChannels(), start,
                                           juce::jmin (blockSize, x.getNumSamples() - start));
            dsp.process (view, settings (block));
        }
    }
}

int main()
{
    Report r ("FH Haas");

    // Rechts 12 ms: Impuls rechts nach 576 Samples, links unverzögert (Latenz 0)
    {
        HaasDsp dsp;
        dsp.prepare (sr, 512, 2);
        auto x = impulse (4096, 100);
        dsp.process (x, {});
        const int right = indexOfPeak (x, 1), left = indexOfPeak (x, 0);
        r.check (left == 100 && near (x.getSample (0, 100), 1.0f, 1.0e-6f), "links unverzögert, Latenz 0 Samples");
        r.check (right == 100 + 576 && near (x.getSample (1, right), 1.0f, 1.0e-4f),
                 "rechts 12 ms verzögert: Impuls bei " + juce::String (right - 100) + " Samples (soll 576)");
        r.check (peak (x, 0, 100 + 570, 1) < 1.0e-4f, "rechts vor der Verzögerung still (Mix 100 %)");
    }

    // Seite links, 5 ms
    {
        HaasDsp dsp;
        HaasDsp::Settings s;
        s.delayRight = false;
        s.delayMs = 5.0f;
        dsp.prepare (sr, 512, 2);
        { auto prime = silence (0.01, sr); dsp.process (prime, s); }   // Einstellungen übernehmen
        dsp.reset();
        auto x = impulse (4096, 100);
        dsp.process (x, s);
        r.check (indexOfPeak (x, 0) == 100 + 240 && indexOfPeak (x, 1) == 100,
                 "Seite links 5 ms: links bei " + juce::String (indexOfPeak (x, 0) - 100) + " Samples (soll 240), rechts 0");
    }

    // Mix 50 %: rechts halb trocken, halb verzögert
    {
        HaasDsp dsp;
        HaasDsp::Settings s;
        s.mix = 0.5f;
        dsp.prepare (sr, 512, 2);
        { auto prime = silence (0.01, sr); dsp.process (prime, s); }   // Einstellungen übernehmen
        dsp.reset();
        auto x = impulse (4096, 100);
        dsp.process (x, s);
        r.check (near (x.getSample (1, 100), 0.5f, 1.0e-4f) && near (x.getSample (1, 676), 0.5f, 1.0e-4f),
                 "Mix 50 %: rechts 0,5 trocken + 0,5 verzögert");
    }

    // Mix 0 %: unverändert
    {
        HaasDsp dsp;
        HaasDsp::Settings s;
        s.mix = 0.0f;
        dsp.prepare (sr, 512, 2);
        { auto prime = silence (0.01, sr); dsp.process (prime, s); }   // Einstellungen übernehmen
        dsp.reset();
        auto x = noise (0.5, sr, 0.5f, 2, 5);
        const auto original = x;
        dsp.process (x, s);
        float d = 0.0f;
        for (int i = 0; i < x.getNumSamples(); ++i)
            d = juce::jmax (d, std::abs (x.getSample (1, i) - original.getSample (1, i)));
        r.check (d < 1.0e-6f, "Mix 0 %: unverändert");
    }

    // Verzögerung drehen und Seite wechseln während ein Sinus läuft: kein Sprung, keine ungültigen Werte
    {
        HaasDsp dsp;
        dsp.prepare (sr, 512, 2);
        auto x = sine (220.0, 3.0, sr, 0.5f);
        processInBlocks (dsp, x, [] (int block)
        {
            HaasDsp::Settings s;
            s.delayMs = 1.0f + 39.0f * (float) ((block / 40) % 2);
            s.delayRight = (block / 60) % 2 == 0;
            return s;
        });
        const auto step = juce::jmax (maxStep (x, 0), maxStep (x, 1));
        // größter natürlicher Schritt eines 220-Hz-Sinus mit 0,5: 0,0144; Tonhöhenänderung beim Gleiten erlaubt etwas mehr
        r.check (step < 0.03f && allFinite (x), "Verzögerung/Seite ändern ohne Sprung (größter Schritt " + fmt (step, 4) + ")");
    }

    // Mono-Bus: unverändert
    {
        HaasDsp dsp;
        dsp.prepare (sr, 512, 1);
        auto x = noise (0.2, sr, 0.5f, 1);
        const auto original = x;
        dsp.process (x, {});
        float d = 0.0f;
        for (int i = 0; i < x.getNumSamples(); ++i)
            d = juce::jmax (d, std::abs (x.getSample (0, i) - original.getSample (0, i)));
        r.check (d < 1.0e-7f, "Mono: unverändert");
    }

    // lautes Rauschen, Stille
    {
        HaasDsp dsp;
        dsp.prepare (sr, 512, 2);
        auto x = noise (0.5, sr, 1.0f);
        dsp.process (x, {});
        r.check (allFinite (x) && peak (x) <= 1.3f, "lautes Rauschen: keine ungültigen Werte");

        auto quiet = silence (0.5, sr);
        dsp.process (quiet, {});
        r.check (peak (quiet, 4800) < 1.0e-6f, "Stille bleibt still (nach Ausklingen der Verzögerung)");
    }

    return r.finish();
}
