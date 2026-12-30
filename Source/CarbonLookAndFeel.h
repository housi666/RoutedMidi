// RoutedMidi v0.2.11.10 · Build 106 · 30.12.2026 · Pre-Alpha (Phase 1)
// Carbon: Schrift Inter (wie StageMate/Shuttered), eingebettet, Lizenz siehe ..\Fonts\Inter-LICENSE.txt
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "BinaryData.h"

namespace RoutedMidi
{
    // Inter direkt aus den eingebetteten Dateien. Die Schrift wird ausdruecklich als Typeface uebergeben,
    // damit JUCE nicht auf eine Systemschrift (Segoe UI) zurueckfaellt.
    inline juce::Typeface::Ptr interTypeface (bool bold)
    {
        static const juce::Typeface::Ptr regularFace = juce::Typeface::createSystemTypefaceFor (BinaryData::InterRegular_ttf, BinaryData::InterRegular_ttfSize);
        static const juce::Typeface::Ptr boldFace    = juce::Typeface::createSystemTypefaceFor (BinaryData::InterBold_ttf, BinaryData::InterBold_ttfSize);
        return bold ? boldFace : regularFace;
    }

    // Display-Schrift: Russo One (fett, kantig-rund, technisch, SIL Open Font License, siehe ..\Fonts\RussoOne-OFL.txt, enthaelt Umlaute)
    inline juce::Typeface::Ptr displayTypeface()
    {
        static const juce::Typeface::Ptr face = juce::Typeface::createSystemTypefaceFor (BinaryData::RussoOneRegular_ttf,
                                                                                         BinaryData::RussoOneRegular_ttfSize);
        return face;
    }

    inline juce::Font displayFont (float height)
    {
        return juce::Font (juce::FontOptions (displayTypeface()).withHeight (height));
    }

    inline juce::Font interFont (float height, bool bold = false)
    {
        return juce::Font (juce::FontOptions (interTypeface (bold)).withHeight (height));
    }

    class CarbonLookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        CarbonLookAndFeel()
            : regular (interTypeface (false)), bold (interTypeface (true))
        {
            setDefaultSansSerifTypeface (regular);
        }

        juce::Typeface::Ptr getTypefaceForFont (const juce::Font& f) override
        {
            return f.isBold() ? bold : regular;
        }

        // Schrift der Displays: Russo One
        juce::Font valueFont (float height) const
        {
            return displayFont (height);
        }

    private:
        juce::Typeface::Ptr regular, bold;
    };
}
