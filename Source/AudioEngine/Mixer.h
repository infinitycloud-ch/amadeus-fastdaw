#pragma once

#include "TrackEngine.h"
#include "MasterBus.h"
#include "MixerSumNode.h"  // Sprint 17
#include <JuceHeader.h>
#include <vector>
#include <memory>

namespace FastDAW {

/**
 * Mixer - Gestion multi-pistes + AudioProcessorGraph Sprint 6
 *
 * Gère 8-12 pistes audio via AudioProcessorGraph
 * Solo logic : si une piste solo → mute toutes les autres
 * Mix vers master bus
 *
 * Architecture graph :
 * Input → [Track1: Inst→FX] → [Track2: Inst→FX] → ... → Master → Output
 */
class Mixer {
public:
    Mixer();
    ~Mixer();

    // === Setup ===
    void prepare(double sampleRate, int maxBufferSize);
    void setNumTracks(int numTracks);  // Défaut : 8 pistes

    // === Processing (audio thread) ===
    void process(juce::AudioBuffer<float>& outputBuffer, juce::MidiBuffer& midi);

    // === Accès pistes ===
    TrackEngine* getTrack(int index);
    int getNumTracks() const;

    // === Solo logic ===
    // Recalcule mutes effectifs selon état solo global
    // Appelé par UI quand solo change
    void updateSoloMutes();

    // === Master ===
    MasterBus& getMasterBus();

    // === Graph ===
    juce::AudioProcessorGraph& getGraph();

    // SPRINT 47: Set playhead for tempo sync
    void setPlayHead(juce::AudioPlayHead* playHead);

    // Reconstruit toutes les connexions du graph
    // Appelé après ajout/retrait de plugins
    void rebuildGraph();

    // === Getters (Sprint 10 - Piano Roll compatibility) ===
    double getSampleRate() const { return sampleRate; }
    int getMaxBufferSize() const { return maxBufferSize; }

private:
    std::vector<std::unique_ptr<TrackEngine>> tracks;
    std::unique_ptr<MasterBus> masterBus;

    // AudioProcessorGraph global (Sprint 17: parallel architecture)
    juce::AudioProcessorGraph graph;
    
    // SPRINT 44 FIX: Dual Input Nodes (Audio + MIDI separation)
    juce::AudioProcessorGraph::NodeID graphAudioInputNodeID;
    juce::AudioProcessorGraph::NodeID graphMidiInputNodeID;
    
    juce::AudioProcessorGraph::NodeID graphOutputNodeID;
    juce::AudioProcessorGraph::NodeID mixerSumNodeID;  // Sprint 17: parallel track summer

    double sampleRate;
    int maxBufferSize;

    // B20_FIX: Race condition protection for graph rebuild
    // When true, audio thread skips graph processing (prevents SIGSEGV during rebuild)
    std::atomic<bool> graphRebuildInProgress{false};

    // SPRINT 1 FIX: Critical section for thread-safe graph modification
    juce::CriticalSection processLock;

    // Helpers
    bool anySoloActive() const;
    void initializeGraph();
};

} // namespace FastDAW
