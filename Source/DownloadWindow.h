// RoutedMidi v0.2.11.10 · Build 106 · 30.12.2026 · Pre-Alpha (Phase 1)
// Download-Fenster mit Ladebalken und Prozentzahl. Nur auf Knopfdruck, Pruefsumme (SHA-256) wird geprueft.
// Die Installation startet erst nach einem weiteren Klick auf "Installieren".
#pragma once

#include "Umlaut.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_cryptography/juce_cryptography.h>
#include <atomic>
#include "UpdateChecker.h"
#include "CarbonLookAndFeel.h"
#include "DisplayStyle.h"

namespace RoutedMidi
{
    class Downloader : public juce::Thread
    {
    public:
        enum State { idle, running, done, failed };

        Downloader() : juce::Thread ("RoutedMidi Download") {}
        ~Downloader() override { stopThread (10000); }

        void begin (const UpdateInfo& i, const juce::File& t)
        {
            info = i;
            target = t;
            received = 0;
            total = info.size;
            state = running;
            startThread();
        }

        std::atomic<juce::int64> received { 0 }, total { 0 };
        std::atomic<int> state { idle };
        juce::String error;

    private:
        void fail (const juce::String& e)
        {
            error = e;
            state = failed;
        }

        void run() override
        {
            auto options = juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress)
                               .withConnectionTimeoutMs (15000)
                               .withNumRedirectsToFollow (8)
                               .withExtraHeaders ("User-Agent: RoutedMidi\n");

            std::unique_ptr<juce::InputStream> in (juce::URL (info.downloadUrl).createInputStream (options));
            if (in == nullptr)
                return fail ("Keine Verbindung zu GitHub");

            const auto len = in->getTotalLength();
            if (len > 0)
                total = len;

            target.deleteFile();
            {
                juce::FileOutputStream out (target);
                if (out.failedToOpen())
                    return fail ("Datei konnte nicht gespeichert werden");

                std::vector<char> buf (64 * 1024);
                while (! threadShouldExit())
                {
                    const int n = in->read (buf.data(), (int) buf.size());
                    if (n < 0)
                        return fail ("Download unterbrochen");
                    if (n == 0)
                        break;
                    if (! out.write (buf.data(), (size_t) n))
                        return fail ("Schreiben fehlgeschlagen (Speicher voll?)");
                    received += n;
                }
                out.flush();
            }

            if (threadShouldExit())
            {
                target.deleteFile();
                return;
            }

            if (total > 0 && received != total)
            {
                target.deleteFile();
                return fail (RoutedMidi::de ("Download unvollst\xc3\xa4ndig"));
            }

            if (info.sha256.isNotEmpty())
            {
                juce::FileInputStream fis (target);
                const auto hash = juce::SHA256 (fis).toHexString();
                if (! hash.equalsIgnoreCase (info.sha256.trim()))
                {
                    target.deleteFile();
                    return fail (RoutedMidi::de ("Pr\xc3\xbc" "fsumme stimmt nicht - Datei verworfen"));
                }
            }

            state = done;
        }

        UpdateInfo info;
        juce::File target;
    };

    class DownloadPanel : public juce::Component, private juce::Timer
    {
    public:
        explicit DownloadPanel (const UpdateInfo& i) : info (i), bar (progress)
        {
            setLookAndFeel (&lnf);
            setSize (440, 220);

            title.setText ("UPDATE " + info.latest + " HERUNTERLADEN", juce::dontSendNotification);
            title.setFont (displayFont (20.0f));
            title.setColour (juce::Label::textColourId, juce::Colour (0xffeef1f6));

            percent.setFont (displayFont (34.0f));
            percent.setColour (juce::Label::textColourId, juce::Colour (0xffff4fb3));
            percent.setJustificationType (juce::Justification::centred);
            percent.setText ("0 %", juce::dontSendNotification);

            status.setFont (displayFont (14.0f));
            status.setColour (juce::Label::textColourId, juce::Colour (0xff9aa3b2));
            status.setJustificationType (juce::Justification::centred);

            bar.setPercentageDisplay (false);
            bar.setColour (juce::ProgressBar::foregroundColourId, juce::Colour (0xffff4fb3));
            bar.setColour (juce::ProgressBar::backgroundColourId, juce::Colour (0xff0e1522));

            closeButton.onClick = [this] { closeWindow(); };
            installButton.onClick = [this]
            {
                status.setText ("Installation gestartet - folge dem Installationsfenster",
                                juce::dontSendNotification);
                installButton.setEnabled (false);
                target.startAsProcess();
            };
            installButton.setEnabled (false);   // erst klickbar, wenn der Download fertig und geprueft ist

            for (auto* c : std::initializer_list<juce::Component*> { &title, &percent, &bar, &status,
                                                                      &installButton, &closeButton })
                addAndMakeVisible (c);

            target = juce::File::getSpecialLocation (juce::File::tempDirectory)
                         .getChildFile ("RoutedMidi-Update").getChildFile (info.assetName);
            target.getParentDirectory().createDirectory();
            downloader.begin (info, target);
            startTimerHz (20);
        }

        ~DownloadPanel() override
        {
            stopTimer();
            downloader.stopThread (10000);
            setLookAndFeel (nullptr);
        }

        void paint (juce::Graphics& g) override
        {
            g.fillAll (juce::Colour (0xff131a26));
            g.setColour (accent);
            g.fillRect (0, 0, getWidth(), 3);
        }

        void resized() override
        {
            auto a = getLocalBounds().reduced (20);
            title.setBounds (a.removeFromTop (30));
            percent.setBounds (a.removeFromTop (44));
            bar.setBounds (a.removeFromTop (16));
            status.setBounds (a.removeFromTop (30));
            auto row = a.removeFromBottom (38);
            closeButton.setBounds (row.removeFromRight (130));
            row.removeFromRight (8);
            installButton.setBounds (row.removeFromRight (170));
        }

    private:
        void closeWindow()
        {
            if (auto* w = findParentComponentOfClass<juce::DialogWindow>())
                w->exitModalState (0);
        }

        void timerCallback() override
        {
            const auto rec = downloader.received.load();
            const auto tot = downloader.total.load();
            const int st = downloader.state.load();

            if (st == Downloader::failed)
            {
                stopTimer();
                status.setColour (juce::Label::textColourId, juce::Colour (0xffff4a4a));
                status.setText (downloader.error, juce::dontSendNotification);
                closeButton.setButtonText ("Schliessen");
                return;
            }

            progress = tot > 0 ? juce::jlimit (0.0, 1.0, (double) rec / (double) tot) : -1.0;
            const int pct = tot > 0 ? (int) (progress * 100.0) : 0;
            percent.setText (juce::String (pct) + " %", juce::dontSendNotification);
            status.setText (juce::String ((double) rec / 1048576.0, 1) + " von "
                                + juce::String ((double) tot / 1048576.0, 1) + " MB",
                            juce::dontSendNotification);

            if (st == Downloader::done)
            {
                stopTimer();
                progress = 1.0;
                percent.setText ("100 %", juce::dontSendNotification);
                status.setText (RoutedMidi::de ("Fertig und gepr\xc3\xbc" "ft. Vor der Installation Reaper speichern."),
                                juce::dontSendNotification);
                installButton.setEnabled (true);
                closeButton.setButtonText ("Schliessen");
            }
        }

        CarbonLookAndFeel lnf;
        UpdateInfo info;
        juce::File target;
        double progress = 0.0;
        juce::ProgressBar bar;
        juce::Label title, percent, status;
        DisplayButton installButton { "Installieren", colZustand };
        DisplayButton closeButton { "Abbrechen", colHost };
        Downloader downloader;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DownloadPanel)
    };

    inline juce::Component::SafePointer<juce::DialogWindow>& downloadWindowRef()
    {
        static juce::Component::SafePointer<juce::DialogWindow> w;
        return w;
    }

    // Ohne passende Setup-Datei im Release wird die Release-Seite im Browser geoeffnet
    inline void openDownloadWindow (const UpdateInfo& info)
    {
        if (info.downloadUrl.isEmpty())
        {
            juce::URL (info.url).launchInDefaultBrowser();
            return;
        }

        auto& w = downloadWindowRef();
        if (w != nullptr)
        {
            w->toFront (true);
            return;
        }

        juce::DialogWindow::LaunchOptions o;
        o.content.setOwned (new DownloadPanel (info));
        o.dialogTitle = "Update herunterladen";
        o.dialogBackgroundColour = juce::Colour (0xff131a26);
        o.escapeKeyTriggersCloseButton = false;
        o.useNativeTitleBar = true;
        o.resizable = false;
        w = o.launchAsync();
    }
}
