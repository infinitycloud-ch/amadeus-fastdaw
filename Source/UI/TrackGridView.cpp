#include "TrackGridView.h"
#include "AudioEngine/AudioEngine.h"

namespace FastDAW
{
    TrackGridView::TrackGridView(AudioEngine* engine)
        : audioEngine(engine)
    {
        // Sprint 16: Create 6 track panels (new constructor: engine, index)
        for (int i = 0; i < 6; ++i)
        {
            auto panel = std::make_unique<TrackPanel>(engine, i);

            // Sprint 16: TrackPanel now handles callbacks internally
            // No external callbacks needed - TrackPanel directly calls audioEngine

            addAndMakeVisible(panel.get());
            trackPanels.push_back(std::move(panel));
        }

        DBG("TrackGridView created with " + juce::String(trackPanels.size()) + " tracks");
    }

    void TrackGridView::paint(juce::Graphics& g)
    {
        // Background
        g.fillAll(Theme::getBackgroundDark());
    }

    void TrackGridView::resized()
    {
        auto bounds = getLocalBounds().reduced(4);

        // Calculate width per track (equal distribution)
        int numTracks = static_cast<int>(trackPanels.size());
        if (numTracks == 0)
            return;

        int trackWidth = bounds.getWidth() / numTracks;

        // CRITICAL FIX: Ensure minimum height for track visibility
        // Each track needs at least 450px to show all components (flexible layout)
        const int minTrackHeight = 450;
        int trackHeight = juce::jmax(minTrackHeight, bounds.getHeight());

        // Layout tracks horizontally with guaranteed height
        for (auto& panel : trackPanels)
        {
            auto trackBounds = bounds.removeFromLeft(trackWidth).reduced(2);
            trackBounds = trackBounds.withHeight(trackHeight);
            panel->setBounds(trackBounds);
        }
    }

    // ========== TRACK ACCESS ==========

    TrackPanel* TrackGridView::getTrackPanel(int index)
    {
        if (index >= 0 && index < static_cast<int>(trackPanels.size()))
            return trackPanels[index].get();
        return nullptr;
    }

    // ========== CALLBACKS ==========

    void TrackGridView::onTrackMuteChanged(int trackIndex, bool muted)
    {
        DBG("TrackGridView: Track " + juce::String(trackIndex) + " mute = " + (muted ? "ON" : "OFF"));

        if (audioEngine)
            audioEngine->setTrackMute(trackIndex, muted);
    }

    void TrackGridView::onTrackSoloChanged(int trackIndex, bool soloed)
    {
        DBG("TrackGridView: Track " + juce::String(trackIndex) + " solo = " + (soloed ? "ON" : "OFF"));

        // Implement solo exclusivity (only one track solo at a time)
        if (soloed)
        {
            handleSoloChanged(trackIndex, soloed);
        }

        if (audioEngine)
            audioEngine->setTrackSoloSafe(trackIndex, soloed);  // B20: Safe wrapper (no crash)
    }

    void TrackGridView::onTrackArmChanged(int trackIndex, bool armed)
    {
        DBG("TrackGridView: Track " + juce::String(trackIndex) + " arm = " + (armed ? "ON" : "OFF"));

        if (audioEngine)
            audioEngine->setTrackRecord(trackIndex, armed);
    }

    void TrackGridView::onTrackVolumeChanged(int trackIndex, float volume)
    {
        DBG("TrackGridView: Track " + juce::String(trackIndex) + " volume = " + juce::String(volume, 3));

        if (audioEngine)
            audioEngine->setTrackVolume(trackIndex, volume);
    }

    // ========== SOLO EXCLUSIVITY ==========

    void TrackGridView::handleSoloChanged(int trackIndex, bool soloed)
    {
        if (!soloed)
            return;  // Only act when solo is activated

        // Sprint 15: Solo exclusivity (deactivate solo on all other tracks)
        for (int i = 0; i < static_cast<int>(trackPanels.size()); ++i)
        {
            if (i != trackIndex && trackPanels[i])
            {
                trackPanels[i]->setSoloed(false);
            }
        }

        DBG("TrackGridView: Solo exclusive on track " + juce::String(trackIndex));
    }
}
