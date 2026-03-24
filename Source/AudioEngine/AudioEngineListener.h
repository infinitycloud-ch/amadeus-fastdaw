#pragma once

#include <JuceHeader.h>

namespace FastDAW {

/**
 * AudioEngineListener - Callback interface for AudioEngine state changes (B20)
 *
 * UI components should inherit from this interface to receive notifications
 * when track states change (mute, solo, arm, FX, MIDI input, etc.)
 *
 * Thread-safety:
 * - Callbacks are called from UI thread (NOT audio thread)
 * - UI can safely update components in these callbacks
 */
class AudioEngineListener {
public:
    virtual ~AudioEngineListener() = default;

    /**
     * onMuteChanged - Called when track mute state changes
     * @param trackId Track index (0-5)
     * @param muted New mute state
     */
    virtual void onMuteChanged(int trackId, bool muted) { (void)trackId; (void)muted; }

    /**
     * onSoloChanged - Called when track solo state changes
     * @param trackId Track index (0-5)
     * @param solo New solo state
     */
    virtual void onSoloChanged(int trackId, bool solo) { (void)trackId; (void)solo; }

    /**
     * onArmChanged - Called when track arm (record) state changes
     * @param trackId Track index (0-5)
     * @param armed New arm state
     */
    virtual void onArmChanged(int trackId, bool armed) { (void)trackId; (void)armed; }

    /**
     * onFXSlotChanged - Called when FX slot state changes (loaded, bypassed, removed)
     * @param trackId Track index (0-5)
     * @param fxSlot FX slot index (0-3)
     */
    virtual void onFXSlotChanged(int trackId, int fxSlot) { (void)trackId; (void)fxSlot; }

    /**
     * onMidiInputChanged - Called when track MIDI input routing changes
     * @param trackId Track index (0-5)
     * @param midiInput New MIDI input index (0=All, 1+=Device ID)
     */
    virtual void onMidiInputChanged(int trackId, int midiInput) { (void)trackId; (void)midiInput; }
};

} // namespace FastDAW
