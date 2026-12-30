// RoutedMidi v0.2.11.5 · Build 101 · 30.12.2026 · Pre-Alpha (Phase 1)
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>

class RoutedMidiProcessor : public juce::AudioProcessor
{
public:
    RoutedMidiProcessor();
    ~RoutedMidiProcessor() override = default;

    void prepareToPlay (double sr, int) override { sampleRate = sr; }
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override { return true; }
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return true; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Vom Editor aufgerufen: Nachrichten werden beim nächsten Audio-Block ausgegeben (Thread-sicher)
    void queueMessages (const juce::MidiBuffer& messages);

    // Ausloesenote: Note On sofort, Note Off nach ca. 100 ms (Kanal 1-16, Note 0-127)
    void queueNote (int ch, int note, int velocity = 100);

    // Gehaltene Note (LED gedrueckt): Note On beim Druecken, Note Off erst beim Loslassen (mindestens ca. 30 ms)
    void holdNoteOn (int ch, int note, int velocity = 100);
    void holdNoteOff();

    // Editor-Einstellungen (werden im DAW-Projekt gespeichert)
    std::atomic<int> channel { 1 };
    std::atomic<int> bank    { 0 };
    std::atomic<int> pc      { 0 };
    std::atomic<int> triggerNote { 60 };

    // Host-Zustand für die Anzeige
    double getHostBpm() const    { return hostBpm.load(); }
    bool   isHostPlaying() const { return hostPlaying.load(); }
    bool   isHostRecording() const { return hostRecording.load(); }

    // MIDI-Monitor: letzte Nachricht (Status<<16 | Daten1<<8 | Daten2) und Zaehler, getrennt Eingang und Ausgang
    struct MidiActivity
    {
        std::atomic<juce::uint32> last { 0 };
        std::atomic<juce::uint32> count { 0 };
    };
    MidiActivity midiIn, midiOut;

private:
    double sampleRate = 44100.0;
    bool   armed = false;                  // unter queueLock
    int    armedChannel = 1, armedNote = 60;
    bool   offActive = false;              // nur Audio-Thread
    int    offRemaining = 0, offChannel = 1, offNote = 60;

    // Gehaltene Note
    bool   heldActive = false;             // unter queueLock
    int    heldChannel = 1, heldNote = 60;
    juce::uint32 heldSinceMs = 0;
    bool   releaseArmed = false;           // unter queueLock
    int    releaseChannel = 1, releaseNote = 60;
    double releaseDelaySec = 0.0;
    bool   relActive = false;              // nur Audio-Thread
    int    relRemaining = 0, relChannel = 1, relNote = 60;

    static void record (MidiActivity& a, const juce::MidiMessage& m);

    std::atomic<double> hostBpm { 0.0 };
    std::atomic<bool>   hostPlaying { false };
    std::atomic<bool>   hostRecording { false };

    juce::SpinLock queueLock;
    juce::MidiBuffer pending;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RoutedMidiProcessor)
};
