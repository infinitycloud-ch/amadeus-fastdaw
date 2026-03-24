#pragma once

#include <JuceHeader.h>
#include <memory>
#include <array>
#include <functional>
#include "LoopCellManager.h"
#include "LoopCellTypes.h"
#include "../Core/ThreadSafeParams.h"  // Sprint 17
#include "MeteringProcessor.h"         // Sprint 17
#include "TrackProcessor.h"            // Sprint 18

namespace FastDAW {

class MidiFilterProcessor; // Forward declaration

/**
 * ActiveNote - Note MIDI active Sprint 10
 *
 * Représente une note actuellement jouée (noteOn sans noteOff encore)
 */
struct ActiveNote {
    int note;           // 0-127
    float velocity;     // 0.0-1.0
    int channel;        // 1-16
};

/**
 * TrackEngine - Piste audio complète Sprint 6
 *
 * Remplace Track.h (Sprint 4/5)
 * Gère instrument + FX chain + fader + metering
 * S'intègre dans AudioProcessorGraph
 */
class TrackEngine {
public:
    static constexpr int MAX_FX_SLOTS = 4;

    TrackEngine();
    ~TrackEngine();

    // === Setup ===
    void prepare(double sampleRate, int maxBufferSize);

    // === Graph integration ===

    // Connecte cette piste au graph
    // Crée les nodes : instrument → FX1 → FX2 → FX3 → FX4 → output
        // SPRINT 44: Dual Input Connection
        void connectToGraph(juce::AudioProcessorGraph& graph,
                            juce::AudioProcessorGraph::NodeID audioInputNodeID,
                            juce::AudioProcessorGraph::NodeID midiInputNodeID,
                            juce::AudioProcessorGraph::NodeID outputNodeID);
    // Déconnecte du graph
    void disconnectFromGraph(juce::AudioProcessorGraph& graph);

    // === Instrument ===

    // Définit l'instrument (ownership transféré)
    bool setInstrument(std::unique_ptr<juce::AudioPluginInstance> instrument);

    // Retire l'instrument
    void removeInstrument();

    // Accès instrument (non-owning)
    juce::AudioPluginInstance* getInstrument();

    // === FX Chain ===

    // Définit un FX au slot (0-3)
    bool setFX(int slotIndex, std::unique_ptr<juce::AudioPluginInstance> fx);

    // Retire FX du slot
    void removeFX(int slotIndex);

    // Bypass FX
    void setFXBypass(int slotIndex, bool bypass);

    // Accès FX (non-owning)
    juce::AudioPluginInstance* getFX(int slotIndex);
    bool isFXSlotOccupied(int slotIndex) const;
    bool isFXBypassed(int slotIndex) const;

    // === Contrôles mixer ===

    void setVolume(float volume);      // 0.0-1.0
    void setPan(float pan);            // -1.0 à +1.0
    void setMute(bool mute);
    void setSolo(bool solo);
    void setArmed(bool armed);
    void setMidiInput(int inputIndex); // 0=global, 1+=device specific (Sprint 7)
    
    // SPRINT 22: Track Identity
    void setTrackIndex(int index) { assignedTrackIndex = index; }
    int getTrackIndex() const { return assignedTrackIndex; }

    // Sprint 19: Internal API for Mixer solo logic (do not modify userMute)
    void setEffectiveMute(bool mute);  // Called by Mixer::updateSoloMutes()

    float getVolume() const { return params.getVolume(); }
    float getPan() const { return params.getPan(); }
    bool isMuted() const { return params.isMuted(); }
    bool isSolo() const { return params.isSolo(); }
    bool isArmed() const { return params.isArmed(); }
    int getMidiInput() const { return midiInputIndex.load(std::memory_order_relaxed); }

    // Sprint 19: Get user mute state (for solo logic restoration)
    bool getUserMute() const { return userMute.load(std::memory_order_relaxed); }

    // === Metering (lecture UI thread) ===

    float getLevelRMS() const { return levelRMS; }
    float getLevelPeak() const { return levelPeak; }

    // Sprint 18: Clip detection
    bool getClip() const { return clipDetected.load(std::memory_order_relaxed); }

    // Sprint 46: Access MeteringProcessor for pitch detection (overlays)
    MeteringProcessor* getMeteringProcessor() { return meteringProcessor; }

    // === Callback MIDI (Sprint 3 compat) ===
    std::function<void(int note, float velocity, bool isNoteOn)> onMidiEvent;

    // === Active Notes (Sprint 10 - Piano Roll Live) ===
    std::vector<ActiveNote> getActiveNotes() const;
    void updateActiveNotes(int note, float velocity, bool isNoteOn, int channel = 1);

    // === Loop Cells (Sprint 15) ===
    static constexpr int NUM_LOOP_CELLS = 4;

    void triggerLoopCell(int cellIndex);
    void playLoopCell(int cellIndex);  // Start playback of existing content (preserves MIDI)
    void stopLoopCell(int cellIndex);
    void setLoopCellLength(int cellIndex, LoopCellLength length);
    void setLoopCellQuantization(int cellIndex, LoopQuantization quant);
    LoopCellState getLoopCellState(int cellIndex) const;
    LoopCellPosition getLoopCellPosition(int cellIndex) const;

    // Sprint F-bis: Access recorded MIDI for export
    bool hasLoopCellContent(int cellIndex) const;
    const juce::MidiBuffer* getLoopCellMidiBuffer(int cellIndex) const;
    int getLoopCellLengthBars(int cellIndex) const;
    void clearLoopCell(int cellIndex);

    // Sprint H: Scene Tags
    void setLoopCellSceneTag(int cellIndex, int sceneTag);
    int getLoopCellSceneTag(int cellIndex) const;

    // Process loop cells (appelé par AudioEngine avant graph processing)
    void processLoopCells(const juce::MidiBuffer& inputMidi,
                          juce::MidiBuffer& outputMidi,
                          int64_t globalSample,
                          double tempo,
                          double sampleRate,
                          int numSamples);

private:
    // Graph nodes (Shared Pointers to nodes in Global Mixer Graph)
    // SPRINT 21: Single Global Graph Architecture
    juce::AudioProcessorGraph::Node::Ptr midiFilterNode; // SPRINT 22: MIDI Routing
    juce::AudioProcessorGraph::Node::Ptr instrumentNode;
    std::array<juce::AudioProcessorGraph::Node::Ptr, MAX_FX_SLOTS> fxNodes;
    juce::AudioProcessorGraph::Node::Ptr trackProcessorNode;
    juce::AudioProcessorGraph::Node::Ptr meteringNode;

    // Pending Plugins (Staging area before graph insertion)
    std::unique_ptr<juce::AudioPluginInstance> pendingInstrument;
    std::array<std::unique_ptr<juce::AudioPluginInstance>, MAX_FX_SLOTS> pendingPlugins;
    std::array<bool, MAX_FX_SLOTS> pendingRemoval; // Flag to remove node in next rebuild
    bool pendingInstrumentRemoval{false}; // Flag to remove instrument in next rebuild

    // Internal processors (Non-owning pointers, owned by graph nodes)
    MidiFilterProcessor* midiFilter = nullptr; // SPRINT 22
    TrackProcessor* trackProcessor = nullptr;
    MeteringProcessor* meteringProcessor = nullptr;
    
    // FX bypass (atomic)
    std::array<std::atomic<bool>, MAX_FX_SLOTS> fxBypassed;

    // Contrôles (Sprint 17: Thread-safe params)
    ThreadSafeParams params;  // volume, pan, mute, solo, armed
    std::atomic<int> midiInputIndex;  // SPRINT 55 FIX: Atomic for thread-safe MIDI bus switching (0=any, 1+=device specific)
    int assignedTrackIndex;   // SPRINT 22: Routing identity (0-based)

    // Sprint 19: User mute state (preserved during solo operations)
    std::atomic<bool> userMute;  // True mute state set by user (not affected by solo)

    // Metering (écrit par graph, lu par UI)
    // Sprint 15: Thread-safe with atomic
    std::atomic<float> levelRMS;
    std::atomic<float> levelPeak;
    std::atomic<bool> clipDetected;  // Sprint 18: Clip detection flag

    // Audio state
    double sampleRate;
    int maxBufferSize;

    // Active notes buffer (Sprint 10 - Piano Roll Live)
    std::vector<ActiveNote> activeNotes;
    mutable juce::SpinLock activeNotesLock;

    // Loop cells (Sprint 15)
    std::array<LoopCellManager, NUM_LOOP_CELLS> loopCells;

    // Helpers
    bool isValidFXSlot(int index) const;

    void rebuildGraphConnections(juce::AudioProcessorGraph& graph,
                                 juce::AudioProcessorGraph::NodeID audioInputNodeID,
                                 juce::AudioProcessorGraph::NodeID midiInputNodeID,
                                 juce::AudioProcessorGraph::NodeID outputNodeID);

    // Active Notes (Sprint 10)
};

} // namespace FastDAW
