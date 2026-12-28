#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace monotone_x1::ui
{
    struct LayoutBounds
    {
        static constexpr float baseWidth  = 1280.0f;
        static constexpr float baseHeight = 560.0f;

        // Oben und unten jeweils um faderExpandY erweitern; Mitte bleibt (y + h / 2)
        static constexpr float faderExpandY = 2.0f;

        // Header & Displays
        static inline const juce::Rectangle<float> displayPresetText { 87.213188f,  28.25819f,  474.34662f, 61.57362f  };
        static inline const juce::Rectangle<float> btnPresetPrev     { 569.62433f,  28.987963f, 48.387714f, 58.024075f };
        static inline const juce::Rectangle<float> btnPresetNext     { 623.07751f,  28.986612f, 48.208595f, 58.026775f };
        static inline const juce::Rectangle<float> displayOctave     { 695.04022f,  28.244711f, 98.101486f, 61.509384f };
        static inline const juce::Rectangle<float> displayMidiCh     { 812.58997f,  28.248587f, 139.91101f, 61.592831f };
        static inline const juce::Rectangle<float> btnSettings       { 985.28809f,  34.888058f, 44.52388f,  46.023884f };
        static inline const juce::Rectangle<float> btnMidiLearn      { 1061.988f,   33.98806f,  44.52388f,  46.02388f  };
        static inline const juce::Rectangle<float> btnPresetFolder   { 1142.7721f,  33.999134f, 44.501732f, 46.001732f };
        static inline const juce::Rectangle<float> keyboardMonitor { 60.0f, 120.0f, 1158.0f, 148.0f };


        // Switches (left panel)
        static inline const juce::Rectangle<float> swWaveform      { 114.53809f,  365.33807f, 12.523825f, 69.523827f };
        static inline const juce::Rectangle<float> swPitchFootage    { 169.86008f,  365.33807f, 12.523825f, 69.523827f };
        static inline const juce::Rectangle<float> swEnvVca          { 230.0f,      334.0f,      28.0f,       28.0f       };
        static inline const juce::Rectangle<float> swEnvVcf          { 230.0f,      441.39999f, 28.0f,       28.0f       };
        static inline const juce::Rectangle<float> swVibratoShape    { 326.25f,     334.0f,      28.0f,       28.0f       };
        static inline const juce::Rectangle<float> swVibratoDest     { 326.25f,     441.39999f, 28.0f,       28.0f       };

        // 12 Vertical Faders (ursprünglich y = 320.0369, h = 146.62622, w = 24.62622)
        static inline const juce::Rectangle<float> fader01Tune       { 421.4299f,   320.0369f - faderExpandY,  24.626219f, 146.62622f + 2.0f * faderExpandY };
        static inline const juce::Rectangle<float> fader02Glide      { 475.33688f,  320.0369f - faderExpandY,  24.626221f, 146.62622f + 2.0f * faderExpandY };
        static inline const juce::Rectangle<float> fader03VibInt     { 530.43689f,  320.0369f - faderExpandY,  24.626221f, 146.62622f + 2.0f * faderExpandY };
        static inline const juce::Rectangle<float> fader04VibSpeed   { 584.83691f,  320.0369f - faderExpandY,  24.626221f, 146.62622f + 2.0f * faderExpandY };
        static inline const juce::Rectangle<float> fader05VcfFreq    { 639.1369f,   320.0369f - faderExpandY,  24.626221f, 146.62622f + 2.0f * faderExpandY };
        static inline const juce::Rectangle<float> fader06VcfEmph    { 694.6369f,   320.0369f - faderExpandY,  24.626221f, 146.62622f + 2.0f * faderExpandY };
        static inline const juce::Rectangle<float> fader07VcfEnv     { 749.33691f,  320.0369f - faderExpandY,  24.626221f, 146.62622f + 2.0f * faderExpandY };
        static inline const juce::Rectangle<float> fader08VcfAttack  { 803.83691f,  320.0369f - faderExpandY,  24.626221f, 146.62622f + 2.0f * faderExpandY };
        static inline const juce::Rectangle<float> fader09VcfDecay   { 858.43591f,  320.0369f - faderExpandY,  24.626221f, 146.62622f + 2.0f * faderExpandY };
        static inline const juce::Rectangle<float> fader10VcaAttack  { 913.1369f,   320.0369f - faderExpandY,  24.626221f, 146.62622f + 2.0f * faderExpandY };
        static inline const juce::Rectangle<float> fader11VcaDecay   { 967.83691f,  320.0369f - faderExpandY,  24.626221f, 146.62622f + 2.0f * faderExpandY };
        static inline const juce::Rectangle<float> fader12Volume     { 1021.7369f,  320.0369f - faderExpandY,  24.626221f, 146.62622f + 2.0f * faderExpandY };

        // Power switch (including SVG group transform matrix)
        static inline const juce::Rectangle<float> swPower           { 1105.2337f,  345.91956f, 44.072323f, 90.97821f  };

        static juce::Rectangle<int> scaleToBounds (juce::Rectangle<float> r,
                                                   juce::Rectangle<int> targetArea) noexcept
        {
            const float sx = static_cast<float> (targetArea.getWidth())  / baseWidth;
            const float sy = static_cast<float> (targetArea.getHeight()) / baseHeight;

            return juce::Rectangle<float> (
                static_cast<float> (targetArea.getX()) + r.getX()      * sx,
                static_cast<float> (targetArea.getY()) + r.getY()      * sy,
                r.getWidth()  * sx,
                r.getHeight() * sy
            ).toNearestInt();
        }
    };
}