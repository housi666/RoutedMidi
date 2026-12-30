// RoutedMidi v0.2.11.11 · Build 107 · 30.12.2026 · Pre-Alpha (Phase 1)
// Update-Prüfung: nur auf Knopfdruck, liest das neueste GitHub-Release.
// Es wird nichts automatisch heruntergeladen oder ausgeführt.
#pragma once

#include <juce_core/juce_core.h>
#include <array>
#include <functional>
#include "Version.h"

namespace RoutedMidi
{
    struct UpdateInfo
    {
        bool ok = false;      // Abfrage erfolgreich
        bool newer = false;   // neuere Version auf GitHub vorhanden
        juce::String latest;  // z. B. "0.2.0"
        juce::String url;     // Release-Seite
        juce::String error;   // Fehlertext, wenn ok == false
        juce::String downloadUrl, assetName, sha256;  // Setup-Datei im Release (leer, wenn keine gefunden)
        juce::int64 size = 0;
    };

    // Vergleicht Versionen Major.Minor.Patch.Revision (führendes "v" wird ignoriert)
    inline bool isNewerVersion (const juce::String& latest, const juce::String& current)
    {
        auto parse = [] (juce::String s)
        {
            s = s.trimCharactersAtStart ("vV").trim();
            juce::StringArray parts;
            parts.addTokens (s, ".", "");
            std::array<int, 4> v { 0, 0, 0, 0 };
            for (int i = 0; i < 4 && i < parts.size(); ++i)
                v[(size_t) i] = parts[i].getIntValue();
            return v;
        };
        return parse (latest) > parse (current);
    }

    inline UpdateInfo fetchLatestRelease()
    {
        UpdateInfo info;
        const juce::String apiUrl = "https://api.github.com/repos/housi666/RoutedMidi/releases/latest";

        juce::URL url (apiUrl);
        auto options = juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress)
                           .withConnectionTimeoutMs (8000)
                           .withExtraHeaders ("Accept: application/vnd.github+json\nUser-Agent: RoutedMidi\n");

        std::unique_ptr<juce::InputStream> stream (url.createInputStream (options));
        if (stream == nullptr)
        {
            info.error = "Keine Verbindung zu GitHub";
            return info;
        }

        const auto json = juce::JSON::parse (stream->readEntireStreamAsString());
        const auto tag = json.getProperty ("tag_name", {}).toString();
        if (json.getProperty ("html_url", {}).toString().isEmpty())
        {
            info.error = "Noch kein Release auf GitHub";
            return info;
        }

        // Version: bevorzugt aus dem Dateinamen der Setup-Datei im Release
        // (RoutedMidi-Setup-v0.1.2-Build30.exe), sonst aus dem Tag. Der Tag darf also frei heissen.
        juce::String best;
        UpdateInfo asset;
        if (auto* assets = json.getProperty ("assets", {}).getArray())
            for (const auto& a : *assets)
            {
                const auto name = a.getProperty ("name", {}).toString();
                const int at = name.indexOf ("-v");
                if (! name.endsWithIgnoreCase (".exe") || at < 0)
                    continue;

                const auto ver = name.substring (at + 2).upToFirstOccurrenceOf ("-", false, false);
                if (ver.containsOnly ("0123456789.") && ver.contains (".")
                    && (best.isEmpty() || isNewerVersion (ver, best)))
                {
                    best = ver;
                    asset.assetName = name;
                    asset.downloadUrl = a.getProperty ("browser_download_url", {}).toString();
                    asset.sha256 = a.getProperty ("digest", {}).toString().fromFirstOccurrenceOf ("sha256:", false, true);
                    asset.size = (juce::int64) a.getProperty ("size", 0);
                }
            }

        info.ok = true;
        info.downloadUrl = asset.downloadUrl;
        info.assetName = asset.assetName;
        info.sha256 = asset.sha256;
        info.size = asset.size;
        info.latest = best.isNotEmpty() ? best : tag.trimCharactersAtStart ("vV");
        info.url = json.getProperty ("html_url", {}).toString();
        if (info.url.isEmpty())
            info.url = "https://github.com/housi666/RoutedMidi/releases";
        return info;
    }

    // Läuft in einem Hintergrund-Thread. Das Ergebnis kommt im Message-Thread an.
    class UpdateChecker : private juce::Thread
    {
    public:
        std::function<void (UpdateInfo)> onResult;

        UpdateChecker() : juce::Thread ("RoutedMidi Update-Check") {}
        ~UpdateChecker() override { stopThread (10000); }

        void start()
        {
            if (! isThreadRunning())
                startThread();
        }

    private:
        void run() override
        {
            auto info = fetchLatestRelease();
            info.newer = info.ok && isNewerVersion (info.latest, juce::String (ROUTEDMIDI_VERSION));

            auto cb = onResult;
            juce::MessageManager::callAsync ([cb, info]
            {
                if (cb)
                    cb (info);
            });
        }
    };
}
