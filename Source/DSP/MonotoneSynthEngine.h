#pragma once

#include <array>
#include <vector>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>

#include "PolyBlepOscillator.h"
#include "VibratoLfo.h"
#include "SxEnvelope.h"
#include "SxFilter.h"
#include "../Parameters/ParameterIDs.h"

namespace monotone_x1::dsp
{
    class MonotoneSynthEngine
    {
    public:
        void connectParameters (juce::AudioProcessorValueTreeState& apvts)
        {
            tuneParam        = apvts.getRawParameterValue (params::vcoTune);
            glideParam       = apvts.getRawParameterValue (params::vcoGlide);
            waveformParam    = apvts.getRawParameterValue (params::vcoWaveform);
            footageParam     = apvts.getRawParameterValue (params::vcoPitchFootage);

            vibIntParam      = apvts.getRawParameterValue (params::vibIntensity);
            vibSpeedParam    = apvts.getRawParameterValue (params::vibSpeed);
            vibWaveParam     = apvts.getRawParameterValue (params::vibWaveform);
            vibDestParam     = apvts.getRawParameterValue (params::vibDestination);

            vcfFreqParam     = apvts.getRawParameterValue (params::vcfFrequency);
            vcfEmphParam     = apvts.getRawParameterValue (params::vcfEmphasis);
            vcfEnvParam      = apvts.getRawParameterValue (params::vcfEnvelope);
            vcfAttackParam   = apvts.getRawParameterValue (params::vcfAttack);
            vcfDecayParam    = apvts.getRawParameterValue (params::vcfDecay);
            vcfEnvModeParam  = apvts.getRawParameterValue (params::vcfEnvMode);

            vcaAttackParam   = apvts.getRawParameterValue (params::vcaAttack);
            vcaDecayParam    = apvts.getRawParameterValue (params::vcaDecay);
            vcaEnvModeParam  = apvts.getRawParameterValue (params::vcaEnvMode);
            volumeParam      = apvts.getRawParameterValue (params::masterVolume);

            octaveParam      = apvts.getRawParameterValue (params::globalOctave);
            midiChannelParam = apvts.getRawParameterValue (params::globalMidiChannel);
        }

        void prepare (double newSampleRate, int /*samplesPerBlock*/)
        {
            sampleRate = newSampleRate > 1.0 ? newSampleRate : 44100.0;
            oscillator.prepare (sampleRate);
            vibrato.prepare (sampleRate);
            vcfEnv.prepare (sampleRate);
            vcaEnv.prepare (sampleRate);
            filter.prepare (sampleRate);

            smoothedVolume.reset (sampleRate, 0.015);
            heldNotes.clear();
            heldNotes.reserve (16);
            pitchBendSemitones = 0.0;
        }

        void reset()
        {
            oscillator.reset();
            vcfEnv.reset();
            vcaEnv.reset();
            filter.reset();
            heldNotes.clear();
            pitchBendSemitones = 0.0;
        }

        void renderBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
        {
            const int numSamples = buffer.getNumSamples();
            const int numChannels = buffer.getNumChannels();
            buffer.clear();

            if (numSamples == 0 || numChannels == 0)
                return;

            updateBlockParameters();

            int currentSample = 0;
            for (const auto metadata : midiMessages)
            {
                const int eventSample = juce::jlimit (0, numSamples, metadata.samplePosition);
                if (eventSample > currentSample)
                {
                    renderSamples (buffer, currentSample, eventSample - currentSample);
                    currentSample = eventSample;
                }
                handleMidiEvent (metadata.getMessage());
            }

            if (currentSample < numSamples)
                renderSamples (buffer, currentSample, numSamples - currentSample);
        }

    private:
        void updateBlockParameters()
        {
            const float tune       = tuneParam       != nullptr ? tuneParam->load()       : 0.0f;
            const float glide      = glideParam      != nullptr ? glideParam->load()      : 0.0f;
            const int   waveform   = waveformParam   != nullptr ? static_cast<int> (waveformParam->load())   : 0;
            const int   footage    = footageParam    != nullptr ? static_cast<int> (footageParam->load())    : 2;

            const float vibInt     = vibIntParam     != nullptr ? vibIntParam->load()     : 0.0f;
            const float vibSpeed   = vibSpeedParam   != nullptr ? vibSpeedParam->load()   : 5.0f;
            const int   vibWave    = vibWaveParam    != nullptr ? static_cast<int> (vibWaveParam->load())    : 0;
            vibDestination         = vibDestParam    != nullptr ? static_cast<int> (vibDestParam->load())    : 1;

            vcfBaseFreq            = vcfFreqParam    != nullptr ? vcfFreqParam->load()    : 1200.0f;
            vcfEmphasis            = vcfEmphParam    != nullptr ? vcfEmphParam->load()    : 0.0f;
            vcfEnvDepth            = vcfEnvParam     != nullptr ? vcfEnvParam->load()     : 0.5f;
            const float vcfAtk     = vcfAttackParam  != nullptr ? vcfAttackParam->load()  : 5.0f;
            const float vcfDec     = vcfDecayParam   != nullptr ? vcfDecayParam->load()   : 350.0f;
            const int   vcfMode    = vcfEnvModeParam != nullptr ? static_cast<int> (vcfEnvModeParam->load()) : 2;

            const float vcaAtk     = vcaAttackParam  != nullptr ? vcaAttackParam->load()  : 2.0f;
            const float vcaDec     = vcaDecayParam   != nullptr ? vcaDecayParam->load()   : 400.0f;
            const int   vcaMode    = vcaEnvModeParam != nullptr ? static_cast<int> (vcaEnvModeParam->load()) : 1;
            const float volume     = volumeParam     != nullptr ? volumeParam->load()     : 0.75f;

            globalOctave           = octaveParam     != nullptr ? static_cast<int> (octaveParam->load())     : 0;
            tuneSemitones          = static_cast<double> (tune);

            oscillator.setGlideTimeMs (glide);
            oscillator.setWaveform (waveform);
            oscillator.setFootageIndex (footage);

            vibrato.setParameters (vibSpeed, vibInt, vibWave);

            vcfEnv.setMode (vcfMode);
            vcfEnv.setTimesMs (vcfAtk, vcfDec);
            vcfEnv.setLoopRateHz (vibSpeed);

            vcaEnv.setMode (vcaMode);
            vcaEnv.setTimesMs (vcaAtk, vcaDec);
            vcaEnv.setLoopRateHz (vibSpeed);

            smoothedVolume.setTargetValue (volume);
        }

        void handleMidiEvent (const juce::MidiMessage& msg)
        {
            const int configuredChannel = midiChannelParam != nullptr
                                              ? static_cast<int> (midiChannelParam->load())
                                              : 0;

            if (configuredChannel > 0 && msg.getChannel() > 0 && msg.getChannel() != configuredChannel)
                return;

            if (msg.isNoteOn())
            {
                const int noteNumber = msg.getNoteNumber();
                const bool isLegato = ! heldNotes.empty();

                heldNotes.erase (std::remove (heldNotes.begin(), heldNotes.end(), noteNumber), heldNotes.end());
                heldNotes.push_back (noteNumber);

                // Vibrato wird bei jedem Tastendruck neu gestartet
                vibrato.trigger();

                oscillator.setTargetNote (static_cast<float> (noteNumber), isLegato);
                vcfEnv.noteOn (isLegato);
                vcaEnv.noteOn (isLegato);
            }
            else if (msg.isNoteOff())
            {
                const int noteNumber = msg.getNoteNumber();
                heldNotes.erase (std::remove (heldNotes.begin(), heldNotes.end(), noteNumber), heldNotes.end());

                if (! heldNotes.empty())
                {
                    // Zurück zur letzten noch gehaltenen Note gleiten, Hüllkurven laufen weiter
                    oscillator.setTargetNote (static_cast<float> (heldNotes.back()), true);
                }
                else
                {
                    vcfEnv.noteOff (false);
                    vcaEnv.noteOff (false);
                }
            }
            else if (msg.isAllNotesOff() || msg.isAllSoundOff())
            {
                heldNotes.clear();
                vcfEnv.reset();
                vcaEnv.reset();
            }
            else if (msg.isPitchWheel())
            {
                const double norm = (static_cast<double> (msg.getPitchWheelValue()) - 8192.0) / 8192.0;
                pitchBendSemitones = norm * 2.0;
            }
        }

        void renderSamples (juce::AudioBuffer<float>& buffer, int startSample, int numSamples)
        {
            auto* left  = buffer.getWritePointer (0);
            auto* right = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;

            for (int i = 0; i < numSamples; ++i)
            {
                const float vibVal = vibrato.processSample();
                const double vcoVibSemitones = (vibDestination == 0) ? static_cast<double> (vibVal) * 1.5 : 0.0;
                const float  vcfVibMod       = (vibDestination == 2) ? vibVal : 0.0f;

                const float oscSample = oscillator.processSample (
                    tuneSemitones + pitchBendSemitones + vcoVibSemitones,
                    0.0,
                    globalOctave);

                const float vcfEnvVal = vcfEnv.processSample();
                const float vcaEnvVal = vcaEnv.processSample();

                filter.setParameters (vcfBaseFreq, vcfEmphasis, vcfEnvDepth, vcfEnvVal, vcfVibMod);
                const float filtered = filter.processSample (oscSample);

                const float outSample = filtered * vcaEnvVal * smoothedVolume.getNextValue() * 0.65f;

                const int idx = startSample + i;
                left[idx] = outSample;
                if (right != nullptr)
                    right[idx] = outSample;
            }
        }

        double sampleRate = 44100.0;

        PolyBlepOscillator oscillator;
        VibratoLfo vibrato;
        SxEnvelope vcfEnv;
        SxEnvelope vcaEnv;
        SxFilter filter;

        std::vector<int> heldNotes;
        double pitchBendSemitones = 0.0;
        double tuneSemitones = 0.0;
        int globalOctave = 0;
        int vibDestination = 1;

        float vcfBaseFreq = 1200.0f;
        float vcfEmphasis = 0.0f;
        float vcfEnvDepth = 0.5f;

        juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedVolume { 0.75f };

        std::atomic<float>* tuneParam        = nullptr;
        std::atomic<float>* glideParam       = nullptr;
        std::atomic<float>* waveformParam    = nullptr;
        std::atomic<float>* footageParam     = nullptr;
        std::atomic<float>* vibIntParam      = nullptr;
        std::atomic<float>* vibSpeedParam    = nullptr;
        std::atomic<float>* vibWaveParam     = nullptr;
        std::atomic<float>* vibDestParam     = nullptr;
        std::atomic<float>* vcfFreqParam     = nullptr;
        std::atomic<float>* vcfEmphParam     = nullptr;
        std::atomic<float>* vcfEnvParam      = nullptr;
        std::atomic<float>* vcfAttackParam   = nullptr;
        std::atomic<float>* vcfDecayParam    = nullptr;
        std::atomic<float>* vcfEnvModeParam  = nullptr;
        std::atomic<float>* vcaAttackParam   = nullptr;
        std::atomic<float>* vcaDecayParam    = nullptr;
        std::atomic<float>* vcaEnvModeParam  = nullptr;
        std::atomic<float>* volumeParam      = nullptr;
        std::atomic<float>* octaveParam      = nullptr;
        std::atomic<float>* midiChannelParam = nullptr;
    };
}