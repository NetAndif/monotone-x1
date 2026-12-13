#pragma once

#include <algorithm>
#include <cmath>
#include <juce_audio_basics/juce_audio_basics.h>

namespace monotone_x1::dsp
{
    class SxEnvelope
    {
    public:
        enum class Mode
        {
            Loop = 0,
            Sustain,
            AD
        };

        void prepare (double newSampleRate) noexcept
        {
            sampleRate = newSampleRate > 1.0 ? newSampleRate : 44100.0;
        }

        void reset() noexcept
        {
            value = 0.0;
            stage = Stage::Idle;
            gateHeld = false;
        }

        // Bei Legato (isLegato == true) läuft die Hüllkurve weiter
        void noteOn (bool isLegato) noexcept
        {
            gateHeld = true;
            if (isLegato)
                return;

            stage = Stage::Attack;
        }

        void noteOff (bool anyNoteStillHeld) noexcept
        {
            if (anyNoteStillHeld)
                return;

            gateHeld = false;
            if (mode == Mode::Sustain && stage != Stage::Idle)
                stage = Stage::Release;
        }

        void setMode (int modeIndex) noexcept
        {
            mode = static_cast<Mode> (juce::jlimit (0, 2, modeIndex));
        }

        void setTimesMs (float attackMs, float decayMs) noexcept
        {
            attackSec = juce::jmax (0.0005, static_cast<double> (attackMs) * 0.001);
            decaySec  = juce::jmax (0.002,  static_cast<double> (decayMs)  * 0.001);
        }

        void setLoopRateHz (float hz) noexcept
        {
            loopRateHz = juce::jlimit (0.05, 50.0, static_cast<double> (hz));
        }

        float processSample() noexcept
        {
            if (mode == Mode::Loop)
            {
                if (! gateHeld && value < 0.0001)
                {
                    value = 0.0;
                    return 0.0f;
                }

                // Loop-Zyklus gekoppelt an Vibrato-Speed
                const double cycleInc = loopRateHz / sampleRate;
                loopPhase += cycleInc;
                if (loopPhase >= 1.0)
                    loopPhase -= 1.0;

                // Attack-Anteil bis max. 0.45 des Zyklus, Rest als Decay
                const double attackRatio = juce::jlimit (0.05, 0.45, attackSec * loopRateHz);
                if (loopPhase < attackRatio)
                {
                    value = loopPhase / attackRatio;
                }
                else
                {
                    const double decPos = (loopPhase - attackRatio) / juce::jmax (0.001, 1.0 - attackRatio);
                    value = std::pow (1.0 - decPos, 1.8);
                }

                if (! gateHeld)
                    value *= 0.995;

                return static_cast<float> (juce::jlimit (0.0, 1.0, value));
            }

            // Modi: Sustain (Gate + Decay bei Release) und AD (ohne Sustain)
            const double attackCoeff = 1.0 - std::exp (-1.0 / (attackSec * sampleRate));
            const double decayCoeff  = 1.0 - std::exp (-1.0 / (decaySec  * sampleRate));

            switch (stage)
            {
                case Stage::Idle:
                    value = 0.0;
                    break;

                case Stage::Attack:
                    value += (1.0 - value) * attackCoeff;
                    if (value >= 0.998)
                    {
                        value = 1.0;
                        stage = (mode == Mode::Sustain) ? Stage::Sustain : Stage::Decay;
                    }
                    break;

                case Stage::Sustain:
                    value = 1.0;
                    break;

                case Stage::Decay:
                    value += (0.0 - value) * decayCoeff;
                    if (value <= 0.0005)
                    {
                        value = 0.0;
                        stage = Stage::Idle;
                    }
                    break;

                case Stage::Release:
                    value += (0.0 - value) * decayCoeff;
                    if (value <= 0.0005)
                    {
                        value = 0.0;
                        stage = Stage::Idle;
                    }
                    break;
            }

            return static_cast<float> (juce::jlimit (0.0, 1.0, value));
        }

    private:
        enum class Stage { Idle, Attack, Sustain, Decay, Release };

        double sampleRate = 44100.0;
        double value = 0.0;
        double loopPhase = 0.0;
        double attackSec = 0.005;
        double decaySec = 0.35;
        double loopRateHz = 5.0;
        bool gateHeld = false;
        Stage stage = Stage::Idle;
        Mode mode = Mode::Sustain;
    };
}