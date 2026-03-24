#pragma once

#include <JuceHeader.h>
#include "Theme.h"

namespace FastDAW
{
    /**
     * LoopCellView - Single Loop Cell component
     *
     * Sprint 15: Loop Cells v1
     * - Displays cell index (1-4)
     * - Displays length (4b, 8b, 16b, 32b bars)
     * - Displays numeric counter (pre-roll "4 3 2 1" or position "x / N")
     * - Color states: Inactive, Armed, Recording, Playing, Waiting
     * - 60 FPS refresh for counter
     *
     * Sprint 16: Visual polish
     * - Hover effects, click flash, recording blink
     * - Alt+Click visual feedback
     * - Enhanced counter text with drop shadow
     *
     * Interaction:
     * - Click = trigger/stop (toggle)
     * - Alt+Click = arm record
     * - Right-Click = settings menu (length, quantization)
     *
     * Layout:
     * ┌─────────────────┐
     * │ Cell 1    [4b]  │  ← Index + Length
     * │                 │
     * │    3 / 8        │  ← Counter (large font)
     * │                 │
     * └─────────────────┘
     */
    class LoopCellView : public juce::Component
    {
    public:
        // ========== ENUMS ==========

        enum class State
        {
            Stopped,   // Inactive, gray
            Armed,     // Armed for record, red
            Recording, // Recording first pass, red blinking
            Playing,   // Playing loop, orange
            Waiting    // Scheduled to start, orange dim
        };

        enum class LoopLength
        {
            Bars4 = 4,
            Bars8 = 8,
            Bars16 = 16,
            Bars32 = 32
        };

        enum class Quantization
        {
            Q16 = 16,   // 1/16 (default)
            Q32 = 32,   // 1/32
            Q64 = 64,   // 1/64
            Q128 = 128  // 1/128
        };

        // ========== CONSTRUCTOR ==========

        LoopCellView(int cellIndex);
        ~LoopCellView() override = default;

        // ========== COMPONENT OVERRIDES ==========

        void paint(juce::Graphics& g) override;
        void resized() override;
        void mouseDown(const juce::MouseEvent& e) override;
        void mouseUp(const juce::MouseEvent& e) override;
        void mouseEnter(const juce::MouseEvent& e) override;  // Sprint 16: Hover effect
        void mouseExit(const juce::MouseEvent& e) override;   // Sprint 16: Hover effect

        // ========== STATE MANAGEMENT ==========

        void setState(State newState);
        State getState() const { return state; }

        // ========== POSITION UPDATE (60 FPS) ==========

        // For pre-roll countdown: setCountdown(4), setCountdown(3), ...
        void setCountdown(int count);

        // For playing/recording: setPosition(currentBar, totalBars, beatPos)
        // beatPos: 0.0-1.0 position within current bar (for clock needle)
        void setPosition(int currentBar, int totalBars, float beatPos = 0.0f);

        // ========== SETTINGS ==========

        void setLoopLength(LoopLength length);
        LoopLength getLoopLength() const { return loopLength; }

        void setQuantization(Quantization quant);
        Quantization getQuantization() const { return quantization; }

        // ========== CALLBACKS ==========

        std::function<void(int cellIndex)> onTrigger;           // Click to trigger/stop
        std::function<void(int cellIndex)> onArmRecord;         // Alt+Click to arm
        std::function<void(int cellIndex, LoopLength)> onLengthChanged;
        std::function<void(int cellIndex, Quantization)> onQuantizationChanged;
        std::function<void(int cellIndex)> onExportMidi;        // Sprint F-bis: Export MIDI
        std::function<void(int cellIndex)> onClear;             // Clear recorded content
        std::function<void(int cellIndex, int sceneTag)> onSceneTagChanged;  // Sprint H: Scene Tags

        // Sprint F-bis: Track if this cell has recorded content
        void setHasContent(bool hasContent) { hasRecordedContent = hasContent; repaint(); }
        bool getHasContent() const { return hasRecordedContent; }

        // Sprint H: Scene Tags (0 = no scene, 1-8 = scene number)
        void setSceneTag(int tag) { sceneTag = juce::jlimit(0, 8, tag); repaint(); }
        int getSceneTag() const { return sceneTag; }

    private:
        // ========== RENDERING HELPERS ==========

        void drawBackground(juce::Graphics& g);
        void drawClockCircle(juce::Graphics& g); // Clock-style position indicator

        juce::Colour getStateColor() const;
        juce::String getCounterText() const;
        juce::String getLengthText() const;

        void showSettingsMenu();

        // ========== STATE ==========

        int cellIndex;          // 1-4
        State state;
        LoopLength loopLength;
        Quantization quantization;

        // Counter display
        bool isCountdown;       // true = pre-roll countdown, false = bar position
        int countdownValue;     // 4, 3, 2, 1
        int currentBar;         // 1-based (1..totalBars)
        int totalBars;          // 4, 8, 16, or 32
        float beatPosition;     // 0.0-1.0 position within current bar (for clock needle)

        // UI state (Sprint 16: Visual polish)
        bool isPressed;
        bool isHovered;         // Sprint 16: Hover effect
        bool flashActive;       // Sprint 16: Click flash feedback
        bool altKeyHeld;        // Sprint 16: Alt+Click visual feedback
        juce::int64 lastClickTime; // Sprint 16: Debounce protection
        bool hasRecordedContent = false; // Sprint F-bis: Track if has MIDI content
        int sceneTag = 0;  // Sprint H: Scene tag (0 = no scene, 1-8 = scene number)

        // Sprint 16: Flash animation
        void startFlash();

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LoopCellView)
    };
}
