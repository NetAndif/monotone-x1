#pragma once

#include <cmath>
#include <juce_audio_basics/juce_audio_basics.h>

namespace monotone_x1::dsp
{
    // Tiefpass mit späterem Cutoff-Verlauf, kräftiger Resonanz ohne Selbstoszillation
    // und stabilen oberen Mitten auch bei voll aufgedrehter Emphasis.
    class SxFilter
    {
    public:
        void prepare (double newSampleRate) noexcept
        {
            sampleRate = newSampleRate > 1.0 ? newSampleRate : 44100.0;
            reset();
        }

        void reset() noexcept
        {
            lp1 = lp2 = lp3 = lp4 = 0.0;
            subLow = 0.0;
        }

        void setParameters (float baseCutoffHz,
                            float emphasis01,
                            float envDepth01,
                            float envValue01,
                            float vibMod01) noexcept
        {
            const double emph = juce::jlimit (0.0, 1.0, static_cast<double> (emphasis01));
            const double envDepth = juce::jlimit (0.0, 1.0, static_cast<double> (envDepth01));
            const double env = juce::jlimit (0.0, 1.0, static_cast<double> (envValue01));

            // Etwas gezügelterer Cutoff-Shift, damit das Filter später/kontrollierter öffnet
            const double emphasisShiftOctaves = emph * 1.15;
            const double envOctaves = env * envDepth * 4.5;
            const double vibOctaves = static_cast<double> (vibMod01) * 1.4;

            const double modCutoff = static_cast<double> (baseCutoffHz)
                                 * std::pow (2.0, emphasisShiftOctaves + envOctaves + vibOctaves);

            cutoffHz = juce::jlimit (20.0, sampleRate * 0.42, modCutoff);

            // Ein Tick mehr Resonanz als zuvor, aber weiterhin kontrolliert unter Selbstoszillation
            resonance = emph * 0.84;

            // Nur extrem tiefe Frequenzen leicht trimmen; Bass und Mitten bleiben erhalten
            subCutFreq = 22.0 + std::pow (emph, 2.2) * 60.0;
            subTrimMix = std::pow (emph, 1.8) * 0.22;
        }

        float processSample (float inputSample) noexcept
        {
            double x = static_cast<double> (inputSample);

            // Sanftes Aufräumen nur ganz unten
            const double subCoeff = 1.0 - std::exp (-2.0 * juce::MathConstants<double>::pi * subCutFreq / sampleRate);
            subLow += (x - subLow) * subCoeff;
            const double xShaped = x - subTrimMix * subLow;

            // 4-Pole-Ladder-Tiefpass mit strafferer Resonanz ohne Selbstoszillation
            const double g = std::tan (juce::MathConstants<double>::pi * cutoffHz / sampleRate);
            const double k = resonance * 3.92; // Knapp unter 4.0 -> keine Selbstoszillation

            const double input = std::tanh (xShaped - k * lp4);
            const double step = g / (1.0 + g);

            lp1 += (std::tanh (input) - lp1) * step;
            lp2 += (lp1 - lp2) * step;
            lp3 += (lp2 - lp3) * step;
            lp4 += (lp3 - lp4) * step;

            // Obere Mitten durch lp2/lp3-Stützung erhalten, statt sie stark auszulöschen
            const double upperMidSupport = lp3 * (resonance * 0.22);
            const double out = (1.0 - resonance * 0.12) * lp4 + upperMidSupport;

            return static_cast<float> (std::tanh (out * 1.15));
        }

    private:
        double sampleRate = 44100.0;
        double cutoffHz = 1200.0;
        double resonance = 0.0;
        double subCutFreq = 22.0;
        double subTrimMix = 0.0;
        double lp1 = 0.0, lp2 = 0.0, lp3 = 0.0, lp4 = 0.0;
        double subLow = 0.0;
    };
}