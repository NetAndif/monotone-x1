#pragma once

#include <cmath>
#include <juce_gui_basics/juce_gui_basics.h>

namespace monotone_x1::ui
{
    class SxFaderLookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        int getSliderThumbRadius (juce::Slider&) override
        {
            return 9; // Feintuning des Laufwegs Richtung 0 und 4
        }

        void drawLinearSlider (juce::Graphics& g,
                             int x, int y, int width, int height,
                             float sliderPos,
                             float /*minSliderPos*/, float /*maxSliderPos*/,
                             juce::Slider::SliderStyle style,
                             juce::Slider& slider) override
        {
            if (style != juce::Slider::LinearVertical)
            {
                LookAndFeel_V4::drawLinearSlider (g, x, y, width, height,
                                                  sliderPos, 0.0f, 0.0f, style, slider);
                return;
            }

            const auto bounds = juce::Rectangle<float> (static_cast<float> (x),
                                                       static_cast<float> (y),
                                                       static_cast<float> (width),
                                                       static_cast<float> (height));

            const float capWidth  = juce::jmax (10.0f, bounds.getWidth());
            const float capHeight = juce::jlimit (10.0f, 20.0f, bounds.getHeight() * 0.13f);

            // Skaliert proportional mit der aktuellen Fader-Höhe statt fixer Pixel
            const float endMargin = juce::jmax (4.0f, bounds.getHeight() * 0.06f);
            const float clampedCenterY = juce::jlimit (bounds.getY() + endMargin,
                                                       bounds.getBottom() - endMargin,
                                                       sliderPos);

            const juce::Rectangle<float> capRect (bounds.getCentreX() - capWidth * 0.5f,
                                                  clampedCenterY - capHeight * 0.5f,
                                                  capWidth,
                                                  capHeight);

            // Schlagschatten unter der Kappe
            g.setColour (juce::Colours::black.withAlpha (0.60f));
            g.fillRoundedRectangle (capRect.translated (1.0f, 2.2f), 2.0f);

            // Rechteckige Kappe in glänzendem Schwarz mit vertikalem Glanzverlauf
            juce::ColourGradient glossGrad (
                juce::Colour (0xff4d5259), capRect.getX(), capRect.getY(),
                juce::Colour (0xff121417), capRect.getX(), capRect.getBottom(),
                false);
            glossGrad.addColour (0.20, juce::Colour (0xff2e3238));
            glossGrad.addColour (0.55, juce::Colour (0xff16181c));
            glossGrad.addColour (0.85, juce::Colour (0xff24282e));

            g.setGradientFill (glossGrad);
            g.fillRoundedRectangle (capRect, 2.0f);

            // Feiner Glanz-Reflex entlang der oberen Kante
            g.setColour (juce::Colours::white.withAlpha (0.28f));
            g.drawLine (capRect.getX() + 2.0f, capRect.getY() + 1.2f,
                        capRect.getRight() - 2.0f, capRect.getY() + 1.2f, 1.0f);

            // Mittiger weißer Teiler-Strich innerhalb der Kappe (Sandwich-Optik)
            const float grooveY = std::round (clampedCenterY);
            const float innerInset = 2.0f;

            g.setColour (juce::Colours::black.withAlpha (0.85f));
            g.drawLine (capRect.getX() + innerInset, grooveY + 1.1f,
                        capRect.getRight() - innerInset, grooveY + 1.1f, 1.2f);

            g.setColour (juce::Colour (0xfff2f4f7));
            g.drawLine (capRect.getX() + innerInset, grooveY,
                        capRect.getRight() - innerInset, grooveY, 1.4f);

            // Dunkler Außenrand
            g.setColour (juce::Colour (0xff090a0c));
            g.drawRoundedRectangle (capRect, 2.0f, 1.1f);
        }
    };
}