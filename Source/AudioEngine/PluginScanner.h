#pragma once

#include <JuceHeader.h>
#include <functional>

namespace FastDAW {

/**
 * PluginScanner - Scan et gestion des plugins VST3/AU
 *
 * Utilise KnownPluginList JUCE pour scanner les plugins
 * Cache dans ~/Library/Application Support/FastDAW/plugins.json
 */
class PluginScanner {
public:
    PluginScanner();
    ~PluginScanner();

    // === Scan ===

    // Scans all standard VST/AU folders (Slow!)
    void scanAllPlugins();
    
    // SPRINT 44: Scan ONLY specific files (Fast, no full scan)
    void scanSpecificPlugins(const std::vector<juce::String>& filePaths);

    // Creates an instance of a plugin description (async)

    // Scan un seul format
    void scanVST3(std::function<void(int, int, juce::String)> onProgress = nullptr);
    void scanAU(std::function<void(int, int, juce::String)> onProgress = nullptr);

    // === Cache ===

    // Charge le cache depuis plugins.json
    // Returns: true si succès
    bool loadCache();

    // Sauvegarde le cache dans plugins.json
    bool saveCache();

    // Retourne chemin du fichier cache
    juce::File getCacheFile() const;

    // === Accès plugins ===

    // Retourne liste de tous les plugins connus
    const juce::KnownPluginList& getKnownPlugins() const;

    // Trouve un plugin par nom
    // Returns: pointeur vers description (nullptr si non trouvé)
    const juce::PluginDescription* findPlugin(const juce::String& name) const;

    // Trouve plugins par catégorie
    juce::Array<const juce::PluginDescription*> findPluginsByCategory(const juce::String& category) const;

    // === Factory ===

    // Crée une instance de plugin
    // Async: callback appelé avec plugin créé (peut être nullptr si échec)
    void createPluginInstance(
        const juce::PluginDescription& description,
        double initialSampleRate,
        int initialBufferSize,
        std::function<void(std::unique_ptr<juce::AudioPluginInstance>, const juce::String& error)> callback
    );

    // === Stats ===
    int getNumPlugins() const;
    int getNumVST3() const;
    int getNumAU() const;

private:
    juce::AudioPluginFormatManager formatManager;
    juce::KnownPluginList knownPluginList;

    // Helpers
    void addStandardFormats();
    juce::File getAppSupportFolder() const;
    void scanFormat(juce::AudioPluginFormat* format, std::function<void(int, int, juce::String)> onProgress);
};

} // namespace FastDAW
