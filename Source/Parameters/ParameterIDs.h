#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace monotone_x1::params
{
    // 12 Fader
    inline constexpr const char* vcoTune        = "vco_tune";
    inline constexpr const char* vcoGlide       = "vco_glide";
    inline constexpr const char* vibIntensity   = "vib_intensity";
    inline constexpr const char* vibSpeed       = "vib_speed";
    inline constexpr const char* vcfFrequency   = "vcf_frequency";
    inline constexpr const char* vcfEmphasis    = "vcf_emphasis";
    inline constexpr const char* vcfEnvelope    = "vcf_envelope";
    inline constexpr const char* vcfAttack      = "vcf_attack";
    inline constexpr const char* vcfDecay       = "vcf_decay";
    inline constexpr const char* vcaAttack      = "vca_attack";
    inline constexpr const char* vcaDecay       = "vca_decay";
    inline constexpr const char* masterVolume   = "master_volume";

    // 6 Switches
    inline constexpr const char* vcoWaveform     = "vco_waveform";
    inline constexpr const char* vcoPitchFootage = "vco_pitch_footage";
    inline constexpr const char* vcaEnvMode      = "vca_env_mode";
    inline constexpr const char* vcfEnvMode      = "vcf_env_mode";
    inline constexpr const char* vibWaveform     = "vib_waveform";
    inline constexpr const char* vibDestination  = "vib_destination";

    // Header / Global
    inline constexpr const char* globalOctave      = "global_octave";
    inline constexpr const char* globalMidiChannel = "global_midi_channel";

    inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout layout;

        auto makeTimeRange = [] (float minMs, float maxMs, float skew = 0.3f)
        {
            return juce::NormalisableRange<float> (minMs, maxMs, 0.1f, skew);
        };

        // VCO
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { vcoTune, 1 }, "Tune",
            juce::NormalisableRange<float> (-12.0f, 12.0f, 0.01f), 0.0f));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { vcoGlide, 1 }, "Glide",
            makeTimeRange (0.0f, 2000.0f, 0.35f), 0.0f));

        layout.add (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { vcoWaveform, 1 }, "Waveform",
            juce::StringArray { "Saw", "Pulse Narrow", "Pulse Medium", "Pulse Wide" }, 0));

        layout.add (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { vcoPitchFootage, 1 }, "Pitch",
            juce::StringArray { "4'", "8'", "16'", "32'" }, 1)); // Default 8'

        // Vibrato
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { vibIntensity, 1 }, "Vibrato Intensity",
            juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f, 0.5f), 0.0f));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { vibSpeed, 1 }, "Vibrato Speed",
            juce::NormalisableRange<float> (0.2f, 25.0f, 0.01f, 0.4f), 5.0f));

        layout.add (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { vibWaveform, 1 }, "Vibrato Waveform",
            juce::StringArray { "Triangle", "Square" }, 0));

        layout.add (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { vibDestination, 1 }, "Vibrato Destination",
            juce::StringArray { "VCO", "Off", "VCF" }, 1)); // Default Off

        // VCF
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { vcfFrequency, 1 }, "VCF Frequency",
            juce::NormalisableRange<float> (20.0f, 18000.0f, 0.1f, 0.15f), 1200.0f));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { vcfEmphasis, 1 }, "VCF Emphasis",
            juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { vcfEnvelope, 1 }, "VCF Envelope",
            juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.5f));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { vcfAttack, 1 }, "VCF Attack",
            makeTimeRange (1.0f, 3000.0f, 0.3f), 5.0f));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { vcfDecay, 1 }, "VCF Decay",
            makeTimeRange (10.0f, 5000.0f, 0.3f), 350.0f));

        layout.add (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { vcfEnvMode, 1 }, "VCF Envelope Mode",
            juce::StringArray { "Loop", "Sustain", "AD" }, 2)); // Default AD

        // VCA & Master
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { vcaAttack, 1 }, "VCA Attack",
            makeTimeRange (1.0f, 3000.0f, 0.3f), 2.0f));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { vcaDecay, 1 }, "VCA Decay",
            makeTimeRange (10.0f, 5000.0f, 0.3f), 400.0f));

        layout.add (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { vcaEnvMode, 1 }, "VCA Envelope Mode",
            juce::StringArray { "Loop", "Sustain", "AD" }, 1)); // Default Sustain

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { masterVolume, 1 }, "Volume",
            juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f, 0.5f), 0.75f));

        // Global Header Controls
        layout.add (std::make_unique<juce::AudioParameterInt> (
            juce::ParameterID { globalOctave, 1 }, "Octave", -2, 2, 0));

        layout.add (std::make_unique<juce::AudioParameterInt> (
            juce::ParameterID { globalMidiChannel, 1 }, "MIDI Channel", 0, 16, 1));

        return layout;
    }
}