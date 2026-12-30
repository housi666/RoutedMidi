// RoutedMidi v0.2.11.6 · Build 102 · 30.12.2026 · Pre-Alpha (Phase 1)
// Platzhalter-Oberfläche. Das Design wird später besprochen (F13, Designkonzept.md).
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <vector>
#include "PluginProcessor.h"
#include "UpdateChecker.h"
#include "SettingsPanel.h"
#include "TipsWindow.h"
#include "SupportWindow.h"
#include "PresetsWindow.h"
#include "DnaPresetNames.h"
#include "CarbonLookAndFeel.h"
#include "DisplayStyle.h"

class RoutedMidiEditor : public juce::AudioProcessorEditor,
                         private juce::Timer
{
public:
    explicit RoutedMidiEditor (RoutedMidiProcessor&);
    ~RoutedMidiEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

private:
    // Entwurf: Hoehe 680, Breite frei. Alles wird mit uiScale() auf die echte Hoehe skaliert,
    // die Breite im Entwurf (designWidth) folgt der Fensterbreite.
    static constexpr float baseH = 680.0f, minDesignW = 780.0f;   // oben 40 frei fuer spaetere Logos
    float uiScale() const { return juce::jmin ((float) getHeight() / baseH, (float) getWidth() / minDesignW); }
    float designWidth() const { return (float) getWidth() / uiScale(); }
    float currentSweep() const { return RoutedMidi::globalSweep (designWidth(), baseH); }   // gemeinsames Glanzband

    void timerCallback() override;
    void glassBase (juce::Graphics&, juce::Rectangle<float> r, float corner, juce::Colour glow);   // dunkles, leuchtendes Glas in der Farbe des Displays
    void glassGloss (juce::Graphics&, juce::Rectangle<float> r, float corner);   // animierter Glanz, laeuft langsam von links nach rechts
    void drawCarbon (juce::Graphics&, juce::Rectangle<float> r, float corner);
    static juce::MidiMessage unpack (juce::uint32 packed);
    void drawDisplay (juce::Graphics&);
    void drawOverview (juce::Graphics&);
    void drawInfoDisplays (juce::Graphics&);
    void drawDeviceThemeDisplays (juce::Graphics&);
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    juce::Rectangle<float> themeBox() const;   // Display THEME oben links (anklickbar: oeffnet die Theme-Auswahl)
    juce::Rectangle<float> deviceBox() const;   // Display GERAET (anklickbar: oeffnet die Geraete-Auswahl)
    // LED-Lauftext (Housi-Knopf und Standby nach 3 Minuten ohne Klick); vor jedem neuen Text laeuft 3 Sekunden die Farbwelle
    enum class TickerMode { off, once, standbyIntro, standbyLoop };
    void startTicker (TickerMode mode, bool withWave = true);
    void onUserActivity();
    bool tickerCell (int bank, int index, juce::Colour& colour, float& alpha) const;   // LED im Lauftext/Farbwelle an?
    struct ActivityListener : public juce::MouseListener
    {
        std::function<void()> onActivity;
        void mouseDown (const juce::MouseEvent&) override { if (onActivity) onActivity(); }
    };
    ActivityListener activity;
    TickerMode tickerMode = TickerMode::off;
    std::vector<juce::uint8> tickerCols;
    juce::int64 tickerStartMs = 0, tickerWaveMs = 0, lastActivityMs = juce::Time::currentTimeMillis();
    juce::Rectangle<float> overviewRectFor (int bank, int index) const;
    bool overviewHit (juce::Point<float> p, int& bank, int& index) const;
    void pressLed (int bank, int index);    // Note On beim Druecken
    void releaseLed();                      // Note Off beim Loslassen
    void startRename();
    void finishRename (bool save);
    void showUpdateResult (const RoutedMidi::UpdateInfo& info);
    juce::Rectangle<int> scaled (juce::Rectangle<int> r) const;

    RoutedMidi::CarbonLookAndFeel carbonLnf;
    RoutedMidiProcessor& processor;
    // Entwurfskoordinaten
    bool themePressed = false, devicePressed = false;
    juce::Rectangle<int> displayBounds, overviewBounds, infoBoundsA, infoBoundsB, topBounds;
    juce::Image weaveTile;           // Kohlefasergewebe
    std::unique_ptr<juce::Drawable> housiLogo;   // Housi-Logo (Logos\Housi-Logo-Neu-Weiss.svg), wird im Knopf unten rechts gezeichnet
    juce::Rectangle<float> titleArea;   // Platz des Titels RoutedMidi (Entwurfskoordinaten), in resized() berechnet
    juce::Path titlePath;            // Umrisse des Titels in Entwurfskoordinaten (einmal berechnet)
    std::unique_ptr<juce::Drawable> titleLogo;   // Titel RoutedMidi oben links (Logos\RoutedMidi-Titel.svg)
    float sweepX = -200.0f;          // Position des Glanzes (Entwurfskoordinaten), pro Bild neu berechnet
    juce::ComponentBoundsConstrainer constrainer;

    std::array<juce::int64, 256> litUntil {};   // Index = Bank * 128 + LED; leuchtet gruen bis zu diesem Zeitpunkt (ms)
    bool anyLitBefore = false;
    juce::Label versionLabel;
    juce::uint32 lastInCount = 0, lastOutCount = 0;
    // Anzeige MIDI IN / OUT: je drei Displays (Info, Note, Kanal und Velocity)
    // Bank, Note, Signalstaerke (Velocity), Kanal (z. B. 16C) und Name des Effekts
    struct MidiView { juce::String bank { "-" }, note { "KEINE NOTE" }, strength { "-" }, channel { "-" }, effect { "-" }; };
    MidiView inView, outView;
    juce::String hostText { "-" }, stateText { "STOP" };
    // weight > 0: Breite nach Gewicht (Zeile oben) bzw. feste Breite (Effekt, rechtes Display); weight = 0: Breite passt sich dem Inhalt an
    // (sample = breitester Wert, der vorkommen kann)
    struct RowItem { juce::String caption, value; float weight; juce::Colour glow; float gapAfter; juce::String sample {}; };
    void drawDisplayRow (juce::Graphics&, juce::Rectangle<float> r, const std::vector<RowItem>& items, int pressedIndex = -1);
    void drawDisplayBox (juce::Graphics&, juce::Rectangle<float> box, const juce::String& caption, const juce::String& value, juce::Colour glow, bool pressed = false);
    void drawMidiRow (juce::Graphics&, juce::Rectangle<float> r, const std::vector<RowItem>& left, const RowItem& right);
    bool inActive = false, outActive = false;               // Note ist gerade an
    juce::int64 inHoldUntil = 0, outHoldUntil = 0;           // Anzeige haelt kurz nach dem Ende
    bool hostPlaying = false, hostRecording = false;
    static juce::String describe (juce::uint32 packed);
    RoutedMidi::GearButton gearButton;
    RoutedMidi::BulbButton bulbButton;
    RoutedMidi::SupportButton supportButton;
    RoutedMidi::DisplayButton presetsButton { "Presets", RoutedMidi::colKanal };
    RoutedMidi::DisplayButton tunerButton { "Tuner", RoutedMidi::colTuner };    // schaltet den Tuner des Geraets (CC 27)
    RoutedMidi::DisplayButton editButton { "", RoutedMidi::colZustand };      // Stift: Name bearbeiten, dann Haken: speichern
    RoutedMidi::DisplayButton housiButton { "Housi", RoutedMidi::colHost };   // Housi-Logo unten rechts als Knopf
    RoutedMidi::DisplayButton lockButton { "Anzeige sperren", RoutedMidi::colTheme };
    juce::TextEditor nameEditor;
    bool renaming = false, displayLocked = false;
    int heldLed = -1;                                                         // Bank * 128 + LED, solange die Maustaste gedrueckt ist
    juce::Component::SafePointer<juce::DialogWindow> settingsWindow, deviceWindow, themeWindow, tipsWindow, supportWindow, presetsWindow;
    RoutedMidi::DisplayButton downloadButton { "Herunterladen", RoutedMidi::colZustand };
    RoutedMidi::UpdateInfo pendingUpdate;
    juce::Label updateLabel;
    juce::String releaseUrl;
    RoutedMidi::UpdateChecker updateChecker;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RoutedMidiEditor)
};
