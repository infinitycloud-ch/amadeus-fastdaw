#include "ProjectManager.h"
#include "AudioEngine.h"
#include "Mixer.h"
#include "TrackEngine.h"
#include "MasterBus.h"
#include "../UI/ThemeManager.h"

namespace FastDAW {

ProjectManager::ProjectManager(AudioEngine* engine)
    : audioEngine(engine)
{
    // Create templates folder if needed
    getTemplatesFolder().createDirectory();
    getProjectsFolder().createDirectory();
}

ProjectManager::~ProjectManager() = default;

// === Save/Load ===

bool ProjectManager::saveProject(const juce::File& file)
{
    if (!audioEngine) return false;

    juce::var projectData = serializeProject();

    juce::String jsonString = juce::JSON::toString(projectData, true);  // Pretty print

    bool success = file.replaceWithText(jsonString);

    if (success) {
        currentProjectPath = file.getFullPathName();
        unsavedChanges = false;
        DBG("Project saved: " + currentProjectPath);
    } else {
        DBG("Failed to save project: " + file.getFullPathName());
    }

    return success;
}

bool ProjectManager::loadProject(const juce::File& file)
{
    if (!audioEngine) return false;

    if (!file.existsAsFile()) {
        DBG("Project file not found: " + file.getFullPathName());
        return false;
    }

    juce::String jsonString = file.loadFileAsString();
    juce::var projectData = juce::JSON::parse(jsonString);

    if (projectData.isVoid()) {
        DBG("Failed to parse project JSON: " + file.getFullPathName());
        return false;
    }

    bool success = deserializeProject(projectData);

    if (success) {
        currentProjectPath = file.getFullPathName();
        unsavedChanges = false;
        DBG("Project loaded: " + currentProjectPath);
    }

    return success;
}

// === Templates ===

bool ProjectManager::saveAsTemplate(const juce::String& templateName)
{
    juce::File templateFile = getTemplatesFolder().getChildFile(templateName + getProjectExtension());
    return saveProject(templateFile);
}

bool ProjectManager::loadTemplate(const juce::String& templateName)
{
    juce::File templateFile = getTemplatesFolder().getChildFile(templateName + getProjectExtension());
    bool success = loadProject(templateFile);

    // Keep the template path so that Save will update the template directly
    // (classic save behavior: Load Template → modify → Save → template updated)
    if (success) {
        currentProjectPath = templateFile.getFullPathName();
        unsavedChanges = false;  // Template is in sync
        DBG("Template loaded, Save will update: " + currentProjectPath);
    }

    return success;
}

juce::StringArray ProjectManager::getAvailableTemplates() const
{
    juce::StringArray templates;

    juce::File templatesFolder = getTemplatesFolder();
    juce::Array<juce::File> templateFiles = templatesFolder.findChildFiles(
        juce::File::findFiles, false, "*" + getProjectExtension());

    for (const auto& file : templateFiles) {
        templates.add(file.getFileNameWithoutExtension());
    }

    templates.sort(false);  // Sort alphabetically
    return templates;
}

bool ProjectManager::deleteTemplate(const juce::String& templateName)
{
    juce::File templateFile = getTemplatesFolder().getChildFile(templateName + getProjectExtension());
    return templateFile.deleteFile();
}

// === Serialization ===

juce::var ProjectManager::serializeProject()
{
    auto* project = new juce::DynamicObject();

    // Version info
    project->setProperty("version", 1);
    project->setProperty("appName", "FastDAW");
    project->setProperty("savedAt", juce::Time::getCurrentTime().toISO8601(true));

    // Global settings
    auto* globals = new juce::DynamicObject();
    globals->setProperty("tempo", audioEngine->getTempo());
    globals->setProperty("theme", ThemeManager::getTheme() == ThemeId::Paper ? "Paper" : "Cyberpunk");
    globals->setProperty("pitchDetection", audioEngine->isPitchDetectionEnabled());
    project->setProperty("globals", juce::var(globals));

    // Tracks
    juce::Array<juce::var> tracksArray;
    Mixer& mixer = audioEngine->getMixer();

    for (int i = 0; i < mixer.getNumTracks(); ++i) {
        TrackEngine* track = mixer.getTrack(i);
        if (track) {
            tracksArray.add(serializeTrack(track, i));
        }
    }
    project->setProperty("tracks", tracksArray);

    // Master
    project->setProperty("master", serializeMaster());

    return juce::var(project);
}

bool ProjectManager::deserializeProject(const juce::var& projectData)
{
    if (!projectData.isObject()) return false;

    // Check version
    int version = projectData.getProperty("version", 0);
    if (version < 1) {
        DBG("Unknown project version");
        return false;
    }

    // Load globals
    juce::var globals = projectData.getProperty("globals", juce::var());
    if (globals.isObject()) {
        double tempo = globals.getProperty("tempo", 120.0);
        audioEngine->setTempo(tempo);

        juce::String theme = globals.getProperty("theme", "Cyberpunk").toString();
        ThemeManager::setTheme(theme == "Paper" ? ThemeId::Paper : ThemeId::Cyberpunk);

        bool pitchDetection = globals.getProperty("pitchDetection", false);
        audioEngine->setPitchDetectionEnabled(pitchDetection);
    }

    // Load tracks
    juce::var tracksVar = projectData.getProperty("tracks", juce::var());
    if (tracksVar.isArray()) {
        const juce::Array<juce::var>* tracksArray = tracksVar.getArray();
        Mixer& mixer = audioEngine->getMixer();

        for (int i = 0; i < tracksArray->size() && i < mixer.getNumTracks(); ++i) {
            TrackEngine* track = mixer.getTrack(i);
            if (track) {
                deserializeTrack(track, (*tracksArray)[i], i);
            }
        }

        // Rebuild graph after loading all plugins
        mixer.rebuildGraph();
    }

    // Load master
    juce::var masterVar = projectData.getProperty("master", juce::var());
    if (masterVar.isObject()) {
        deserializeMaster(masterVar);
    }

    return true;
}

juce::var ProjectManager::serializeTrack(TrackEngine* track, int trackIndex)
{
    auto* trackObj = new juce::DynamicObject();

    trackObj->setProperty("index", trackIndex);

    // Mixer settings
    trackObj->setProperty("volume", track->getVolume());
    trackObj->setProperty("pan", track->getPan());
    trackObj->setProperty("mute", track->isMuted());
    trackObj->setProperty("solo", track->isSolo());
    trackObj->setProperty("armed", track->isArmed());
    trackObj->setProperty("midiInput", track->getMidiInput());

    // Instrument
    auto* instrument = track->getInstrument();
    if (instrument) {
        trackObj->setProperty("instrument", serializePluginState(instrument));
    }

    // FX Chain
    juce::Array<juce::var> fxArray;
    for (int fxSlot = 0; fxSlot < TrackEngine::MAX_FX_SLOTS; ++fxSlot) {
        auto* fxObj = new juce::DynamicObject();
        fxObj->setProperty("slot", fxSlot);
        fxObj->setProperty("occupied", track->isFXSlotOccupied(fxSlot));
        fxObj->setProperty("bypassed", track->isFXBypassed(fxSlot));

        auto* fx = track->getFX(fxSlot);
        if (fx) {
            fxObj->setProperty("plugin", serializePluginState(fx));
        }

        fxArray.add(juce::var(fxObj));
    }
    trackObj->setProperty("fx", fxArray);

    // Loop cells (basic state - we don't save recorded MIDI for now)
    // Future: could add loop cell MIDI data export

    return juce::var(trackObj);
}

bool ProjectManager::deserializeTrack(TrackEngine* track, const juce::var& trackData, int trackIndex)
{
    if (!trackData.isObject()) return false;

    // Mixer settings
    track->setVolume(trackData.getProperty("volume", 0.8f));
    track->setPan(trackData.getProperty("pan", 0.0f));
    track->setMute(trackData.getProperty("mute", false));
    track->setSolo(trackData.getProperty("solo", false));
    track->setArmed(trackData.getProperty("armed", false));
    track->setMidiInput(trackData.getProperty("midiInput", 0));

    // Instrument
    juce::var instrumentVar = trackData.getProperty("instrument", juce::var());
    if (instrumentVar.isObject()) {
        std::unique_ptr<juce::AudioPluginInstance> plugin;
        if (loadPluginFromData(instrumentVar, plugin)) {
            track->setInstrument(std::move(plugin));
        }
    } else {
        track->removeInstrument();
    }

    // FX Chain
    juce::var fxVar = trackData.getProperty("fx", juce::var());
    if (fxVar.isArray()) {
        const juce::Array<juce::var>* fxArray = fxVar.getArray();

        for (int i = 0; i < fxArray->size() && i < TrackEngine::MAX_FX_SLOTS; ++i) {
            const juce::var& fxData = (*fxArray)[i];
            int slot = fxData.getProperty("slot", i);
            bool occupied = fxData.getProperty("occupied", false);
            bool bypassed = fxData.getProperty("bypassed", false);

            if (occupied) {
                juce::var pluginVar = fxData.getProperty("plugin", juce::var());
                if (pluginVar.isObject()) {
                    std::unique_ptr<juce::AudioPluginInstance> plugin;
                    if (loadPluginFromData(pluginVar, plugin)) {
                        track->setFX(slot, std::move(plugin));
                        track->setFXBypass(slot, bypassed);
                    }
                }
            } else {
                track->removeFX(slot);
            }
        }
    }

    return true;
}

juce::var ProjectManager::serializeMaster()
{
    auto* masterObj = new juce::DynamicObject();

    MasterBus& master = audioEngine->getMixer().getMasterBus();
    masterObj->setProperty("volume", master.getVolume());

    // Master FX Chain
    FXChain& fxChain = master.getFXChain();
    juce::Array<juce::var> fxArray;

    for (int fxSlot = 0; fxSlot < FXChain::MAX_FX_SLOTS; ++fxSlot) {
        auto* fxObj = new juce::DynamicObject();
        fxObj->setProperty("slot", fxSlot);
        fxObj->setProperty("occupied", fxChain.isSlotOccupied(fxSlot));
        fxObj->setProperty("bypassed", fxChain.isBypassed(fxSlot));

        auto* fx = fxChain.getPlugin(fxSlot);
        if (fx) {
            fxObj->setProperty("plugin", serializePluginState(fx));
        }

        fxArray.add(juce::var(fxObj));
    }
    masterObj->setProperty("fx", fxArray);

    return juce::var(masterObj);
}

bool ProjectManager::deserializeMaster(const juce::var& masterData)
{
    if (!masterData.isObject()) return false;

    MasterBus& master = audioEngine->getMixer().getMasterBus();
    master.setVolume(masterData.getProperty("volume", 1.0f));

    // Master FX Chain
    juce::var fxVar = masterData.getProperty("fx", juce::var());
    if (fxVar.isArray()) {
        FXChain& fxChain = master.getFXChain();
        const juce::Array<juce::var>* fxArray = fxVar.getArray();

        for (int i = 0; i < fxArray->size() && i < FXChain::MAX_FX_SLOTS; ++i) {
            const juce::var& fxData = (*fxArray)[i];
            int slot = fxData.getProperty("slot", i);
            bool occupied = fxData.getProperty("occupied", false);
            bool bypassed = fxData.getProperty("bypassed", false);

            if (occupied) {
                juce::var pluginVar = fxData.getProperty("plugin", juce::var());
                if (pluginVar.isObject()) {
                    std::unique_ptr<juce::AudioPluginInstance> plugin;
                    if (loadPluginFromData(pluginVar, plugin)) {
                        fxChain.setPlugin(slot, std::move(plugin));
                        fxChain.setBypass(slot, bypassed);
                    }
                }
            } else {
                fxChain.removePlugin(slot);
            }
        }
    }

    return true;
}

juce::var ProjectManager::serializePluginState(juce::AudioPluginInstance* plugin)
{
    if (!plugin) return juce::var();

    auto* pluginObj = new juce::DynamicObject();

    // Plugin identification
    auto desc = plugin->getPluginDescription();
    pluginObj->setProperty("name", desc.name);
    pluginObj->setProperty("pluginFormatName", desc.pluginFormatName);
    pluginObj->setProperty("fileOrIdentifier", desc.fileOrIdentifier);
    pluginObj->setProperty("uniqueId", juce::String(desc.uniqueId));
    pluginObj->setProperty("manufacturerName", desc.manufacturerName);
    pluginObj->setProperty("isInstrument", desc.isInstrument);

    // Plugin state (binary, Base64 encoded)
    juce::MemoryBlock stateBlock;
    plugin->getStateInformation(stateBlock);

    if (stateBlock.getSize() > 0) {
        juce::String stateBase64 = stateBlock.toBase64Encoding();
        pluginObj->setProperty("state", stateBase64);
    }

    return juce::var(pluginObj);
}

bool ProjectManager::loadPluginFromData(const juce::var& pluginData,
                                        std::unique_ptr<juce::AudioPluginInstance>& outPlugin)
{
    if (!pluginData.isObject()) return false;

    // Rebuild the PluginDescription directly from saved data (hardcoded approach)
    juce::PluginDescription desc;
    desc.name = pluginData.getProperty("name", "").toString();
    desc.pluginFormatName = pluginData.getProperty("pluginFormatName", "").toString();
    desc.fileOrIdentifier = pluginData.getProperty("fileOrIdentifier", "").toString();
    desc.uniqueId = pluginData.getProperty("uniqueId", "").toString().getIntValue();
    desc.manufacturerName = pluginData.getProperty("manufacturerName", "").toString();
    desc.isInstrument = pluginData.getProperty("isInstrument", false);

    if (desc.fileOrIdentifier.isEmpty()) {
        DBG("Plugin fileOrIdentifier is empty, cannot load");
        return false;
    }

    DBG("Loading plugin directly: " + desc.name + " (uniqueId=" + juce::String(desc.uniqueId) + ")");

    // Create format manager
    juce::AudioPluginFormatManager formatManager;
    formatManager.addDefaultFormats();

    // Create plugin instance directly from the saved description (hardcoded)
    juce::String error;
    outPlugin = formatManager.createPluginInstance(
        desc,
        audioEngine->getSampleRate(),
        512,  // Default buffer size
        error
    );

    if (!outPlugin) {
        DBG("Failed to create plugin instance: " + error);
        return false;
    }

    // Restore plugin state
    juce::String stateBase64 = pluginData.getProperty("state", "").toString();
    if (stateBase64.isNotEmpty()) {
        juce::MemoryBlock stateBlock;
        if (stateBlock.fromBase64Encoding(stateBase64)) {
            outPlugin->setStateInformation(stateBlock.getData(), (int)stateBlock.getSize());
            DBG("Plugin state restored: " + desc.name);
        }
    }

    DBG("Plugin loaded: " + desc.name);
    return true;
}

// === Paths ===

juce::File ProjectManager::getTemplatesFolder() const
{
    juce::File appData = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory);
    return appData.getChildFile("FastDAW").getChildFile("Templates");
}

juce::File ProjectManager::getProjectsFolder() const
{
    juce::File docs = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory);
    return docs.getChildFile("FastDAW Projects");
}

// === Default Session (auto-save/restore) ===

juce::File ProjectManager::getDefaultSessionFile() const
{
    juce::File appData = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory);
    return appData.getChildFile("FastDAW").getChildFile("default_session.fdaw");
}

bool ProjectManager::saveDefaultSession()
{
    juce::File sessionFile = getDefaultSessionFile();

    // Ensure parent folder exists
    sessionFile.getParentDirectory().createDirectory();

    juce::var projectData = serializeProject();
    juce::String jsonString = juce::JSON::toString(projectData, true);

    bool success = sessionFile.replaceWithText(jsonString);

    if (success) {
        DBG("Default session saved: " + sessionFile.getFullPathName());
    } else {
        DBG("Failed to save default session");
    }

    return success;
}

bool ProjectManager::loadDefaultSession()
{
    juce::File sessionFile = getDefaultSessionFile();

    if (!sessionFile.existsAsFile()) {
        DBG("No default session found, starting fresh");
        return false;
    }

    juce::String jsonString = sessionFile.loadFileAsString();
    juce::var projectData = juce::JSON::parse(jsonString);

    if (projectData.isVoid()) {
        DBG("Failed to parse default session JSON");
        return false;
    }

    bool success = deserializeProject(projectData);

    if (success) {
        // Keep the default session path so Save button works
        currentProjectPath = sessionFile.getFullPathName();
        unsavedChanges = false;
        DBG("Default session restored: " + sessionFile.getFullPathName());
    }

    return success;
}

} // namespace FastDAW
