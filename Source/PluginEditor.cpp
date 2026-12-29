#include "PluginEditor.h"
#include <cmath>

#if __has_include ("BinaryData.h")
 #include "BinaryData.h"
 #define HAS_MONOTONE_BINARY_DATA 1
#else
 #define HAS_MONOTONE_BINARY_DATA 0
#endif

#if __has_include (<juce_audio_plugin_client/Standalone/juce_StandaloneFilterWindow.h>)
 #include <juce_audio_plugin_client/Standalone/juce_StandaloneFilterWindow.h>
 #define HAS_STANDALONE_FILTER_WINDOW 1
#else
 #define HAS_STANDALONE_FILTER_WINDOW 0
#endif

namespace
{
    constexpr std::array<const char*, 12> kFaderParamIds
    {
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

    constexpr std::array<double, 4> kUiScalePresets { 0.50, 0.75, 1.00, 1.25 };

    juce::PropertiesFile::Options makeMonotonePropsOptions()
    {
        juce::PropertiesFile::Options opts;
        opts.applicationName     = "MonotoneX1";
        opts.filenameSuffix      = "settings";
        opts.folderName          = "NetAndif/MonotoneX1";
        opts.osxLibrarySubFolder = "Application Support";
        opts.storageFormat       = juce::PropertiesFile::storeAsXML;
        return opts;
    }

    double snapUiScale (double raw) noexcept
    {
        double best = 1.0;
        double bestDiff = std::abs (raw - best);

        for (double preset : kUiScalePresets)
        {
            const double diff = std::abs (raw - preset);
            if (diff < bestDiff)
            {
                bestDiff = diff;
                best = preset;
            }
        }
        return best;
    }

    double loadSavedUiScale()
    {
        juce::PropertiesFile props (makeMonotonePropsOptions());
        return snapUiScale (props.getDoubleValue ("uiScale", 1.0));
    }

    void saveUiScale (double scale)
    {
        juce::PropertiesFile props (makeMonotonePropsOptions());
        props.setValue ("uiScale", snapUiScale (scale));
        props.saveIfNeeded();
    }
}

MonotoneX1AudioProcessorEditor::MonotoneX1AudioProcessorEditor (MonotoneX1AudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
   #if HAS_MONOTONE_BINARY_DATA
    backgroundImage = juce::ImageCache::getFromMemory (BinaryData::background_main_png,
                                                       BinaryData::background_main_pngSize);
    lcdTypeface = juce::Typeface::createSystemTypefaceFor (BinaryData::RobotoCondensedRegular_ttf,
                                                           BinaryData::RobotoCondensedRegular_ttfSize);
   #endif

    // 12 Fader mit SxFaderLookAndFeel initialisieren
    for (size_t i = 0; i < faders.size(); ++i)
    {
        setupFader (faders[i]);
        addAndMakeVisible (faders[i]);
        faderAttachments[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
            audioProcessor.apvts, kFaderParamIds[i], faders[i]);
    }

    // 2 Schiebeschalter (Waveform & Pitch/Footage)
    swWaveform = std::make_unique<monotone_x1::ui::SlideSwitch> (
        audioProcessor.apvts, monotone_x1::params::vcoWaveform, 4);
    addAndMakeVisible (*swWaveform);

    swPitchFootage = std::make_unique<monotone_x1::ui::SlideSwitch> (
        audioProcessor.apvts, monotone_x1::params::vcoPitchFootage, 4);
    addAndMakeVisible (*swPitchFootage);

    // 4 Metall-Kippschalter (Envelope VCA/VCF & Vibrato Shape/Dest)
    swEnvVca = std::make_unique<monotone_x1::ui::MetalToggleSwitch> (
        audioProcessor.apvts, monotone_x1::params::vcaEnvMode, 3);
    addAndMakeVisible (*swEnvVca);

    swEnvVcf = std::make_unique<monotone_x1::ui::MetalToggleSwitch> (
        audioProcessor.apvts, monotone_x1::params::vcfEnvMode, 3);
    addAndMakeVisible (*swEnvVcf);

    swVibratoShape = std::make_unique<monotone_x1::ui::MetalToggleSwitch> (
        audioProcessor.apvts, monotone_x1::params::vibWaveform, 2);
    addAndMakeVisible (*swVibratoShape);

    swVibratoDest = std::make_unique<monotone_x1::ui::MetalToggleSwitch> (
        audioProcessor.apvts, monotone_x1::params::vibDestination, 3);
    addAndMakeVisible (*swVibratoDest);

    // Preset-Label mit Doppelklick-Umbenennung und Rechtsklick-Reset
    presetNameLabel.setJustificationType (juce::Justification::centredLeft);
    presetNameLabel.setEditable (false, true, false);
    presetNameLabel.setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    presetNameLabel.setColour (juce::Label::backgroundWhenEditingColourId, juce::Colour (0xff1a1208));
    presetNameLabel.setColour (juce::Label::outlineWhenEditingColourId, juce::Colour (0xffff9b26));
    presetNameLabel.setColour (juce::Label::textColourId, juce::Colour (0xffff9b26));
    presetNameLabel.setColour (juce::Label::textWhenEditingColourId, juce::Colour (0xffffb85c));
    presetNameLabel.setText (audioProcessor.presetManager.getFormattedDisplayText(),
                             juce::dontSendNotification);

    presetNameLabel.onEditorShow = [this]
    {
        if (auto* ed = presetNameLabel.getCurrentTextEditor())
        {
            ed->setInputRestrictions (monotone_x1::PresetManager::maxNameChars);
            ed->setFont (presetNameLabel.getFont());
            ed->setText (audioProcessor.presetManager.getCurrentSlotName(), false);
            ed->selectAll();
        }
    };

    presetNameLabel.onEditorHide = [this]
    {
        commitPresetNameFromEditor();
    };

    presetNameLabel.setMouseCursor (juce::MouseCursor::PointingHandCursor);
    presetNameLabel.addMouseListener (&presetLabelMenuListener, false);
    addAndMakeVisible (presetNameLabel);

    // Header: Linksklick = +, Shift+Linksklick = -, Mausrad = Scroll
    btnOctaveCycle.setAlpha (0.0f);
    btnOctaveCycle.setMouseCursor (juce::MouseCursor::PointingHandCursor);
    btnOctaveCycle.addMouseListener (&octaveClickListener, false);
    addAndMakeVisible (btnOctaveCycle);

    btnMidiChCycle.setAlpha (0.0f);
    btnMidiChCycle.setMouseCursor (juce::MouseCursor::PointingHandCursor);
    btnMidiChCycle.addMouseListener (&midiChClickListener, false);
    addAndMakeVisible (btnMidiChCycle);

    // Preset Prev / Next Buttons
    btnPresetPrev.setAlpha (0.0f);
    btnPresetPrev.setMouseCursor (juce::MouseCursor::PointingHandCursor);
    btnPresetPrev.onClick = [this]
    {
        audioProcessor.presetManager.selectPreviousPreset();
        syncPresetDisplay (true);
    };
    addAndMakeVisible (btnPresetPrev);

    btnPresetNext.setAlpha (0.0f);
    btnPresetNext.setMouseCursor (juce::MouseCursor::PointingHandCursor);
    btnPresetNext.onClick = [this]
    {
        audioProcessor.presetManager.selectNextPreset();
        syncPresetDisplay (true);
    };
    addAndMakeVisible (btnPresetNext);

    // Settings-Icon: Audio / MIDI Options & UI-Skalierung
    btnSettings.setAlpha (0.0f);
    btnSettings.setMouseCursor (juce::MouseCursor::PointingHandCursor);
    btnSettings.onClick = [this] { openAudioMidiOptions(); };
    addAndMakeVisible (btnSettings);

    // Share-Icon (btnMidiLearn): aktuelles Preset als Datei exportieren
    btnMidiLearn.setAlpha (0.0f);
    btnMidiLearn.setMouseCursor (juce::MouseCursor::PointingHandCursor);
    btnMidiLearn.onClick = [this] { exportCurrentPresetToFile(); };
    addAndMakeVisible (btnMidiLearn);

    // Folder-Icon (btnPresetFolder): Preset aus Datei laden und aktuellen Slot überschreiben
    btnPresetFolder.setAlpha (0.0f);
    btnPresetFolder.setMouseCursor (juce::MouseCursor::PointingHandCursor);
    btnPresetFolder.onClick = [this] { importPresetIntoCurrentSlot(); };
    addAndMakeVisible (btnPresetFolder);

   #if defined(MONOTONE_X1_ENABLE_KEYBOARD) && MONOTONE_X1_ENABLE_KEYBOARD
    keyboardMonitor = std::make_unique<monotone_x1::ui::KeyboardMonitor> (41, 84);
    addAndMakeVisible (*keyboardMonitor);
   #endif

    setResizable (true, true);
    setResizeLimits (640, 280, 2560, 1120);
    getConstrainer()->setFixedAspectRatio (1280.0 / 560.0);

    currentUiScale = loadSavedUiScale();
    setSize (juce::roundToInt (monotone_x1::ui::LayoutBounds::baseWidth  * currentUiScale),
             juce::roundToInt (monotone_x1::ui::LayoutBounds::baseHeight * currentUiScale));

    updatePresetLabelFont();
    startTimerHz (15);
}

MonotoneX1AudioProcessorEditor::~MonotoneX1AudioProcessorEditor()
{
    stopTimer();
    saveUiScale (currentUiScale);
    activeFileChooser.reset();
    presetNameLabel.removeMouseListener (&presetLabelMenuListener);
    btnOctaveCycle.removeMouseListener (&octaveClickListener);
    btnMidiChCycle.removeMouseListener (&midiChClickListener);

    for (auto& fader : faders)
        fader.setLookAndFeel (nullptr);
}

void MonotoneX1AudioProcessorEditor::setupFader (juce::Slider& slider)
{
    slider.setLookAndFeel (&faderLookAndFeel);
    slider.setSliderStyle (juce::Slider::LinearVertical);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setColour (juce::Slider::trackColourId, juce::Colours::transparentBlack);
    slider.setColour (juce::Slider::backgroundColourId, juce::Colours::transparentBlack);
}

void MonotoneX1AudioProcessorEditor::updatePresetLabelFont()
{
    using monotone_x1::ui::LayoutBounds;
    const auto presetRect = LayoutBounds::scaleToBounds (LayoutBounds::displayPresetText, getLocalBounds());
    const float fontHeight = static_cast<float> (presetRect.getHeight()) * 0.56f;

    juce::Font displayFont = (lcdTypeface != nullptr)
                                 ? juce::Font (juce::FontOptions (lcdTypeface).withHeight (fontHeight))
                                 : juce::Font (juce::FontOptions (fontHeight));

    presetNameLabel.setFont (displayFont);

    if (auto* ed = presetNameLabel.getCurrentTextEditor())
        ed->setFont (displayFont);
}

void MonotoneX1AudioProcessorEditor::syncPresetDisplay (bool forceRepaint)
{
    if (! presetNameLabel.isBeingEdited())
    {
        const auto formatted = audioProcessor.presetManager.getFormattedDisplayText();
        if (presetNameLabel.getText() != formatted)
            presetNameLabel.setText (formatted, juce::dontSendNotification);
    }

    if (swWaveform != nullptr)     swWaveform->repaint();
    if (swPitchFootage != nullptr) swPitchFootage->repaint();
    if (swEnvVca != nullptr)       swEnvVca->repaint();
    if (swEnvVcf != nullptr)       swEnvVcf->repaint();
    if (swVibratoShape != nullptr) swVibratoShape->repaint();
    if (swVibratoDest != nullptr)  swVibratoDest->repaint();

    if (forceRepaint)
        repaint();
}

void MonotoneX1AudioProcessorEditor::commitPresetNameFromEditor()
{
    const juce::String raw = presetNameLabel.getText();
    const int dashPos = raw.indexOf (" - ");
    const juce::String cleanName = (dashPos >= 0) ? raw.substring (dashPos + 3) : raw;

    audioProcessor.presetManager.setCurrentSlotName (cleanName);
    presetNameLabel.setText (audioProcessor.presetManager.getFormattedDisplayText(),
                             juce::dontSendNotification);
    giveAwayKeyboardFocus();
    repaint();
}

void MonotoneX1AudioProcessorEditor::showPresetContextMenu (juce::Point<int> screenPos)
{
    juce::PopupMenu menu;
    menu.addItem (1, "Reset Slot to Init");

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea ({ screenPos.x, screenPos.y, 1, 1 }),
                        [this] (int chosenId)
                        {
                            if (chosenId == 1)
                            {
                                audioProcessor.presetManager.resetCurrentSlotToInit();
                                syncPresetDisplay (true);
                            }
                        });
}

void MonotoneX1AudioProcessorEditor::cycleOctave (bool reverse)
{
    if (auto* param = dynamic_cast<juce::AudioParameterInt*> (
            audioProcessor.apvts.getParameter (monotone_x1::params::globalOctave)))
    {
        constexpr int minOct = -2;
        constexpr int maxOct =  2;
        const int current = param->get();

        const int next = reverse
            ? ((current <= minOct) ? maxOct : (current - 1))
            : ((current >= maxOct) ? minOct : (current + 1));

        param->beginChangeGesture();
        *param = next;
        param->endChangeGesture();
        repaint();
    }
}

void MonotoneX1AudioProcessorEditor::cycleMidiChannel (bool reverse)
{
    if (auto* param = dynamic_cast<juce::AudioParameterInt*> (
            audioProcessor.apvts.getParameter (monotone_x1::params::globalMidiChannel)))
    {
        constexpr int minCh =  0;
        constexpr int maxCh = 16;
        const int current = param->get();

        const int next = reverse
            ? ((current <= minCh) ? maxCh : (current - 1))
            : ((current >= maxCh) ? minCh : (current + 1));

        param->beginChangeGesture();
        *param = next;
        param->endChangeGesture();
        repaint();
    }
}

void MonotoneX1AudioProcessorEditor::applyUiScale (double newScale)
{
    const double snapped = snapUiScale (newScale);
    currentUiScale = snapped;

    setSize (juce::roundToInt (monotone_x1::ui::LayoutBounds::baseWidth  * snapped),
             juce::roundToInt (monotone_x1::ui::LayoutBounds::baseHeight * snapped));

    saveUiScale (snapped);
}

void MonotoneX1AudioProcessorEditor::openAudioMidiOptions()
{
    enum MenuIds
    {
        idAudioMidiDialog = 1,
        idDawHostInfo     = 2,
        idScaleBase       = 100,
        idAbout           = 200
    };

    bool isStandalone = false;

   #if HAS_STANDALONE_FILTER_WINDOW
    isStandalone = juce::JUCEApplicationBase::isStandaloneApp()
                   && (juce::StandalonePluginHolder::getInstance() != nullptr);
   #endif

    juce::PopupMenu menu;

    if (isStandalone)
        menu.addItem (idAudioMidiDialog, "Audio / MIDI Settings...");
    else
        menu.addItem (idDawHostInfo, "Audio / MIDI (managed by host)", false, false);

    juce::PopupMenu scaleSubMenu;
    for (size_t i = 0; i < kUiScalePresets.size(); ++i)
    {
        const double scale = kUiScalePresets[i];
        const int percent = juce::roundToInt (scale * 100.0);
        const bool isCurrent = std::abs (currentUiScale - scale) < 0.001;

        scaleSubMenu.addItem (idScaleBase + static_cast<int> (i),
                              juce::String (percent) + "%",
                              true,
                              isCurrent);
    }

    menu.addSeparator();
    menu.addSubMenu ("UI Scale", scaleSubMenu);
    menu.addSeparator();
    menu.addItem (idAbout, "About");

    const auto options = juce::PopupMenu::Options()
                             .withTargetComponent (&btnSettings);

    juce::Component::SafePointer<MonotoneX1AudioProcessorEditor> safeThis (this);

    menu.showMenuAsync (options, [safeThis] (int result)
    {
        if (safeThis == nullptr || result == 0)
            return;

        if (result == idAudioMidiDialog)
        {
           #if HAS_STANDALONE_FILTER_WINDOW
            if (auto* holder = juce::StandalonePluginHolder::getInstance())
                holder->showAudioSettingsDialog();
           #endif
            return;
        }

        if (result >= idScaleBase
            && result < idScaleBase + static_cast<int> (kUiScalePresets.size()))
        {
            const double chosen = kUiScalePresets[static_cast<size_t> (result - idScaleBase)];
            safeThis->applyUiScale (chosen);
            return;
        }

        if (result == idAbout)
        {
            const juce::String aboutText =
                "monotone X1 v" + juce::String (MONOTONE_VERSION_STRING) + " by NetAndif" + juce::newLine + juce::newLine + "(https://www.github.com/NetAndif/monotone-x1)";
            juce::AlertWindow::showMessageBoxAsync (
                juce::MessageBoxIconType::InfoIcon,
                "About",
                aboutText);
        }
    });
}

void MonotoneX1AudioProcessorEditor::exportCurrentPresetToFile()
{
    audioProcessor.presetManager.commitCurrentSlotToMemory();

    juce::String safeName = audioProcessor.presetManager.getCurrentSlotName().trim();
    if (safeName.isEmpty())
        safeName = "PRESET";
    safeName = juce::File::createLegalFileName (safeName);

    const auto initialDir = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                              .getChildFile ("NetAndif")
                              .getChildFile ("MonotoneX1");
    initialDir.createDirectory();

    const auto defaultFile = initialDir.getChildFile (safeName + ".mx1preset");

    activeFileChooser = std::make_unique<juce::FileChooser> (
        "Export Preset",
        defaultFile,
        "*.mx1preset;*.xml");

    activeFileChooser->launchAsync (
        juce::FileBrowserComponent::saveMode
        | juce::FileBrowserComponent::canSelectFiles
        | juce::FileBrowserComponent::warnAboutOverwriting,
        [this] (const juce::FileChooser& chooser)
        {
            const auto result = chooser.getResult();
            activeFileChooser.reset();

            if (result == juce::File {})
                return;

            juce::File targetFile = result;
            if (! targetFile.hasFileExtension (".mx1preset") && ! targetFile.hasFileExtension (".xml"))
                targetFile = targetFile.withFileExtension (".mx1preset");

            const auto tree = audioProcessor.presetManager.exportCurrentPresetToValueTree();
            if (auto xml = tree.createXml())
                xml->writeTo (targetFile);
        });
}

void MonotoneX1AudioProcessorEditor::importPresetIntoCurrentSlot()
{
    const auto initialDir = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                              .getChildFile ("NetAndif")
                              .getChildFile ("MonotoneX1");

    activeFileChooser = std::make_unique<juce::FileChooser> (
        "Load Preset into Current Slot",
        initialDir.exists() ? initialDir : juce::File {},
        "*.mx1preset;*.xml");

    activeFileChooser->launchAsync (
        juce::FileBrowserComponent::openMode
        | juce::FileBrowserComponent::canSelectFiles,
        [this] (const juce::FileChooser& chooser)
        {
            const auto result = chooser.getResult();
            activeFileChooser.reset();

            if (! result.existsAsFile())
                return;

            std::unique_ptr<juce::XmlElement> xml (juce::XmlDocument::parse (result));
            if (xml == nullptr)
                return;

            const juce::ValueTree tree = juce::ValueTree::fromXml (*xml);
            const juce::String fallbackName = result.getFileNameWithoutExtension();

            if (audioProcessor.presetManager.importPresetFromValueTree (tree, fallbackName))
                syncPresetDisplay (true);
        });
}

void MonotoneX1AudioProcessorEditor::timerCallback()
{
    // Hält Schalter, Preset-Label und LCD-Anzeigen auch bei DAW-Automation / Preset-Wechsel synchron
    syncPresetDisplay (false);

   #if defined(MONOTONE_X1_ENABLE_KEYBOARD) && MONOTONE_X1_ENABLE_KEYBOARD
    if (keyboardMonitor != nullptr)
    {
        bool changed = false;
        for (int note = 0; note < 128; ++note)
        {
            const uint8_t vel = audioProcessor.getMonitorNoteVelocity (note);
            keyboardMonitor->setNoteState (note, vel > 0, vel);
            changed = true;
        }
        if (changed)
            keyboardMonitor->repaint();
    }
   #endif

    repaint();
}

void MonotoneX1AudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black);

    if (backgroundImage.isValid())
        g.drawImageWithin (backgroundImage, 0, 0, getWidth(), getHeight(), juce::RectanglePlacement::stretchToFit);

    using monotone_x1::ui::LayoutBounds;
    const auto area = getLocalBounds();

    const auto octRect  = LayoutBounds::scaleToBounds (LayoutBounds::displayOctave, area);
    const auto midiRect = LayoutBounds::scaleToBounds (LayoutBounds::displayMidiCh, area);

    const float fontHeight = presetNameLabel.getFont().getHeight();
    juce::Font displayFont = (lcdTypeface != nullptr)
                                 ? juce::Font (juce::FontOptions (lcdTypeface).withHeight (fontHeight))
                                 : juce::Font (juce::FontOptions (fontHeight));

    g.setFont (displayFont);
    g.setColour (juce::Colour (0xffff9b26)); // Vintage Orange LCD

    const int octVal = static_cast<int> (audioProcessor.apvts.getRawParameterValue (monotone_x1::params::globalOctave)->load());
    const juce::String octText = "OCT: " + (octVal > 0 ? ("+" + juce::String (octVal)) : juce::String (octVal));
    g.drawText (octText, octRect, juce::Justification::centred, true);

    const int chVal = static_cast<int> (audioProcessor.apvts.getRawParameterValue (monotone_x1::params::globalMidiChannel)->load());
    const juce::String chText = (chVal == 0) ? "MIDI: ALL" : ("MIDI: CH " + juce::String (chVal));
    g.drawText (chText, midiRect, juce::Justification::centred, true);
}

void MonotoneX1AudioProcessorEditor::resized()
{
    using monotone_x1::ui::LayoutBounds;
    const auto area = getLocalBounds();

    const std::array<juce::Rectangle<float>, 12> faderRects
    {
        LayoutBounds::fader01Tune,
        LayoutBounds::fader02Glide,
        LayoutBounds::fader03VibInt,
        LayoutBounds::fader04VibSpeed,
        LayoutBounds::fader05VcfFreq,
        LayoutBounds::fader06VcfEmph,
        LayoutBounds::fader07VcfEnv,
        LayoutBounds::fader08VcfAttack,
        LayoutBounds::fader09VcfDecay,
        LayoutBounds::fader10VcaAttack,
        LayoutBounds::fader11VcaDecay,
        LayoutBounds::fader12Volume
    };

    // Leicht horizontal erweitern, damit der überstehende weiße Teiler-Strich
    // links und rechts der Fader-Kappe nicht abgeschnitten wird
    for (size_t i = 0; i < faders.size(); ++i)
        faders[i].setBounds (LayoutBounds::scaleToBounds (faderRects[i], area).expanded (6, 0));

    swWaveform    ->setBounds (LayoutBounds::scaleToBounds (LayoutBounds::swWaveform,     area));
    swPitchFootage->setBounds (LayoutBounds::scaleToBounds (LayoutBounds::swPitchFootage, area));
    swEnvVca      ->setBounds (LayoutBounds::scaleToBounds (LayoutBounds::swEnvVca,       area));
    swEnvVcf      ->setBounds (LayoutBounds::scaleToBounds (LayoutBounds::swEnvVcf,       area));
    swVibratoShape->setBounds (LayoutBounds::scaleToBounds (LayoutBounds::swVibratoShape, area));
    swVibratoDest ->setBounds (LayoutBounds::scaleToBounds (LayoutBounds::swVibratoDest,  area));

    presetNameLabel.setBounds (LayoutBounds::scaleToBounds (LayoutBounds::displayPresetText, area).reduced (14, 0));
    btnPresetPrev  .setBounds (LayoutBounds::scaleToBounds (LayoutBounds::btnPresetPrev,     area));
    btnPresetNext  .setBounds (LayoutBounds::scaleToBounds (LayoutBounds::btnPresetNext,     area));
    btnOctaveCycle .setBounds (LayoutBounds::scaleToBounds (LayoutBounds::displayOctave,     area));
    btnMidiChCycle .setBounds (LayoutBounds::scaleToBounds (LayoutBounds::displayMidiCh,     area));
    btnSettings    .setBounds (LayoutBounds::scaleToBounds (LayoutBounds::btnSettings,     area));
    btnMidiLearn   .setBounds (LayoutBounds::scaleToBounds (LayoutBounds::btnMidiLearn,    area));
    btnPresetFolder.setBounds (LayoutBounds::scaleToBounds (LayoutBounds::btnPresetFolder, area));

   #if defined(MONOTONE_X1_ENABLE_KEYBOARD) && MONOTONE_X1_ENABLE_KEYBOARD
    if (keyboardMonitor != nullptr)
        keyboardMonitor->setBounds (
            monotone_x1::ui::LayoutBounds::scaleToBounds (
                monotone_x1::ui::LayoutBounds::keyboardMonitor, area));
   #endif

    swEnvVca      ->setBounds (LayoutBounds::scaleToBounds (LayoutBounds::swEnvVca,       area).expanded (6, 4));
    swEnvVcf      ->setBounds (LayoutBounds::scaleToBounds (LayoutBounds::swEnvVcf,       area).expanded (6, 4));
    swVibratoShape->setBounds (LayoutBounds::scaleToBounds (LayoutBounds::swVibratoShape, area).expanded (6, 4));
    swVibratoDest ->setBounds (LayoutBounds::scaleToBounds (LayoutBounds::swVibratoDest,  area).expanded (6, 4));

    updatePresetLabelFont();
}
