#pragma once

#include <JuceHeader.h>
#include "LoopCellTypes.h"
#include <array>
#include <atomic>

namespace FastDAW {

// Forward declarations
class Mixer;

/**
 * SceneManager - Sprint H: Scene Tags & Launch
 *
 * Manages scene-based loop synchronization:
 * - Scene tags (1-8) assigned to loop cells
 * - Scene Launch: trigger all loops with same tag on same boundary
 * - Global sync: all loops in a scene start at exactly the same sample
 *
 * Thread Safety:
 * - launchScene() called from UI thread
 * - process() called from audio thread
 * - Uses atomic for pending launch state
 */
class SceneManager {
public:
    static constexpr int NUM_SCENES = 8;
    static constexpr int NUM_TRACKS = 6;
    static constexpr int NUM_CELLS_PER_TRACK = 4;

    SceneManager();
    ~SceneManager() = default;

    //==============================================================================
    // Scene Launch (UI Thread)

    /**
     * Launch all loops tagged with sceneId (1-8)
     * All loops will start playing on the next quantization boundary
     * @param sceneId Scene number (1-8, 0 = stop all)
     */
    void launchScene(int sceneId);

    /**
     * Stop all loops in a scene
     * @param sceneId Scene number (1-8, 0 = stop all scenes)
     */
    void stopScene(int sceneId);

    /**
     * Stop all playing loops across all scenes
     */
    void stopAllScenes();

    //==============================================================================
    // Audio Thread Processing

    /**
     * Called from audio thread to check for pending scene launches
     * Returns the boundary sample if a scene launch is pending, 0 otherwise
     */
    int64_t getPendingLaunchBoundary() const { return pendingLaunchBoundary.load(); }

    /**
     * Called from audio thread after scene launch is processed
     */
    void clearPendingLaunch() {
        pendingLaunchBoundary.store(0);
        pendingSceneId.store(0);
    }

    /**
     * Get the scene ID that's pending launch
     */
    int getPendingSceneId() const { return pendingSceneId.load(); }

    /**
     * Set the launch boundary (called from audio thread when calculating)
     */
    void setLaunchBoundary(int64_t boundary) { pendingLaunchBoundary.store(boundary); }

    /**
     * Check if a specific loop should be launched with the current scene
     * @param trackIdx Track index (0-5)
     * @param cellIdx Cell index (0-3)
     * @param sceneTag The loop's scene tag
     * @return true if this loop should be launched
     */
    bool shouldLaunchLoop(int trackIdx, int cellIdx, int sceneTag) const {
        int pendingScene = pendingSceneId.load();
        return pendingScene > 0 && sceneTag == pendingScene;
    }

    //==============================================================================
    // Scene State

    /**
     * Get currently active scene (0 = none)
     */
    int getActiveScene() const { return activeSceneId.load(); }

    /**
     * Set active scene (called when scene launch completes)
     */
    void setActiveScene(int sceneId) { activeSceneId.store(sceneId); }

private:
    // Pending launch state (atomic for thread safety)
    std::atomic<int> pendingSceneId{0};           // Scene waiting to launch (1-8, 0 = none)
    std::atomic<int64_t> pendingLaunchBoundary{0}; // Sample position for launch
    std::atomic<int> activeSceneId{0};             // Currently playing scene

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SceneManager)
};

} // namespace FastDAW
