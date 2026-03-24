#include "Mixer.h"

namespace FastDAW {

const int kDefaultNumTracks = 6; // Standard 6 tracks

Mixer::Mixer()
    : sampleRate(48000.0)
    , maxBufferSize(512)
{
    // Create Master Bus
    masterBus = std::make_unique<MasterBus>();
    masterBus->setVolume(0.14f); // DEFAULT: -17 dB (approx 0.14)

    // Create tracks
    for (int i = 0; i < kDefaultNumTracks; ++i) {
        auto track = std::make_unique<TrackEngine>();
        track->setTrackIndex(i);
        track->setVolume(0.5f); // DEFAULT: -6 dB (approx 0.5)
        tracks.push_back(std::move(track));
    }

    // SPRINT 45 FIX: Configure graph BEFORE initializing
    // This ensures audioOutputNode has 2 input channels available
    graph.setPlayConfigDetails(2, 2, sampleRate, maxBufferSize);

    // Initialise graph
    initializeGraph();
}

Mixer::~Mixer() {
    // Release resources
    tracks.clear();
    masterBus.reset();
}

void Mixer::prepare(double newSampleRate, int newMaxBufferSize) {
    sampleRate = newSampleRate;
    maxBufferSize = newMaxBufferSize;

    // Prépare Master Bus
    masterBus->prepare(sampleRate, maxBufferSize);

    // Prépare Pistes
    for (auto& track : tracks) {
        track->prepare(sampleRate, maxBufferSize);
    }

    // Prépare Graph global
    graph.setPlayConfigDetails(2, 2, sampleRate, maxBufferSize);
    graph.prepareToPlay(sampleRate, maxBufferSize);
}

void Mixer::process(juce::AudioBuffer<float>& outputBuffer, juce::MidiBuffer& midi) {
    // B20_FIX: Thread-safety guard
    if (graphRebuildInProgress.load(std::memory_order_acquire)) {
        outputBuffer.clear();
        return;
    }

    // SPRINT 1 FIX: Critical section for processing
    const juce::ScopedLock lock(processLock);

    // Note: Graph handles everything (Instruments -> FX -> Summing -> Master)
    // We just run the graph.
    // The "midi" buffer contains routing for all tracks (via MidiRouter logic).
    
    // Process Graph
    // Graph: Tracks -> MixerSum -> Output
    graph.processBlock(outputBuffer, midi);

    // DEBUG: Check graph output
    static int gdbg = 0;
    if (++gdbg % 500 == 0) {
        float lvl = outputBuffer.getMagnitude(0, 0, outputBuffer.getNumSamples());
        DBG("Graph OUT: level=" << lvl << " ch=" << outputBuffer.getNumChannels() << " samples=" << outputBuffer.getNumSamples());
    }

    // SPRINT 45 FIX: Apply Master Bus Post-Processing (Volume / Metering)
    // The graph outputs summed audio. MasterBus applies volume + metering.
    masterBus->process(outputBuffer, midi);
}

TrackEngine* Mixer::getTrack(int index) {
    if (index >= 0 && index < tracks.size()) {
        return tracks[index].get();
    }
    return nullptr;
}

int Mixer::getNumTracks() const {
    return static_cast<int>(tracks.size());
}

MasterBus& Mixer::getMasterBus() {
    return *masterBus;
}

juce::AudioProcessorGraph& Mixer::getGraph() {
    return graph;
}

// SPRINT 47: Set playhead for tempo sync to VST plugins
void Mixer::setPlayHead(juce::AudioPlayHead* playHead) {
    graph.setPlayHead(playHead);
    DBG("Mixer: PlayHead set for tempo sync to VST plugins");
}

void Mixer::initializeGraph() {
    graph.clear();

    // 1. Input Nodes (Audio + MIDI)
    // SPRINT 44 FIX: Create separate nodes for Audio and MIDI inputs.
    // JUCE Graph Input Node is EITHER audio OR midi, not both usually unless configured.
    // Using two nodes is cleaner and robust.
    
    // Audio Input
    auto audioInProcessor = std::make_unique<juce::AudioProcessorGraph::AudioGraphIOProcessor>(
        juce::AudioProcessorGraph::AudioGraphIOProcessor::audioInputNode);
    auto audioInNode = graph.addNode(std::move(audioInProcessor));
    graphAudioInputNodeID = audioInNode->nodeID;

    // MIDI Input
    auto midiInProcessor = std::make_unique<juce::AudioProcessorGraph::AudioGraphIOProcessor>(
        juce::AudioProcessorGraph::AudioGraphIOProcessor::midiInputNode);
    auto midiInNode = graph.addNode(std::move(midiInProcessor));
    graphMidiInputNodeID = midiInNode->nodeID;

    // 2. Output Node (Audio Out)
    auto outputProcessor = std::make_unique<juce::AudioProcessorGraph::AudioGraphIOProcessor>(
        juce::AudioProcessorGraph::AudioGraphIOProcessor::audioOutputNode);
    auto outputNode = graph.addNode(std::move(outputProcessor));
    graphOutputNodeID = outputNode->nodeID;

    // 3. Master Bus Node (Final Gain/Metering)
    // Note: MasterBus is a class managing state, but we need a Processor in the graph.
    // Sprint 17: We reuse MasterBus class but it's not an AudioProcessor.
    // We should use a GainProcessor or similar for Master.
    // For now, let's assume the MixerSumNode connects directly to Output,
    // and MasterBus applies volume post-process?
    // No, graph architecture requires nodes.
    
    // Let's use MixerSumNode as the summer.
    auto sumProcessor = std::make_unique<MixerSumNode>();
    auto sumNode = graph.addNode(std::move(sumProcessor));
    mixerSumNodeID = sumNode->nodeID;

    // Connect Sum -> Output (Stereo)
    for (int ch = 0; ch < 2; ++ch) {
        bool connected = graph.addConnection({{mixerSumNodeID, ch}, {graphOutputNodeID, ch}});
        DBG("MixerSum -> Output ch" << ch << ": " << (connected ? "OK" : "FAILED"));
    }

    // Connect tracks
    rebuildGraph();
}

void Mixer::rebuildGraph() {
    // B20_FIX: Thread-safety flag
    graphRebuildInProgress.store(true, std::memory_order_release);
    
    // SPRINT 1 FIX: Lock processing
    const juce::ScopedLock lock(processLock);

    // Disconnect all tracks from Sum Node
    // (Simplification: Disconnect everything from Sum input)
    // Actually, we delegate to TrackEngine to connect itself.
    
    // Iterate tracks and connect
    for (auto& track : tracks) {
        // Disconnect old
        track->disconnectFromGraph(graph);
        
        // Connect New: Audio + Midi Inputs -> Track -> Output (Sum Node)
        track->connectToGraph(graph, graphAudioInputNodeID, graphMidiInputNodeID, mixerSumNodeID);
    }
    
    // Re-enable processing
    graphRebuildInProgress.store(false, std::memory_order_release);
}

void Mixer::updateSoloMutes() {
    bool soloActive = anySoloActive();

    for (auto& track : tracks) {
        if (soloActive) {
            // Si solo global actif :
            // Mute si pas solo
            // Unmute si solo
            if (track->isSolo()) {
                track->setEffectiveMute(false); // Force unmute
            } else {
                track->setEffectiveMute(true);  // Force mute
            }
        } else {
            // Pas de solo global :
            // Restaure état mute utilisateur
            track->setEffectiveMute(track->getUserMute());
        }
    }
}

bool Mixer::anySoloActive() const {
    for (const auto& track : tracks) {
        if (track->isSolo()) {
            return true;
        }
    }
    return false;
}

} // namespace FastDAW