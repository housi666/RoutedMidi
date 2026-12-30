// RoutedMidi v0.2.11.11 · Build 107 · 30.12.2026 · Pre-Alpha (Phase 1)
// Zahnrad-Knopf (kleines Display) und Einstellungsfenster: Update-Einstellungen (Geraet und Theme: eigene Fenster). Alle Knoepfe sind Displays.
#pragma once

#include "Umlaut.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include "Settings.h"
#include "UpdateChecker.h"
#include "CarbonLookAndFeel.h"
#include "DisplayStyle.h"
#include "DownloadWindow.h"

namespace RoutedMidi
{
    // Zahnrad-Knopf als kleines Display
    class GearButton : public DisplayButton
    {
    public:
        GearButton() : DisplayButton ("Einstellungen", colZustand)
        {
            setTooltip ("Einstellungen");
            setIcon ([] (juce::Graphics& g, juce::Rectangle<float> b, juce::Colour c)
            {
                const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
                const auto ctr = b.getCentre();
                g.setColour (c);
                for (int i = 0; i < 8; ++i)
                {
                    juce::Path tooth;
                    tooth.addRoundedRectangle (-r * 0.17f, -r, r * 0.34f, r * 0.42f, 1.0f);
                    g.fillPath (tooth, juce::AffineTransform::rotation (juce::MathConstants<float>::twoPi * (float) i / 8.0f)
                                           .translated (ctr.x, ctr.y));
                }
                g.fillEllipse (juce::Rectangle<float> (r * 1.45f, r * 1.45f).withCentre (ctr));
                g.setColour (juce::Colour (0xff0b0e18));
                g.fillEllipse (juce::Rectangle<float> (r * 0.7f, r * 0.7f).withCentre (ctr));
            });
        }
    };

    // Inhalt des Einstellungsfensters
    class SettingsPanel : public juce::Component
    {
    public:
        SettingsPanel()
        {
            setLookAndFeel (&lnf);
            setSize (400, 340);

            title.setFont (displayFont (22.0f));
            title.setColour (juce::Label::textColourId, juce::Colour (0xffeef1f6));
            title.setText ("EINSTELLUNGEN", juce::dontSendNotification);

            updateSettingsButton.onClick = [this] { showPage (1); };
            backButton.onClick           = [this] { showPage (0); };

            autoUpdateToggle.setClickingTogglesState (true);
            autoUpdateToggle.setToggleState (autoUpdateEnabled(), juce::dontSendNotification);
            refreshToggleText();
            autoUpdateToggle.onClick = [this]
            {
                setAutoUpdateEnabled (autoUpdateToggle.getToggleState());
                refreshToggleText();
            };

            hint.setText (RoutedMidi::de ("Automatisch: beim \xc3\x96" "ffnen wird nur gepr\xc3\xbc" "ft und ein Hinweis angezeigt. "
                          "Es wird nichts automatisch heruntergeladen oder installiert."),
                          juce::dontSendNotification);
            hint.setFont (displayFont (13.0f));
            hint.setColour (juce::Label::textColourId, juce::Colour (0xff9aa3b2));
            hint.setJustificationType (juce::Justification::topLeft);

            result.setFont (displayFont (14.0f));
            result.setColour (juce::Label::textColourId, juce::Colour (0xffeef1f6));
            result.setJustificationType (juce::Justification::centredLeft);

            checkButton.onClick = [this]
            {
                result.setText (RoutedMidi::de ("Pr\xc3\xbc" "fe auf Updates ..."), juce::dontSendNotification);
                downloadButton.setVisible (false);
                checker.start();
            };
            downloadButton.onClick = [this] { openDownloadWindow (lastInfo); };

            checker.onResult = [safe = juce::Component::SafePointer<SettingsPanel> (this)] (UpdateInfo info)
            {
                if (safe == nullptr)
                    return;

                if (! info.ok)
                    safe->result.setText (info.error, juce::dontSendNotification);
                else if (info.newer)
                {
                    safe->releaseUrl = info.url;
                    safe->lastInfo = info;
                    safe->result.setText ("Neue Version " + info.latest + RoutedMidi::de (" verf\xc3\xbcgbar"), juce::dontSendNotification);
                    safe->downloadButton.setVisible (true);
                }
                else
                    safe->result.setText ("Aktuell: Version " + juce::String (ROUTEDMIDI_VERSION) + " ist die neueste",
                                          juce::dontSendNotification);
            };

            for (auto* c : std::initializer_list<juce::Component*> { &title, &updateSettingsButton, &backButton,
                                                                      &autoUpdateToggle, &hint, &checkButton,
                                                                      &result, &downloadButton })
                addAndMakeVisible (c);

            showPage (0);
        }

        ~SettingsPanel() override { setLookAndFeel (nullptr); }

        void paint (juce::Graphics& g) override
        {
            g.fillAll (juce::Colour (0xff131a26));
            g.setColour (accent);
            g.fillRect (0, 0, getWidth(), 3);
        }

        void resized() override
        {
            auto area = getLocalBounds().reduced (20);
            title.setBounds (area.removeFromTop (32));
            area.removeFromTop (12);

            // Hauptseite: Update-Einstellungen
            updateSettingsButton.setBounds (area.removeFromTop (40));

            // Seite 2: Update-Einstellungen
            auto a2 = getLocalBounds().reduced (20);
            a2.removeFromTop (44);
            autoUpdateToggle.setBounds (a2.removeFromTop (38));
            a2.removeFromTop (8);
            hint.setBounds (a2.removeFromTop (54));
            checkButton.setBounds (a2.removeFromTop (38).removeFromLeft (190));
            a2.removeFromTop (8);
            result.setBounds (a2.removeFromTop (24));
            a2.removeFromTop (6);
            downloadButton.setBounds (a2.removeFromTop (38).removeFromLeft (190));

            backButton.setBounds (getLocalBounds().reduced (20).removeFromBottom (38).removeFromLeft (130));
        }

    private:
        void refreshToggleText()
        {
            autoUpdateToggle.setButtonText (autoUpdateToggle.getToggleState() ? "Automatische Updates: ein"
                                                                              : "Automatische Updates: aus");
        }

        void showPage (int newPage)
        {
            page = newPage;
            const bool main = (page == 0), updatePage = (page == 1);
            updateSettingsButton.setVisible (main);

            for (auto* c : std::initializer_list<juce::Component*> { &autoUpdateToggle, &hint, &checkButton, &result })
                c->setVisible (updatePage);
            backButton.setVisible (! main);

            downloadButton.setVisible (updatePage && releaseUrl.isNotEmpty() && result.getText().startsWith ("Neue"));
            title.setText (main ? "EINSTELLUNGEN" : "UPDATE-EINSTELLUNGEN", juce::dontSendNotification);
            resized();
            repaint();
        }

        CarbonLookAndFeel lnf;
        int page = 0;
        juce::Label title;
        DisplayButton updateSettingsButton { "Update", colUebers };
        DisplayButton backButton { RoutedMidi::de ("Zur\xc3\xbc" "ck"), colMidiIn };
        DisplayButton autoUpdateToggle { "Automatische Updates", colZustand };
        juce::Label hint;
        DisplayButton checkButton { "Update suchen", colKanal };
        juce::Label result;
        DisplayButton downloadButton { "Herunterladen", colMidiOut };
        juce::String releaseUrl;
        UpdateInfo lastInfo;
        UpdateChecker checker;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SettingsPanel)
    };

    // Fenster oeffnen; ein zweiter Klick holt das vorhandene nach vorn
    inline void openSettingsWindow (juce::Component::SafePointer<juce::DialogWindow>& window)
    {
        if (window != nullptr)
        {
            window->toFront (true);
            return;
        }

        auto* panel = new SettingsPanel();
        juce::DialogWindow::LaunchOptions o;
        o.content.setOwned (panel);
        o.dialogTitle = "Einstellungen";
        o.dialogBackgroundColour = juce::Colour (0xff131a26);
        o.escapeKeyTriggersCloseButton = true;
        o.useNativeTitleBar = true;
        o.resizable = false;
        window = o.launchAsync();
    }
}
