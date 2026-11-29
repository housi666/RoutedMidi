// RoutedMidi v0.1.0 · Build 9 · 17.11.2026 · Pre-Alpha (Phase 1)
// Core: MIDI-Zuordnung des DNAfx GiT Pro. Quelle: Handbuch Seiten 53–62 (MidiMap_DNA.pdf).
// Keine Gerätedaten, die nicht im Handbuch stehen (SysEx und Parameter sind offen, F9/F10).
#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

namespace RoutedMidi
{
    namespace Device
    {
        constexpr int numBanks          = 2;    // Bank 0 = Presets 1A–32D, Bank 1 = 33A–64D
        constexpr int numPrograms       = 128;  // PC 0–127
        constexpr int presetsPerNumber  = 4;    // A bis D

        constexpr int ccBankSelect      = 0;    // MIDI Bank, Wert 0 oder 1
        constexpr int ccTapTempo        = 25;
        constexpr int ccTuner           = 27;   // Tuner (Handbuch S. 53-62; am Geraet geprueft 22.11.2026: Wert 127 ruft den Tuner auf, beendet wird er am Geraet mit A, B, C oder D)
        constexpr int ccPlay            = 46;
        constexpr int ccStop            = 47;
    }

    // Anzeigename wie im Handbuch, z. B. "1A" (Bank 0, PC 0) oder "33A" (Bank 1, PC 0)
    inline juce::String presetName (int bank, int pc)
    {
        const int base = bank == 0 ? 1 : 33;
        const int number = base + pc / Device::presetsPerNumber;
        const auto letter = (juce::juce_wchar) ('A' + pc % Device::presetsPerNumber);
        return juce::String (number) + juce::String::charToString (letter);
    }

    // Tuner aufrufen: CC 27, Wert 127 (volle Velocity). Einen Wert 0 gibt es nicht
    inline juce::MidiBuffer tunerMessage (int channel)
    {
        juce::MidiBuffer buffer;
        buffer.addEvent (juce::MidiMessage::controllerEvent (juce::jlimit (1, 16, channel), Device::ccTuner, 127), 0);
        return buffer;
    }

    // Preset-Wahl: erst Bank (CC0), dann Program Change, beide im selben Sample
    inline juce::MidiBuffer presetMessages (int channel, int bank, int pc)
    {
        const int ch = juce::jlimit (1, 16, channel);
        juce::MidiBuffer buffer;
        buffer.addEvent (juce::MidiMessage::controllerEvent (ch, Device::ccBankSelect, juce::jlimit (0, 1, bank)), 0);
        buffer.addEvent (juce::MidiMessage::programChange (ch, juce::jlimit (0, 127, pc)), 0);
        return buffer;
    }
}
