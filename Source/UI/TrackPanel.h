#pragma once

#include <JuceHeader.h>
#include "LoopCellsPanel.h"
#include "TrackMixerView.h"
#include "PluginWindow.h" // SPRINT 44 FIX

namespace FastDAW {

class AudioEngine;

/**
 * TrackPanel - Vue Track verticale complète (Sprint 16)
 *
 * Layout vertical:
 * ┌─────────────────┐
 * │  TRACK STRIP    │ <- Nom + Mute/Solo/Arm buttons
 * ├─────────────────┤
 * │  LOOPS (4)      │ <- LoopCellsPanel
 * │  Cell 1-4       │
 * ├─────────────────┤
 * │  MIDI Placeholder│ <- Sprint futur
 * ├─────────────────┤
 * │  MIXER (fader)  │ <- TrackMixerView
 * └─────────────────┘
 */
class TrackPanel : public juce::Component, private juce::Timer {
public:
    TrackPanel(AudioEngine* engine, int trackIndex);
    ~TrackPanel() override = default;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& event) override;

    // Timer 60 FPS pour updates
    void timerCallback() override;

    int getTrackIndex() const { return trackIdx; }

    // Sprint 15: Solo exclusivity
    void setSoloed(bool soloed);

    // SPRINT 44 FIX: Public Update Method for Child Components
    void updatePluginName();

private:
    AudioEngine* audioEngine;
    int trackIdx;

    // === TRACK STRIP (plugin name only, MSR buttons moved to TrackMixerView) ===
    juce::Label pluginNameLabel;

    // === LOOP CELLS ===
    std::unique_ptr<LoopCellsPanel> loopCellsPanel;

    // === MIDI Placeholder (Sprint futur) ===
    juce::Label midiPlaceholder;

    // === MIXER ===
    std::unique_ptr<TrackMixerView> mixerView;
    
    // SPRINT 44 FIX: Instrument Window Management
    std::unique_ptr<PluginWindow> instrumentWindow;

    // === Update ===
    // (moved to public)

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TrackPanel)
};

} // namespace FastDAW
