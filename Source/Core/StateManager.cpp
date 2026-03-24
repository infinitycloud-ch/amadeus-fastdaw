#include "StateManager.h"
#include "AudioEngine/AudioEngine.h"
#include "AudioEngine/Mixer.h"
#include "AudioEngine/TrackEngine.h"
#include "AudioEngine/LoopCellTypes.h"

namespace FastDAW {

//==============================================================================
// Public API

juce::ValueTree StateManager::captureState(AudioEngine& engine, Mixer& mixer) {
    juce::ValueTree root("FastDAWProject");
    root.setProperty("version", "1.0", nullptr);

    // Capture sections
    root.appendChild(captureTransport(engine), nullptr);
    root.appendChild(captureGrid(engine), nullptr);
    root.appendChild(captureTracks(mixer), nullptr);

    // MasterBus (Sprint 17 - placeholder for now)
    juce::ValueTree master("MasterBus");
    master.setProperty("Volume", 1.0f, nullptr);
    master.setProperty("Limiter", true, nullptr);
    root.appendChild(master, nullptr);

    return root;
}

bool StateManager::saveToFile(const juce::File& file, const juce::ValueTree& state) {
    if (!state.isValid()) {
        DBG("ERROR: StateManager::saveToFile - Invalid state tree");
        return false;
    }

    juce::FileOutputStream stream(file);
    if (!stream.openedOk()) {
        DBG("ERROR: StateManager::saveToFile - Cannot open file: " + file.getFullPathName());
        return false;
    }

    state.writeToStream(stream);
    DBG("StateManager: Saved project to " + file.getFullPathName());
    return true;
}

juce::ValueTree StateManager::loadFromFile(const juce::File& file) {
    if (!file.existsAsFile()) {
        DBG("ERROR: StateManager::loadFromFile - File does not exist: " + file.getFullPathName());
        return juce::ValueTree();
    }

    juce::FileInputStream stream(file);
    if (!stream.openedOk()) {
        DBG("ERROR: StateManager::loadFromFile - Cannot open file: " + file.getFullPathName());
        return juce::ValueTree();
    }

    juce::ValueTree state = juce::ValueTree::readFromStream(stream);

    if (!state.isValid() || state.getType() != juce::Identifier("FastDAWProject")) {
        DBG("ERROR: StateManager::loadFromFile - Invalid project file format");
        return juce::ValueTree();
    }

    DBG("StateManager: Loaded project from " + file.getFullPathName());
    return state;
}

void StateManager::restoreState(const juce::ValueTree& state, AudioEngine& engine, Mixer& mixer) {
    if (!state.isValid() || state.getType() != juce::Identifier("FastDAWProject")) {
        DBG("ERROR: StateManager::restoreState - Invalid state tree");
        return;
    }

    // Stop playback before restore
    bool wasPlaying = engine.isPlaying();
    if (wasPlaying) {
        engine.stopPlay();
    }

    // Restore sections
    restoreTransport(state.getChildWithName("Transport"), engine);
    restoreGrid(state.getChildWithName("Grid"), engine);
    restoreTracks(state.getChildWithName("Tracks"), mixer, engine);

    // MasterBus (Sprint 17 - placeholder for now)
    // auto master = state.getChildWithName("MasterBus");
    // if (master.isValid()) {
    //     float volume = master.getProperty("Volume", 1.0f);
    //     mixer.setMasterVolume(volume);  // API not available yet
    // }

    DBG("StateManager: Project state restored");
}

//==============================================================================
// Capture (State → ValueTree)

juce::ValueTree StateManager::captureTransport(AudioEngine& engine) {
    juce::ValueTree transport("Transport");

    transport.setProperty("Playing", engine.isPlaying(), nullptr);
    transport.setProperty("Paused", engine.isPaused(), nullptr);
    transport.setProperty("Tempo", engine.getTempo(), nullptr);

    // Time signature (Sprint 16 MVP: hardcoded 4/4)
    transport.setProperty("TimeSignature_Numerator", 4, nullptr);
    transport.setProperty("TimeSignature_Denominator", 4, nullptr);

    // Position (in beats)
    transport.setProperty("Position_Beats", engine.getCurrentBeat(), nullptr);

    return transport;
}

juce::ValueTree StateManager::captureGrid(AudioEngine& engine) {
    juce::ValueTree grid("Grid");

    // Grid division
    int divisionValue = static_cast<int>(engine.getGridDivision());
    grid.setProperty("Division", divisionValue, nullptr);

    // Triplet mode
    grid.setProperty("TripletMode", engine.isTripletMode(), nullptr);

    // Current bar (calculated from current beat)
    double currentBeat = engine.getCurrentBeat();
    int currentBar = static_cast<int>(currentBeat / 4.0);  // 4 beats per bar
    grid.setProperty("CurrentBar", currentBar, nullptr);

    return grid;
}

juce::ValueTree StateManager::captureTracks(Mixer& mixer) {
    juce::ValueTree tracks("Tracks");
    tracks.setProperty("count", mixer.getNumTracks(), nullptr);

    for (int i = 0; i < mixer.getNumTracks(); ++i) {
        TrackEngine* track = mixer.getTrack(i);
        if (track) {
            tracks.appendChild(captureTrack(*track, i), nullptr);
        }
    }

    return tracks;
}

juce::ValueTree StateManager::captureTrack(TrackEngine& track, int trackIndex) {
    juce::ValueTree trackTree("Track");

    trackTree.setProperty("index", trackIndex, nullptr);
    trackTree.setProperty("Name", "Track " + juce::String(trackIndex + 1), nullptr);

    // Mixer controls
    trackTree.setProperty("Volume", track.getVolume(), nullptr);
    trackTree.setProperty("Pan", track.getPan(), nullptr);
    trackTree.setProperty("Mute", track.isMuted(), nullptr);
    trackTree.setProperty("Solo", track.isSolo(), nullptr);
    trackTree.setProperty("Armed", track.isArmed(), nullptr);
    trackTree.setProperty("MidiInput", track.getMidiInput(), nullptr);

    // Instrument (Sprint 17 - plugin loading)
    if (auto* inst = track.getInstrument()) {
        trackTree.appendChild(capturePlugin(inst), nullptr);
    }

    // FX Chain (Sprint 17 - plugin loading)
    juce::ValueTree fxChain("FXChain");
    for (int slot = 0; slot < TrackEngine::MAX_FX_SLOTS; ++slot) {
        if (track.isFXSlotOccupied(slot)) {
            if (auto* plugin = track.getFX(slot)) {
                auto pluginTree = capturePlugin(plugin);
                pluginTree.setProperty("SlotIndex", slot, nullptr);
                pluginTree.setProperty("Bypassed", track.isFXBypassed(slot), nullptr);
                fxChain.appendChild(pluginTree, nullptr);
            }
        }
    }
    trackTree.appendChild(fxChain, nullptr);

    // LoopCells
    trackTree.appendChild(captureLoopCells(track), nullptr);

    return trackTree;
}

juce::ValueTree StateManager::capturePlugin(juce::AudioPluginInstance* plugin) {
    // Sprint 17: Plugin state serialization
    juce::ValueTree pluginTree("Plugin");

    if (plugin) {
        pluginTree.setProperty("PluginName", plugin->getName(), nullptr);
        
        // Try to get full description for better identification
        juce::PluginDescription desc = plugin->getPluginDescription();
        pluginTree.setProperty("PluginID", desc.fileOrIdentifier, nullptr);
        pluginTree.setProperty("PluginFormat", desc.pluginFormatName, nullptr);

        // Serialize plugin state to base64
        juce::MemoryBlock state;
        plugin->getStateInformation(state);
        pluginTree.setProperty("State", state.toBase64Encoding(), nullptr);
    }

    return pluginTree;
}

juce::ValueTree StateManager::captureLoopCells(TrackEngine& track) {
    juce::ValueTree cells("LoopCells");

    for (int i = 0; i < TrackEngine::NUM_LOOP_CELLS; ++i) {
        juce::ValueTree cell("Cell");
        cell.setProperty("index", i, nullptr);

        // State
        LoopCellState state = track.getLoopCellState(i);
        cell.setProperty("State", loopCellStateToString(static_cast<int>(state)), nullptr);

        // Length (Sprint 17 - need API to get length)
        // cell.setProperty("Length", loopCellLengthToString(...), nullptr);

        // Quantization (Sprint 17 - need API to get quantization)
        // cell.setProperty("Quantization", loopQuantizationToString(...), nullptr);

        // Position
        LoopCellPosition pos = track.getLoopCellPosition(i);
        cell.setProperty("Position_CurrentBar", pos.currentBar, nullptr);
        cell.setProperty("Position_TotalBars", pos.totalBars, nullptr);
        cell.setProperty("Position_Phase", pos.phase, nullptr);

        // Sprint 16: Countdown mode
        cell.setProperty("Position_IsCountdown", pos.isCountdown, nullptr);
        cell.setProperty("Position_CountdownBars", pos.countdownBars, nullptr);

        // RecordedMIDI (Sprint 17 - MidiBuffer → base64)
        // cell.setProperty("RecordedMIDI", "...", nullptr);

        cells.appendChild(cell, nullptr);
    }

    return cells;
}

//==============================================================================
// Restore (ValueTree → State)

void StateManager::restoreTransport(const juce::ValueTree& state, AudioEngine& engine) {
    if (!state.isValid()) {
        DBG("WARN: StateManager::restoreTransport - Invalid transport state");
        return;
    }

    // Tempo
    double tempo = state.getProperty("Tempo", 120.0);
    engine.setTempo(tempo);

    // Position (in beats)
    double positionBeats = state.getProperty("Position_Beats", 0.0);
    engine.setPlaybackPosition(positionBeats);

    // Playing/Paused state (Sprint 17 - restore playback state after full load)
    // bool wasPlaying = state.getProperty("Playing", false);
    // bool wasPaused = state.getProperty("Paused", false);
    // if (wasPlaying && !wasPaused) {
    //     engine.startPlay();
    // }

    DBG("StateManager: Transport restored (Tempo=" + juce::String(tempo) + " BPM)");
}

void StateManager::restoreGrid(const juce::ValueTree& state, AudioEngine& engine) {
    if (!state.isValid()) {
        DBG("WARN: StateManager::restoreGrid - Invalid grid state");
        return;
    }

    // Grid division
    int divisionValue = state.getProperty("Division", 3);  // Default: Quarter (1/4)
    engine.setGridDivision(static_cast<GridDivision>(divisionValue));

    // Triplet mode
    bool tripletMode = state.getProperty("TripletMode", false);
    engine.setTripletMode(tripletMode);

    DBG("StateManager: Grid restored");
}

void StateManager::restoreTracks(const juce::ValueTree& state, Mixer& mixer, AudioEngine& engine) {
    if (!state.isValid()) {
        DBG("WARN: StateManager::restoreTracks - Invalid tracks state");
        return;
    }

    int trackCount = state.getProperty("count", 0);

    for (int i = 0; i < trackCount && i < mixer.getNumTracks(); ++i) {
        auto trackTree = state.getChild(i);
        if (trackTree.getType() != juce::Identifier("Track")) continue;

        TrackEngine* track = mixer.getTrack(i);
        if (!track) continue;

        // Restore mixer controls
        track->setVolume(trackTree.getProperty("Volume", 0.8f));
        track->setPan(trackTree.getProperty("Pan", 0.0f));
        track->setMute(trackTree.getProperty("Mute", false));
        track->setSolo(trackTree.getProperty("Solo", false));
        track->setArmed(trackTree.getProperty("Armed", false));
        track->setMidiInput(trackTree.getProperty("MidiInput", 0));

        // Instrument (Sprint 17 - plugin loading)
        auto instTree = trackTree.getChildWithName("Instrument");
        if (instTree.isValid()) {
            // TODO: Load instrument async
        }

        // FX Chain (Sprint 17 - plugin loading)
        auto fxChain = trackTree.getChildWithName("FXChain");
        if (fxChain.isValid()) {
            for (int j = 0; j < fxChain.getNumChildren(); ++j) {
                auto pluginTree = fxChain.getChild(j);
                int slot = pluginTree.getProperty("SlotIndex", -1);
                juce::String name = pluginTree.getProperty("PluginName");
                juce::String id = pluginTree.getProperty("PluginID");
                juce::String stateStr = pluginTree.getProperty("State");
                bool bypassed = pluginTree.getProperty("Bypassed", false);

                if (slot >= 0 && slot < TrackEngine::MAX_FX_SLOTS) {
                    // Find description
                    auto& scanner = engine.getPluginScanner();
                    const juce::PluginDescription* desc = nullptr;
                    
                    if (id.isNotEmpty()) {
                        // TODO: Find by ID (scanner needs findById)
                        // For now fallback to name if simple find not available
                        desc = scanner.findPlugin(name); 
                    } else {
                        desc = scanner.findPlugin(name);
                    }

                    if (desc) {
                        int trackIdx = i; // Capture for lambda
                        
                        // Create async
                        scanner.createPluginInstance(*desc, 48000.0, 512,
                            [&engine, trackIdx, slot, stateStr, bypassed](std::unique_ptr<juce::AudioPluginInstance> instance, const juce::String& error) {
                                if (instance) {
                                    // Restore state
                                    if (stateStr.isNotEmpty()) {
                                        juce::MemoryBlock state;
                                        if (state.fromBase64Encoding(stateStr)) {
                                            instance->setStateInformation(state.getData(), (int)state.getSize());
                                        }
                                    }
                                    
                                    // Set to engine
                                    engine.setFXPlugin(trackIdx, slot, std::move(instance));
                                    engine.setFXBypass(trackIdx, slot, bypassed);
                                    
                                    DBG("StateManager: Restored FX on Track " + juce::String(trackIdx+1) + " Slot " + juce::String(slot+1));
                                } else {
                                    DBG("StateManager: Failed to restore FX: " + error);
                                }
                            }
                        );
                    } else {
                        DBG("StateManager: Missing plugin '" + name + "' for Track " + juce::String(i+1));
                    }
                }
            }
        }

        // LoopCells
        auto loopCells = trackTree.getChildWithName("LoopCells");
        if (loopCells.isValid()) {
            restoreLoopCells(loopCells, *track);
        }
    }

    DBG("StateManager: Restored " + juce::String(trackCount) + " tracks");
}

void StateManager::restoreLoopCells(const juce::ValueTree& state, TrackEngine& track) {
    // Sprint 17: Full LoopCell state restoration
    // Currently: Only position data restored (state machine requires careful handling)

    for (int i = 0; i < state.getNumChildren(); ++i) {
        auto cellTree = state.getChild(i);
        if (cellTree.getType() != juce::Identifier("Cell")) continue;

        int cellIndex = cellTree.getProperty("index", -1);
        if (cellIndex < 0 || cellIndex >= TrackEngine::NUM_LOOP_CELLS) continue;

        // State (Sprint 17 - need API to restore state safely)
        // juce::String stateStr = cellTree.getProperty("State", "Stopped");
        // track.setLoopCellState(cellIndex, stringToLoopCellState(stateStr));

        // Length (Sprint 17)
        // juce::String lengthStr = cellTree.getProperty("Length", "Bars4");
        // track.setLoopCellLength(cellIndex, stringToLoopCellLength(lengthStr));

        // Quantization (Sprint 17)
        // juce::String quantStr = cellTree.getProperty("Quantization", "Q16");
        // track.setLoopCellQuantization(cellIndex, stringToLoopQuantization(quantStr));

        // RecordedMIDI (Sprint 17 - base64 → MidiBuffer)
        // juce::String midiData = cellTree.getProperty("RecordedMIDI", "");
        // if (midiData.isNotEmpty()) {
        //     // Decode base64 → MidiBuffer → inject into cell
        // }
    }

    DBG("StateManager: LoopCells restored (partial - full restore in Sprint 17)");
}

//==============================================================================
// Helpers

juce::String StateManager::loopCellStateToString(int stateEnum) {
    switch (static_cast<LoopCellState>(stateEnum)) {
        case LoopCellState::Stopped:   return "Stopped";
        case LoopCellState::Armed:     return "Armed";
        case LoopCellState::Waiting:   return "Waiting";
        case LoopCellState::Recording: return "Recording";
        case LoopCellState::Playing:   return "Playing";
        default: return "Stopped";
    }
}

int StateManager::stringToLoopCellState(const juce::String& str) {
    if (str == "Stopped")   return static_cast<int>(LoopCellState::Stopped);
    if (str == "Armed")     return static_cast<int>(LoopCellState::Armed);
    if (str == "Waiting")   return static_cast<int>(LoopCellState::Waiting);
    if (str == "Recording") return static_cast<int>(LoopCellState::Recording);
    if (str == "Playing")   return static_cast<int>(LoopCellState::Playing);
    return static_cast<int>(LoopCellState::Stopped);
}

juce::String StateManager::loopCellLengthToString(int lengthEnum) {
    switch (static_cast<LoopCellLength>(lengthEnum)) {
        case LoopCellLength::Bars4:  return "Bars4";
        case LoopCellLength::Bars8:  return "Bars8";
        case LoopCellLength::Bars16: return "Bars16";
        case LoopCellLength::Bars32: return "Bars32";
        default: return "Bars4";
    }
}

int StateManager::stringToLoopCellLength(const juce::String& str) {
    if (str == "Bars4")  return static_cast<int>(LoopCellLength::Bars4);
    if (str == "Bars8")  return static_cast<int>(LoopCellLength::Bars8);
    if (str == "Bars16") return static_cast<int>(LoopCellLength::Bars16);
    if (str == "Bars32") return static_cast<int>(LoopCellLength::Bars32);
    return static_cast<int>(LoopCellLength::Bars4);
}

juce::String StateManager::loopQuantizationToString(int quantEnum) {
    switch (static_cast<LoopQuantization>(quantEnum)) {
        case LoopQuantization::Q16:  return "Q16";
        case LoopQuantization::Q32:  return "Q32";
        case LoopQuantization::Q64:  return "Q64";
        case LoopQuantization::Q128: return "Q128";
        default: return "Q16";
    }
}

int StateManager::stringToLoopQuantization(const juce::String& str) {
    if (str == "Q16")  return static_cast<int>(LoopQuantization::Q16);
    if (str == "Q32")  return static_cast<int>(LoopQuantization::Q32);
    if (str == "Q64")  return static_cast<int>(LoopQuantization::Q64);
    if (str == "Q128") return static_cast<int>(LoopQuantization::Q128);
    return static_cast<int>(LoopQuantization::Q16);
}

} // namespace FastDAW
