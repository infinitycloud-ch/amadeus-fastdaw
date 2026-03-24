#include "FXChain.h"

namespace FastDAW {

namespace {
    struct AtomicGuard {
        std::atomic<bool>& flag;
        AtomicGuard(std::atomic<bool>& f) : flag(f) { flag.store(true, std::memory_order_release); }
        ~AtomicGuard() { flag.store(false, std::memory_order_release); }
    };
}

FXChain::FXChain()
    : sampleRate(48000.0)
    , maxBufferSize(512)
{
    // Initialise bypass flags
    for (auto& b : bypassed) {
        b.store(false, std::memory_order_relaxed);
    }

    // SPRINT 45 FIX: Configure graph BEFORE adding nodes
    // This ensures input/output nodes have correct channel configuration
    graph.setPlayConfigDetails(2, 2, sampleRate, maxBufferSize);

    // Crée input/output nodes
    inputNodeID = graph.addNode(std::make_unique<juce::AudioProcessorGraph::AudioGraphIOProcessor>(
        juce::AudioProcessorGraph::AudioGraphIOProcessor::audioInputNode))->nodeID;

    outputNodeID = graph.addNode(std::make_unique<juce::AudioProcessorGraph::AudioGraphIOProcessor>(
        juce::AudioProcessorGraph::AudioGraphIOProcessor::audioOutputNode))->nodeID;

    // Initialise FX node IDs (invalides)
    for (auto& id : fxNodeIDs) {
        id = juce::AudioProcessorGraph::NodeID();
    }

    // Connexion directe input → output (bypass par défaut)
    rebuildGraph();
}

FXChain::~FXChain() {
    graph.clear();
}

void FXChain::prepare(double newSampleRate, int newMaxBufferSize) {
    sampleRate = newSampleRate;
    maxBufferSize = newMaxBufferSize;

    graph.setPlayConfigDetails(2, 2, sampleRate, maxBufferSize);
    graph.prepareToPlay(sampleRate, maxBufferSize);
}

void FXChain::reset() {
    AtomicGuard guard(isLocked);
    graph.reset();
}

bool FXChain::setPlugin(int slotIndex, std::unique_ptr<juce::AudioPluginInstance> plugin) {
    AtomicGuard guard(isLocked);

    DBG("[FX LOAD] FXChain::setPlugin called for slot " + juce::String(slotIndex));

    if (!isValidSlotIndex(slotIndex)) {
        DBG("[FX LOAD] ERROR: Invalid slot index " + juce::String(slotIndex));
        return false;
    }

    if (!plugin) {
        DBG("[FX LOAD] ERROR: Plugin instance is null");
        return false;
    }

    // Retire ancien plugin si présent
    // Internal call to removePlugin: careful, removePlugin ALSO uses AtomicGuard.
    // Recursive locking with this simple bool is NOT supported -> DEADLOCK/Race if not careful?
    // No, it's not a deadlock, it just sets true to true. But the destructor of the inner guard will set it to FALSE!
    // This will expose the graph while the outer function is still running!
    
    // FIX: We must access internal logic without the guard for internal calls, OR refactor.
    // Refactoring: Extract `removePluginInternal` without lock.
    
    // Quick fix for this iteration: Inline the removal logic here or ensure removePlugin checks if already locked?
    // Atomic bool doesn't know which thread holds it.
    
    // I will manually implement removal here to avoid the nested guard issue.
    // OR I will make a `removePluginLocked` private helper.
    // Let's implement the removal logic directly here to be safe.
    
    // --- Inline removePlugin logic ---
    if (isSlotOccupied(slotIndex)) {
        graph.removeNode(fxNodeIDs[slotIndex]);
        fxNodeIDs[slotIndex] = juce::AudioProcessorGraph::NodeID();
        plugins[slotIndex].reset();
        bypassed[slotIndex].store(false, std::memory_order_relaxed);
    }
    // ---------------------------------

    // Ajoute nouveau plugin au graph
    juce::String pluginName = plugin->getName();
    auto node = graph.addNode(std::move(plugin));
    
    if (!node) {
        DBG("[FX LOAD] ERROR: Failed to add node to AudioProcessorGraph for " + pluginName);
        return false;
    }

    // Stocke node ID et plugin
    fxNodeIDs[slotIndex] = node->nodeID;
    plugins[slotIndex] = std::unique_ptr<juce::AudioPluginInstance>(
        dynamic_cast<juce::AudioPluginInstance*>(node->getProcessor()));

    DBG("[FX LOAD] Node added successfully (ID: " + juce::String(node->nodeID.uid) + "). Rebuilding graph...");

    // Rebuild connections
    rebuildGraph();

    DBG("[FX LOAD] FXChain::setPlugin complete for " + pluginName);
    return true;
}

void FXChain::removePlugin(int slotIndex) {
    AtomicGuard guard(isLocked);

    if (!isValidSlotIndex(slotIndex)) {
        return;
    }

    if (!isSlotOccupied(slotIndex)) {
        return;
    }

    // Retire du graph
    graph.removeNode(fxNodeIDs[slotIndex]);

    // Reset
    fxNodeIDs[slotIndex] = juce::AudioProcessorGraph::NodeID();
    plugins[slotIndex].reset();
    bypassed[slotIndex].store(false, std::memory_order_relaxed);

    // Rebuild connections
    rebuildGraph();
}

void FXChain::setBypass(int slotIndex, bool bypass) {
    AtomicGuard guard(isLocked);

    if (!isValidSlotIndex(slotIndex)) {
        return;
    }

    bypassed[slotIndex].store(bypass, std::memory_order_relaxed);
    rebuildGraph();
}

void FXChain::clearAll() {
    AtomicGuard guard(isLocked);
    // Manually clear to avoid nested lock issue
    for (int i = 0; i < MAX_FX_SLOTS; ++i) {
        if (isSlotOccupied(i)) {
            graph.removeNode(fxNodeIDs[i]);
            fxNodeIDs[i] = juce::AudioProcessorGraph::NodeID();
            plugins[i].reset();
            bypassed[i].store(false, std::memory_order_relaxed);
        }
    }
    rebuildGraph();
}

void FXChain::process(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) {
    // Wait-free bypass: if locked (being modified), skip processing
    if (isLocked.load(std::memory_order_acquire)) {
        return;
    }
    
    // Defensive checks
    if (graph.getNumNodes() < 2) {
        return;
    }
    
    if (inputNodeID.uid == 0 || outputNodeID.uid == 0) {
        return;
    }

    // Délègue processing au graph
    graph.processBlock(buffer, midi);
}

juce::AudioPluginInstance* FXChain::getPlugin(int slotIndex) {
    if (!isValidSlotIndex(slotIndex)) {
        return nullptr;
    }

    return plugins[slotIndex].get();
}

bool FXChain::isSlotOccupied(int slotIndex) const {
    if (!isValidSlotIndex(slotIndex)) {
        return false;
    }

    return fxNodeIDs[slotIndex].uid != 0;
}

bool FXChain::isBypassed(int slotIndex) const {
    if (!isValidSlotIndex(slotIndex)) {
        return false;
    }

    return bypassed[slotIndex].load(std::memory_order_relaxed);
}

//==============================================================================
// Private helpers

void FXChain::rebuildGraph() {
    // Efface toutes les connexions
    auto connections = graph.getConnections();
    for (const auto& conn : connections) {
        graph.removeConnection(conn);
    }

    // Construit chaîne : Input → [FX1] → [FX2] → [FX3] → [FX4] → Output

    juce::AudioProcessorGraph::NodeID prevNode = inputNodeID;

    // Parcourt les FX slots dans l'ordre
    for (int i = 0; i < MAX_FX_SLOTS; ++i) {
        if (isSlotOccupied(i) && !isBypassed(i)) {
            // Verify nodes exist in graph
            if (!graph.getNodeForId(prevNode) || !graph.getNodeForId(fxNodeIDs[i])) {
                DBG("[FX LOAD] ERROR: Invalid node ID during rebuildGraph (Slot " + juce::String(i) + ")");
                continue;
            }

            // Connecte prev → FX[i]
            for (int ch = 0; ch < 2; ++ch) {  // Stéréo
                graph.addConnection({
                    {prevNode, ch},
                    {fxNodeIDs[i], ch}
                });
            }

            // FX[i] devient le nouveau prev
            prevNode = fxNodeIDs[i];
        }
    }

    // Connecte dernier node → output
    if (graph.getNodeForId(prevNode) && graph.getNodeForId(outputNodeID)) {
        for (int ch = 0; ch < 2; ++ch) {
            graph.addConnection({
                {prevNode, ch},
                {outputNodeID, ch}
            });
        }
    } else {
        DBG("[FX LOAD] ERROR: Invalid output connection in rebuildGraph");
    }
}

bool FXChain::isValidSlotIndex(int index) const {
    return index >= 0 && index < MAX_FX_SLOTS;
}

} // namespace FastDAW
