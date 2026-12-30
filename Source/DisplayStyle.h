// RoutedMidi v0.2.11.5 · Build 101 · 30.12.2026 · Pre-Alpha (Phase 1)
// Gemeinsamer Display-Stil: dunkel leuchtendes Glas, schraeges Glanzband, Kohlefaser-Gewebe,
// DisplayButton (Knopf als animiertes Display) und CarbonButton (Kohlefaser-Knopf fuer das Theme-Menue).
#pragma once

#include "Umlaut.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>
#include "CarbonLookAndFeel.h"

namespace RoutedMidi
{

    // Sieben dunkel leuchtende Farben, je Display eine
    inline const juce::Colour accent    (0xffff4fb3);   // Produktakzent Magenta
    inline const juce::Colour colKanal   (0xff4b3fd0);   // Indigo
    inline const juce::Colour colUebers  (0xff2a6bff);   // Blau
    inline const juce::Colour colMidiIn  (0xff9040f0);   // Violett
    inline const juce::Colour colMidiOut (0xffff2d78);   // dunkles Neonpink
    inline const juce::Colour colHost    (0xff8a1538);   // Wein
    inline const juce::Colour colZustand (0xff1ba3a8);   // Petrol
    inline const juce::Colour colTheme   (0xffd01fd0);   // Magenta
    inline const juce::Colour colTuner   (0xff22b04a);   // Gruen (Tuner)

    // Glanzband: gleicher Winkel ueberall (Steigung = seitlicher Versatz je Hoehe 1)
    inline constexpr float glossSlope = 0.7f, glossBandW = 150.0f;

    // Glasflaeche: dunkles Glas in der Farbe des Displays, mit weichem Leuchten in der Mitte
    inline void drawGlass (juce::Graphics& g, juce::Rectangle<float> r, float corner, juce::Colour glow)
    {
        g.setColour (juce::Colour (0xff050608));
        g.fillRoundedRectangle (r.expanded (2.0f), corner + 2.0f);

        juce::ColourGradient glass (glow.withMultipliedBrightness (0.40f), 0.0f, r.getY(),
                                    glow.withMultipliedBrightness (0.09f), 0.0f, r.getBottom(), false);
        g.setGradientFill (glass);
        g.fillRoundedRectangle (r, corner);

        const float rad = juce::jmax (r.getHeight() * 1.2f, r.getWidth() * 0.3f);
        juce::ColourGradient halo (glow.withAlpha (0.20f), r.getCentreX(), r.getY() + r.getHeight() * 0.4f,
                                   glow.withAlpha (0.0f), r.getCentreX() + rad, r.getY() + r.getHeight() * 0.4f, true);
        g.setGradientFill (halo);
        g.fillRoundedRectangle (r, corner);

        g.setColour (glow.withAlpha (0.45f));
        g.drawRoundedRectangle (r, corner, 1.0f);
    }

    // Glanz: festes Licht oben, dazu ein schraeges Lichtband bei sweepX (Lage des Bandes auf Hoehe 0)
    inline void drawGloss (juce::Graphics& g, juce::Rectangle<float> r, float corner, float sweepX)
    {
        juce::Graphics::ScopedSaveState state (g);
        juce::Path clip;
        clip.addRoundedRectangle (r, corner);
        g.reduceClipRegion (clip);

        const auto e = juce::Rectangle<float> (r.getX() - r.getWidth() * 0.25f, r.getY() - r.getHeight() * 0.85f,
                                               r.getWidth() * 1.5f, r.getHeight() * 1.35f);
        juce::ColourGradient top (juce::Colour (0x1cffffff), 0.0f, r.getY(),
                                  juce::Colour (0x03ffffff), 0.0f, r.getY() + r.getHeight() * 0.5f, false);
        g.setGradientFill (top);
        g.fillEllipse (e);

        const float bw = glossBandW, sl = glossSlope;
        const float xTop = sweepX - sl * r.getY(), xBot = sweepX - sl * r.getBottom();
        if (xBot < r.getRight() && xTop + bw > r.getX())
        {
            juce::Path band;
            band.startNewSubPath (xTop, r.getY());
            band.lineTo (xTop + bw, r.getY());
            band.lineTo (xBot + bw, r.getBottom());
            band.lineTo (xBot, r.getBottom());
            band.closeSubPath();

            const float cy = r.getCentreY();
            const juce::Point<float> p1 (sweepX - sl * cy, cy);
            const juce::Point<float> p2 = p1 + juce::Point<float> (1.0f, sl) * (bw / (1.0f + sl * sl));
            juce::ColourGradient beam (juce::Colour (0x00ffffff), p1, juce::Colour (0x00ffffff), p2, false);
            beam.addColour (0.5, juce::Colour (0x3cffffff));
            g.setGradientFill (beam);
            g.fillPath (band);
        }

        g.setColour (juce::Colour (0x30ffffff));
        g.drawLine (r.getX() + corner, r.getY() + 1.2f, r.getRight() - corner, r.getY() + 1.2f, 1.0f);
    }

    // Lage des Bandes fuer einzelne Knoepfe (gleiche Geschwindigkeit in Pixeln wie im Hauptfenster)
    inline float localSweep (float w, float h)
    {
        const float range = w + glossSlope * h + glossBandW;
        const double t = std::fmod ((double) juce::Time::getMillisecondCounter() / 1000.0 * 150.0 / (double) range, 1.25);
        return -glossBandW + (float) juce::jmin (1.0, t) * range;
    }

    // Gemeinsames Glanzband des Hauptfensters (Entwurfskoordinaten): ca. 11 Sekunden pro Durchgang, danach kurze Pause.
    // Displays und Knoepfe im Hauptfenster benutzen dieselbe Funktion, so laeuft das Band ueberall als eine Linie.
    inline float globalSweep (float designW, float designH)
    {
        const double t = std::fmod ((double) juce::Time::getMillisecondCounter() / 11000.0, 1.25);
        return -glossBandW + (float) juce::jmin (1.0, t) * (designW + glossSlope * designH + glossBandW);
    }

    // Kohlefasergewebe: Kachel 12 x 12, Faeden wechselnd waagerecht und senkrecht
    inline juce::Image makeWeaveTile()
    {
        juce::Image tile (juce::Image::ARGB, 12, 12, true);
        juce::Image::BitmapData bd (tile, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < 12; ++y)
            for (int x = 0; x < 12; ++x)
            {
                const bool horizontal = ((x / 6) + (y / 6)) % 2 == 0;
                const float k = horizontal ? (float) (y % 6) : (float) (x % 6);
                const float bump = std::sin (juce::MathConstants<float>::pi * (k + 0.5f) / 6.0f);
                const int l = horizontal ? 0x22 + (int) (16.0f * bump) : 0x15 + (int) (10.0f * bump);
                bd.setPixelColour (x, y, juce::Colour::fromRGB ((juce::uint8) l, (juce::uint8) l, (juce::uint8) (l + 2)));
            }
        return tile;
    }

    inline void drawCarbonPanel (juce::Graphics& g, const juce::Image& tile, juce::Rectangle<float> r, float corner)
    {
        g.setColour (juce::Colour (0xff1d1e21));
        g.fillRoundedRectangle (r, corner);
        g.setTiledImageFill (tile, 0, 0, 1.0f);
        g.fillRoundedRectangle (r, corner);

        juce::ColourGradient shade (juce::Colour (0x00000000), r.getCentreX(), r.getCentreY(),
                                    juce::Colour (0x50000000), r.getX(), r.getY(), true);
        g.setGradientFill (shade);
        g.fillRoundedRectangle (r, corner);

        g.setColour (juce::Colour (0x14ffffff));
        g.drawRoundedRectangle (r, corner, 1.0f);
    }

    // Knopf als animiertes Display: Glas in einer Farbe, Text oder Symbol, laufender Glanz.
    // Gesperrt (setEnabled (false)) wird er abgedunkelt und ohne Glanz gezeichnet.
    class DisplayButton : public juce::Button, private juce::Timer
    {
    public:
        using IconFn = std::function<void (juce::Graphics&, juce::Rectangle<float>, juce::Colour)>;

        DisplayButton (const juce::String& text, juce::Colour glowColour)
            : juce::Button (text), glow (glowColour)
        {
            setMouseCursor (juce::MouseCursor::PointingHandCursor);
            startTimerHz (30);
        }

        ~DisplayButton() override { stopTimer(); }

        void setGlow (juce::Colour c) { glow = c; repaint(); }
        void setIcon (IconFn f) { icon = std::move (f); }
        void setKeepCase (bool k) { keepCase = k; repaint(); }   // Text nicht in Grossbuchstaben wandeln
        void setMarked (bool m) { if (marked != m) { marked = m; repaint(); } }   // gewaehlt: magenta umrandet
        void setTextLayout (bool left, float padLeft, float padRight) { leftAlign = left; padL = padLeft; padR = padRight; repaint(); }

        // Hauptfenster: Der Knopf wird in Entwurfskoordinaten gezeichnet, genau wie die Displays (gleiche Groesse, gleiche Rundung,
        // gleicher Glanz). scale = Faktor Entwurf -> Pixel, visual = sichtbare Flaeche in Entwurfskoordinaten,
        // origin = linke obere Ecke der Komponente in Entwurfskoordinaten, sweep = Lage des gemeinsamen Glanzbandes.
        void setDesignMap (float scale, juce::Rectangle<float> visual, juce::Point<float> origin, std::function<float()> sweep)
        {
            mapScale = scale;
            mapRect = visual;
            mapOrigin = origin;
            sweepFn = std::move (sweep);
        }

        void paintButton (juce::Graphics& g, bool over, bool down) override
        {
            const bool mapped = mapScale > 0.0f && sweepFn != nullptr;
            juce::Graphics::ScopedSaveState mapState (g);
            juce::Rectangle<float> r;
            if (mapped)
            {
                g.addTransform (juce::AffineTransform::translation (-mapOrigin.x, -mapOrigin.y).scaled (mapScale));
                r = mapRect;
            }
            else
            {
                r = getLocalBounds().toFloat().reduced (2.0f);
            }
            const float corner = juce::jmin (8.0f, r.getHeight() * 0.3f);
            const bool on = isEnabled();

            auto col = glow;
            if (! on)
                col = col.withMultipliedBrightness (0.35f).withMultipliedSaturation (0.5f);
            else if (getClickingTogglesState() && ! getToggleState())
                col = col.withMultipliedBrightness (0.5f);

            drawGlass (g, r, corner, col);
            if (down && on)
            {
                g.setColour (accent.withAlpha (0.8f));
                g.drawRoundedRectangle (r, corner, 1.5f);
            }

            if (marked)
            {
                g.setColour (accent);
                g.drawRoundedRectangle (r.reduced (0.5f), corner, 2.4f);
            }

            const auto textCol = ! on ? juce::Colour (0xff6b6e7c)
                                      : (over || down) ? accent : juce::Colour (0xffeef1f6);
            if (icon)
            {
                juce::Graphics::ScopedSaveState iconState (g);
                if (down && on)
                    g.addTransform (juce::AffineTransform::translation (0.0f, 1.0f));   // Symbol 1 px nach unten, wie der Text
                icon (g, r.reduced (juce::jmin (r.getWidth(), r.getHeight()) * 0.16f), textCol);
            }
            else
            {
                g.setColour (textCol);
                g.setFont (displayFont (juce::jlimit (9.0f, 40.0f, r.getHeight() * 0.46f)));
                auto tr = r.withTrimmedLeft (6.0f + padL).withTrimmedRight (6.0f + padR).translated (0.0f, down ? 1.0f : 0.0f);
                g.drawText (keepCase ? getButtonText() : getButtonText().toUpperCase(), tr,
                            leftAlign ? juce::Justification::centredLeft : juce::Justification::centred, true);
            }

            if (on)
                drawGloss (g, r, corner, mapped ? sweepFn() : localSweep (r.getRight(), r.getBottom()));
        }

    private:
        void timerCallback() override
        {
            if (isShowing() && isEnabled())
                repaint();
        }

        juce::Colour glow;
        IconFn icon;
        bool keepCase = false, marked = false, leftAlign = false;
        float padL = 0.0f, padR = 0.0f;
        float mapScale = 0.0f;                      // 0 = normal zeichnen (Fenster), > 0 = Entwurfskoordinaten (Hauptfenster)
        juce::Rectangle<float> mapRect;
        juce::Point<float> mapOrigin;
        std::function<float()> sweepFn;
    };

    // Kohlefaser-Knopf (Theme-Auswahl): Gewebe, Name, bei Auswahl magenta Rand und Marke
    class CarbonButton : public juce::Button
    {
    public:
        explicit CarbonButton (const juce::String& text) : juce::Button (text), weave (makeWeaveTile())
        {
            setMouseCursor (juce::MouseCursor::PointingHandCursor);
        }

        void setSelected (bool s) { selected = s; repaint(); }

        void paintButton (juce::Graphics& g, bool over, bool down) override
        {
            auto r = getLocalBounds().toFloat().reduced (2.0f);
            drawCarbonPanel (g, weave, r, 6.0f);
            if (over || down)
            {
                g.setColour (juce::Colour (0x22ffffff));
                g.fillRoundedRectangle (r, 6.0f);
            }
            g.setColour (selected ? accent : juce::Colour (0x40ffffff));
            g.drawRoundedRectangle (r, 6.0f, selected ? 1.6f : 1.0f);
            if (down)                                            // Klick-Rueckmeldung wie bei den Display-Knoepfen
            {
                g.setColour (accent.withAlpha (0.8f));
                g.drawRoundedRectangle (r, 6.0f, 1.5f);
            }
            g.setColour (down ? accent : juce::Colour (0xffeef1f6));
            g.setFont (displayFont (juce::jlimit (9.0f, 40.0f, r.getHeight() * 0.46f)));
            g.drawText (getButtonText().toUpperCase(), down ? r.translated (0.0f, 1.0f) : r, juce::Justification::centred);
            if (selected)
            {
                g.setColour (accent);
                g.fillEllipse (r.getX() + 12.0f, r.getCentreY() - 3.5f, 7.0f, 7.0f);
            }
        }

    private:
        juce::Image weave;
        bool selected = false;
    };
}
