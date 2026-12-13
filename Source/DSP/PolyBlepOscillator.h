#pragma once

#include <cmath>
#include <juce_audio_basics/juce_audio_basics.h>

namespace monotone_x1::dsp
{
    class PolyBlepOscillator
    {
    public:
        enum class Waveform
        {
            Saw = 0,
            PulseNarrow,
            PulseMedium,
            PulseWide
        };

        void prepare (double newSampleRate) noexcept
        {
            sampleRate = newSampleRate > 1.0 ? newSampleRate : 44100.0;
            reset();
        }

        void reset() noexcept
        {
            phase = 0.0;
            currentMidiNote = 60.0;
            targetMidiNote = 60.0;
        }

        void setTargetNote (float midiNote, bool isLegato) noexcept
        {
            targetMidiNote = static_cast<double> (midiNote);
            if (! isLegato && glideMs <= 0.5)
                currentMidiNote = targetMidiNote;
        }

        void setGlideTimeMs (float ms) noexcept
        {
            glideMs = juce::jmax (0.0, static_cast<double> (ms));
        }

        void setWaveform (int index) noexcept
        {
            waveform = static_cast<Waveform> (juce::jlimit (0, 3, index));
        }

        // footageIndex: 0 = 4', 1 = 8', 2 = 16', 3 = 32'
        void setFootageIndex (int index) noexcept
        {
            footageIndex = juce::jlimit (0, 3, index);
        }

        float processSample (double pitchModSemitones, double tuneSemitones, int globalOctave) noexcept
        {
            // Glide wirkt immer (auch bei Legato), wie am Original beobachtet
            if (glideMs > 0.5)
            {
                const double tauSeconds = glideMs * 0.001;
                const double coeff = 1.0 - std::exp (-1.0 / (tauSeconds * sampleRate));
                currentMidiNote += (targetMidiNote - currentMidiNote) * coeff;
            }
            else
            {
                currentMidiNote = targetMidiNote;
            }

            const double footageSemitones[] { +24.0, +12.0, 0.0, -12.0 }; // 4', 8', 16', 32'
            const double effectiveNote = currentMidiNote
                                       + static_cast<double> (globalOctave) * 12.0
                                       + footageSemitones[footageIndex]
                                       + tuneSemitones
                                       + pitchModSemitones;

            const double clampedNote = juce::jlimit (0.0, 127.0, effectiveNote);
            const double freq = 440.0 * std::pow (2.0, (clampedNote - 69.0) / 12.0);
            const double phaseInc = juce::jlimit (0.0, 0.49, freq / sampleRate);

            double out = 0.0;
            switch (waveform)
            {
                case Waveform::Saw:
                {
                    out = 2.0 * phase - 1.0;
                    out -= polyBlep (phase, phaseInc);
                    break;
                }
                case Waveform::PulseNarrow:
                case Waveform::PulseMedium:
                case Waveform::PulseWide:
                {
                    const double dutyWidths[] { 0.14, 0.28, 0.45 };
                    const double pw = dutyWidths[static_cast<int> (waveform) - 1];
                    out = (phase < pw) ? 1.0 : -1.0;
                    out += polyBlep (phase, phaseInc);
                    out -= polyBlep (std::fmod (phase + (1.0 - pw), 1.0), phaseInc);
                    break;
                }
            }

            phase += phaseInc;
            if (phase >= 1.0)
                phase -= 1.0;

            return static_cast<float> (out);
        }

    private:
        static double polyBlep (double t, double dt) noexcept
        {
            if (dt <= 0.0)
                return 0.0;

            if (t < dt)
            {
                const double x = t / dt;
                return x + x - x * x - 1.0;
            }
            if (t > 1.0 - dt)
            {
                const double x = (t - 1.0) / dt;
                return x * x + x + x + 1.0;
            }
            return 0.0;
        }

        double sampleRate = 44100.0;
        double phase = 0.0;
        double currentMidiNote = 60.0;
        double targetMidiNote = 60.0;
        double glideMs = 0.0;
        Waveform waveform = Waveform::Saw;
        int footageIndex = 2; // Default 16'
    };
}