#pragma once

#include <JuceHeader.h>
#include <memory>
#include <array>

namespace FastDAW {

/**
 * FXChain - Gestion de la chaîne d'effets (1-4 plugins)
 *
 * Utilise AudioProcessorGraph JUCE pour le routing automatique
 * Ordre strict : Input → FX1 → FX2 → FX3 → FX4 → Output
 *
 * Thread-safety : modifications uniquement pendant stop()
 */
class FXChain {
public:
    static constexpr int MAX_FX_SLOTS = 4;

    FXChain();
    ~FXChain();

    // === Setup ===
    void prepare(double sampleRate, int maxBufferSize);
    void reset();

    // === Gestion plugins (modifications pendant stop() uniquement) ===

    // Ajoute un plugin au slot (0-3)
    // Prend ownership du plugin
    // Returns: true si succès, false si slot occupé
    bool setPlugin(int slotIndex, std::unique_ptr<juce::AudioPluginInstance> plugin);

    // Retire le plugin du slot
    void removePlugin(int slotIndex);

    // Bypass plugin (bypass = true → audio passe sans traitement)
    void setBypass(int slotIndex, bool bypass);

    // Clear tous les plugins
    void clearAll();

    // === Processing (audio thread) ===
    void process(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi);

    // === Accesseurs (lecture thread-safe) ===

    // Retourne pointeur non-owning vers plugin (nullptr si vide)
    // Utilisé par UI pour ouvrir l'éditeur
    juce::AudioPluginInstance* getPlugin(int slotIndex);

    // Vérifie si slot occupé
    bool isSlotOccupied(int slotIndex) const;

    // Vérifie si slot bypassed
    bool isBypassed(int slotIndex) const;

private:
    // AudioProcessorGraph pour routing
    juce::AudioProcessorGraph graph;

    // Nodes du graph
    juce::AudioProcessorGraph::NodeID inputNodeID;
    juce::AudioProcessorGraph::NodeID outputNodeID;
    std::array<juce::AudioProcessorGraph::NodeID, MAX_FX_SLOTS> fxNodeIDs;

    // État bypass (atomic pour thread-safety)
    std::array<std::atomic<bool>, MAX_FX_SLOTS> bypassed;

    // Ownership des plugins
    std::array<std::unique_ptr<juce::AudioPluginInstance>, MAX_FX_SLOTS> plugins;

    // Sample rate / buffer size
    double sampleRate;
    int maxBufferSize;

    // Helpers
    void rebuildGraph();
    bool isValidSlotIndex(int index) const;

    // SPRINT 21 FIX: Atomic flag for wait-free audio thread bypass
    std::atomic<bool> isLocked {false};
};

} // namespace FastDAW
