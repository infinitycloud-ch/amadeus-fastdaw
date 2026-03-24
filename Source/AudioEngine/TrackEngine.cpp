#include "TrackEngine.h"
#include "MidiRouter.h" // SPRINT 22
#include <algorithm>

namespace FastDAW {

namespace {
    void configurePluginBuses(juce::AudioPluginInstance* plugin) {
        if (!plugin) return;
        
        // SPRINT 44 FIX: Relaxed Bus Configuration
        // Do not force-disable extra buses (causes Kontakt/Opus to crash/silence).
        // Just ensure Main Output is Stereo if possible.
        
        auto layout = plugin->getBusesLayout();
        bool changed = false;
        
        // Force Main Output to Stereo
        if (plugin->getBusCount(false) > 0) {
            auto& bus = *plugin->getBus(false, 0);
            if (bus.isLayoutSupported(juce::AudioChannelSet::stereo())) {
                if (layout.outputBuses.getReference(0) != juce::AudioChannelSet::stereo()) {
                    layout.outputBuses.getReference(0) = juce::AudioChannelSet::stereo();
                    changed = true;
                }
            }
        }
        
        // DISABLED: Disabling extra outputs (Broke multi-out plugins)
        /*
        for (int i = 1; i < layout.outputBuses.size(); ++i) {
            if (layout.outputBuses.getReference(i) != juce::AudioChannelSet::disabled()) {
                layout.outputBuses.getReference(i) = juce::AudioChannelSet::disabled();
                changed = true;
            }
        }
        */
            
        // Force Main Input to Stereo (or match output)
        if (plugin->getBusCount(true) > 0) {
             auto& bus = *plugin->getBus(true, 0);
             if (bus.isLayoutSupported(juce::AudioChannelSet::stereo())) {
                 if (layout.inputBuses.getReference(0) != juce::AudioChannelSet::stereo()) {
                    layout.inputBuses.getReference(0) = juce::AudioChannelSet::stereo();
                    changed = true;
                 }
             }
        }
        
        if (changed) {
            plugin->setBusesLayout(layout);
        }
    }
}

TrackEngine::TrackEngine()
    : params()              // Sprint 17: ThreadSafeParams (default init: vol=0.8, pan=0.0, mute=false, etc.)
    , midiInputIndex(0)
    , assignedTrackIndex(0) // SPRINT 22: Default 0
    , userMute(false)       // Sprint 19: User mute state
    , levelRMS(0.0f)
    , levelPeak(0.0f)
    , clipDetected(false)   // Sprint 18: Initialize clip detection
    , sampleRate(48000.0)
    , maxBufferSize(512)
{
    // Initialise node pointers (null)
    midiFilterNode = nullptr;
    instrumentNode = nullptr;
    trackProcessorNode = nullptr;
    meteringNode = nullptr;
    for (auto& node : fxNodes) {
        node = nullptr;
    }
    
    // trackProcessor and meteringProcessor are created lazily in connectToGraph
}

TrackEngine::~TrackEngine() {
}

void TrackEngine::prepare(double newSampleRate, int newMaxBufferSize) {
    sampleRate = newSampleRate;
    maxBufferSize = newMaxBufferSize;

    // Note: Plugins in the graph are prepared by Mixer::graph.prepareToPlay().
    // We don't need to manually prepare them here unless they are pending.
    if (pendingInstrument) {
        pendingInstrument->prepareToPlay(sampleRate, maxBufferSize);
    }
    for (auto& fx : pendingPlugins) {
        if (fx) fx->prepareToPlay(sampleRate, maxBufferSize);
    }
}

void TrackEngine::connectToGraph(juce::AudioProcessorGraph& graph,
                                  juce::AudioProcessorGraph::NodeID audioInputNodeID,
                                  juce::AudioProcessorGraph::NodeID midiInputNodeID,
                                  juce::AudioProcessorGraph::NodeID outputNodeID) {
    
    // 0. Ensure MIDI Filter (Track Routing)
    if (!midiFilterNode) {
        // Filter MIDI to only accept Channel = TrackIndex + 1 (1-based)
        auto newFilter = std::make_unique<MidiFilterProcessor>(assignedTrackIndex + 1);
        midiFilter = newFilter.get();
        midiFilterNode = graph.addNode(std::move(newFilter));
    }

    // 1. Update Instrument
    // Handle Instrument Removal (Sprint 51 Fix)
    if (pendingInstrumentRemoval) {
        if (instrumentNode) {
            graph.disconnectNode(instrumentNode->nodeID);
            graph.removeNode(instrumentNode->nodeID);
            instrumentNode = nullptr;
        }
        pendingInstrumentRemoval = false;
    }

    if (pendingInstrument) {
        if (instrumentNode) {
            // SPRINT 44: Disconnect instead of remove to keep ID stable if possible?
            // No, removing node replaces it.
            // But verify if pendingInstrument is NEW or same.
            // Assuming always new.
            graph.disconnectNode(instrumentNode->nodeID);
            graph.removeNode(instrumentNode->nodeID);
        }
        // Configure buses for Stereo output (Critical for Kontakt)
        configurePluginBuses(pendingInstrument.get());
        
        // Move to temp first to avoid losing if addNode fails (though addNode takes ownership anyway)
        auto newNode = graph.addNode(std::move(pendingInstrument));
        if (newNode) {
            instrumentNode = newNode;
        } else {
            DBG("ERROR: Failed to add instrument node to graph");
        }
    }

    // 2. Update FX Nodes
    for (int i = 0; i < MAX_FX_SLOTS; ++i) {
        // Handle Removal
        if (pendingRemoval[i]) {
            if (fxNodes[i]) {
                graph.disconnectNode(fxNodes[i]->nodeID);
                graph.removeNode(fxNodes[i]->nodeID);
                fxNodes[i] = nullptr;
            }
            pendingRemoval[i] = false;
        }

        // Handle New Plugin
        if (pendingPlugins[i]) {
            if (fxNodes[i]) {
                graph.disconnectNode(fxNodes[i]->nodeID);
                graph.removeNode(fxNodes[i]->nodeID);
            }
            
            configurePluginBuses(pendingPlugins[i].get());

            auto newNode = graph.addNode(std::move(pendingPlugins[i]));
            if (newNode) {
                fxNodes[i] = newNode;
            } else {
                DBG("ERROR: Failed to add FX node to graph for slot " + juce::String(i));
            }
        }
    }

    // 3. Ensure Track Processor (Vol/Pan) is in graph
    if (!trackProcessorNode) {
        // Recreate if destroyed (e.g. by disconnect)
        auto newProc = std::make_unique<TrackProcessor>(&params);
        newProc->prepareToPlay(sampleRate, maxBufferSize);
        trackProcessor = newProc.get(); // Store raw pointer
        auto newNode = graph.addNode(std::move(newProc));
        if (newNode) {
            trackProcessorNode = newNode;
            DBG("Track " << assignedTrackIndex << ": TrackProcessor node created ID=" << (int)newNode->nodeID.uid);
        } else {
            DBG("Track " << assignedTrackIndex << ": FAILED to create TrackProcessor node!");
        }
    }

    // 4. Ensure Metering Processor is in graph
    if (!meteringNode) {
        auto newProc = std::make_unique<MeteringProcessor>();
        newProc->setExternalTargets(&levelRMS, &levelPeak);
        newProc->setExternalClipTarget(&clipDetected);
        newProc->prepareToPlay(sampleRate, maxBufferSize);
        meteringProcessor = newProc.get(); // Store raw pointer
        auto newNode = graph.addNode(std::move(newProc));
        if (newNode) meteringNode = newNode;
    }

    // Rebuild connections (Internal Routing)
    rebuildGraphConnections(graph, audioInputNodeID, midiInputNodeID, outputNodeID);
}

void TrackEngine::disconnectFromGraph(juce::AudioProcessorGraph& graph) {
    // SPRINT 44 FIX: DO NOT REMOVE NODES.
    // Removing nodes destroys the plugin instance and state (causing crashes/resets).
    // Instead, just disconnect them so we can rewire.
    
    if (midiFilterNode) graph.disconnectNode(midiFilterNode->nodeID);
    if (instrumentNode) graph.disconnectNode(instrumentNode->nodeID);

    for (int i = 0; i < MAX_FX_SLOTS; ++i) {
        if (fxNodes[i]) {
            graph.disconnectNode(fxNodes[i]->nodeID);
        }
    }

    if (trackProcessorNode) graph.disconnectNode(trackProcessorNode->nodeID);
    if (meteringNode) graph.disconnectNode(meteringNode->nodeID);
    
    // Note: We leave the pointers valid (e.g. instrumentNode) because the node is still in the graph.
    // connectToGraph will reuse them.
}

bool TrackEngine::setInstrument(std::unique_ptr<juce::AudioPluginInstance> newInstrument) {
    if (!newInstrument) return false;

    newInstrument->prepareToPlay(sampleRate, maxBufferSize);
    pendingInstrument = std::move(newInstrument);
    return true;
}

void TrackEngine::removeInstrument() {
    pendingInstrument.reset(); // Clear any pending add
    pendingInstrumentRemoval = true;  // Signal removal in next rebuild
}

juce::AudioPluginInstance* TrackEngine::getInstrument() {
    if (instrumentNode) {
        return dynamic_cast<juce::AudioPluginInstance*>(instrumentNode->getProcessor());
    }
    return nullptr;
}

bool TrackEngine::setFX(int slotIndex, std::unique_ptr<juce::AudioPluginInstance> fx) {
    if (!isValidFXSlot(slotIndex)) {
        return false;
    }
    // Note: If fx is null, it's invalid (use removeFX)
    if (!fx) return false;

    fx->prepareToPlay(sampleRate, maxBufferSize); // Pre-prepare
    pendingPlugins[slotIndex] = std::move(fx);
    return true;
}

void TrackEngine::removeFX(int slotIndex) {
    if (!isValidFXSlot(slotIndex)) {
        return;
    }
    pendingPlugins[slotIndex].reset(); // Ensure no pending add
    pendingRemoval[slotIndex] = true;  // Signal removal
}

void TrackEngine::setFXBypass(int slotIndex, bool bypass) {
    if (!isValidFXSlot(slotIndex)) {
        return;
    }

    fxBypassed[slotIndex].store(bypass, std::memory_order_relaxed);
}

juce::AudioPluginInstance* TrackEngine::getFX(int slotIndex) {
    if (!isValidFXSlot(slotIndex)) {
        return nullptr;
    }
    
    if (fxNodes[slotIndex]) {
        return dynamic_cast<juce::AudioPluginInstance*>(fxNodes[slotIndex]->getProcessor());
    }

    return nullptr;
}

bool TrackEngine::isFXSlotOccupied(int slotIndex) const {
    if (!isValidFXSlot(slotIndex)) {
        return false;
    }
    // Check active node or pending plugin
    return (fxNodes[slotIndex] != nullptr) || (pendingPlugins[slotIndex] != nullptr);
}

bool TrackEngine::isFXBypassed(int slotIndex) const {
    if (!isValidFXSlot(slotIndex)) {
        return false;
    }

    return fxBypassed[slotIndex].load(std::memory_order_relaxed);
}

void TrackEngine::setVolume(float newVolume) {
    // Sprint 17: Delegate to ThreadSafeParams (handles clamping + atomic store)
    params.setVolume(newVolume);
}

void TrackEngine::setPan(float newPan) {
    // Sprint 17: Delegate to ThreadSafeParams
    params.setPan(newPan);
}

void TrackEngine::setMute(bool newMute) {
    // Sprint 19: Store user mute state (preserved during solo operations)
    userMute.store(newMute, std::memory_order_relaxed);

    // Sprint 17: Delegate to ThreadSafeParams (effective mute used by audio processing)
    params.setMute(newMute);
}

void TrackEngine::setEffectiveMute(bool newMute) {
    // Sprint 19: Set effective mute WITHOUT modifying userMute
    // Used by Mixer::updateSoloMutes() to apply solo logic
    params.setMute(newMute);
}

void TrackEngine::setSolo(bool newSolo) {
    // B20_FIX: Hard assert to detect crash source (requested by Minh-Tam)
    // This will trigger if setSolo is called on invalid/destroyed TrackEngine
    jassert(sampleRate > 0.0);  // Basic sanity check: sampleRate should be initialized

    // Sprint 17: Delegate to ThreadSafeParams
    params.setSolo(newSolo);

    // B20_FIX: Debug log for tracking solo changes
    DBG("TrackEngine::setSolo(" << (newSolo ? "true" : "false") << ") - sampleRate=" << sampleRate);
}

void TrackEngine::setArmed(bool newArmed) {
    // Sprint 17: Delegate to ThreadSafeParams
    params.setArmed(newArmed);
}

void TrackEngine::setMidiInput(int inputIndex) {
    // SPRINT 55 FIX: Use atomic store for thread-safe visibility to audio thread
    midiInputIndex.store(inputIndex, std::memory_order_relaxed);

    // SPRINT 55 FIX: Update MidiFilterProcessor target channel when bus changes
    // inputIndex 0 = "Any" (all channels), inputIndex N = Bus N (channel N)
    // The MidiFilterProcessor expects 1-based channel numbers
    if (midiFilter) {
        // inputIndex 0 = Any → pass channel 0 (system messages only, not useful)
        // For practical routing: inputIndex maps to channel (1-based for tracks)
        // Actually, the UI selector values are:
        //   0 = "Any" (all devices)
        //   1+ = specific MIDI device/bus
        // The filter uses channel = track index + 1 by default
        // When user changes bus, we update the filter to match
        int newChannel = (inputIndex == 0) ? (assignedTrackIndex + 1) : inputIndex;
        midiFilter->setTargetChannel(newChannel);
        DBG("TrackEngine::setMidiInput - Track " << assignedTrackIndex << " now listening on channel " << newChannel);
    }
}

//==============================================================================
// Private helpers

bool TrackEngine::isValidFXSlot(int index) const {
    return index >= 0 && index < MAX_FX_SLOTS;
}

void TrackEngine::rebuildGraphConnections(juce::AudioProcessorGraph& graph,
                                           juce::AudioProcessorGraph::NodeID /* audioInputNodeID */,
                                           juce::AudioProcessorGraph::NodeID midiInputNodeID,
                                           juce::AudioProcessorGraph::NodeID outputNodeID) {

    // SPRINT 45 FIX: For MIDI instruments, audio chain starts from instrument output.
    // No need for global audio input - instruments generate their own audio from MIDI.

    juce::AudioProcessorGraph::NodeID prevAudioNode; // Will be set when we have audio source
    bool hasAudioSource = false;

    // 0. MIDI Filter - Only MIDI routing, no audio passthrough needed
    if (midiFilterNode) {
        // Connect MIDI from Global MIDI Input to Filter
        graph.addConnection({{midiInputNodeID, juce::AudioProcessorGraph::midiChannelIndex},
                             {midiFilterNode->nodeID, juce::AudioProcessorGraph::midiChannelIndex}});
    }

    // 1. Instrument (MIDI -> Audio conversion happens here)
    if (instrumentNode) {
        // Connect MIDI: Filter -> Instrument
        if (midiFilterNode) {
            graph.addConnection({{midiFilterNode->nodeID, juce::AudioProcessorGraph::midiChannelIndex},
                                 {instrumentNode->nodeID, juce::AudioProcessorGraph::midiChannelIndex}});
        } else {
            // Direct MIDI connection if no filter
            graph.addConnection({{midiInputNodeID, juce::AudioProcessorGraph::midiChannelIndex},
                                 {instrumentNode->nodeID, juce::AudioProcessorGraph::midiChannelIndex}});
        }

        // Audio chain STARTS here from instrument output
        prevAudioNode = instrumentNode->nodeID;
        hasAudioSource = true;
    }

    // 2. FX Chain (only if we have audio source)
    for (int i = 0; i < MAX_FX_SLOTS; ++i) {
        if (fxNodes[i] && !isFXBypassed(i) && hasAudioSource) {
            for (int ch = 0; ch < 2; ++ch) {
                graph.addConnection({{prevAudioNode, ch}, {fxNodes[i]->nodeID, ch}});
            }
            prevAudioNode = fxNodes[i]->nodeID;
        }
    }

    // 3. Track Processor (Vol/Pan) - only if we have audio
    if (trackProcessorNode && hasAudioSource) {
        DBG("Track " << assignedTrackIndex << ": Connecting Instrument -> TrackProcessor");
        for (int ch = 0; ch < 2; ++ch) {
            bool ok = graph.addConnection({{prevAudioNode, ch}, {trackProcessorNode->nodeID, ch}});
            DBG("  ch" << ch << ": " << (ok ? "OK" : "FAILED"));
        }
        prevAudioNode = trackProcessorNode->nodeID;
    } else {
        DBG("Track " << assignedTrackIndex << ": Skip TrackProcessor (node=" << (trackProcessorNode ? "yes" : "no") << " audio=" << (hasAudioSource ? "yes" : "no") << ")");
    }

    // 4. Metering - only if we have audio
    if (meteringNode && hasAudioSource) {
        DBG("Track " << assignedTrackIndex << ": Connecting TrackProcessor -> Metering");
        for (int ch = 0; ch < 2; ++ch) {
            bool ok = graph.addConnection({{prevAudioNode, ch}, {meteringNode->nodeID, ch}});
            DBG("  ch" << ch << ": " << (ok ? "OK" : "FAILED"));
        }
        prevAudioNode = meteringNode->nodeID;
    }

    // 5. Output - only if we have audio source
    if (hasAudioSource) {
        for (int ch = 0; ch < 2; ++ch) {
            bool connected = graph.addConnection({{prevAudioNode, ch}, {outputNodeID, ch}});
            DBG("Track " << assignedTrackIndex << " -> Output ch" << ch << ": " << (connected ? "OK" : "FAILED"));
        }
    } else {
        DBG("Track " << assignedTrackIndex << ": No audio source (no instrument)");
    }
}

//==============================================================================
// Active Notes (Sprint 10 - Piano Roll Live)

std::vector<ActiveNote> TrackEngine::getActiveNotes() const {
    const juce::SpinLock::ScopedLockType lock(activeNotesLock);
    return activeNotes;  // Copie thread-safe
}

void TrackEngine::updateActiveNotes(int note, float velocity, bool isNoteOn, int channel) {
    const juce::SpinLock::ScopedLockType lock(activeNotesLock);

    if (isNoteOn) {
        // Ajoute note active
        activeNotes.push_back({note, velocity, channel});
    } else {
        // Retire note active
        activeNotes.erase(
            std::remove_if(activeNotes.begin(), activeNotes.end(),
                [note, channel](const ActiveNote& n) {
                    return n.note == note && n.channel == channel;
                }),
            activeNotes.end()
        );
    }
}

//==============================================================================
// Loop Cells (Sprint 15)

void TrackEngine::triggerLoopCell(int cellIndex) {
    if (cellIndex < 0 || cellIndex >= NUM_LOOP_CELLS) {
        return;
    }
    loopCells[cellIndex].trigger();
}

void TrackEngine::playLoopCell(int cellIndex) {
    if (cellIndex < 0 || cellIndex >= NUM_LOOP_CELLS) {
        return;
    }
    loopCells[cellIndex].play();
}

void TrackEngine::stopLoopCell(int cellIndex) {
    if (cellIndex < 0 || cellIndex >= NUM_LOOP_CELLS) {
        return;
    }
    loopCells[cellIndex].stop();
}

void TrackEngine::setLoopCellLength(int cellIndex, LoopCellLength length) {
    if (cellIndex < 0 || cellIndex >= NUM_LOOP_CELLS) {
        return;
    }
    loopCells[cellIndex].setLength(length);
}

void TrackEngine::setLoopCellQuantization(int cellIndex, LoopQuantization quant) {
    if (cellIndex < 0 || cellIndex >= NUM_LOOP_CELLS) {
        return;
    }
    loopCells[cellIndex].setQuantization(quant);
}

LoopCellState TrackEngine::getLoopCellState(int cellIndex) const {
    if (cellIndex < 0 || cellIndex >= NUM_LOOP_CELLS) {
        return LoopCellState::Stopped;
    }
    return loopCells[cellIndex].getState();
}

LoopCellPosition TrackEngine::getLoopCellPosition(int cellIndex) const {
    if (cellIndex < 0 || cellIndex >= NUM_LOOP_CELLS) {
        return LoopCellPosition();
    }
    return loopCells[cellIndex].getPosition();
}

// Sprint F-bis: Access recorded MIDI for export
bool TrackEngine::hasLoopCellContent(int cellIndex) const {
    if (cellIndex < 0 || cellIndex >= NUM_LOOP_CELLS) {
        return false;
    }
    return loopCells[cellIndex].hasRecordedMidi();
}

const juce::MidiBuffer* TrackEngine::getLoopCellMidiBuffer(int cellIndex) const {
    if (cellIndex < 0 || cellIndex >= NUM_LOOP_CELLS) {
        return nullptr;
    }
    return &loopCells[cellIndex].getRecordedMidi();
}

int TrackEngine::getLoopCellLengthBars(int cellIndex) const {
    if (cellIndex < 0 || cellIndex >= NUM_LOOP_CELLS) {
        return 4;  // Default
    }
    return loopCells[cellIndex].getLengthBars();
}

void TrackEngine::clearLoopCell(int cellIndex) {
    if (cellIndex < 0 || cellIndex >= NUM_LOOP_CELLS) {
        DBG("ERROR: TrackEngine::clearLoopCell - Invalid cellIndex " + juce::String(cellIndex));
        return;
    }
    loopCells[cellIndex].clear();
    DBG("TrackEngine::clearLoopCell - Cell " + juce::String(cellIndex) + " cleared");
}

void TrackEngine::setLoopCellSceneTag(int cellIndex, int sceneTag) {
    if (cellIndex < 0 || cellIndex >= NUM_LOOP_CELLS) {
        return;
    }
    loopCells[cellIndex].setSceneTag(sceneTag);
}

int TrackEngine::getLoopCellSceneTag(int cellIndex) const {
    if (cellIndex < 0 || cellIndex >= NUM_LOOP_CELLS) {
        return 0;
    }
    return loopCells[cellIndex].getSceneTag();
}

void TrackEngine::processLoopCells(const juce::MidiBuffer& inputMidi,
                                     juce::MidiBuffer& outputMidi,
                                     int64_t globalSample,
                                     double tempo,
                                     double sampleRate,
                                     int numSamples) {
    // Process chaque cell (indépendamment)
    // SPRINT 22: Loop Cells output to Track Channel
    juce::MidiBuffer trackMidi;
    for (int i = 0; i < NUM_LOOP_CELLS; ++i) {
        loopCells[i].process(inputMidi, trackMidi, globalSample, tempo, sampleRate, numSamples);
    }
    
    // Enforce Channel = TrackIndex + 1
    int channel = assignedTrackIndex + 1;
    for (const auto metadata : trackMidi) {
        auto msg = metadata.getMessage();
        msg.setChannel(channel);
        outputMidi.addEvent(msg, metadata.samplePosition);
    }
}

} // namespace FastDAW
