#pragma once

#include <vector>
#include <JuceHeader.h>
#include "Parameters/ParameterIDs.h"
#include "DSP/MonotoneSynthEngine.h"
#include "PresetManager.h"
#if defined(MONOTONE_X1_ENABLE_KEYBOARD) && MONOTONE_X1_ENABLE_KEYBOARD
 #include <array>
 #include <atomic>
 #include <cstdint>
#endif

class MonotoneX1AudioProcessor : public juce::AudioProcessor
{
public:
    MonotoneX1AudioProcessor();
    ~MonotoneX1AudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #if ! JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::UndoManager undoManager;
    juce::AudioProcessorValueTreeState apvts;
    monotone_x1::PresetManager presetManager;

    #if defined(MONOTONE_X1_ENABLE_KEYBOARD) && MONOTONE_X1_ENABLE_KEYBOARD
    public:
        uint8_t getMonitorNoteVelocity (int midiNote) const noexcept
        {
            if (midiNote < 0 || midiNote >= 128)
                return 0;

            return monitorNotes[static_cast<size_t> (midiNote)].load (std::memory_order_acquire);
        }

        void clearMonitorNotes() noexcept
        {
            for (auto& note : monitorNotes)
                note.store (0, std::memory_order_release);
        }

    private:
     std::array<std::atomic<uint8_t>, 128> monitorNotes {};
    #endif

private:
    static std::vector<const char*> getPresetParameterIds();

    monotone_x1::dsp::MonotoneSynthEngine synthEngine;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MonotoneX1AudioProcessor)
};