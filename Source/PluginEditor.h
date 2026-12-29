#pragma once

#include <array>
#include <functional>
#include <memory>
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "UI/MonotoneX1Layout.h"
#include "UI/SlideSwitch.h"
#include "UI/MetalToggleSwitch.h"
#include "UI/SxFaderLookAndFeel.h"
#if defined(MONOTONE_X1_ENABLE_KEYBOARD) && MONOTONE_X1_ENABLE_KEYBOARD
 #include "UI/KeyboardMonitor.h"
#endif

class MonotoneX1AudioProcessorEditor : public juce::AudioProcessorEditor,
                                      private juce::Timer
{
public:
    explicit MonotoneX1AudioProcessorEditor (MonotoneX1AudioProcessor&);
    ~MonotoneX1AudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct PresetLabelContextMenuListener : public juce::MouseListener
    {
        explicit PresetLabelContextMenuListener (MonotoneX1AudioProcessorEditor& ownerEditor)
            : editor (ownerEditor) {}

        void mouseDown (const juce::MouseEvent& e) override
        {
            if (e.mods.isPopupMenu())
                editor.showPresetContextMenu (e.getScreenPosition());
        }

        MonotoneX1AudioProcessorEditor& editor;
    };

    struct CycleButtonMouseListener : public juce::MouseListener
    {
        explicit CycleButtonMouseListener (std::function<void (bool reverse)> callback)
            : onCycle (std::move (callback)) {}

        void mouseDown (const juce::MouseEvent& e) override
        {
            if (e.mods.isLeftButtonDown() && onCycle)
                onCycle (e.mods.isShiftDown());
        }

        void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override
        {
            if (wheel.deltaY == 0.0f || ! onCycle)
                return;

            onCycle (wheel.deltaY < 0.0f);
            juce::ignoreUnused (e);
        }

        std::function<void (bool reverse)> onCycle;
    };

    void timerCallback() override;
    void setupFader (juce::Slider& slider);
    void updatePresetLabelFont();
    void syncPresetDisplay (bool forceRepaint);
    void commitPresetNameFromEditor();
    void showPresetContextMenu (juce::Point<int> screenPos);
    void cycleOctave (bool reverse);
    void cycleMidiChannel (bool reverse);
    void openAudioMidiOptions();
    void applyUiScale (double newScale);
    void exportCurrentPresetToFile();
    void importPresetIntoCurrentSlot();

    MonotoneX1AudioProcessor& audioProcessor;

    juce::Image backgroundImage;
    juce::Typeface::Ptr lcdTypeface;

    // Custom LookAndFeel für die 12 polierten schwarzen Fader-Kappen
    monotone_x1::ui::SxFaderLookAndFeel faderLookAndFeel;

    // 12 Fader + APVTS-Attachments
    std::array<juce::Slider, 12> faders;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, 12> faderAttachments;

    // 2 Schiebeschalter (graue Kunststoffkappen)
    std::unique_ptr<monotone_x1::ui::SlideSwitch> swWaveform;
    std::unique_ptr<monotone_x1::ui::SlideSwitch> swPitchFootage;

    // 4 Metall-Kippschalter
    std::unique_ptr<monotone_x1::ui::MetalToggleSwitch> swEnvVca;
    std::unique_ptr<monotone_x1::ui::MetalToggleSwitch> swEnvVcf;
    std::unique_ptr<monotone_x1::ui::MetalToggleSwitch> swVibratoShape;
    std::unique_ptr<monotone_x1::ui::MetalToggleSwitch> swVibratoDest;

    // Header-Preset-Label & Buttons
    juce::Label presetNameLabel;
    juce::TextButton btnOctaveCycle;
    juce::TextButton btnMidiChCycle;
    juce::TextButton btnPresetPrev;
    juce::TextButton btnPresetNext;
    juce::TextButton btnSettings;
    juce::TextButton btnMidiLearn;
    juce::TextButton btnPresetFolder;

    #if defined(MONOTONE_X1_ENABLE_KEYBOARD) && MONOTONE_X1_ENABLE_KEYBOARD
        std::unique_ptr<monotone_x1::ui::KeyboardMonitor> keyboardMonitor;
    #endif

    double currentUiScale = 1.0;

    const juce::String versionString { MONOTONE_VERSION_STRING };

    std::unique_ptr<juce::FileChooser> activeFileChooser;

    PresetLabelContextMenuListener presetLabelMenuListener { *this };
    CycleButtonMouseListener octaveClickListener { [this] (bool reverse) { cycleOctave (reverse); } };
    CycleButtonMouseListener midiChClickListener { [this] (bool reverse) { cycleMidiChannel (reverse); } };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MonotoneX1AudioProcessorEditor)
};
