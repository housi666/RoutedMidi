// RoutedMidi v0.2.11.10 · Build 106 · 30.12.2026 · Pre-Alpha (Phase 1)
// Gluehbirnen-Knopf und Tipps-Fenster (Vorlage nach Regelwerk, Vorbild StageMate): Titel "Tipps", Hinweis auf Claude (KI),
// Knopf "Tutorial" (gesperrt bis zur Prerelease-Phase), "Alle aufklappen"/"Alle zuklappen",
// zuerst die Kategorie "Diese Seite: RoutedMidi" (aufgeklappt), zuletzt "Allgemein" (zugeklappt).
// Ein Tipp = Symbol, Titel, Text. Schliessen mit dem Kreuz oder Esc.
#pragma once

#include "Umlaut.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <vector>
#include "CarbonLookAndFeel.h"
#include "DisplayStyle.h"

namespace RoutedMidi
{
    // Gluehbirnen-Knopf als kleines Display (nur Symbol, kein Text)
    class BulbButton : public DisplayButton
    {
    public:
        BulbButton() : DisplayButton ("Tipps", colTheme)
        {
            setTooltip ("Tipps");
            setIcon ([] (juce::Graphics& g, juce::Rectangle<float> b, juce::Colour col)
            {
                const float w = juce::jmin (b.getWidth(), b.getHeight());
                const auto c = b.getCentre();
                g.setColour (col);
                g.fillEllipse (c.x - w * 0.30f, c.y - w * 0.48f, w * 0.60f, w * 0.60f);
                g.fillRoundedRectangle (c.x - w * 0.17f, c.y + w * 0.06f, w * 0.34f, w * 0.18f, 1.5f);
                g.fillRoundedRectangle (c.x - w * 0.13f, c.y + w * 0.28f, w * 0.26f, w * 0.10f, 1.5f);
                g.setColour (juce::Colour (0xff0b0e18));
                g.drawLine (c.x - w * 0.08f, c.y + w * 0.02f, c.x, c.y - w * 0.14f, 1.4f);
                g.drawLine (c.x, c.y - w * 0.14f, c.x + w * 0.08f, c.y + w * 0.02f, 1.4f);
            });
        }
    };

    struct Tip
    {
        juce::String title, text;
    };

    struct TipCategory
    {
        juce::String title;
        std::vector<Tip> tips;
        bool open = false;
    };

    // Liste der Kategorien mit Tipps (zeichnet selbst, Klick auf eine Kategorie klappt sie auf und zu)
    class TipsList : public juce::Component
    {
    public:
        TipsList()
        {
            // Inhalte: nur Verhalten, das im Plugin so vorhanden ist (ASCII, wie alle Texte im Plugin)
            TipCategory page;
            page.title = "Diese Seite: RoutedMidi";
            page.open = true;
            page.tips = {
                { "LEDs anklicken und halten",
                  RoutedMidi::de ("Jede LED ist eine weisse Gummitaste. Solange du die Maustaste gedr\xc3\xbc" "ckt h\xc3\xa4ltst, wird die Note mit der LED-Nummer (0 bis 127) auf Kanal 1 dauerhaft gesendet, beim Loslassen endet sie. Die Taste leuchtet in der Zeit gr\xc3\xbcn.") },
                { "Anzeige sperren",
                  RoutedMidi::de ("Das Schloss-Symbol links im Kanal-Display (Anzeige sperren) sch\xc3\xbctzt vor versehentlichen Klicks. Gesperrt ist das Display abgedunkelt und die LEDs senden nichts. Die Sperre bleibt beim n\xc3\xa4" "chsten \xc3\x96" "ffnen erhalten.") },
                { "Bank 0, Bank 1 und die Zeilen A bis D",
                  RoutedMidi::de ("Links steht Bank 0 (Presets 1A bis 32D), rechts Bank 1 (33A bis 64D). Die Buchstaben A bis D links neben jeder Zeile zeigen, welche LED einer Preset-Nummer gemeint ist. Das zuletzt gew\xc3\xa4hlte Preset ist magenta umrandet.") },
                { "Das Kanal-Display",
                  RoutedMidi::de ("Oben zeigt das Kanal-Display gross den Namen des Presets (zuerst unbenannt) und darunter den Platz der zuletzt gespielten Note (z. B. 7B). Mit dem Stift rechts \xc3\xa4nderst du den Namen, der Haken oder Enter speichert, Esc verwirft. Ein leerer Name l\xc3\xb6scht den Eintrag.") },
                { "Tuner",
                  RoutedMidi::de ("Der gr\xc3\xbcne Knopf Tuner in der Kopfzeile (links neben Support) ruft den Tuner des Ger\xc3\xa4ts auf. Er sendet CC 27 mit dem vollen Wert 127 auf dem gespeicherten Kanal (Standard 1), unabh\xc3\xa4ngig vom gew\xc3\xa4hlten Preset. Beendet wird der Tuner am Ger\xc3\xa4t mit einer der Tasten A, B, C oder D, danach ist wieder der vorher eingestellte Effekt aktiv. Beim Klick zeigen die Displays MIDI OUT unten kurz CC 27, den Wert 127 und den Effekt TUNER. Am Ger\xc3\xa4t selbst ruft man den Tuner mit gehaltener Taste D auf. Zur\xc3\xbc" "ck in den Effekt kommst du in Reaper, indem du wie gewohnt einen Effekt w\xc3\xa4hlst.") },
                { "Housi-Knopf und Standby",
                  RoutedMidi::de ("Der Knopf mit dem Housi-Logo unten rechts l\xc3\xa4sst den LED-Lauftext einmal \xc3\xbc" "ber die LEDs laufen: erst 3 Sekunden Farbwelle, dann ROUTEDMIDI BY BLUEMLIFIGGER HOUSI. Nach 3 Minuten ohne Klick schaltet das Plugin in den Standby: Farbwelle, DEVICE [ ROUTED MIDI ] SWITCHES TO STANDBY, danach wiederholt sich der Name, bis du irgendwo im Plugin klickst.") },
                { "Presets",
                  RoutedMidi::de ("Der Knopf Presets in der Kopfzeile (links neben Support) \xc3\xb6" "ffnet die Liste der benannten Presets. Es werden nur die Presets des gew\xc3\xa4hlten Ger\xc3\xa4ts gezeigt. Die Presets liegen in einer eigenen Datei (Presets.xml im Ordner RoutedMidi unter AppData\\Roaming, dazu eine Sicherung Presets.bak) und bleiben bei Updates erhalten. Ein Klick auf einen Eintrag w\xc3\xa4hlt ihn (magenta umrandet). Neu legt einen Eintrag f\xc3\xbcr das aktuelle Preset an, Duplizieren kopiert ihn auf den n\xc3\xa4" "chsten freien Platz, L\xc3\xb6schen entfernt ihn. Die Wahl sendet keine Note.") },
                { "Gross und klein",
                  RoutedMidi::de ("Mit dem Mausrad \xc3\xbc" "ber dem Fenster wird gezoomt. An der Fensterecke ziehen \xc3\xa4ndert die Breite. Die Gr\xc3\xb6sse bleibt beim n\xc3\xa4" "chsten \xc3\x96" "ffnen erhalten.") },
                { "MIDI IN und MIDI OUT",
                  RoutedMidi::de ("F\xc3\xbcr MIDI IN (kommt an) und MIDI OUT (wird gesendet) gibt es je f\xc3\xbcnf Displays: Bank, Note (nur die aktuelle), Signalst\xc3\xa4rke (Velocity), Kanal (z. B. 16C) und den Namen des Effekts. Jedes Display ist nur so breit wie sein Inhalt. Ohne Note stehen Platzhalter da.") },
                { RoutedMidi::de ("Ger\xc3\xa4t und Theme"),
                  RoutedMidi::de ("In der Kopfzeile, links neben Presets, zeigen zwei Displays das gew\xc3\xa4hlte Ger\xc3\xa4t und das aktuelle Theme. Ein Klick auf das Display Ger\xc3\xa4t zeigt alle Ger\xc3\xa4te. Ein Klick auf das Display Theme zeigt nur die Themes des gew\xc3\xa4hlten Ger\xc3\xa4ts. Im Zahnrad gibt es dazu nichts mehr.") },
                { "HOST und ZUSTAND",
                  "Rechts neben den MIDI-Displays zeigt HOST den Takt (BPM) und ZUSTAND, ob der Host spielt (PLAY), steht (STOP) oder aufnimmt (REC, dann blinkt das Display rot)." }
            };
            cats.push_back (page);

            TipCategory general;
            general.title = "Allgemein";
            general.open = false;
            general.tips = {
                { "Einstellungen",
                  RoutedMidi::de ("Das Zahnrad oben rechts \xc3\xb6" "ffnet die Einstellungen. Dort stellst du die Updates ein. Ger\xc3\xa4t und Theme w\xc3\xa4hlst du \xc3\xbc" "ber die beiden Displays oben links. Automatische Updates sind standardm\xc3\xa4ssig aus.") },
                { "Themes",
                  RoutedMidi::de ("Zuerst w\xc3\xa4hlst du das Ger\xc3\xa4t (im Moment H&B DNAfx GiT Pro), darin \xc3\xb6" "ffnet sich die Theme-Auswahl. F\xc3\xbcr dieses Ger\xc3\xa4t gibt es das Theme CARBON DNA. Es wird nur gezeigt, wenn das Ger\xc3\xa4t gew\xc3\xa4hlt ist. Weitere Themes folgen sp\xc3\xa4ter.") },
                { "Updates",
                  RoutedMidi::de ("Ein neues Update wird nur auf Knopfdruck heruntergeladen. Der Knopf Installieren ist erst klickbar, wenn der Download fertig und gepr\xc3\xbc" "ft ist. Deine Presets und Einstellungen bleiben beim Update erhalten.") },
                { "Phase: Pre-Alpha",
                  RoutedMidi::de ("RoutedMidi ist in der Pre-Alpha-Phase. Funktionen k\xc3\xb6nnen sich \xc3\xa4ndern oder noch fehlen.") },
                { "Support",
                  RoutedMidi::de ("Der Knopf Support oben rechts \xc3\xb6" "ffnet ein Fenster mit den Links zu Instagram und TikTok (housi_666). Das ist der Support-Kontakt f\xc3\xbcr Fragen, Probleme und Ideen. Dort findest du auch die Rechtstexte: Nutzungsbedingungen, Datenschutz und Lizenzen.") }
            };
            cats.push_back (general);
        }

        void setAllOpen (bool shouldBeOpen)
        {
            for (auto& c : cats)
                c.open = shouldBeOpen;
            relayout();
        }

        // Berechnet die Zeilen fuer die Breite und liefert die noetige Hoehe
        int layoutFor (int width)
        {
            rows.clear();
            const float textW = (float) juce::jmax (80, width - 24 - 40 - 16);
            int y = 4;
            for (int ci = 0; ci < (int) cats.size(); ++ci)
            {
                rows.push_back ({ y, 36, ci, -1, 0 });
                y += 36 + 4;
                if (! cats[(size_t) ci].open)
                    continue;

                for (int ti = 0; ti < (int) cats[(size_t) ci].tips.size(); ++ti)
                {
                    const int textH = (int) std::ceil (makeLayout (cats[(size_t) ci].tips[(size_t) ti].text, textW).getHeight());
                    const int h = 10 + 20 + textH + 12;
                    rows.push_back ({ y, h, ci, ti, textH });
                    y += h;
                }
                y += 6;
            }
            return y + 4;
        }

        void resized() override {}

        void paint (juce::Graphics& g) override
        {
            const float textW = (float) juce::jmax (80, getWidth() - 24 - 40 - 16);
            for (const auto& r : rows)
            {
                const auto& cat = cats[(size_t) r.cat];
                if (r.tip < 0)
                {
                    auto b = juce::Rectangle<float> (8.0f, (float) r.y, (float) getWidth() - 16.0f, (float) r.h);
                    g.setColour (juce::Colour (0xff1a2233));
                    g.fillRoundedRectangle (b, 8.0f);
                    g.setColour (juce::Colour (0x14ffffff));
                    g.drawRoundedRectangle (b, 8.0f, 1.0f);
                    if (pressedCat == r.cat)                       // Klick-Rueckmeldung wie bei den Knoepfen
                    {
                        g.setColour (juce::Colour (0xffff4fb3).withAlpha (0.8f));
                        g.drawRoundedRectangle (b, 8.0f, 1.5f);
                    }

                    // Pfeil (rechts = zu, unten = auf)
                    juce::Path arrow;
                    const float ax = b.getX() + 16.0f, ay = b.getCentreY();
                    if (cat.open)
                        arrow.addTriangle (ax - 5.0f, ay - 3.0f, ax + 5.0f, ay - 3.0f, ax, ay + 4.0f);
                    else
                        arrow.addTriangle (ax - 3.0f, ay - 5.0f, ax - 3.0f, ay + 5.0f, ax + 4.0f, ay);
                    g.setColour (juce::Colour (0xffff4fb3));
                    g.fillPath (arrow);

                    g.setColour (juce::Colour (0xffeef1f6));
                    g.setFont (RoutedMidi::interFont (14.0f, true));
                    g.drawText (cat.title, b.withTrimmedLeft (34.0f), juce::Justification::centredLeft);

                    g.setColour (juce::Colour (0xff9aa3b2));
                    g.setFont (RoutedMidi::interFont (12.0f));
                    g.drawText ("(" + juce::String ((int) cat.tips.size()) + ")",
                                b.withTrimmedRight (14.0f), juce::Justification::centredRight);
                }
                else
                {
                    const auto& tip = cat.tips[(size_t) r.tip];
                    const float x = 24.0f;
                    // Symbol: magenta Punkt mit hellem Kern
                    g.setColour (juce::Colour (0xffff4fb3));
                    g.fillEllipse (x, (float) r.y + 15.0f, 10.0f, 10.0f);
                    g.setColour (juce::Colour (0xffffc2e4));
                    g.fillEllipse (x + 3.0f, (float) r.y + 18.0f, 4.0f, 4.0f);

                    g.setColour (juce::Colour (0xffeef1f6));
                    g.setFont (RoutedMidi::interFont (13.0f, true));
                    g.drawText (tip.title, juce::Rectangle<float> (x + 22.0f, (float) r.y + 10.0f, textW, 20.0f),
                                juce::Justification::centredLeft);

                    makeLayout (tip.text, textW).draw (g, juce::Rectangle<float> (x + 22.0f, (float) r.y + 32.0f, textW, (float) r.textH + 4.0f));
                }
            }
        }

        void mouseDown (const juce::MouseEvent& e) override
        {
            for (const auto& r : rows)
                if (r.tip < 0 && e.y >= r.y && e.y < r.y + r.h)
                {
                    pressedCat = r.cat;
                    repaint();
                    return;
                }
        }

        // Auf- und Zuklappen beim Loslassen, bis dahin zeigt der Rand die Rueckmeldung
        void mouseUp (const juce::MouseEvent& e) override
        {
            const int cat = pressedCat;
            pressedCat = -1;
            for (const auto& r : rows)
                if (r.tip < 0 && r.cat == cat && e.y >= r.y && e.y < r.y + r.h)
                {
                    cats[(size_t) r.cat].open = ! cats[(size_t) r.cat].open;
                    relayout();
                    return;
                }
            repaint();
        }

    private:
        struct Row
        {
            int y, h, cat, tip, textH;
        };
        int pressedCat = -1;

        static juce::TextLayout makeLayout (const juce::String& text, float width)
        {
            juce::AttributedString as;
            as.setJustification (juce::Justification::topLeft);
            as.append (text, juce::Font (RoutedMidi::interFont (13.0f)), juce::Colour (0xffc9ced8));
            juce::TextLayout tl;
            tl.createLayout (as, width);
            return tl;
        }

        void relayout()
        {
            setSize (getWidth(), layoutFor (getWidth()));
            repaint();
        }

        std::vector<TipCategory> cats;
        std::vector<Row> rows;
    };

    class TipsPanel : public juce::Component
    {
    public:
        TipsPanel()
        {
            setLookAndFeel (&lnf);

            title.setText ("Tipps", juce::dontSendNotification);
            title.setFont (RoutedMidi::interFont (22.0f, true));
            title.setColour (juce::Label::textColourId, juce::Colour (0xffeef1f6));
            note.setText ("Dieses Tool wurde mit Claude (KI) erstellt", juce::dontSendNotification);
            note.setFont (RoutedMidi::interFont (12.0f));
            note.setColour (juce::Label::textColourId, juce::Colour (0xff9aa3b2));

            tutorial.setEnabled (false);       // erst ab der Prerelease-Phase (v0.9.0)
            tutorial.setTooltip (RoutedMidi::de ("Verf\xc3\xbcgbar ab der Prerelease-Phase"));
            expandAll.onClick = [this] { list.setAllOpen (true); fitList(); };
            collapseAll.onClick = [this] { list.setAllOpen (false); fitList(); };

            addAndMakeVisible (title);
            addAndMakeVisible (note);
            addAndMakeVisible (tutorial);
            addAndMakeVisible (expandAll);
            addAndMakeVisible (collapseAll);
            addAndMakeVisible (viewport);
            viewport.setViewedComponent (&list, false);
            viewport.setScrollBarsShown (true, false);

            setSize (580, 640);
        }

        ~TipsPanel() override
        {
            setLookAndFeel (nullptr);
        }

        void paint (juce::Graphics& g) override
        {
            g.fillAll (juce::Colour (0xff131a26));
        }

        void resized() override
        {
            auto area = getLocalBounds().reduced (16);
            title.setBounds (area.removeFromTop (30));
            note.setBounds (area.removeFromTop (20));
            area.removeFromTop (8);
            auto row = area.removeFromTop (38);
            tutorial.setBounds (row.removeFromLeft (120));
            row.removeFromLeft (8);
            expandAll.setBounds (row.removeFromLeft (170));
            row.removeFromLeft (8);
            collapseAll.setBounds (row.removeFromLeft (170));
            area.removeFromTop (10);
            viewport.setBounds (area);
            fitList();
        }

    private:
        void fitList()
        {
            const int w = juce::jmax (100, viewport.getWidth() - viewport.getScrollBarThickness());
            list.setSize (w, list.layoutFor (w));
            list.repaint();
        }

        RoutedMidi::CarbonLookAndFeel lnf;
        juce::Label title, note;
        DisplayButton tutorial { "Tutorial", colHost }, expandAll { "Alle aufklappen", colUebers },
                      collapseAll { "Alle zuklappen", colMidiIn };
        juce::Viewport viewport;
        TipsList list;
    };

    // Fenster oeffnen; ein zweiter Klick holt das vorhandene nach vorn
    inline void openTipsWindow (juce::Component::SafePointer<juce::DialogWindow>& window)
    {
        if (window != nullptr)
        {
            window->toFront (true);
            return;
        }

        juce::DialogWindow::LaunchOptions o;
        o.content.setOwned (new TipsPanel());
        o.dialogTitle = "Tipps";
        o.dialogBackgroundColour = juce::Colour (0xff131a26);
        o.escapeKeyTriggersCloseButton = true;
        o.useNativeTitleBar = true;
        o.resizable = true;
        window = o.launchAsync();
    }
}
