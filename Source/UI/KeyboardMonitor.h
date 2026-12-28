#pragma once

#include <array>
#include <atomic>
#include <juce_core/juce_core.h>
#include <juce_gui_basics/juce_gui_basics.h>

namespace monotone_x1::ui
{
    class KeyboardMonitor : public juce::Component
    {
    public:
        KeyboardMonitor (int lowestNote = 36, int highestNote = 84);

        void setNoteState (int midiNote, bool isDown, uint8_t velocity = 0) noexcept;
        void clearAllNotes() noexcept;
        void setNoteRange (int lowestNote, int highestNote) noexcept;

        void paint (juce::Graphics& g) override;

    private:
        static bool isBlackKey (int midiNote) noexcept;

        int lowestNote  = 36;
        int highestNote = 84;

        // 0 = aus, 1..127 = Velocity der aktiven Note
        std::array<std::atomic<uint8_t>, 128> activeNotes {};

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KeyboardMonitor)
    };
}
