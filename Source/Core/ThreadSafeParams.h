#pragma once

#include <JuceHeader.h>
#include <atomic>

namespace FastDAW {

/**
 * ThreadSafeParams - Thread-safe parameter storage (Sprint 17)
 *
 * Responsabilités :
 * - Stockage thread-safe de paramètres audio (volume, pan, mute, solo, armed)
 * - Lecture lock-free depuis audio thread
 * - Écriture thread-safe depuis UI thread
 * - Smoothing automatique pour éviter clicks/pops
 *
 * Architecture :
 * - std::atomic pour booleans (mute, solo, armed)
 * - std::atomic<float> pour values (volume, pan)
 * - Smoothing buffer pour transitions douces
 *
 * Thread-safety :
 * - Audio thread : read-only (lock-free atomics)
 * - UI thread : write (atomic store)
 * - NO mutexes dans audio thread (real-time safe)
 */
class ThreadSafeParams {
public:
    ThreadSafeParams();
    ~ThreadSafeParams() = default;

    //==========================================================================
    // UI Thread - Write Parameters

    /**
     * setVolume - Set volume (UI thread)
     * @param newVolume Volume 0.0-1.0
     * Thread-safe : atomic store
     */
    void setVolume(float newVolume);

    /**
     * setPan - Set pan (UI thread)
     * @param newPan Pan -1.0 (left) to +1.0 (right)
     * Thread-safe : atomic store
     */
    void setPan(float newPan);

    /**
     * setMute - Set mute state (UI thread)
     * @param shouldMute True to mute
     * Thread-safe : atomic store
     */
    void setMute(bool shouldMute);

    /**
     * setSolo - Set solo state (UI thread)
     * @param shouldSolo True to solo
     * Thread-safe : atomic store
     */
    void setSolo(bool shouldSolo);

    /**
     * setArmed - Set armed state (UI thread)
     * @param shouldArm True to arm for recording
     * Thread-safe : atomic store
     */
    void setArmed(bool shouldArm);

    //==========================================================================
    // Audio Thread + UI Thread - Read Parameters

    /**
     * getVolume - Get current volume (any thread)
     * @return Volume 0.0-1.0
     * Thread-safe : atomic load
     */
    float getVolume() const;

    /**
     * getPan - Get current pan (any thread)
     * @return Pan -1.0 to +1.0
     * Thread-safe : atomic load
     */
    float getPan() const;

    /**
     * isMuted - Get mute state (any thread)
     * @return True if muted
     * Thread-safe : atomic load
     */
    bool isMuted() const;

    /**
     * isSolo - Get solo state (any thread)
     * @return True if solo
     * Thread-safe : atomic load
     */
    bool isSolo() const;

    /**
     * isArmed - Get armed state (any thread)
     * @return True if armed
     * Thread-safe : atomic load
     */
    bool isArmed() const;

    //==========================================================================
    // Audio Thread - Smoothed Parameter Access

    /**
     * getSmoothedVolume - Get smoothed volume for current buffer (audio thread only)
     * @param numSamples Buffer size
     * @return Smoothed volume value (no clicks)
     *
     * Call once per audio callback, smooths volume changes over time
     */
    float getSmoothedVolume(int numSamples);

    /**
     * getSmoothedPan - Get smoothed pan for current buffer (audio thread only)
     * @param numSamples Buffer size
     * @return Smoothed pan value (no clicks)
     *
     * Call once per audio callback, smooths pan changes over time
     */
    float getSmoothedPan(int numSamples);

    /**
     * reset - Reset smoothing state (UI thread, when transport stops)
     */
    void reset();

private:
    //==========================================================================
    // Atomic storage (lock-free)

    std::atomic<float> volume;      // 0.0-1.0
    std::atomic<float> pan;         // -1.0 to +1.0
    std::atomic<bool> mute;
    std::atomic<bool> solo;
    std::atomic<bool> armed;

    //==========================================================================
    // Smoothing state (audio thread only, no atomics needed)

    float volumeSmoothed;           // Current smoothed volume
    float panSmoothed;              // Current smoothed pan

    // Smoothing constants
    static constexpr float SMOOTHING_COEFF = 0.99f;  // Smooth over ~100 samples @ 48kHz
    static constexpr float MIN_DELTA = 0.0001f;      // Stop smoothing below this threshold
};

} // namespace FastDAW
