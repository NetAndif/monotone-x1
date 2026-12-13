#pragma once

#include <cmath>
#include <juce_audio_basics/juce_audio_basics.h>

namespace monotone_x1::dsp
{
    class VibratoLfo
    {
    public:
        enum class Shape
        {
            Triangle = 0,
            Square
        };

        void prepare (double newSampleRate) noexcept
        {
            sampleRate = newSampleRate > 1.0 ? newSampleRate : 44100.0;
        }

        // Wird bei jedem Tastendruck (Note-On) aufgerufen
        void trigger() noexcept
        {
            phase = 0.0;
        }

        void setParameters (float speedHz, float intensity01, int shapeIndex) noexcept
        {
            speed = juce::jlimit (0.05, 50.0, static_cast<double> (speedHz));
            intensity = juce::jlimit (0.0, 1.0, static_cast<double> (intensity01));
            shape = static_cast<Shape> (juce::jlimit (0, 1, shapeIndex));
        }

        // Liefert Wert in [-1.0, +1.0] skaliert mit intensity
        float processSample() noexcept
        {
            double raw = 0.0;
            if (shape == Shape::Triangle)
            {
                raw = 4.0 * std::abs (phase - 0.5) - 1.0;
            }
            else
            {
                raw = (phase < 0.5) ? 1.0 : -1.0;
            }

            phase += speed / sampleRate;
            if (phase >= 1.0)
                phase -= 1.0;

            return static_cast<float> (raw * intensity);
        }

    private:
        double sampleRate = 44100.0;
        double phase = 0.0;
        double speed = 5.0;
        double intensity = 0.0;
        Shape shape = Shape::Triangle;
    };
}