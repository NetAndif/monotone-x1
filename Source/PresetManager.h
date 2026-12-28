#pragma once

#include <vector>
#include <JuceHeader.h>

namespace monotone_x1
{
    struct PresetSlot
    {
        int index = 0;
        juce::String name;
        juce::ValueTree state;
    };

    class PresetManager : public juce::AudioProcessorValueTreeState::Listener,
                          private juce::Timer
    {
    public:
        static constexpr int defaultSlotCount = 32;
        static constexpr int autoSaveDelayMs  = 400;
        static constexpr int maxNameChars     = 14;

        PresetManager (juce::AudioProcessorValueTreeState& apvtsToUse,
                       const std::vector<const char*>& paramIdsToWatch,
                       int numSlots = defaultSlotCount)
            : apvts (apvtsToUse), watchedParamIds (paramIdsToWatch)
        {
            slots.reserve (static_cast<size_t> (numSlots));

            for (int i = 0; i < numSlots; ++i)
            {
                PresetSlot slot;
                slot.index = i;
                slot.name  = getDefaultSlotName (i);
                slot.state = apvts.copyState();
                slots.push_back (std::move (slot));
            }

            initState = apvts.copyState();

            const auto bankFile = getBankFile();
            if (bankFile.existsAsFile())
            {
                loadBankFromDisk (bankFile);
            }
            else
            {
                applySlotState (0);
                persistBankToDisk();
            }

            for (const auto* paramId : watchedParamIds)
                apvts.addParameterListener (paramId, this);
        }

        ~PresetManager() override
        {
            stopTimer();

            for (const auto* paramId : watchedParamIds)
                apvts.removeParameterListener (paramId, this);
        }

        int getNumSlots() const noexcept { return static_cast<int> (slots.size()); }
        int getCurrentSlotIndex() const noexcept { return currentSlotIndex; }

        static juce::String getDefaultSlotName (int /*slotIndex*/)
        {
            return "INIT BASS";
        }

        juce::String getCurrentSlotName() const
        {
            if (isValidIndex (currentSlotIndex))
                return slots[static_cast<size_t> (currentSlotIndex)].name;

            return {};
        }

        juce::String getFormattedDisplayText() const
        {
            const juce::String numStr = juce::String (currentSlotIndex + 1).paddedLeft ('0', 2);
            return "PRESET: " + numStr + " - " + getCurrentSlotName();
        }

        void setCurrentSlotName (const juce::String& newName)
        {
            if (! isValidIndex (currentSlotIndex))
                return;

            const juce::String cleaned = newName.trim().toUpperCase().substring (0, maxNameChars);
            slots[static_cast<size_t> (currentSlotIndex)].name =
                cleaned.isNotEmpty() ? cleaned : "UNTITLED";

            dirty = true;
            saveSlotAndPersist();
        }

        void selectPreset (int newIndex)
        {
            if (! isValidIndex (newIndex))
                return;

            if (dirty)
                saveSlotAndPersist();

            stopTimer();
            currentSlotIndex = newIndex;
            applySlotState (currentSlotIndex);
        }

        void selectNextPreset()
        {
            if (slots.empty())
                return;

            selectPreset ((currentSlotIndex + 1) % getNumSlots());
        }

        void selectPreviousPreset()
        {
            if (slots.empty())
                return;

            const int total = getNumSlots();
            selectPreset ((currentSlotIndex - 1 + total) % total);
        }

        void resetCurrentSlotToInit()
        {
            if (! isValidIndex (currentSlotIndex) || ! initState.isValid())
                return;

            stopTimer();

            auto& slot = slots[static_cast<size_t> (currentSlotIndex)];
            slot.name  = getDefaultSlotName (currentSlotIndex);
            slot.state = initState.createCopy();

            {
                const juce::ScopedValueSetter<bool> guard (isApplyingPreset, true);
                apvts.replaceState (initState.createCopy());
            }

            dirty = false;
            persistBankToDisk();
        }

        // Speichert nur im Arbeitsspeicher (z. B. vor DAW-State-Export)
        void commitCurrentSlotToMemory()
        {
            stopTimer();

            if (! isValidIndex (currentSlotIndex))
                return;

            slots[static_cast<size_t> (currentSlotIndex)].state = apvts.copyState();
            dirty = false;
        }

        // Schreibt die Preset-Bank auf die Festplatte
        void persistBankToDisk() const
        {
            if (auto xml = exportBankState().createXml())
                xml->writeTo (getBankFile());
        }

        // Speichert im RAM und schreibt auf die Festplatte
        void saveSlotAndPersist()
        {
            commitCurrentSlotToMemory();
            persistBankToDisk();
        }

        juce::ValueTree exportCurrentPresetToValueTree() const
        {
            juce::ValueTree presetTree ("MONOTONE_X1_PRESET");
            presetTree.setProperty ("name", getCurrentSlotName(), nullptr);

            juce::ValueTree paramsTree ("PARAMS");
            for (const char* paramId : watchedParamIds)
            {
                if (paramId == nullptr)
                    continue;

                if (auto* param = apvts.getParameter (paramId))
                    paramsTree.setProperty (paramId, param->getValue(), nullptr);
            }

            presetTree.appendChild (paramsTree, nullptr);
            return presetTree;
        }

        bool importPresetFromValueTree (const juce::ValueTree& presetTree,
                                           const juce::String& fallbackName = {})
        {
            if (! presetTree.isValid() || ! presetTree.hasType ("MONOTONE_X1_PRESET"))
                return false;

            juce::String newName = presetTree.getProperty ("name", fallbackName).toString().trim().toUpperCase();
            if (newName.isEmpty())
                newName = fallbackName.trim().toUpperCase();
            if (newName.isEmpty())
                newName = getDefaultSlotName (currentSlotIndex);
            if (newName.length() > maxNameChars)
                newName = newName.substring (0, maxNameChars);

            const auto paramsTree = presetTree.getChildWithName ("PARAMS");
            if (! paramsTree.isValid())
                return false;

            const juce::ScopedValueSetter<bool> guard (isApplyingPreset, true);
            stopTimer();

            for (const char* paramId : watchedParamIds)
            {
                if (paramId == nullptr || ! paramsTree.hasProperty (paramId))
                    continue;

                if (auto* param = apvts.getParameter (paramId))
                {
                    const float normVal = juce::jlimit (0.0f, 1.0f, static_cast<float> (paramsTree[paramId]));
                    param->beginChangeGesture();
                    param->setValueNotifyingHost (normVal);
                    param->endChangeGesture();
                }
            }

            if (isValidIndex (currentSlotIndex))
                slots[static_cast<size_t> (currentSlotIndex)].name = newName;

            dirty = true;
            saveSlotAndPersist();
            return true;
        }

        juce::ValueTree exportBankState() const
        {
            juce::ValueTree bank ("PRESET_BANK");
            bank.setProperty ("currentSlot", currentSlotIndex, nullptr);

            for (const auto& slot : slots)
            {
                juce::ValueTree entry ("SLOT");
                entry.setProperty ("index", slot.index, nullptr);
                entry.setProperty ("name", slot.name, nullptr);
                entry.appendChild (slot.state.createCopy(), nullptr);
                bank.appendChild (entry, nullptr);
            }

            return bank;
        }

        void importBankState (const juce::ValueTree& bank)
        {
            if (! bank.isValid() || ! bank.hasType ("PRESET_BANK"))
                return;

            const juce::ScopedValueSetter<bool> guard (isApplyingPreset, true);
            stopTimer();

            for (int i = 0; i < bank.getNumChildren(); ++i)
            {
                const auto entry = bank.getChild (i);
                const int idx = entry.getProperty ("index", -1);
                if (isValidIndex (idx))
                {
                    auto& slot = slots[static_cast<size_t> (idx)];
                    slot.name = entry.getProperty ("name", slot.name).toString()
                                     .trim().toUpperCase().substring (0, maxNameChars);
                    if (slot.name.isEmpty())
                        slot.name = getDefaultSlotName (idx);

                    if (entry.getNumChildren() > 0)
                        slot.state = entry.getChild (0).createCopy();
                }
            }

            const int savedSlot = bank.getProperty ("currentSlot", 0);
            currentSlotIndex = isValidIndex (savedSlot) ? savedSlot : 0;
            applySlotState (currentSlotIndex);
            dirty = false;
        }

    private:
        void loadBankFromDisk (const juce::File& file)
        {
            if (auto xml = juce::XmlDocument::parse (file))
            {
                const juce::ValueTree loadedTree = juce::ValueTree::fromXml (*xml);
                if (loadedTree.isValid() && loadedTree.hasType ("PRESET_BANK"))
                {
                    importBankState (loadedTree);
                    return;
                }
            }

            applySlotState (0);
            persistBankToDisk();
        }

        void parameterChanged (const juce::String& /*parameterID*/, float /*newValue*/) override
        {
            if (isApplyingPreset)
                return;

            dirty = true;
            startTimer (autoSaveDelayMs);
        }

        void timerCallback() override
        {
            stopTimer();
            if (dirty)
                saveSlotAndPersist();
        }

        void applySlotState (int slotIdx)
        {
            if (! isValidIndex (slotIdx))
                return;

            const juce::ScopedValueSetter<bool> guard (isApplyingPreset, true);
            const auto& slotState = slots[static_cast<size_t> (slotIdx)].state;
            if (slotState.isValid())
                apvts.replaceState (slotState.createCopy());
        }

        bool isValidIndex (int idx) const noexcept
        {
            return idx >= 0 && idx < static_cast<int> (slots.size());
        }

        static juce::File getPresetDirectory()
        {
           #if JUCE_MAC
            auto dir = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                           .getChildFile ("Application Support")
                           .getChildFile ("MonotoneX1");
           #else
            auto dir = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                           .getChildFile ("NetAndif")
                           .getChildFile ("MonotoneX1");
           #endif

            dir.createDirectory();
            return dir;
        }

        static juce::File getBankFile()
        {
            const auto targetDir  = getPresetDirectory();
            const auto targetFile = targetDir.getChildFile ("presets_bank.xml");

           #if JUCE_MAC
            const auto legacyFile = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                                        .getChildFile ("NetAndif")
                                        .getChildFile ("MonotoneX1")
                                        .getChildFile ("presets_bank.xml");

            if (! targetFile.existsAsFile() && legacyFile.existsAsFile())
                legacyFile.copyFileTo (targetFile);
           #endif

            return targetFile;
        }

        juce::AudioProcessorValueTreeState& apvts;
        std::vector<const char*> watchedParamIds;
        std::vector<PresetSlot> slots;
        juce::ValueTree initState;

        int currentSlotIndex = 0;
        bool dirty = false;
        bool isApplyingPreset = false;
    };
}