// RoutedMidi v0.2.11.11 · Build 107 · 30.12.2026 · Pre-Alpha (Phase 1)
#include "PluginEditor.h"
#include "MidiModel.h"
#include "Settings.h"
#include "ChoiceWindow.h"
#include "LedTicker.h"
#include <juce_audio_utils/juce_audio_utils.h>

#if JucePlugin_Build_Standalone
 juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();   // wird im JUCE-Header gebraucht
 #include <juce_audio_plugin_client/Standalone/juce_StandaloneFilterWindow.h>
#endif

// Einstellungsdatei der Standalone-App (nullptr im Plugin), siehe RoutedMidi::sharedSettings
static juce::PropertiesFile* standaloneSettings()
{
   #if JucePlugin_Build_Standalone
    if (auto* holder = juce::StandalonePluginHolder::getInstance())
        if (auto* f = dynamic_cast<juce::PropertiesFile*> (holder->settings.get()))
            if (f->getFile() == RoutedMidi::settingsOptions().getDefaultFile())
                return f;
   #endif
    return nullptr;
}

// Produktakzent (Magenta), Basis-Theme Carbon
static const juce::Colour carbonAccent (0xffff4fb3);

// Farben, Glas und Glanz kommen aus DisplayStyle.h
using RoutedMidi::colKanal;
using RoutedMidi::colUebers;
using RoutedMidi::colMidiIn;
using RoutedMidi::colMidiOut;
using RoutedMidi::colHost;
using RoutedMidi::colZustand;
using RoutedMidi::glossSlope;
using RoutedMidi::glossBandW;

// Mittelpunkt-Zeichen explizit als UTF-8 (unabhaengig vom Quelltext-Zeichensatz des Compilers)
static juce::String middot()
{
    return juce::String::fromUTF8 ("\xc2\xb7");
}

RoutedMidiEditor::RoutedMidiEditor (RoutedMidiProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    RoutedMidi::sharedSettings() = &standaloneSettings;
    setLookAndFeel (&carbonLnf);

    // Frei skalierbar: Breite und Hoehe getrennt, Mausrad zoomt beides
    constrainer.setSizeLimits (420, 320, 4096, 1600);
    setConstrainer (&constrainer);
    setResizable (true, true);
    const auto size = RoutedMidi::savedWindowSize();
    setSize (size.x, size.y);

    addAndMakeVisible (versionLabel);
    versionLabel.setText (juce::String ("RoutedMidi  ") + middot() + "  Version " + ROUTEDMIDI_VERSION
                              + "  " + middot() + "  Build " + ROUTEDMIDI_BUILD,
                          juce::dontSendNotification);
    versionLabel.setJustificationType (juce::Justification::centred);
    versionLabel.setColour (juce::Label::textColourId, juce::Colour (0xff6b6e7c));
    addAndMakeVisible (gearButton);
    addAndMakeVisible (bulbButton);
    addAndMakeVisible (supportButton);
    addAndMakeVisible (presetsButton);
    addAndMakeVisible (tunerButton);
    addAndMakeVisible (housiButton);
    addAndMakeVisible (editButton);
    addAndMakeVisible (lockButton);
    addChildComponent (nameEditor);
    addAndMakeVisible (downloadButton);
    addAndMakeVisible (updateLabel);

    weaveTile = RoutedMidi::makeWeaveTile();
    housiLogo = juce::Drawable::createFromImageData (BinaryData::HousiLogoNeuWeiss_svg, (size_t) BinaryData::HousiLogoNeuWeiss_svgSize);

    // Housi-Logo unten rechts als Knopf (Display-Stil, Farbe Wein wie HOST). Zeigt nur die Druck-Rueckmeldung; eine Aktion ist noch nicht festgelegt.
    housiButton.setTooltip ("Housi");
    housiButton.setIcon ([this] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour)
    {
        if (housiLogo != nullptr)
            housiLogo->drawWithin (g, r.expanded (5.0f, 0.0f), juce::RectanglePlacement::centred | juce::RectanglePlacement::onlyReduceInSize, 1.0f);
    });
    housiButton.onClick = [this] { startTicker (TickerMode::once); };   // LED-Lauftext: ROUTEDMIDI BY BLUEMLIFIGGER HOUSI

    // Jeder Klick irgendwo im Plugin setzt die Ruhezeit zurueck und beendet den Standby-Lauftext
    activity.onActivity = [this] { onUserActivity(); };
    addMouseListener (&activity, true);
    titleLogo = juce::Drawable::createFromImageData (BinaryData::RoutedMidiTitel_svg, (size_t) BinaryData::RoutedMidiTitel_svgSize);

    gearButton.onClick = [this] { RoutedMidi::openSettingsWindow (settingsWindow); };
    bulbButton.onClick = [this] { RoutedMidi::openTipsWindow (tipsWindow); };
    supportButton.onClick = [this] { RoutedMidi::openSupportWindow (supportWindow); };

    // Presets: Fenster zur Wahl und Verwaltung. Die Wahl setzt Bank und LED, sie sendet nichts.
    // Tuner: normaler Knopf, sendet bei jedem Klick CC 27 = 127 auf dem gespeicherten Kanal (Standard 1).
    // Beendet wird der Tuner am Geraet mit einer der Tasten A, B, C oder D.
    tunerButton.setTooltip (RoutedMidi::de ("Tuner des Ger\xc3\xa4ts aufrufen (CC 27, Wert 127)"));
    tunerButton.onClick = [this]
    {
        processor.queueMessages (RoutedMidi::tunerMessage (processor.channel.load()));
    };

    presetsButton.onClick = [this]
    {
        juce::Component::SafePointer<RoutedMidiEditor> safe (this);
        RoutedMidi::openPresetsWindow (presetsWindow,
            [safe] () -> std::pair<int, int>
            {
                if (safe == nullptr)
                    return { 0, 0 };
                return { safe->processor.bank.load(), safe->processor.pc.load() };
            },
            [safe] (int bank, int led)
            {
                if (safe == nullptr)
                    return;
                safe->processor.bank = bank;
                safe->processor.pc = led;
                safe->processor.triggerNote = led;
                safe->repaint();
            });
    };

    // Stift: Namen des aktuellen Presets bearbeiten (Haken oder Enter speichert, Esc verwirft)
    editButton.setTooltip ("Name bearbeiten");
    editButton.setIcon ([this] (juce::Graphics& g, juce::Rectangle<float> b, juce::Colour c)
    {
        const float w = juce::jmin (b.getWidth(), b.getHeight());
        const auto ctr = b.getCentre();
        g.setColour (c);
        if (renaming)
        {
            juce::Path tick;
            tick.startNewSubPath (ctr.x - w * 0.38f, ctr.y);
            tick.lineTo (ctr.x - w * 0.10f, ctr.y + w * 0.28f);
            tick.lineTo (ctr.x + w * 0.40f, ctr.y - w * 0.30f);
            g.strokePath (tick, juce::PathStrokeType (2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        else
        {
            juce::Path pencil;
            pencil.addRectangle (-w * 0.11f, -w * 0.42f, w * 0.22f, w * 0.62f);
            pencil.addTriangle (-w * 0.11f, w * 0.22f, w * 0.11f, w * 0.22f, 0.0f, w * 0.44f);
            g.fillPath (pencil, juce::AffineTransform::rotation (juce::MathConstants<float>::pi * 0.25f).translated (ctr.x, ctr.y));
        }
    });
    editButton.onClick = [this]
    {
        if (renaming)
            finishRename (true);
        else
            startRename();
    };

    nameEditor.setMultiLine (false);
    nameEditor.setReturnKeyStartsNewLine (false);
    nameEditor.setInputRestrictions (24);
    nameEditor.setJustification (juce::Justification::centred);
    nameEditor.setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff0b0e18));
    nameEditor.setColour (juce::TextEditor::textColourId, juce::Colour (0xffeef1f6));
    nameEditor.setColour (juce::TextEditor::outlineColourId, carbonAccent);
    nameEditor.setColour (juce::TextEditor::focusedOutlineColourId, carbonAccent);
    nameEditor.onReturnKey = [this] { finishRename (true); };
    nameEditor.onEscapeKey = [this] { finishRename (false); };

    // Anzeige sperren: LED-Klicks werden ignoriert
    displayLocked = RoutedMidi::displayLocked();
    lockButton.setClickingTogglesState (true);
    lockButton.setToggleState (displayLocked, juce::dontSendNotification);
    lockButton.setButtonText ("Anzeige sperren");
    lockButton.setTooltip ("Anzeige sperren");
    // Schloss-Symbol: geschlossen = gesperrt, offen = frei
    lockButton.setIcon ([this] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
    {
        const float s = 19.14f * 1.25f;   // feste Symbolgroesse 19,14 x 1,25 (22.11.2026), unabhaengig von der Knopfform; waechst aus der Mitte
        const float cx = r.getCentreX();
        const auto body = juce::Rectangle<float> (s * 0.95f, s * 0.62f).withCentre ({ cx, r.getCentreY() + s * 0.25f });
        const float w = body.getWidth() * 0.58f, rad = w * 0.5f, lift = displayLocked ? 0.0f : s * 0.22f;
        const float archY = body.getY() - s * 0.22f + (displayLocked ? 0.0f : -lift);

        juce::Path shackle;
        shackle.startNewSubPath (cx - rad, body.getY());
        shackle.lineTo (cx - rad, archY);
        shackle.addCentredArc (cx, archY, rad, rad, 0.0f, -juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi, false);
        shackle.lineTo (cx + rad, displayLocked ? body.getY() : archY + s * 0.12f);
        g.setColour (c);
        g.strokePath (shackle, juce::PathStrokeType (s * 0.15f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.fillRoundedRectangle (body, s * 0.12f);

        g.setColour (juce::Colour (0xff15161a));
        g.fillEllipse (juce::Rectangle<float> (s * 0.17f, s * 0.17f).withCentre (body.getCentre().translated (0.0f, -s * 0.03f)));
        g.fillRect (juce::Rectangle<float> (s * 0.07f, s * 0.2f).withCentre (body.getCentre().translated (0.0f, s * 0.1f)));
    });
    lockButton.onClick = [this]
    {
        releaseLed();
        displayLocked = lockButton.getToggleState();
        RoutedMidi::setDisplayLocked (displayLocked);
        repaint();
    };
    downloadButton.onClick = [this] { RoutedMidi::openDownloadWindow (pendingUpdate); };
    downloadButton.setVisible (false);
    updateLabel.setText ({}, juce::dontSendNotification);
    updateLabel.setJustificationType (juce::Justification::centredLeft);
    updateChecker.onResult = [safe = juce::Component::SafePointer<RoutedMidiEditor> (this)] (RoutedMidi::UpdateInfo info)
    {
        if (safe != nullptr)
            safe->showUpdateResult (info);
    };

    startTimerHz (30);

    if (RoutedMidi::autoUpdateEnabled())
        updateChecker.start();
}

RoutedMidiEditor::~RoutedMidiEditor()
{
    stopTimer();
    removeMouseListener (&activity);
    releaseLed();
    RoutedMidi::setSavedWindowSize (getWidth(), getHeight());
    setLookAndFeel (nullptr);
}

void RoutedMidiEditor::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& wheel)
{
    if (wheel.deltaY == 0.0f)
        return;

    const float f = wheel.deltaY > 0.0f ? 1.1f : 1.0f / 1.1f;
    setSize (juce::jlimit (420, 4096, juce::roundToInt ((float) getWidth() * f)),
             juce::jlimit (320, 1600, juce::roundToInt ((float) getHeight() * f)));
}

juce::Rectangle<int> RoutedMidiEditor::scaled (juce::Rectangle<int> r) const
{
    const float s = uiScale();
    return { juce::roundToInt ((float) r.getX() * s), juce::roundToInt ((float) r.getY() * s),
             juce::roundToInt ((float) r.getWidth() * s), juce::roundToInt ((float) r.getHeight() * s) };
}

void RoutedMidiEditor::paint (juce::Graphics& g)
{
    // Carbon-Basis (siehe Carbon-Theme.md) mit Produktakzent Magenta
    juce::ColourGradient body (juce::Colour (0xff35383e), 0.0f, 0.0f,
                               juce::Colour (0xff1a1c1f), 0.0f, (float) getHeight(), false);
    g.setGradientFill (body);
    g.fillAll();

    g.addTransform (juce::AffineTransform::scale (uiScale()));

    // Ein gemeinsames, schraeges Lichtband laeuft langsam von links nach rechts ueber alle Displays und Knoepfe
    // (siehe globalSweep). sweepX = Lage des Bandes auf Hoehe 0.
    const float W = designWidth();
    sweepX = currentSweep();

    drawCarbon (g, juce::Rectangle<float> (0.0f, 0.0f, W, baseH).reduced (8.0f), 10.0f);

    // Titel oben links in der Ecke, ueber den Displays (Entwurfskoordinaten)
    // Oberflaeche wie bei den Knoepfen: dunkles, leuchtendes Glas mit Glanzschicht und dem gemeinsamen, schraegen Lichtband
    if (titleLogo != nullptr)
    {
        if (titlePath.isEmpty() && ! titleArea.isEmpty())
        {
            titlePath = titleLogo->getOutlineAsPath();
            if (! titlePath.isEmpty())
                titlePath.applyTransform (juce::RectanglePlacement (juce::RectanglePlacement::xLeft | juce::RectanglePlacement::yMid
                                                                    | juce::RectanglePlacement::onlyReduceInSize)
                                              .getTransformToFit (titlePath.getBounds(), titleArea));
        }

        if (titlePath.isEmpty())   // Notbehelf, falls die Umrisse nicht lesbar sind
            titleLogo->drawWithin (g, titleArea, juce::RectanglePlacement::xLeft | juce::RectanglePlacement::yMid
                                                     | juce::RectanglePlacement::onlyReduceInSize, 1.0f);
        else
        {
            const auto tb = titlePath.getBounds();
            {
                juce::Graphics::ScopedSaveState state (g);
                g.reduceClipRegion (titlePath, juce::AffineTransform());
                RoutedMidi::drawGlass (g, tb, 0.0f, RoutedMidi::accent);

                // bunt: Farbverlauf ueber den ganzen Schriftzug in den Farben der Knoepfe (Magenta, Violett, Blau, Petrol, Gruen)
                juce::ColourGradient rainbow (RoutedMidi::accent.brighter (0.1f), tb.getX(), 0.0f,
                                              RoutedMidi::colTuner.brighter (0.5f), tb.getRight(), 0.0f, false);
                rainbow.addColour (0.25, RoutedMidi::colMidiIn.brighter (0.5f));
                rainbow.addColour (0.50, RoutedMidi::colUebers.brighter (0.5f));
                rainbow.addColour (0.75, RoutedMidi::colZustand.brighter (0.5f));
                g.setGradientFill (rainbow);
                g.setOpacity (0.9f);
                g.fillPath (titlePath);

                RoutedMidi::drawGloss (g, tb, 0.0f, sweepX);
            }
            {
                juce::ColourGradient line (RoutedMidi::accent, tb.getX(), 0.0f, RoutedMidi::colTuner.brighter (0.5f), tb.getRight(), 0.0f, false);
                line.addColour (0.25, RoutedMidi::colMidiIn.brighter (0.5f));
                line.addColour (0.50, RoutedMidi::colUebers.brighter (0.5f));
                line.addColour (0.75, RoutedMidi::colZustand.brighter (0.5f));
                g.setGradientFill (line);
                g.setOpacity (0.7f);
                g.strokePath (titlePath, juce::PathStrokeType (0.6f));
            }
        }
    }

    drawDisplay (g);
    drawOverview (g);
    drawInfoDisplays (g);
    drawDeviceThemeDisplays (g);
}

// Kohlefasergewebe als Hintergrund (wie in Shuttered)
void RoutedMidiEditor::drawCarbon (juce::Graphics& g, juce::Rectangle<float> r, float corner)
{
    RoutedMidi::drawCarbonPanel (g, weaveTile, r, corner);
}

// Glas und Glanz: gemeinsamer Stil aus DisplayStyle.h
void RoutedMidiEditor::glassBase (juce::Graphics& g, juce::Rectangle<float> r, float corner, juce::Colour glow)
{
    RoutedMidi::drawGlass (g, r, corner, glow);
}

void RoutedMidiEditor::glassGloss (juce::Graphics& g, juce::Rectangle<float> r, float corner)
{
    RoutedMidi::drawGloss (g, r, corner, sweepX);
}

// Anzeigename eines Platzes: eigener Name aus dem Plugin, sonst (beim DNAfx) der Name aus dem Ordner der DNAfx-Software, sonst "unbenannt"
static juce::String displayNameFor (int bank, int pc)
{
    const auto& store = RoutedMidi::PresetStore::get();
    if (store.find (bank, pc) != nullptr)
        return store.nameFor (bank, pc);

    if (RoutedMidi::selectedDevice() == RoutedMidi::dnafxName())
    {
        const auto dna = RoutedMidi::DnaPresetNames::get().nameFor (RoutedMidi::presetName (bank, pc));
        if (dna.isNotEmpty())
            return dna;                      // genau wie in der Datei (z. B. "Empty")
    }
    return RoutedMidi::PresetStore::defaultName();
}

// Kanal-Display oben, ueber die ganze Breite: Preset-Platz der zuletzt gespielten Note (z. B. 7B) und Name des Presets
void RoutedMidiEditor::drawDisplay (juce::Graphics& g)
{
    auto r = displayBounds.toFloat();
    glassBase (g, r, 10.0f, colKanal);

    g.setColour (juce::Colour (0xff9aa3b2));
    g.setFont (carbonLnf.valueFont (12.0f));
    g.drawText ("KANAL", juce::Rectangle<float> (r.getX(), r.getY() + 6.0f, r.getWidth(), 14.0f), juce::Justification::centred);

    // gross: Name des Presets (Magenta), darunter der Platz (z. B. 7B)
    const int bank = processor.bank.load(), pc = processor.pc.load();
    if (! renaming)
    {
        g.setColour (carbonAccent);
        g.setFont (carbonLnf.valueFont (28.0f));
        g.drawText (displayNameFor (bank, pc),
                    juce::Rectangle<float> (r.getX() + 70.0f, r.getY() + 17.0f, r.getWidth() - 140.0f, 32.0f), juce::Justification::centred, true);
    }

    g.setColour (juce::Colour (0xffeef1f6));
    g.setFont (carbonLnf.valueFont (16.0f));
    g.drawText (RoutedMidi::presetName (bank, pc),
                juce::Rectangle<float> (r.getX(), r.getY() + 50.0f, r.getWidth(), 18.0f), juce::Justification::centred);

    glassGloss (g, r, 10.0f);
}

// Name des aktuellen Presets bearbeiten
void RoutedMidiEditor::startRename()
{
    const auto& store = RoutedMidi::PresetStore::get();
    nameEditor.setText (store.find (processor.bank.load(), processor.pc.load()) != nullptr
                            ? store.nameFor (processor.bank.load(), processor.pc.load()) : juce::String(),
                        juce::dontSendNotification);
    renaming = true;
    nameEditor.setVisible (true);
    nameEditor.grabKeyboardFocus();
    nameEditor.selectAll();
    repaint();
}

void RoutedMidiEditor::finishRename (bool save)
{
    if (! renaming)
        return;
    renaming = false;
    if (save)
        RoutedMidi::PresetStore::get().setName (processor.bank.load(), processor.pc.load(), nameEditor.getText());
    nameEditor.setVisible (false);
    repaint();
}

// Uebersicht: beide Banken nebeneinander, Bank 0 links, Bank 1 rechts, durch Trennlinie klar getrennt.
// Je Bank 2 Zeilen x 16 Spalten x 4 LEDs (A bis D untereinander). Breite der LEDs folgt der Fensterbreite.
static constexpr float ovPad = 14.0f, ovGap = 32.0f, ovTitle = 30.0f, ovNumH = 14.0f;
static constexpr float ovLabelW = 18.0f;   // Platz links je Bank fuer die Zeilenbuchstaben A bis D
static constexpr float ovLedH = 16.0f, ovPitch = 26.0f, ovGroupGap = 20.0f;
static constexpr float ovGroupH = ovNumH + 4.0f * ovPitch;

static float ovColW (juce::Rectangle<float> r)
{
    return (((r.getWidth() - 2.0f * ovPad - ovGap) / 2.0f) - ovLabelW) / 16.0f;
}

static float ovLedW (float colW)
{
    return juce::jlimit (10.0f, 46.0f, colW * 0.72f);
}

juce::Rectangle<float> RoutedMidiEditor::overviewRectFor (int bank, int index) const
{
    const int globalCol = index / 4, led = index % 4;
    const int group = globalCol / 16, col = globalCol % 16;
    auto r = overviewBounds.toFloat();
    const float colW = ovColW (r);
    const float halfW = colW * 16.0f + ovLabelW;
    const float x0 = r.getX() + ovPad + (float) bank * (halfW + ovGap);
    const float cx = x0 + ovLabelW + ((float) col + 0.5f) * colW;
    const float w = ovLedW (colW);
    const float y = r.getY() + ovTitle + (float) group * (ovGroupH + ovGroupGap) + ovNumH
                    + (float) led * ovPitch + (ovPitch - ovLedH) * 0.5f;
    return { cx - w * 0.5f, y, w, ovLedH };
}

bool RoutedMidiEditor::overviewHit (juce::Point<float> p, int& bank, int& index) const
{
    if (! overviewBounds.toFloat().contains (p))
        return false;
    const float colW = ovColW (overviewBounds.toFloat());
    const float padX = (colW - ovLedW (colW)) * 0.5f;
    const float padY = (ovPitch - ovLedH) * 0.5f;
    for (int b = 0; b < 2; ++b)
        for (int i = 0; i < 128; ++i)
            if (overviewRectFor (b, i).expanded (padX, padY).contains (p))
            {
                bank = b;
                index = i;
                return true;
            }
    return false;
}

// LED gedrueckt: Note On, solange die Maustaste gehalten wird; Note Off beim Loslassen
void RoutedMidiEditor::pressLed (int bank, int index)
{
    releaseLed();
    processor.bank = bank;
    processor.pc = index;
    processor.triggerNote = index;
    processor.holdNoteOn (processor.channel.load(), index);   // Note = LED-Nummer, Kanal wie gespeichert
    heldLed = bank * 128 + index;
    litUntil[(size_t) heldLed] = juce::Time::currentTimeMillis() + 3600000;   // leuchtet, solange gehalten
    repaint();
}

void RoutedMidiEditor::releaseLed()
{
    if (heldLed < 0)
        return;
    processor.holdNoteOff();
    litUntil[(size_t) heldLed] = juce::Time::currentTimeMillis() + 200;
    heldLed = -1;
    repaint();
}

void RoutedMidiEditor::mouseUp (const juce::MouseEvent& e)
{
    if (themePressed || devicePressed)
    {
        const bool wasTheme = themePressed;
        themePressed = devicePressed = false;
        repaint (scaled (topBounds.expanded (6)));
        const auto p = e.position / uiScale();
        if (wasTheme && themeBox().contains (p))
            RoutedMidi::openChoiceWindow (themeWindow, RoutedMidi::ChoicePanel::Mode::theme);       // Themes des gewaehlten Geraets
        else if (! wasTheme && deviceBox().contains (p))
            RoutedMidi::openChoiceWindow (deviceWindow, RoutedMidi::ChoicePanel::Mode::device);     // alle Geraete
        return;
    }
    releaseLed();
}

// Display THEME (rechts im Doppeldisplay oben links), Gewichte wie in drawDeviceThemeDisplays (2,1 : 1,4, Luecke 8)
juce::Rectangle<float> RoutedMidiEditor::themeBox() const
{
    const auto r = topBounds.toFloat();
    const float unit = (r.getWidth() - 8.0f) / 3.5f;
    return { r.getX() + unit * 2.1f + 8.0f, r.getY(), unit * 1.4f, r.getHeight() };
}

// Display GERAET (links im Doppeldisplay oben links)
juce::Rectangle<float> RoutedMidiEditor::deviceBox() const
{
    const auto r = topBounds.toFloat();
    const float unit = (r.getWidth() - 8.0f) / 3.5f;
    return { r.getX(), r.getY(), unit * 2.1f, r.getHeight() };
}

void RoutedMidiEditor::mouseDown (const juce::MouseEvent& e)
{
    if (renaming)
        finishRename (true);

    const auto p = e.position / uiScale();   // in Entwurfskoordinaten
    if (themeBox().contains (p))
    {
        themePressed = true;                 // Klick-Rueckmeldung wie bei den Knoepfen, geoeffnet wird beim Loslassen
        repaint (scaled (topBounds.expanded (6)));
        return;
    }
    if (deviceBox().contains (p))
    {
        devicePressed = true;
        repaint (scaled (topBounds.expanded (6)));
        return;
    }

    if (displayLocked)
        return;

    int bank = 0, index = 0;
    if (overviewHit (p, bank, index))
        pressLed (bank, index);
}

void RoutedMidiEditor::drawOverview (juce::Graphics& g)
{
    auto r = overviewBounds.toFloat();
    glassBase (g, r, 12.0f, colUebers);

    const float colW = ovColW (r);
    const float halfW = colW * 16.0f + ovLabelW;
    const auto now = juce::Time::currentTimeMillis();
    const int selBank = processor.bank.load(), selPc = processor.pc.load();

    // Trennlinie zwischen Bank 0 und Bank 1
    const float sepX = r.getX() + ovPad + halfW + ovGap * 0.5f;
    g.setColour (juce::Colour (0x66ff4fb3));
    g.drawLine (sepX, r.getY() + 12.0f, sepX, r.getBottom() - 12.0f, 1.5f);

    for (int b = 0; b < 2; ++b)
    {
        const float x0 = r.getX() + ovPad + (float) b * (halfW + ovGap);
        g.setColour (b == selBank ? carbonAccent : juce::Colour (0xff9aa3b2));
        g.setFont (carbonLnf.valueFont (13.0f));
        g.drawText (b == 0 ? "BANK 0   1A-32D" : "BANK 1   33A-64D",
                    juce::Rectangle<float> (x0, r.getY() + 7.0f, halfW, 18.0f),
                    juce::Justification::centredLeft);

        // Preset-Nummern ueber jeder Spalte
        g.setFont (carbonLnf.valueFont (10.0f));
        g.setColour (juce::Colour (0xff6b6e7c));
        for (int group = 0; group < 2; ++group)
            for (int col = 0; col < 16; ++col)
            {
                const float cx = x0 + ovLabelW + ((float) col + 0.5f) * colW;
                const float y = r.getY() + ovTitle + (float) group * (ovGroupH + ovGroupGap);
                g.drawText (juce::String (b * 32 + group * 16 + col + 1),
                            juce::Rectangle<float> (cx - colW * 0.5f, y, colW, ovNumH),
                            juce::Justification::centred);
            }

        // Zeilenbuchstaben A bis D links neben jeder Zeile
        g.setFont (carbonLnf.valueFont (12.0f));
        g.setColour (juce::Colour (0xffb9bfcc));
        for (int group = 0; group < 2; ++group)
            for (int led = 0; led < 4; ++led)
            {
                const float y = r.getY() + ovTitle + (float) group * (ovGroupH + ovGroupGap) + ovNumH + (float) led * ovPitch;
                g.drawText (juce::String::charToString ((juce::juce_wchar) ('A' + led)),
                            juce::Rectangle<float> (x0, y, ovLabelW - 4.0f, ovPitch), juce::Justification::centredRight);
            }

        for (int i = 0; i < 128; ++i)
        {
            auto l = overviewRectFor (b, i);
            const bool keyLit = litUntil[(size_t) (b * 128 + i)] > now;
            juce::Colour tickColour;
            float tickAlpha = 0.0f;
            const bool tick = tickerCell (b, i, tickColour, tickAlpha);
            const bool lit = keyLit || tick;
            const bool selected = (b == selBank && i == selPc);

            if (lit)
            {
                if (tickerMode != TickerMode::off && ! keyLit)
                {
                    g.setColour (juce::Colour (0xff1b2030));                                    // Lauftext/Farbwelle: ausgeschaltete LED dunkel
                    g.fillRoundedRectangle (l, 4.0f);
                }
                if (keyLit)
                {
                    g.setColour (juce::Colour (0x553ddc84));                                   // Leuchthof
                    g.fillRoundedRectangle (l.expanded (3.0f, 3.0f), 6.0f);
                    g.setColour (juce::Colour (0xff3ddc84));                                   // gedrueckt: gruen
                    g.fillRoundedRectangle (l, 4.0f);
                }
                else
                {
                    // Lauftext/Farbwelle: kraeftiges Leuchten mit zwei Hoefen, aufgehellter Farbe und hellem Kern
                    g.setColour (tickColour.withAlpha (0.35f * tickAlpha));
                    g.fillRoundedRectangle (l.expanded (6.0f, 6.0f), 9.0f);
                    g.setColour (tickColour.withAlpha (0.6f * tickAlpha));
                    g.fillRoundedRectangle (l.expanded (3.0f, 3.0f), 6.0f);
                    g.setColour (tickColour.brighter (0.3f).withAlpha (tickAlpha));
                    g.fillRoundedRectangle (l, 4.0f);
                    g.setColour (juce::Colours::white.withAlpha (0.45f * tickAlpha));
                    g.fillRoundedRectangle (l.reduced (3.0f, 3.5f), 2.5f);
                }
            }
            else if (tickerMode != TickerMode::off)
            {
                g.setColour (juce::Colour (0xff1b2030));                                        // Lauftext/Farbwelle: ausgeschaltete LED dunkel
                g.fillRoundedRectangle (l, 4.0f);
                g.setColour (juce::Colour (0x33ffffff));
                g.drawRoundedRectangle (l, 4.0f, 0.8f);
            }
            else
            {
                // weisse Gummitaste (wie die Tasten am StudioLive): leicht erhaben, weicher Glanz oben
                const float cr = 4.0f;
                g.setColour (juce::Colour (0x77000000));
                g.fillRoundedRectangle (l.translated (0.0f, 1.6f), cr);
                juce::ColourGradient rub (juce::Colour (0xfffdf6f1), 0.0f, l.getY(),
                                          juce::Colour (0xffdcc8c3), 0.0f, l.getBottom(), false);
                g.setGradientFill (rub);
                g.fillRoundedRectangle (l, cr);
                auto hi = l.reduced (2.0f, 1.2f);
                hi = hi.removeFromTop (hi.getHeight() * 0.42f);
                g.setColour (juce::Colour (0x66ffffff));
                g.fillRoundedRectangle (hi, 2.5f);
                g.setColour (selected ? carbonAccent : juce::Colour (0x66906f68));
                g.drawRoundedRectangle (l, cr, selected ? 1.8f : 0.8f);
            }
        }
    }

    if (displayLocked)
    {
        g.setColour (juce::Colour (0x66000000));
        g.fillRoundedRectangle (r, 12.0f);
    }

    glassGloss (g, r, 12.0f);
}

// Eine Zeile aus Displays nebeneinander; Breite nach Gewicht, optional groesserer Abstand nach einem Display
void RoutedMidiEditor::drawDisplayRow (juce::Graphics& g, juce::Rectangle<float> r, const std::vector<RowItem>& items, int pressedIndex)
{
    float total = 0.0f, gaps = 0.0f;
    for (size_t i = 0; i < items.size(); ++i)
    {
        total += items[i].weight;
        if (i + 1 < items.size())
            gaps += items[i].gapAfter;
    }
    const float unit = (r.getWidth() - gaps) / total;

    float x = r.getX();
    for (size_t i = 0; i < items.size(); ++i)
    {
        const auto& it = items[i];
        const juce::Rectangle<float> box (x, r.getY(), unit * it.weight, r.getHeight());
        drawDisplayBox (g, box, it.caption, it.value, it.glow, (int) i == pressedIndex);
        x += box.getWidth() + it.gapAfter;
    }
}

// Ein Display: kleine Beschriftung oben, Wert darunter
void RoutedMidiEditor::drawDisplayBox (juce::Graphics& g, juce::Rectangle<float> box, const juce::String& caption,
                                       const juce::String& value, juce::Colour glow, bool pressed)
{
    glassBase (g, box, 8.0f, glow);

    // gedrueckt (anklickbare Displays): Text in Akzentfarbe und 1 px nach unten, wie bei allen Knoepfen
    const float dy = pressed ? 1.0f : 0.0f;
    g.setColour (pressed ? carbonAccent : juce::Colour (0xffb9bfcc));
    g.setFont (carbonLnf.valueFont (10.0f));
    g.drawText (caption, juce::Rectangle<float> (box.getX() + 10.0f, box.getY() + 5.0f + dy, box.getWidth() - 20.0f, 12.0f),
                juce::Justification::centredLeft, true);

    g.setColour (pressed ? carbonAccent : juce::Colour (0xffeef1f6));
    g.setFont (carbonLnf.valueFont (14.0f));
    g.drawText (value, juce::Rectangle<float> (box.getX() + 10.0f, box.getY() + 18.0f + dy, box.getWidth() - 20.0f, 24.0f),
                juce::Justification::centredLeft, true);

    glassGloss (g, box, 8.0f);
}

static float textWidth (const juce::Font& f, const juce::String& t)
{
    juce::GlyphArrangement ga;
    ga.addLineOfText (f, t, 0.0f, 0.0f);
    return ga.getBoundingBox (0, -1, true).getWidth();
}

// MIDI-Zeile: links die MIDI-Displays, jedes nur so breit wie sein Inhalt (ausser dem Effekt: feste Breite wie bisher),
// rechts, an den Rand gesetzt, das Display Host bzw. Zustand
void RoutedMidiEditor::drawMidiRow (juce::Graphics& g, juce::Rectangle<float> r, const std::vector<RowItem>& left, const RowItem& right)
{
    constexpr float gap = 6.0f, pad = 30.0f;
    const float unit = (r.getWidth() - 40.0f) / 9.25f;     // Bezugsbreite wie vorher (Summe der Gewichte 9,25, Abstaende 40)

    std::vector<float> w;
    float fixedSum = 0.0f, autoSum = 0.0f;
    for (const auto& it : left)
    {
        float width = 0.0f;
        if (it.weight > 0.0f)
        {
            width = unit * it.weight;
            fixedSum += width;
        }
        else
        {
            width = juce::jmax (textWidth (carbonLnf.valueFont (10.0f), it.caption),
                                textWidth (carbonLnf.valueFont (14.0f), it.sample)) + pad;
            autoSum += width;
        }
        w.push_back (width);
    }

    const float rightW = unit * right.weight;
    const float avail = r.getWidth() - rightW - 16.0f - gap * (float) (left.size() - 1) - fixedSum;
    const float f = autoSum > avail && autoSum > 0.0f ? juce::jmax (0.3f, avail / autoSum) : 1.0f;

    float x = r.getX();
    for (size_t i = 0; i < left.size(); ++i)
    {
        const float width = left[i].weight > 0.0f ? w[i] : w[i] * f;
        drawDisplayBox (g, { x, r.getY(), width, r.getHeight() }, left[i].caption, left[i].value, left[i].glow);
        x += width + gap;
    }

    drawDisplayBox (g, { r.getRight() - rightW, r.getY(), rightW, r.getHeight() }, right.caption, right.value, right.glow);
}

// Kopfzeile: gewaehltes Geraet und gewaehltes Theme, links neben Presets (je anklickbar: eigenes Auswahlfenster)
void RoutedMidiEditor::drawDeviceThemeDisplays (juce::Graphics& g)
{
    drawDisplayRow (g, topBounds.toFloat(), {
        { RoutedMidi::de ("GER\xc3\x84T"), RoutedMidi::selectedDevice(), 2.1f, colZustand, 8.0f },
        { "THEME",  RoutedMidi::selectedTheme(),  1.4f, RoutedMidi::colTheme, 0.0f } },
        devicePressed ? 0 : themePressed ? 1 : -1);

    // anklickbar: gedrueckt = Akzent-Rand wie bei allen Knoepfen
    if (themePressed || devicePressed)
    {
        g.setColour (carbonAccent.withAlpha (0.8f));
        g.drawRoundedRectangle (themePressed ? themeBox() : deviceBox(), 8.0f, 1.5f);
    }
}

// Zwei Zeilen: MIDI IN (Bank, Note, Signalstaerke, Kanal, Effekt) + HOST, MIDI OUT (dasselbe) + ZUSTAND.
// Die Farbe zeigt IN (violett) bzw. OUT (neonpink), das Wort MIDI steht nicht mehr in den Beschriftungen.
void RoutedMidiEditor::drawInfoDisplays (juce::Graphics& g)
{
    const auto strengthCaption = RoutedMidi::de ("SIGNALST\xc3\x84RKE");

    auto row = [&] (juce::Rectangle<float> r, const MidiView& v, juce::Colour glow, const RowItem& right)
    {
        drawMidiRow (g, r, {
            { "BANK",           v.bank,     0.0f, glow, 0.0f, "BANK 1" },
            { "NOTE",           v.note,     0.0f, glow, 0.0f, "KEINE NOTE" },
            { strengthCaption,  v.strength, 0.0f, glow, 0.0f, "127" },
            { "KANAL",          v.channel,  0.0f, glow, 0.0f, "32D" },
            { "EFFEKT",         v.effect,   2.1f, glow, 0.0f } }, right);
    };

    row (infoBoundsA.toFloat(), inView,  colMidiIn,  { "HOST",    hostText, 1.6f, colHost, 0.0f });
    // Aufnahme: das Display blinkt rot, 0,3 s an und 0,7 s aus (ausgeschaltet bleibt es dunkel, der Text bleibt lesbar)
    juce::Colour stateGlow = colZustand;
    if (hostRecording)
        stateGlow = (juce::Time::getMillisecondCounter() % 1000) < 300 ? juce::Colour (0xffe0102a)
                                                                       : colZustand.withMultipliedBrightness (0.3f);
    row (infoBoundsB.toFloat(), outView, colMidiOut, { "ZUSTAND", stateText, 1.6f, stateGlow, 0.0f });
}

// MIDI-Meldungen aus dem gepackten Wert (Status, Daten 1, Daten 2) zurueckbauen
juce::MidiMessage RoutedMidiEditor::unpack (juce::uint32 v)
{
    return juce::MidiMessage ((int) ((v >> 16) & 0xff), (int) ((v >> 8) & 0xff), (int) (v & 0xff));
}

void RoutedMidiEditor::resized()
{
    // Layout in Entwurfskoordinaten (Hoehe 680, Breite frei), danach auf die echte Fenstergroesse skaliert
    const float s = uiScale();
    const int W = juce::roundToInt (designWidth());

    // Oben 40 frei fuer spaetere Logos. Abstand zwischen den Bloecken einheitlich 12 (Zeilen der MIDI-Displays 8)
    const int y0 = 43;
    // Kopfzeile von rechts nach links: Zahnrad, Tipps, Support, Tuner, Presets, Theme, Geraet; ganz links der Titel RoutedMidi.
    // Geraet und Theme sind ein Doppeldisplay direkt links neben Presets; der Titel (doppelt so gross wie vorher, 380 x 52) nimmt den Rest.
    const int presetsX = W - 24 - 44 - 8 - 44 - 8 - 124 - 8 - 104 - 8 - 120;
    const int avail = presetsX - 8 - 24;
    const int topW = juce::jlimit (150, 460, avail - 380 - 12);
    topBounds      = { presetsX - 8 - topW, y0, topW, 44 };
    titleArea      = { 24.0f, (float) (y0 + 22 - 26), (float) juce::jlimit (100, 380, topBounds.getX() - 12 - 24), 52.0f };
    titlePath.clear();
    displayBounds  = { 24, y0 + 56, W - 48, 70 };
    overviewBounds = { 24, y0 + 138, W - 48, 300 };
    infoBoundsA    = { 24, y0 + 450, W - 48, 48 };
    infoBoundsB    = { 24, y0 + 506, W - 48, 48 };

    // Alle Knoepfe im Hauptfenster werden wie die Displays in Entwurfskoordinaten gezeichnet (gleiche Groesse, Rundung, Glanzlinie).
    // Die Komponente ist 3 groesser als die sichtbare Flaeche, damit der dunkle Rand der Displays nicht abgeschnitten wird.
    auto place = [this, s] (RoutedMidi::DisplayButton& b, juce::Rectangle<int> r)
    {
        const auto big = r.expanded (3);
        b.setBounds (scaled (big));
        b.setDesignMap (s, r.toFloat(), big.getPosition().toFloat(), [this] { return currentSweep(); });
    };

    place (editButton, { 24 + (W - 48) - 14 - 50, displayBounds.getY() + 18, 50, 34 });
    nameEditor.setBounds (scaled ({ W / 2 - 150, displayBounds.getY() + 18, 300, 30 }));
    place (lockButton, { 32, displayBounds.getY() + 6, 79, 58 });   // links im Kanal-Display, 8 nach rechts verschoben (vorher x 24); 34 + 45 = 79 breit, 58 hoch, Mitte x 63,5 wie vorher (aus der Mitte verbreitert)

    // Support, Tipps und Zahnrad: so hoch wie die Displays Geraet und Theme; rechter Rand auf Linie mit den Displays darunter
    place (gearButton,    { W - 24 - 44, y0, 44, 44 });
    place (bulbButton,    { W - 24 - 44 - 8 - 44, y0, 44, 44 });
    place (supportButton, { W - 24 - 44 - 8 - 44 - 8 - 124, y0, 124, 44 });
    // Presets und Tuner in der Kopfzeile, links neben Support, gleiche Hoehe wie die anderen
    place (tunerButton,   { W - 24 - 44 - 8 - 44 - 8 - 124 - 8 - 104, y0, 104, 44 });
    place (presetsButton, { presetsX, y0, 120, 44 });

    // Housi-Knopf unten rechts in der Ecke; der Update-Knopf steht links daneben
    place (housiButton, { W - 24 - 84, infoBoundsB.getBottom() + 12, 84, 54 });   // 12 Abstand zum Display ZUSTAND, wie zwischen den anderen Bloecken
    updateLabel.setBounds (scaled ({ 24, y0 + 567, W - 48 - 170 - 92, 30 }));
    place (downloadButton, { W - 24 - 84 - 8 - 160, y0 + 565, 160, 34 });
    versionLabel.setBounds (scaled ({ 24, y0 + 607, W - 48, 20 }));

    nameEditor.setFont (RoutedMidi::displayFont (20.0f * s));
    nameEditor.applyFontToAllText (RoutedMidi::displayFont (20.0f * s));
    versionLabel.setFont (RoutedMidi::interFont (11.0f * s));
    updateLabel.setFont (RoutedMidi::interFont (13.0f * s));
}

void RoutedMidiEditor::startTicker (TickerMode mode, bool withWave)
{
    tickerMode = mode;
    tickerCols = RoutedMidi::tickerColumns (mode == TickerMode::standbyIntro ? RoutedMidi::tickerTextStandby
                                                                             : RoutedMidi::tickerTextName);
    tickerStartMs = juce::Time::currentTimeMillis();
    tickerWaveMs = withWave ? RoutedMidi::tickerWaveDurationMs : 0;   // vor jedem neuen oder anderen Text: 3 Sekunden Farbwelle
    repaint (scaled (overviewBounds.expanded (6)));
}

void RoutedMidiEditor::onUserActivity()
{
    lastActivityMs = juce::Time::currentTimeMillis();
    if (tickerMode == TickerMode::standbyIntro || tickerMode == TickerMode::standbyLoop)
        tickerMode = TickerMode::off;
}

// Ist die LED (Bank, Index) von Farbwelle oder Lauftext gerade an? Raster: Spalte = Bank * 16 + Spalte, Zeile = Gruppe * 4 + LED
bool RoutedMidiEditor::tickerCell (int bank, int index, juce::Colour& colour, float& alpha) const
{
    if (tickerMode == TickerMode::off)
        return false;
    const int globalCol = index / 4, led = index % 4;
    const int row = (globalCol / 16) * 4 + led;
    const int x = bank * 16 + globalCol % 16;
    const auto elapsed = juce::Time::currentTimeMillis() - tickerStartMs;

    if (elapsed < tickerWaveMs)
    {
        // Farbwelle ueber alle LEDs: Helligkeit laeuft als Welle von links nach rechts, die Farbe wandert durch die Palette
        static const juce::Colour palette[] { juce::Colour (0xffff4fb3), juce::Colour (0xff9040f0), juce::Colour (0xff4b3fd0),
                                              juce::Colour (0xff2a6bff), juce::Colour (0xff1ba3a8), juce::Colour (0xff22b04a) };
        const float t = (float) elapsed / (float) tickerWaveMs;
        const float ph = (float) x / 32.0f * 2.0f + (float) row / 8.0f * 0.6f - t * 2.0f;
        const float v = (std::sin (ph * juce::MathConstants<float>::twoPi) + 1.0f) * 0.5f;
        const float edge = juce::jmin (1.0f, juce::jmin ((float) elapsed, (float) (tickerWaveMs - elapsed)) / 300.0f);   // weich ein- und ausblenden
        colour = palette[(int) std::floor (((float) x / 32.0f + t * 1.5f) * 6.0f) % 6];
        alpha = (0.4f + 0.6f * v) * edge;   // kraeftig: dunkelste Stellen bleiben bei 40 % Helligkeit
        return alpha > 0.02f;
    }

    if (row > 6)
        return false;
    const int offset = (int) ((float) (elapsed - tickerWaveMs) * 0.001f * RoutedMidi::tickerColsPerSecond);
    const int c = offset + x - RoutedMidi::tickerWidth;
    if (c < 0 || c >= (int) tickerCols.size())
        return false;
    colour = juce::Colour (0xffff4fb3);
    alpha = 1.0f;
    return ((tickerCols[(size_t) c] >> row) & 1) != 0;
}

void RoutedMidiEditor::timerCallback()
{
    const auto nowMs = juce::Time::currentTimeMillis();

    // LED-Lauftext: Ende des Durchlaufs, Wiederholung und Standby nach 3 Minuten ohne Klick
    if (tickerMode != TickerMode::off)
    {
        const auto textMs = nowMs - tickerStartMs - tickerWaveMs;
        const float cols = (float) textMs * 0.001f * RoutedMidi::tickerColsPerSecond;
        if (textMs >= 0 && cols >= (float) ((int) tickerCols.size() + RoutedMidi::tickerWidth))
        {
            if (tickerMode == TickerMode::once)
            {
                tickerMode = TickerMode::off;
                lastActivityMs = nowMs;
            }
            else if (tickerMode == TickerMode::standbyIntro)
                startTicker (TickerMode::standbyLoop, true);    // neuer Text: zuerst 3 Sekunden Farbwelle
            else
                startTicker (TickerMode::standbyLoop, false);   // gleicher Text noch einmal, ohne Farbwelle
        }
    }
    else if (isShowing() && nowMs - lastActivityMs >= RoutedMidi::standbyAfterMs)
        startTicker (TickerMode::standbyIntro, true);

    // MIDI IN / OUT: Bank, Note, Signalstaerke (Velocity), Kanal (z. B. 16C) und Effektname. Ohne Note stehen Platzhalter da.
    // Die zuletzt gespielte Note bestimmt auch den Platz (z. B. 7B) im oberen Display.
    auto follow = [this, nowMs] (juce::uint32 count, juce::uint32& lastCount, juce::uint32 last,
                                 MidiView& v, bool& active, juce::int64& holdUntil)
    {
        if (count != lastCount)
        {
            lastCount = count;
            const auto m = unpack (last);
            if (m.isNoteOn())
            {
                const int note = m.getNoteNumber();
                processor.pc = note;
                const int bank = processor.bank.load();
                v.bank = "BANK " + juce::String (bank);
                v.note = juce::String (note) + "  "
                         + juce::MidiMessage::getMidiNoteName (note, true, true, 3).toUpperCase();
                v.strength = juce::String (m.getVelocity());
                v.channel = RoutedMidi::presetName (bank, note);
                v.effect = displayNameFor (bank, note);
                active = true;
                holdUntil = nowMs + 450;          // kurze Noten bleiben lesbar
            }
            else if (m.isNoteOff())
            {
                active = false;
            }
            else if (m.isController() && m.getControllerNumber() == RoutedMidi::Device::ccBankSelect)
            {
                const int bank = juce::jlimit (0, 1, m.getControllerValue());
                processor.bank = bank;
                v.bank = "BANK " + juce::String (bank);
                holdUntil = nowMs + 1200;
            }
            else if (m.isController() && m.getControllerNumber() == RoutedMidi::Device::ccTuner)
            {
                // Tuner (CC 27): erscheint in den vorhandenen Displays, ohne Note und ohne Preset-Platz
                v.bank = "BANK " + juce::String (processor.bank.load());
                v.note = "CC " + juce::String (RoutedMidi::Device::ccTuner);
                v.strength = juce::String (m.getControllerValue());
                v.channel = "-";
                v.effect = "TUNER";
                active = false;
                holdUntil = nowMs + 1500;
            }
            else if (m.isProgramChange())
            {
                processor.pc = m.getProgramChangeNumber();
            }
        }
        if (! active && nowMs >= holdUntil && (v.note != "KEINE NOTE" || v.bank != "-"))
            v = MidiView();
    };

    follow (processor.midiIn.count.load(), lastInCount, processor.midiIn.last.load(), inView, inActive, inHoldUntil);
    follow (processor.midiOut.count.load(), lastOutCount, processor.midiOut.last.load(), outView, outActive, outHoldUntil);

    // Host: Tempo; Zustand: REC (die DAW nimmt auf), PLAY oder STOP
    const auto newHost = juce::String (processor.getHostBpm(), 1) + " BPM";
    const bool playing = processor.isHostPlaying();
    const bool recording = processor.isHostRecording();
    const auto newState = recording ? juce::String ("REC") : (playing ? juce::String ("PLAY") : juce::String ("STOP"));
    if (newHost != hostText || newState != stateText)
    {
        hostText = newHost;
        stateText = newState;
        hostPlaying = playing;
        hostRecording = recording;
    }

    // Glanz-Animation: alle Displays laufend neu zeichnen
    repaint (scaled (displayBounds.expanded (6)));
    repaint (scaled (overviewBounds.expanded (6)));
    repaint (scaled (topBounds.expanded (6)));
    repaint (scaled (infoBoundsA.expanded (6)));
    repaint (scaled (infoBoundsB.expanded (6)));
}

void RoutedMidiEditor::showUpdateResult (const RoutedMidi::UpdateInfo& info)
{
    if (! info.ok)
        return;

    if (info.newer)
    {
        releaseUrl = info.url;
        pendingUpdate = info;
        updateLabel.setText ("Neue Version " + info.latest + RoutedMidi::de (" verf\xc3\xbcgbar"), juce::dontSendNotification);
        downloadButton.setVisible (true);
    }
}
