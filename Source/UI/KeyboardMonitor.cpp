#include "KeyboardMonitor.h"

namespace monotone_x1::ui
{
    KeyboardMonitor::KeyboardMonitor (int lowest, int highest)
        : lowestNote (lowest), highestNote (highest)
    {
        setInterceptsMouseClicks (false, false);
        clearAllNotes();
    }

    void KeyboardMonitor::setNoteState (int midiNote, bool isDown, uint8_t velocity) noexcept
    {
        if (midiNote < 0 || midiNote >= 128)
            return;

        const uint8_t value = isDown ? juce::jmax<uint8_t> (1, velocity) : 0;
        activeNotes[static_cast<size_t> (midiNote)].store (value, std::memory_order_release);
    }

    void KeyboardMonitor::clearAllNotes() noexcept
    {
        for (auto& entry : activeNotes)
            entry.store (0, std::memory_order_release);
    }

    void KeyboardMonitor::setNoteRange (int lowest, int highest) noexcept
    {
        lowestNote  = juce::jlimit (0, 127, lowest);
        highestNote = juce::jlimit (lowestNote, 127, highest);
    }

    bool KeyboardMonitor::isBlackKey (int midiNote) noexcept
    {
        switch (midiNote % 12)
        {
            case 1: case 3: case 6: case 8: case 10:
                return true;
            default:
                return false;
        }
    }

    void KeyboardMonitor::paint (juce::Graphics& g)
    {
        const auto bounds = getLocalBounds().toFloat();
        if (bounds.isEmpty())
            return;

        int whiteKeyCount = 0;
        for (int note = lowestNote; note <= highestNote; ++note)
            if (! isBlackKey (note))
                ++whiteKeyCount;

        if (whiteKeyCount <= 0)
            return;

        const float whiteWidth = bounds.getWidth() / static_cast<float> (whiteKeyCount);
        const float blackWidth = whiteWidth * 0.62f;
        const float blackHeight = bounds.getHeight() * 0.60f;

        g.setColour (juce::Colour (0xff101215));
        g.fillRect (bounds);

        // 1. Weiße Tasten
        int whiteIndex = 0;
        for (int note = lowestNote; note <= highestNote; ++note)
        {
            if (isBlackKey (note))
                continue;

            const juce::Rectangle<float> keyRect (
                bounds.getX() + static_cast<float> (whiteIndex) * whiteWidth,
                bounds.getY(),
                whiteWidth,
                bounds.getHeight());

            const uint8_t vel = activeNotes[static_cast<size_t> (note)].load (std::memory_order_acquire);
            g.setColour (vel > 0 ? juce::Colour (0xffff9b26) : juce::Colour (0xffd8dce2));
            g.fillRect (keyRect.reduced (0.5f, 0.0f));

            g.setColour (juce::Colour (0xff1b1e24));
            g.drawRect (keyRect, 1.0f);

            ++whiteIndex;
        }

        // 2. Schwarze Tasten darüber
        whiteIndex = 0;
        for (int note = lowestNote; note <= highestNote; ++note)
        {
            if (! isBlackKey (note))
            {
                ++whiteIndex;
                continue;
            }

            const float centerX = bounds.getX() + static_cast<float> (whiteIndex) * whiteWidth;
            const juce::Rectangle<float> keyRect (
                centerX - blackWidth * 0.5f,
                bounds.getY(),
                blackWidth,
                blackHeight);

            const uint8_t vel = activeNotes[static_cast<size_t> (note)].load (std::memory_order_acquire);
            g.setColour (vel > 0 ? juce::Colour (0xffffb85c) : juce::Colour (0xff23272e));
            g.fillRoundedRectangle (keyRect, 1.5f);

            g.setColour (juce::Colours::black);
            g.drawRoundedRectangle (keyRect, 1.5f, 1.0f);
        }
    }
}
