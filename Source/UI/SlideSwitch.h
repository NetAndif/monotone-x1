#pragma once

#include <cmath>
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>

namespace monotone_x1::ui
{
    class SlideSwitch : public juce::Component
    {
    public:
        SlideSwitch (juce::AudioProcessorValueTreeState& apvtsIn,
                     const juce::String& paramIdIn,
                     int numStepsIn)
            : apvts (apvtsIn),
              paramId (paramIdIn),
              numSteps (juce::jmax (2, numStepsIn))
        {
            setRepaintsOnMouseActivity (true);
        }

        int getCurrentIndex() const noexcept
        {
            if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter (paramId)))
                return juce::jlimit (0, numSteps - 1, choice->getIndex());

            if (auto* raw = apvts.getRawParameterValue (paramId))
                return juce::jlimit (0, numSteps - 1, static_cast<int> (std::lround (raw->load())));

            return 0;
        }

        void setIndex (int newIndex) noexcept
        {
            const int clamped = juce::jlimit (0, numSteps - 1, newIndex);
            if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter (paramId)))
            {
                if (choice->getIndex() != clamped)
                {
                    choice->beginChangeGesture();
                    *choice = clamped;
                    choice->endChangeGesture();
                    repaint();
                }
            }
        }

        void paint (juce::Graphics& g) override
        {
            const auto bounds = getLocalBounds().toFloat();
            if (bounds.isEmpty())
                return;

            const int idx = getCurrentIndex();
            const float normPos = (numSteps > 1)
                                      ? static_cast<float> (idx) / static_cast<float> (numSteps - 1)
                                      : 0.0f;

            // Kappenbreite minimal unter der Element-Breite, Kappenhoehe kompakt fuer 4 Raststufen
            const float capWidth  = juce::jmax (6.0f, bounds.getWidth() * 0.97f);
            const float capHeight = juce::jlimit (10.0f, bounds.getHeight() * 0.36f, bounds.getHeight() * 0.32f);

            const float usableTravel = juce::jmax (0.0f, bounds.getHeight() - capHeight);
            const float capX = bounds.getCentreX() - capWidth * 0.5f;
            const float capY = bounds.getY() + normPos * usableTravel;

            const juce::Rectangle<float> capRect (capX, capY, capWidth, capHeight);

            // Dezenter Schatten unter der Kappe
            g.setColour (juce::Colours::black.withAlpha (0.55f));
            g.fillRoundedRectangle (capRect.translated (0.0f, 1.5f), 2.0f);

            // Grauer Kunststoffkoerper mit leichtem vertikalem Verlauf
            juce::ColourGradient plasticGrad (
                juce::Colour (0xff9b9fa4), capRect.getX(), capRect.getY(),
                juce::Colour (0xff6e7277), capRect.getX(), capRect.getBottom(),
                false);
            g.setGradientFill (plasticGrad);
            g.fillRoundedRectangle (capRect, 2.0f);

            // Feine Oberkanten-Aufhellung & dunkler Rahmen
            g.setColour (juce::Colour (0xffbcc0c4).withAlpha (0.65f));
            g.drawLine (capRect.getX() + 1.5f, capRect.getY() + 1.0f,
                        capRect.getRight() - 1.5f, capRect.getY() + 1.0f, 1.0f);

            g.setColour (juce::Colour (0xff181a1c));
            g.drawRoundedRectangle (capRect, 2.0f, 1.0f);

            // Feiner schwarzer horizontaler Strich exakt in der Mitte der Kappe
            const float centerY = std::round (capRect.getCentreY());
            const float lineInset = juce::jmax (2.0f, capWidth * 0.16f);
            g.setColour (juce::Colour (0xff101112));
            g.drawLine (capRect.getX() + lineInset, centerY,
                        capRect.getRight() - lineInset, centerY, 1.25f);
        }

        void mouseDown (const juce::MouseEvent& e) override
        {
            updateFromMouseY (e.position.y);
        }

        void mouseDrag (const juce::MouseEvent& e) override
        {
            updateFromMouseY (e.position.y);
        }

    private:
        void updateFromMouseY (float yPos)
        {
            const auto bounds = getLocalBounds().toFloat();
            if (bounds.getHeight() <= 1.0f || numSteps <= 1)
                return;

            const float capHeight = juce::jlimit (10.0f, bounds.getHeight() * 0.32f, bounds.getHeight() * 0.28f);
            const float halfCap = capHeight * 0.5f;
            const float minCenter = bounds.getY() + halfCap;
            const float maxCenter = bounds.getBottom() - halfCap;

            const float clampedCenter = juce::jlimit (minCenter, maxCenter, yPos);
            const float norm = (maxCenter > minCenter)
                                   ? (clampedCenter - minCenter) / (maxCenter - minCenter)
                                   : 0.0f;

            const int targetStep = juce::jlimit (0, numSteps - 1,
                                               static_cast<int> (std::lround (norm * static_cast<float> (numSteps - 1))));
            setIndex (targetStep);
        }

        juce::AudioProcessorValueTreeState& apvts;
        juce::String paramId;
        int numSteps = 4;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SlideSwitch)
    };
}