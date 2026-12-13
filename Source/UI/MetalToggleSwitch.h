#pragma once

#include <cmath>
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>

namespace monotone_x1::ui
{
    class MetalToggleSwitch : public juce::Component
    {
    public:
        MetalToggleSwitch (juce::AudioProcessorValueTreeState& apvtsIn,
                           const juce::String& paramIdIn,
                           int numPositionsIn)
            : apvts (apvtsIn),
              paramId (paramIdIn),
              numPositions (juce::jlimit (2, 3, numPositionsIn))
        {
            setRepaintsOnMouseActivity (true);
        }

        int getCurrentIndex() const noexcept
        {
            if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter (paramId)))
                return juce::jlimit (0, numPositions - 1, choice->getIndex());

            if (auto* raw = apvts.getRawParameterValue (paramId))
                return juce::jlimit (0, numPositions - 1, static_cast<int> (std::lround (raw->load())));

            return 0;
        }

        void setIndex (int newIndex) noexcept
        {
            const int clamped = juce::jlimit (0, numPositions - 1, newIndex);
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

            const float size = juce::jmin (bounds.getWidth(), bounds.getHeight());
            const auto cx = bounds.getCentreX();
            const auto cy = bounds.getCentreY();

            // 1. Sockel / Befestigungsring (ca. 2 mm im Durchmesser größer)
            // const float nutRadius = size * 0.40f + 2.8f;
            const float nutRadius = size * 0.48f;
            juce::ColourGradient nutGrad (
                juce::Colour (0xffa8adb3), cx - nutRadius * 0.5f, cy - nutRadius * 0.7f,
                juce::Colour (0xff45494e), cx + nutRadius * 0.6f, cy + nutRadius * 0.8f,
                true);
            g.setGradientFill (nutGrad);
            g.fillEllipse (cx - nutRadius, cy - nutRadius, nutRadius * 2.0f, nutRadius * 2.0f);

            g.setColour (juce::Colour (0xff141618));
            g.drawEllipse (cx - nutRadius, cy - nutRadius, nutRadius * 2.0f, nutRadius * 2.0f, 1.1f);

            // Dunkle Innenbuchse
            const float collarRadius = size * 0.18f;
            g.setColour (juce::Colour (0xff181a1d));
            g.fillEllipse (cx - collarRadius, cy - collarRadius, collarRadius * 2.0f, collarRadius * 2.0f);

            // 2. Kippwinkel (-1.0 = links, 0.0 = Mitte, +1.0 = rechts)
            const int idx = getCurrentIndex();
            float tiltNorm = 0.0f;
            if (numPositions == 2)
                tiltNorm = (idx == 0) ? -1.0f : 1.0f;
            else
                tiltNorm = static_cast<float> (idx - 1);

            const float leverLength = size * 0.44f;
            const float tipX = cx + tiltNorm * leverLength;
            const float tipY = cy - std::abs (tiltNorm) * (size * 0.06f)
                                + (1.0f - std::abs (tiltNorm)) * (size * 0.05f);

            const float baseRadius = size * 0.08f;
            const float tipRadius  = size * 0.10f;

            // 3. Schlagschatten des Hebels + runder Spitze
            {
                const float shadowOffsetX = 2.0f + tiltNorm * 1.5f;
                const float shadowOffsetY = 3.2f;
                g.setColour (juce::Colours::black.withAlpha (0.55f));
                drawTaperedLever (g,
                                cx + shadowOffsetX * 0.4f, cy + shadowOffsetY * 0.4f, baseRadius,
                                tipX + shadowOffsetX, tipY + shadowOffsetY, tipRadius);
            }

            // 4. Konischer Schaft
            juce::ColourGradient shaftGrad (
                juce::Colour (0xffd5dade), juce::jmin (cx, tipX), cy - tipRadius,
                juce::Colour (0xff666c73), juce::jmax (cx, tipX), cy + tipRadius,
                false);
            g.setGradientFill (shaftGrad);
            drawTaperedLever (g, cx, cy, baseRadius, tipX, tipY, tipRadius * 0.88f);

            // 5. Sauber runde Griffspitze mit radialem Chromverlauf
            juce::ColourGradient tipGrad (
                juce::Colour (0xfff5f7fa), tipX - tipRadius * 0.35f, tipY - tipRadius * 0.35f,
                juce::Colour (0xff585e65), tipX + tipRadius * 0.55f, tipY + tipRadius * 0.60f,
                true);
            tipGrad.addColour (0.55, juce::Colour (0xffb8bec6));

            const juce::Rectangle<float> tipRect (tipX - tipRadius, tipY - tipRadius,
                                          tipRadius * 2.0f, tipRadius * 2.0f);
            g.setGradientFill (tipGrad);
            g.fillEllipse (tipRect);

            g.setColour (juce::Colour (0xff1c1f22).withAlpha (0.90f));
            g.drawEllipse (tipRect, 1.0f);

            // Kleiner Glanzpunkt auf der runden Spitze
            g.setColour (juce::Colours::white.withAlpha (0.80f));
            g.fillEllipse (tipX - tipRadius * 0.48f, tipY - tipRadius * 0.52f,
                        tipRadius * 0.55f, tipRadius * 0.42f);
        }

        void mouseDown (const juce::MouseEvent& e) override
        {
            const float relX = e.position.x / juce::jmax (1.0f, static_cast<float> (getWidth()));

            if (numPositions == 2)
            {
                // Bei 2-Wege-Schaltern schaltet ein Klick direkt um
                setIndex (1 - getCurrentIndex());
                return;
            }

            // Bei 3-Wege-Schaltern: Klick links -> 0, Mitte -> 1, rechts -> 2
            // (wenn genau auf die aktive Position geklickt wird, schaltet er einen Schritt weiter)
            int clickedPos = 1;
            if (relX < 0.36f)
                clickedPos = 0;
            else if (relX > 0.64f)
                clickedPos = 2;

            if (clickedPos == getCurrentIndex())
                clickedPos = (getCurrentIndex() + 1) % 3;

            setIndex (clickedPos);
        }

        void mouseDrag (const juce::MouseEvent& e) override
        {
            const float relX = juce::jlimit (0.0f, 1.0f, e.position.x / juce::jmax (1.0f, static_cast<float> (getWidth())));
            if (numPositions == 2)
            {
                setIndex (relX < 0.5f ? 0 : 1);
            }
            else
            {
                if (relX < 0.35f)
                    setIndex (0);
                else if (relX > 0.65f)
                    setIndex (2);
                else
                    setIndex (1);
            }
        }

    private:
        static void drawTaperedLever (juce::Graphics& g,
                                      float x1, float y1, float r1,
                                      float x2, float y2, float r2)
        {
            const float dx = x2 - x1;
            const float dy = y2 - y1;
            const float len = std::hypot (dx, dy);

            if (len < 0.5f)
            {
                g.fillEllipse (x2 - r2, y2 - r2, r2 * 2.0f, r2 * 2.0f);
                return;
            }

            const float nx = -dy / len;
            const float ny =  dx / len;

            juce::Path p;
            p.startNewSubPath (x1 + nx * r1, y1 + ny * r1);
            p.lineTo        (x2 + nx * r2, y2 + ny * r2);
            p.lineTo        (x2 - nx * r2, y2 - ny * r2);
            p.lineTo        (x1 - nx * r1, y1 - ny * r1);
            p.closeSubPath();

            g.fillPath (p);
            g.fillEllipse (x1 - r1, y1 - r1, r1 * 2.0f, r1 * 2.0f);
            g.fillEllipse (x2 - r2, y2 - r2, r2 * 2.0f, r2 * 2.0f);
        }

        juce::AudioProcessorValueTreeState& apvts;
        juce::String paramId;
        int numPositions = 3;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MetalToggleSwitch)
    };
}