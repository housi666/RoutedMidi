// RoutedMidi v0.2.11.6 · Build 102 · 30.12.2026 · Pre-Alpha (Phase 1)
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "MidiModel.h"

RoutedMidiProcessor::RoutedMidiProcessor()
    : AudioProcessor (BusesProperties())
{
}

void RoutedMidiProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    buffer.clear();

    // Transport und Tempo von der DAW abfragen
    if (auto* hostPlayHead = getPlayHead())
    {
        if (auto position = hostPlayHead->getPosition())
        {
            if (auto bpm = position->getBpm())
                hostBpm.store (*bpm);

            hostPlaying.store (position->getIsPlaying());
            hostRecording.store (position->getIsRecording());
        }
    }

    // LESEN: alles, was die DAW von der MIDI-Spur liefert, wird erfasst (und unveraendert durchgereicht,
    // weil der Puffer nicht geleert wird)
    for (const auto event : midi)
        record (midiIn, event.getMessage());

    // Wartende Nachrichten (Preset-Wahl aus dem Editor) an den Ausgang geben
    {
        const juce::SpinLock::ScopedTryLockType lock (queueLock);
        if (lock.isLocked() && ! pending.isEmpty())
        {
            for (const auto event : pending)
                midi.addEvent (event.getMessage(), 0);

            pending.clear();
        }

        if (lock.isLocked() && armed)
        {
            // Noch laufende Note zuerst beenden, dann die neue Ausloesenote zeitlich einplanen
            if (offActive)
                midi.addEvent (juce::MidiMessage::noteOff (offChannel, offNote), 0);

            armed = false;
            offActive = true;
            offChannel = armedChannel;
            offNote = armedNote;
            offRemaining = juce::jmax (1, (int) (0.1 * sampleRate));
        }
    }

    // Gehaltene Note: Freigabe uebernehmen und Note Off zum richtigen Zeitpunkt ausgeben
    {
        const juce::SpinLock::ScopedTryLockType lock (queueLock);
        if (lock.isLocked() && releaseArmed)
        {
            releaseArmed = false;
            if (relActive)
                midi.addEvent (juce::MidiMessage::noteOff (relChannel, relNote), 0);   // vorherige noch offene Freigabe zuerst
            relActive = true;
            relChannel = releaseChannel;
            relNote = releaseNote;
            relRemaining = (int) (releaseDelaySec * sampleRate);
        }
    }
    if (relActive)
    {
        const int n = buffer.getNumSamples();
        if (relRemaining < n)
        {
            midi.addEvent (juce::MidiMessage::noteOff (relChannel, relNote), juce::jmax (0, relRemaining));
            relActive = false;
        }
        else
        {
            relRemaining -= n;
        }
    }

    // Note Off der Ausloesenote nach ca. 100 ms
    if (offActive)
    {
        const int n = buffer.getNumSamples();
        if (offRemaining < n)
        {
            midi.addEvent (juce::MidiMessage::noteOff (offChannel, offNote), juce::jmax (0, offRemaining));
            offActive = false;
        }
        else
        {
            offRemaining -= n;
        }
    }

    // SCHREIBEN/SENDEN: der gesamte Ausgang (durchgereichte plus selbst erzeugte Nachrichten)
    for (const auto event : midi)
        record (midiOut, event.getMessage());
}

void RoutedMidiProcessor::record (MidiActivity& a, const juce::MidiMessage& m)
{
    const auto* d = m.getRawData();
    const int n = m.getRawDataSize();
    const juce::uint32 packed = ((juce::uint32) d[0] << 16)
                              | ((juce::uint32) (n > 1 ? d[1] : 0) << 8)
                              |  (juce::uint32) (n > 2 ? d[2] : 0);
    a.last.store (packed);
    a.count.fetch_add (1);
}

void RoutedMidiProcessor::queueNote (int ch, int note, int velocity)
{
    const juce::SpinLock::ScopedLockType lock (queueLock);

    ch = juce::jlimit (1, 16, ch);
    note = juce::jlimit (0, 127, note);
    pending.addEvent (juce::MidiMessage::noteOn (ch, note, (juce::uint8) juce::jlimit (1, 127, velocity)), 0);
    armed = true;
    armedChannel = ch;
    armedNote = note;
}

void RoutedMidiProcessor::holdNoteOn (int ch, int note, int velocity)
{
    const juce::SpinLock::ScopedLockType lock (queueLock);

    ch = juce::jlimit (1, 16, ch);
    note = juce::jlimit (0, 127, note);
    if (heldActive)   // eine noch gehaltene Note zuerst beenden
        pending.addEvent (juce::MidiMessage::noteOff (heldChannel, heldNote), 0);

    pending.addEvent (juce::MidiMessage::noteOn (ch, note, (juce::uint8) juce::jlimit (1, 127, velocity)), 0);
    heldActive = true;
    heldChannel = ch;
    heldNote = note;
    heldSinceMs = juce::Time::getMillisecondCounter();
}

void RoutedMidiProcessor::holdNoteOff()
{
    const juce::SpinLock::ScopedLockType lock (queueLock);

    if (! heldActive)
        return;

    heldActive = false;
    const double elapsed = (double) (juce::Time::getMillisecondCounter() - heldSinceMs) / 1000.0;
    releaseArmed = true;
    releaseChannel = heldChannel;
    releaseNote = heldNote;
    releaseDelaySec = juce::jmax (0.0, 0.03 - elapsed);   // sehr kurze Klicks bleiben mindestens ca. 30 ms
}

void RoutedMidiProcessor::queueMessages (const juce::MidiBuffer& messages)
{
    const juce::SpinLock::ScopedLockType lock (queueLock);

    for (const auto event : messages)
        pending.addEvent (event.getMessage(), 0);
}

juce::AudioProcessorEditor* RoutedMidiProcessor::createEditor()
{
    return new RoutedMidiEditor (*this);
}

void RoutedMidiProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::XmlElement xml ("RoutedMidiState");
    xml.setAttribute ("channel", channel.load());
    xml.setAttribute ("bank", bank.load());
    xml.setAttribute ("pc", pc.load());
    xml.setAttribute ("triggerNote", triggerNote.load());
    copyXmlToBinary (xml, destData);
}

void RoutedMidiProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        if (xml->hasTagName ("RoutedMidiState"))
        {
            channel = juce::jlimit (1, 16, xml->getIntAttribute ("channel", 1));
            bank    = juce::jlimit (0, 1, xml->getIntAttribute ("bank", 0));
            pc      = juce::jlimit (0, 127, xml->getIntAttribute ("pc", 0));
            triggerNote = juce::jlimit (0, 127, xml->getIntAttribute ("triggerNote", 60));
        }
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new RoutedMidiProcessor();
}
