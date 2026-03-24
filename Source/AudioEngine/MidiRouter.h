#pragma once

#include <JuceHeader.h>
#include <vector>

namespace FastDAW {

// Forward declaration
class Mixer;

/**
 * MidiRouter - Routage MIDI vers pistes Sprint 6
 *
 * Modes de routing :
 * - SELECTED : uniquement la piste sélectionnée reçoit MIDI
 * - ARMED : toutes les pistes armées reçoivent MIDI
 * - CHANNELMAP : canal MIDI 1 → piste 0, canal 2 → piste 1, etc.
 */
class MidiRouter {
public:
    enum class RoutingMode {
        SELECTED,    // Piste sélectionnée uniquement
        ARMED,       // Toutes les pistes armées
        CHANNELMAP   // Map canal MIDI → index piste
    };

    MidiRouter();
    ~MidiRouter();

    // === Setup ===

    // Définit le mode de routing
    void setRoutingMode(RoutingMode mode);
    RoutingMode getRoutingMode() const { return routingMode; }

    // Définit la piste sélectionnée (pour mode SELECTED)
    void setSelectedTrack(int trackIndex);
    int getSelectedTrack() const { return selectedTrackIndex; }

    // === MIDI Processing ===

    // Route les messages MIDI vers les pistes appropriées
    // Modifie midiBuffer si nécessaire (allNotesOff sur changement piste)
    void routeMidi(juce::MidiBuffer& midiBuffer, Mixer& mixer);

    // === AllNotesOff ===

    // Envoie AllNotesOff à une piste spécifique
    void sendAllNotesOff(int trackIndex, Mixer& mixer);

    // Envoie AllNotesOff à toutes les pistes
    void sendAllNotesOffAllTracks(Mixer& mixer);

private:
    RoutingMode routingMode;
    int selectedTrackIndex;
    int previousSelectedTrack;  // Pour détecter changement

    // Buffers temporaires par piste
    std::vector<juce::MidiBuffer> perTrackBuffers;

    // Helpers
    void buildPerTrackBuffers(const juce::MidiBuffer& inputMidi, Mixer& mixer);
    void applyRoutingMode(const juce::MidiBuffer& inputMidi, Mixer& mixer);
    void routeSelected(const juce::MidiBuffer& inputMidi, Mixer& mixer);
    void routeArmed(const juce::MidiBuffer& inputMidi, Mixer& mixer);
    void routeChannelMap(const juce::MidiBuffer& inputMidi, Mixer& mixer);
};

// SPRINT 22: MIDI Channel Filter Processor
// Ensures each track only receives MIDI intended for its assigned channel.
// SPRINT 55 FIX: Added setTargetChannel() for dynamic bus switching
class MidiFilterProcessor : public juce::AudioProcessor {
public:
    MidiFilterProcessor(int channelToPass)
        : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                          .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
          targetChannel(channelToPass)
    {}

    // SPRINT 55: Allow dynamic channel change from UI
    void setTargetChannel(int newChannel) { targetChannel.store(newChannel, std::memory_order_relaxed); }
    int getTargetChannel() const { return targetChannel.load(std::memory_order_relaxed); }

    ~MidiFilterProcessor() override = default;

    void prepareToPlay(double, int) override {}
    void releaseResources() override {}

    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) override {
        juce::MidiBuffer processedMidi;

        for (const auto metadata : midiMessages) {
            auto msg = metadata.getMessage();

            // SPRINT G: Filter by channel - each track only receives MIDI on its assigned channel
            // Channel mapping: Track 1 = Channel 1, Track 2 = Channel 2, etc.
            // Channel 0 messages (system messages like clock) pass through to all tracks
            if (msg.getChannel() == 0 || msg.getChannel() == targetChannel) {
                // Rechannelize to 1 for the instrument (Plugins usually expect Ch 1)
                if (msg.getChannel() > 0) {
                    msg.setChannel(1);
                }
                processedMidi.addEvent(msg, metadata.samplePosition);
            }
        }

        midiMessages.swapWith(processedMidi);

        // Ensure buffer is touched to prevent silence optimization
        if (buffer.getNumSamples() > 0) {
            buffer.applyGain(1.0f);
        }
    }

    // SPRINT 44 FIX: Enable connections
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override {
        // Pass-through: Input must match Output
        if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet()) return false;
        return true;
    }

    // Boilerplate
    juce::AudioProcessorEditor* createEditor() override { return nullptr; }
    bool hasEditor() const override { return false; }
    const juce::String getName() const override { return "Midi Filter"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 0; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override {}
    void setStateInformation(const void*, int) override {}

private:
    std::atomic<int> targetChannel;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MidiFilterProcessor)
};

} // namespace FastDAW
