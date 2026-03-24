// ============================================================================
// SPRINT 16: LEGACY MIXERVIEW DISABLED
// This component has been replaced by TrackGridView (Sprint 16)
// ============================================================================
#warning "Legacy MixerView disabled (Sprint 5) – replaced by TrackGridView"

#if 0  // Sprint 16: Entire file disabled

#include "MixerView.h"
#include "TrackGridView.h"
#include "AudioEngine/Track.h"

namespace FastDAW
{
    MixerView::MixerView(AudioEngine* engine)
        : audioEngine(engine)  // Sprint 15: Store for Loop Cells
        , horizontalScrollBar(false)  // horizontal = false means horizontal scrollbar
        , selectedTrackIndex(-1)  // Sprint 6: No track selected by default
    {
        // Setup viewport
        viewport.setViewedComponent(&tracksContainer, false);  // false = we manage lifetime
        viewport.setScrollBarsShown(false, false);  // Hide default scrollbars
        addAndMakeVisible(viewport);

        // Setup horizontal scrollbar
        horizontalScrollBar.addListener(this);
        horizontalScrollBar.setAutoHide(false);
        addAndMakeVisible(horizontalScrollBar);

        DBG("MixerView created");
    }

    MixerView::~MixerView()
    {
        horizontalScrollBar.removeListener(this);
        clearTracks();
    }

    void MixerView::addTrack(const juce::String& name, Track* audioTrack)
    {
        if (tracks.size() >= maxTracks)
        {
            DBG("MixerView: Cannot add track, max " + juce::String(maxTracks) + " reached");
            return;
        }

        // Create new TrackGridView
        auto trackView = std::make_unique<TrackGridView>(name, static_cast<int>(tracks.size()), audioTrack, audioEngine);  // Sprint 15: Pass AudioEngine

        // Setup solo callback
        trackView->onSoloChanged = [this](int trackIndex, bool soloed) {
            handleSoloStateChanged(trackIndex, soloed);
        };

        // Sprint 6: Setup selection callback
        trackView->onTrackSelected = [this](int trackIndex) {
            handleTrackSelection(trackIndex);
        };

        // Add to container
        tracksContainer.addAndMakeVisible(trackView.get());
        tracks.push_back(std::move(trackView));

        DBG("MixerView: Added track '" + name + "' (total: " + juce::String(tracks.size()) + ")");

        // Update layout
        updateTracksContainerSize();
        layoutTracks();
        resized();
    }

    void MixerView::removeTrack(int index)
    {
        if (index < 0 || index >= static_cast<int>(tracks.size()))
            return;

        tracks.erase(tracks.begin() + index);
        DBG("MixerView: Removed track " + juce::String(index));

        updateTracksContainerSize();
        layoutTracks();
        resized();
    }

    void MixerView::clearTracks()
    {
        tracks.clear();
        DBG("MixerView: All tracks cleared");

        updateTracksContainerSize();
        resized();
    }

    TrackGridView* MixerView::getTrack(int index)
    {
        if (index >= 0 && index < static_cast<int>(tracks.size()))
            return tracks[index].get();
        return nullptr;
    }

    int MixerView::getNumTracks() const
    {
        return static_cast<int>(tracks.size());
    }

    void MixerView::handleSoloStateChanged(int trackIndex, bool soloed)
    {
        if (!soloed)
            return;  // Only act when solo is activated

        // Deactivate solo on all other tracks (exclusivity)
        for (int i = 0; i < static_cast<int>(tracks.size()); ++i)
        {
            if (i != trackIndex && tracks[i])
            {
                tracks[i]->setSoloState(false);
            }
        }

        DBG("MixerView: Solo exclusive on track " + juce::String(trackIndex));
    }

    void MixerView::handleTrackSelection(int trackIndex)
    {
        // Sprint 6: Track selection exclusivity (only one track selected at a time)
        if (trackIndex < 0 || trackIndex >= static_cast<int>(tracks.size()))
            return;

        // Deselect all other tracks
        for (int i = 0; i < static_cast<int>(tracks.size()); ++i)
        {
            if (tracks[i])
            {
                tracks[i]->setSelected(i == trackIndex);
            }
        }

        selectedTrackIndex = trackIndex;
        DBG("MixerView: Track " + juce::String(trackIndex) + " selected");
    }

    int MixerView::getSelectedTrackIndex() const
    {
        return selectedTrackIndex;
    }

    void MixerView::paint(juce::Graphics& g)
    {
        g.fillAll(Theme::getBackgroundDark());

        // Optional: draw border
        g.setColour(Theme::getBorderColor());
        g.drawRect(getLocalBounds(), 1);
    }

    void MixerView::resized()
    {
        auto bounds = getLocalBounds();

        // Reserve space for horizontal scrollbar at bottom
        auto scrollBarBounds = bounds.removeFromBottom(Theme::mixerScrollBarHeight);
        horizontalScrollBar.setBounds(scrollBarBounds);

        // Viewport takes remaining space
        viewport.setBounds(bounds);

        // Update scrollbar range
        int totalWidth = static_cast<int>(tracks.size()) * Theme::trackWidth;
        int viewportWidth = viewport.getMaximumVisibleWidth();

        if (totalWidth > viewportWidth)
        {
            horizontalScrollBar.setRangeLimits(0.0, totalWidth);
            horizontalScrollBar.setCurrentRange(0.0, viewportWidth);
            horizontalScrollBar.setVisible(true);
        }
        else
        {
            horizontalScrollBar.setVisible(false);
        }
    }

    void MixerView::scrollBarMoved(juce::ScrollBar* scrollBarThatHasMoved, double newRangeStart)
    {
        if (scrollBarThatHasMoved == &horizontalScrollBar)
        {
            viewport.setViewPosition(static_cast<int>(newRangeStart), viewport.getViewPositionY());
        }
    }

    void MixerView::updateTracksContainerSize()
    {
        int totalWidth = static_cast<int>(tracks.size()) * Theme::trackWidth;
        int height = viewport.getHeight();

        tracksContainer.setSize(totalWidth, height);
    }

    void MixerView::layoutTracks()
    {
        int x = 0;
        int trackHeight = tracksContainer.getHeight();

        for (auto& track : tracks)
        {
            track->setBounds(x, 0, Theme::trackWidth, trackHeight);
            x += Theme::trackWidth;
        }
    }
}

#endif  // Sprint 16: End of disabled legacy MixerView
