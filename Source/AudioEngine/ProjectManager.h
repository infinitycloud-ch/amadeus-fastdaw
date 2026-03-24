#pragma once

#include <JuceHeader.h>
#include <memory>

namespace FastDAW {

class AudioEngine;
class Mixer;
class TrackEngine;

/**
 * ProjectManager - Save/Load project state (Sprint Save)
 *
 * Serializes the complete DAW state:
 * - Per-track: instrument path, FX paths, bypass states, volume/pan/mute/solo
 * - Master: volume, FX paths
 * - Tempo, time signature
 * - Theme selection
 * - Loop cell states (optional)
 *
 * File format: JSON (.fdaw extension)
 * Templates: Same format, stored in Templates folder
 */
class ProjectManager {
public:
    ProjectManager(AudioEngine* engine);
    ~ProjectManager();

    // === Save/Load ===

    // Save current project state to file
    // Returns true on success
    bool saveProject(const juce::File& file);

    // Load project from file
    // Replaces all current state
    bool loadProject(const juce::File& file);

    // === Templates ===

    // Save as template (stores in app templates folder)
    bool saveAsTemplate(const juce::String& templateName);

    // Load template
    bool loadTemplate(const juce::String& templateName);

    // Get available templates
    juce::StringArray getAvailableTemplates() const;

    // Delete template
    bool deleteTemplate(const juce::String& templateName);

    // === Project Info ===

    juce::String getCurrentProjectPath() const { return currentProjectPath; }
    bool hasUnsavedChanges() const { return unsavedChanges; }
    void markUnsavedChanges() { unsavedChanges = true; }

    // === File Extension ===
    static juce::String getProjectExtension() { return ".fdaw"; }
    static juce::String getProjectWildcard() { return "*.fdaw"; }

    // === Paths (public for UI access) ===
    juce::File getTemplatesFolder() const;
    juce::File getProjectsFolder() const;

    // === Default Session (auto-save/restore) ===
    // Save current state to default session file (called on app quit)
    bool saveDefaultSession();
    // Load default session file (called on app startup)
    bool loadDefaultSession();
    // Get default session file path
    juce::File getDefaultSessionFile() const;

private:
    AudioEngine* audioEngine;
    juce::String currentProjectPath;
    bool unsavedChanges = false;

    // Serialization helpers
    juce::var serializeProject();
    bool deserializeProject(const juce::var& projectData);

    juce::var serializeTrack(TrackEngine* track, int trackIndex);
    bool deserializeTrack(TrackEngine* track, const juce::var& trackData, int trackIndex);

    juce::var serializeMaster();
    bool deserializeMaster(const juce::var& masterData);

    // Plugin state serialization
    juce::var serializePluginState(juce::AudioPluginInstance* plugin);
    bool loadPluginFromData(const juce::var& pluginData,
                           std::unique_ptr<juce::AudioPluginInstance>& outPlugin);
};

} // namespace FastDAW
