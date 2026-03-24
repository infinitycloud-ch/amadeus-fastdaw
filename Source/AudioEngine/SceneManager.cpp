#include "SceneManager.h"

namespace FastDAW {

SceneManager::SceneManager() {
    // Initialize with no active scene
    pendingSceneId.store(0);
    pendingLaunchBoundary.store(0);
    activeSceneId.store(0);
}

void SceneManager::launchScene(int sceneId) {
    if (sceneId < 0 || sceneId > NUM_SCENES) {
        DBG("SceneManager::launchScene() - Invalid scene ID: " + juce::String(sceneId));
        return;
    }

    // Set pending scene for audio thread to process
    // Audio thread will calculate the boundary and trigger all loops with matching tag
    pendingSceneId.store(sceneId);

    DBG("SceneManager::launchScene() - Scene " + juce::String(sceneId) + " queued for launch");
}

void SceneManager::stopScene(int sceneId) {
    if (sceneId == 0) {
        // Stop all scenes
        stopAllScenes();
        return;
    }

    // TODO: Queue stop for specific scene
    // For now, just clear active scene if it matches
    if (activeSceneId.load() == sceneId) {
        activeSceneId.store(0);
    }

    DBG("SceneManager::stopScene() - Scene " + juce::String(sceneId) + " stopped");
}

void SceneManager::stopAllScenes() {
    pendingSceneId.store(0);
    pendingLaunchBoundary.store(0);
    activeSceneId.store(0);

    DBG("SceneManager::stopAllScenes() - All scenes stopped");
}

} // namespace FastDAW
