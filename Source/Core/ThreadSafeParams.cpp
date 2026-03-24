#include "ThreadSafeParams.h"
#include <algorithm>
#include <cmath>

namespace FastDAW {

//==============================================================================
// Constructor
//==============================================================================

ThreadSafeParams::ThreadSafeParams()
    : volume(0.8f)              // Default 80% volume
    , pan(0.0f)                 // Default center pan
    , mute(false)               // Default unmuted
    , solo(false)               // Default not solo
    , armed(false)              // Default not armed
    , volumeSmoothed(0.8f)      // Match initial volume
    , panSmoothed(0.0f)         // Match initial pan
{
}

//==============================================================================
// UI Thread - Write Parameters
//==============================================================================

void ThreadSafeParams::setVolume(float newVolume)
{
    // Clamp to valid range [0.0, 1.0]
    float clampedVolume = std::max(0.0f, std::min(1.0f, newVolume));

    // Atomic store (memory_order_relaxed is safe here - no ordering dependency)
    volume.store(clampedVolume, std::memory_order_relaxed);
}

void ThreadSafeParams::setPan(float newPan)
{
    // Clamp to valid range [-1.0, +1.0]
    float clampedPan = std::max(-1.0f, std::min(1.0f, newPan));

    // Atomic store
    pan.store(clampedPan, std::memory_order_relaxed);
}

void ThreadSafeParams::setMute(bool shouldMute)
{
    // Atomic store
    mute.store(shouldMute, std::memory_order_relaxed);
}

void ThreadSafeParams::setSolo(bool shouldSolo)
{
    // Atomic store
    solo.store(shouldSolo, std::memory_order_relaxed);
}

void ThreadSafeParams::setArmed(bool shouldArm)
{
    // Atomic store
    armed.store(shouldArm, std::memory_order_relaxed);
}

//==============================================================================
// Audio Thread + UI Thread - Read Parameters
//==============================================================================

float ThreadSafeParams::getVolume() const
{
    // Atomic load (lock-free, safe from any thread)
    return volume.load(std::memory_order_relaxed);
}

float ThreadSafeParams::getPan() const
{
    // Atomic load
    return pan.load(std::memory_order_relaxed);
}

bool ThreadSafeParams::isMuted() const
{
    // Atomic load
    return mute.load(std::memory_order_relaxed);
}

bool ThreadSafeParams::isSolo() const
{
    // Atomic load
    return solo.load(std::memory_order_relaxed);
}

bool ThreadSafeParams::isArmed() const
{
    // Atomic load
    return armed.load(std::memory_order_relaxed);
}

//==============================================================================
// Audio Thread - Smoothed Parameter Access
//==============================================================================

float ThreadSafeParams::getSmoothedVolume(int numSamples)
{
    // Get target volume from atomic
    float targetVolume = volume.load(std::memory_order_relaxed);

    // Calculate delta
    float delta = targetVolume - volumeSmoothed;

    // If delta is tiny, snap to target (avoid infinite smoothing)
    if (std::abs(delta) < MIN_DELTA)
    {
        volumeSmoothed = targetVolume;
        return volumeSmoothed;
    }

    // Smooth towards target using exponential smoothing
    // SMOOTHING_COEFF = 0.99 means we smooth over ~100 samples @ 48kHz
    // Higher coeff = slower smoothing (smoother, but more latency)
    // Lower coeff = faster smoothing (more responsive, but potentially clicks)

    // Calculate smoothing factor based on buffer size
    // For small buffers (e.g., 64 samples), we need to smooth per-sample
    // For large buffers (e.g., 512 samples), we smooth once per buffer
    float smoothingFactor = std::pow(SMOOTHING_COEFF, static_cast<float>(numSamples));

    // Smooth: new = old * factor + target * (1 - factor)
    volumeSmoothed = volumeSmoothed * smoothingFactor + targetVolume * (1.0f - smoothingFactor);

    return volumeSmoothed;
}

float ThreadSafeParams::getSmoothedPan(int numSamples)
{
    // Get target pan from atomic
    float targetPan = pan.load(std::memory_order_relaxed);

    // Calculate delta
    float delta = targetPan - panSmoothed;

    // If delta is tiny, snap to target
    if (std::abs(delta) < MIN_DELTA)
    {
        panSmoothed = targetPan;
        return panSmoothed;
    }

    // Smooth towards target (same algorithm as volume)
    float smoothingFactor = std::pow(SMOOTHING_COEFF, static_cast<float>(numSamples));
    panSmoothed = panSmoothed * smoothingFactor + targetPan * (1.0f - smoothingFactor);

    return panSmoothed;
}

void ThreadSafeParams::reset()
{
    // Reset smoothing state to match current atomic values
    // Called from UI thread when transport stops
    volumeSmoothed = volume.load(std::memory_order_relaxed);
    panSmoothed = pan.load(std::memory_order_relaxed);
}

} // namespace FastDAW
