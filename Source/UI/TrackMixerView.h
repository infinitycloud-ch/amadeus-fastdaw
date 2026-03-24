#pragma once

#include <JuceHeader.h>
#include "VUMeterComponent.h"
#include "../AudioEngine/AudioEngineListener.h"
#include "PluginWindow.h"

namespace FastDAW {

// Forward declaration
class AudioEngine;
class TrackPanel; // SPRINT 44 FIX

// Custom LookAndFeel for bigger ComboBox font
class BigFontComboBoxLookAndFeel : public juce::LookAndFeel_V4 {
public:
    BigFontComboBoxLookAndFeel() {
        setDefaultSansSerifTypeface(juce::Font(juce::FontOptions(14.0f)).getTypefacePtr());
    }

    juce::Font getComboBoxFont(juce::ComboBox&) override {
        return juce::Font(juce::FontOptions(14.0f, juce::Font::bold));
    }

    juce::Font getPopupMenuFont() override {
        return juce::Font(juce::FontOptions(14.0f));
    }
};

/**
 * TrackMixerView - Fader vertical simple pour une track (Sprint 16-B20)
 *
 * Affiche:
 * - Fader vertical (volume 0.0-1.0)
 * - Label track name
 * - VU-mètre colorisé (green/yellow/red) - Sprint 17 restored
 * - Pan control horizontal (-100% to +100%) - Sprint 18
 * - dB label (volume display) - Sprint 18
 * - Clip indicator (red LED) - Sprint 18
 * - Solo/Mute/Arm buttons - Sprint 19
 * - AudioEngineListener callbacks - B20
 */
class TrackMixerView : public juce::Component, public AudioEngineListener {
public:
    TrackMixerView(AudioEngine* engine, int trackIndex);
    ~TrackMixerView() override;

    void paint(juce::Graphics& g) override;
    
    // SPRINT 44 FIX: Link to parent for UI updates
    void setParentPanel(TrackPanel* panel) { parentPanel = panel; }
    
    void resized() override;
    void mouseDown(const juce::MouseEvent& event) override;  // B20: FX slot interaction

    // Update de l'UI depuis état backend
    void updateFromBackend();

    // B20: AudioEngineListener callbacks
    void onMuteChanged(int trackId, bool muted) override;
    void onSoloChanged(int trackId, bool solo) override;
    void onArmChanged(int trackId, bool armed) override;
    void onFXSlotChanged(int trackId, int fxSlot) override;
    void onMidiInputChanged(int trackId, int midiInput) override;

private:
    AudioEngine* audioEngine;
    TrackPanel* parentPanel = nullptr; // SPRINT 44 FIX
    int trackIdx;

    // Volume control
    juce::Slider volumeSlider;
    juce::Label volumeDbLabel;  // Sprint 18: dB display

    // REMOVED: Pan control (not needed on track graphic, saves vertical space)

    // B20: MIDI input selector (22px dropdown with bigger font)
    juce::ComboBox midiInputSelector;
    BigFontComboBoxLookAndFeel midiSelectorLookAndFeel;

    // Sprint 19: Solo/Mute/Arm buttons
    juce::TextButton soloButton;
    juce::TextButton muteButton;
    juce::TextButton armButton;

    // Sprint 17: VU meter component (colorized green/yellow/red)
    std::unique_ptr<VUMeterComponent> vuMeter;

    // Sprint 18: Clip indicator
    bool isClipping;
    juce::Rectangle<int> clipIndicatorBounds;

    // Sprint 19: FX Slots (4 slots per track)
    static constexpr int NUM_FX_SLOTS = 4;
    std::array<juce::Rectangle<int>, NUM_FX_SLOTS> fxSlotBounds;

    // B20: HOT badge (track armed + audible)
    bool isHot;
    juce::Rectangle<int> hotBadgeBounds;

    // SPRINT 22: Plugin Windows Management
    std::array<std::unique_ptr<PluginWindow>, NUM_FX_SLOTS> pluginWindows;

    // Callbacks
    void onVolumeChanged();
    void onMidiInputChanged();  // B20: MIDI routing
    void onSoloClicked();       // Sprint 19
    void onMuteClicked();       // Sprint 19
    void onArmClicked();        // Sprint 19

    // Utility
    float linearToDb(float linear) const;
    void drawFXSlot(juce::Graphics& g, const juce::Rectangle<int>& bounds, int slotIndex);  // Sprint 19

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TrackMixerView)
};

} // namespace FastDAW
