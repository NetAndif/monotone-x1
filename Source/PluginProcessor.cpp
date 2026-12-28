#include "PluginProcessor.h"
#include "PluginEditor.h"

std::vector<const char*> MonotoneX1AudioProcessor::getPresetParameterIds()
{
    return {
        monotone_x1::params::vcoWaveform,
        monotone_x1::params::vcoPitchFootage,
        monotone_x1::params::vcaEnvMode,
        monotone_x1::params::vcfEnvMode,
        monotone_x1::params::vibWaveform,
        monotone_x1::params::vibDestination,
        monotone_x1::params::vcoTune,
        monotone_x1::params::vcoGlide,
        monotone_x1::params::vibIntensity,
        monotone_x1::params::vibSpeed,
        monotone_x1::params::vcfFrequency,
        monotone_x1::params::vcfEmphasis,
        monotone_x1::params::vcfEnvelope,
        monotone_x1::params::vcfAttack,
        monotone_x1::params::vcfDecay,
        monotone_x1::params::vcaAttack,
        monotone_x1::params::vcaDecay,
        monotone_x1::params::masterVolume
    };
}

MonotoneX1AudioProcessor::MonotoneX1AudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
    : AudioProcessor (BusesProperties()
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, &undoManager, "PARAMETERS", monotone_x1::params::createParameterLayout()),
      presetManager (apvts, getPresetParameterIds(), monotone_x1::PresetManager::defaultSlotCount)
#else
    : apvts (*this, &undoManager, "PARAMETERS", monotone_x1::params::createParameterLayout()),
      presetManager (apvts, getPresetParameterIds(), monotone_x1::PresetManager::defaultSlotCount)
#endif
{
    synthEngine.connectParameters (apvts);
}

const juce::String MonotoneX1AudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool MonotoneX1AudioProcessor::acceptsMidi() const
{
    return true;
}

bool MonotoneX1AudioProcessor::producesMidi() const
{
    return false;
}

bool MonotoneX1AudioProcessor::isMidiEffect() const
{
    return false;
}

double MonotoneX1AudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int MonotoneX1AudioProcessor::getNumPrograms()
{
    return 1;
}

int MonotoneX1AudioProcessor::getCurrentProgram()
{
    return 0;
}

void MonotoneX1AudioProcessor::setCurrentProgram (int)
{
}

const juce::String MonotoneX1AudioProcessor::getProgramName (int)
{
    return {};
}

void MonotoneX1AudioProcessor::changeProgramName (int, const juce::String&)
{
}

void MonotoneX1AudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    synthEngine.prepare (sampleRate, samplesPerBlock);
}

void MonotoneX1AudioProcessor::releaseResources()
{
    synthEngine.reset();
    #if defined(MONOTONE_X1_ENABLE_KEYBOARD) && MONOTONE_X1_ENABLE_KEYBOARD
        clearMonitorNotes();
    #endif
}

#if ! JucePlugin_PreferredChannelConfigurations
bool MonotoneX1AudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}
#endif

void MonotoneX1AudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    for (auto i = getTotalNumInputChannels(); i < getTotalNumOutputChannels(); ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

   #if defined(MONOTONE_X1_ENABLE_KEYBOARD) && MONOTONE_X1_ENABLE_KEYBOARD
    for (const auto metadata : midiMessages)
    {
        const auto msg = metadata.getMessage();
        if (msg.isNoteOn() && msg.getVelocity() > 0)
        {
            monitorNotes[static_cast<size_t> (msg.getNoteNumber())].store (
                static_cast<uint8_t> (juce::jlimit (1, 127, static_cast<int> (msg.getVelocity()))),
                std::memory_order_release);
        }
        else if (msg.isNoteOff() || msg.isNoteOn() || msg.isAllNotesOff() || msg.isAllSoundOff())
        {
            if (msg.isNoteOff() || msg.isNoteOn())
                monitorNotes[static_cast<size_t> (msg.getNoteNumber())].store (0, std::memory_order_release);
            else
                clearMonitorNotes();
        }
    }
   #endif

    synthEngine.renderBlock (buffer, midiMessages);
}

bool MonotoneX1AudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* MonotoneX1AudioProcessor::createEditor()
{
    return new MonotoneX1AudioProcessorEditor (*this);
}

void MonotoneX1AudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    presetManager.commitCurrentSlotToMemory();

    juce::ValueTree rootState ("MONOTONE_X1_STATE");
    rootState.appendChild (apvts.copyState(), nullptr);
    rootState.appendChild (presetManager.exportBankState(), nullptr);

    if (auto xml = rootState.createXml())
        copyXmlToBinary (*xml, destData);
}

void MonotoneX1AudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState == nullptr)
        return;

    const juce::ValueTree rootState = juce::ValueTree::fromXml (*xmlState);
    if (! rootState.isValid())
        return;

    const auto bankTree = rootState.getChildWithName ("PRESET_BANK");
    if (bankTree.isValid())
        presetManager.importBankState (bankTree);

    const auto apvtsTree = rootState.getChildWithName (apvts.state.getType());
    if (apvtsTree.isValid())
        apvts.replaceState (apvtsTree);
    else if (rootState.hasType (apvts.state.getType()))
        apvts.replaceState (rootState);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MonotoneX1AudioProcessor();
}