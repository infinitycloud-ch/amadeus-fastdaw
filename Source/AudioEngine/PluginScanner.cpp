#include "PluginScanner.h"

namespace FastDAW {

PluginScanner::PluginScanner() {
    addStandardFormats();
}

PluginScanner::~PluginScanner() {
}

void PluginScanner::addStandardFormats() {
    formatManager.addDefaultFormats();
    DBG("PluginScanner: Initialized with " + juce::String(formatManager.getNumFormats()) + " formats.");
}

void PluginScanner::scanAllPlugins() {
    DBG("PluginScanner: Scanning all system plugins...");
    
    // Default paths for Mac
    juce::FileSearchPath vst3Path("/Library/Audio/Plug-Ins/VST3;~/Library/Audio/Plug-Ins/VST3");
    juce::FileSearchPath auPath("/Library/Audio/Plug-Ins/Components;~/Library/Audio/Plug-Ins/Components");
    
    // Iterate through all available formats (VST3, AU, etc.)
    for (int i = 0; i < formatManager.getNumFormats(); ++i) {
        auto* format = formatManager.getFormat(i);
        if (!format) continue;
        
        juce::FileSearchPath searchPath;
        if (format->getName().contains("VST3")) searchPath = vst3Path;
        else if (format->getName().contains("AudioUnit")) searchPath = auPath;
        else continue; // Skip VST2 or others for now if not configured

        DBG("PluginScanner: Scanning format " + format->getName());
        
        juce::PluginDirectoryScanner scanner(knownPluginList, 
                                             *format, 
                                             searchPath, 
                                             true,  // recursive
                                             getAppSupportFolder().getChildFile("dead_mans_pedal.txt"));
                                         
        juce::String name;
        while (scanner.scanNextFile(true, name)) {
            DBG("PluginScanner: Scanned " + name);
        }
    }
    
    saveCache();
    
    DBG("PluginScanner: Scan complete. Total plugins: " + juce::String(knownPluginList.getNumTypes()));
}

void PluginScanner::scanVST3(std::function<void(int, int, juce::String)> onProgress) {
    // Simplified: just redirect to scanAllPlugins for now
    juce::ignoreUnused(onProgress);
    scanAllPlugins();
}

void PluginScanner::scanAU(std::function<void(int, int, juce::String)> onProgress) {
    // Simplified
    juce::ignoreUnused(onProgress);
    scanAllPlugins();
}

bool PluginScanner::loadCache() {
    auto file = getCacheFile();
    if (!file.existsAsFile()) return false;

    auto xml = juce::XmlDocument::parse(file);
    if (xml) {
        knownPluginList.recreateFromXml(*xml);
        DBG("PluginScanner: Loaded cache. Plugins: " + juce::String(knownPluginList.getNumTypes()));
        return true;
    }
    return false;
}

bool PluginScanner::saveCache() {
    auto file = getCacheFile();
    if (!file.getParentDirectory().exists()) {
        file.getParentDirectory().createDirectory();
    }

    auto xml = knownPluginList.createXml();
    if (xml) {
        return xml->writeTo(file);
    }
    return false;
}

juce::File PluginScanner::getCacheFile() const {
    return getAppSupportFolder().getChildFile("plugins.xml");
}

const juce::KnownPluginList& PluginScanner::getKnownPlugins() const {
    return knownPluginList;
}

const juce::PluginDescription* PluginScanner::findPlugin(const juce::String& name) const {
    for (const auto& desc : knownPluginList.getTypes()) {
        if (desc.name == name) return &desc;
    }
    return nullptr;
}

juce::Array<const juce::PluginDescription*> PluginScanner::findPluginsByCategory(const juce::String& category) const {
    juce::Array<const juce::PluginDescription*> results;
    for (const auto& desc : knownPluginList.getTypes()) {
        if (desc.category.containsIgnoreCase(category)) {
            results.add(&desc);
        }
    }
    return results;
}

void PluginScanner::createPluginInstance(const juce::PluginDescription& description,
    double initialSampleRate,
    int initialBufferSize,
    std::function<void(std::unique_ptr<juce::AudioPluginInstance>, const juce::String&)> callback) {
    
    formatManager.createPluginInstanceAsync(
        description, 
        initialSampleRate, 
        initialBufferSize, 
        [callback](std::unique_ptr<juce::AudioPluginInstance> instance, const juce::String& error) {
            if (callback) {
                callback(std::move(instance), error);
            }
        }
    );
}

// SPRINT 44: Targeted Scan Implementation
void PluginScanner::scanSpecificPlugins(const std::vector<juce::String>& filePaths)
{
    DBG("PluginScanner: Targeted Scan (" + juce::String(filePaths.size()) + " files)...");
    
    // Fix: Declare dummyDescription
    juce::OwnedArray<juce::PluginDescription> dummyDescription;
    
    for (const auto& path : filePaths) {
        juce::File file(path);
        
        // Auto-fallback: If Component missing, try VST3
        if (!file.exists() && path.endsWith(".component")) {
            juce::String vst3Path = path.replace(".component", ".vst3").replace("Components", "VST3");
            juce::File vst3(vst3Path);
            if (vst3.exists()) {
                file = vst3;
                DBG("PluginScanner: Switched to VST3 for " + path);
            }
        }
        
        if (file.exists()) {
            bool scanned = false;
            // Iterate formats to find one that accepts this file
            for (int i = 0; i < formatManager.getNumFormats(); ++i) {
                auto* format = formatManager.getFormat(i);
                if (format->fileMightContainThisPluginType(file.getFullPathName())) {
                    knownPluginList.scanAndAddFile(file.getFullPathName(), true, dummyDescription, *format);
                    DBG("PluginScanner: Scanned " + file.getFileName() + " using " + format->getName());
                    scanned = true;
                    break;
                }
            }
            
            if (!scanned) {
                DBG("PluginScanner: No format accepted " + file.getFileName());
            }
        } else {
            DBG("PluginScanner: File not found: " + path);
        }
    }
    
    saveCache();
    DBG("PluginScanner: Targeted scan complete.");
}

int PluginScanner::getNumPlugins() const {
    return knownPluginList.getNumTypes();
}

int PluginScanner::getNumVST3() const {
    int count = 0;
    for (const auto& desc : knownPluginList.getTypes()) {
        if (desc.pluginFormatName == "VST3") count++;
    }
    return count;
}

int PluginScanner::getNumAU() const {
    int count = 0;
    for (const auto& desc : knownPluginList.getTypes()) {
        if (desc.pluginFormatName == "AudioUnit") count++;
    }
    return count;
}

//==============================================================================
// Private helpers

juce::File PluginScanner::getAppSupportFolder() const {
    auto folder = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("FastDAW");
        
    if (!folder.exists()) {
        folder.createDirectory();
    }
    return folder;
}

void PluginScanner::scanFormat(juce::AudioPluginFormat* format,
                                std::function<void(int, int, juce::String)> onProgress) {
    juce::ignoreUnused(format, onProgress);
}

} // namespace FastDAW
