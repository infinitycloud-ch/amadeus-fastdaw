#pragma once

#include <JuceHeader.h>

namespace FastDAW
{
    /**
     * Theme - Multi-theme system for FastDAW
     *
     * Sprint 5: Two themes
     * - ThemeDark (Neon/Cyberpunk): Orange accents, dark backgrounds, gradients
     * - ThemeA4 (Classic): Warm beige, neumorphic, partition-inspired
     *
     * Usage:
     *   Theme::setCurrentTheme(Theme::ThemeType::ThemeDark);
     *   Colour bg = Theme::getBackgroundDark();
     */
    class Theme
    {
    public:
        enum class ThemeType
        {
            ThemeDark,    // Neon/Cyberpunk (orange, cyan, dark)
            ThemeA4       // Classic (beige, wood, neumorphic)
        };

        // Theme selection
        static void setCurrentTheme(ThemeType type);
        static ThemeType getCurrentTheme();

        // ========== DYNAMIC COLOR GETTERS ==========
        // Return colors based on current theme

        // Backgrounds
        static juce::Colour getBackgroundDark();
        static juce::Colour getBackgroundMedium();
        static juce::Colour getBackgroundLight();

        // Text
        static juce::Colour getTextColor();
        static juce::Colour getTextColorDim();

        // Accents
        static juce::Colour getAccentPrimary();    // Main accent (orange or brass)
        static juce::Colour getAccentSecondary();  // Secondary (cyan or wood)

        // Buttons state
        static juce::Colour getMuteColor();
        static juce::Colour getSoloColor();
        static juce::Colour getArmColor();

        // FX Slots
        static juce::Colour getFXEmptyColor();
        static juce::Colour getFXActiveColor();
        static juce::Colour getFXBypassColor();

        // VU Meter
        static juce::Colour getVUGreen();
        static juce::Colour getVUYellow();
        static juce::Colour getVURed();

        // Borders
        static juce::Colour getBorderColor();

        // ========== LAYOUT CONSTANTS (theme-independent) ==========

        // MixerView
        static constexpr int trackWidth = 200;
        static constexpr int trackMinWidth = 180;
        static constexpr int trackMaxWidth = 250;
        static constexpr int mixerScrollBarHeight = 20;

        // TrackView sections
        static constexpr int headerHeight = 50;
        static constexpr int inputSectionHeight = 30;
        static constexpr int meteringHeight = 150;
        static constexpr int volumeFaderHeight = 200;
        static constexpr int buttonSectionHeight = 50;
        static constexpr int fxChainHeight = 180;  // 4 slots x 45px

        // Sub-components
        static constexpr int vuMeterWidth = 20;
        static constexpr int panKnobSize = 50;
        static constexpr int fxSlotSize = 40;
        static constexpr int fxSlotSpacing = 5;

        // Spacing
        static constexpr int margin = 5;
        static constexpr int padding = 10;
        static constexpr int buttonHeight = 30;

        // Fonts (+2pt for better readability)
        static constexpr float fontSizeLarge = 18.0f;
        static constexpr float fontSizeMedium = 16.0f;
        static constexpr float fontSizeSmall = 14.0f;

        // VU Meter thresholds (dBFS)
        static constexpr float vuGreenThreshold = -18.0f;
        static constexpr float vuYellowThreshold = -6.0f;
        static constexpr float vuDecayRate = 20.0f;  // dB/sec

        // Sprint 9: Piano Roll / Staff notation
        static constexpr int staffLineSpacing = 14;      // Pixels between staff lines (INCREASED from 10 for better visibility)
        static constexpr int staffLinesPerStaff = 5;     // 5 lines per staff
        static constexpr int spaceBetweenStaves = 40;    // Treble to bass gap (INCREASED from 30)
        static constexpr int pixelsPerBeat = 60;         // Base horizontal spacing
        static constexpr float minZoom = 0.5f;           // Minimum zoom factor
        static constexpr float maxZoom = 4.0f;           // Maximum zoom factor

        // Sprint 9: Piano Roll colors
        static juce::Colour getStaffLineColor();
        static juce::Colour getClefColor();
        static juce::Colour getMeasureLineColor();
        static juce::Colour getPianoRollBackground();
        static juce::Colour getOverlayTrackColor(int trackIndex);  // 0-3

        // ========== SPRINT 16: LOOP CELLS COLORS ==========

        // Loop Cell state colors (theme-independent for clear state differentiation)
        struct LoopCellColors
        {
            static const juce::Colour Stopped;    // Dark gray #2A2A2A
            static const juce::Colour Armed;      // Red #FF4444
            static const juce::Colour Recording;  // Bright red #FF0000
            static const juce::Colour Playing;    // Orange #FF8800
            static const juce::Colour Waiting;    // Dim orange #AA5500
        };

    private:
        static ThemeType currentTheme;

        // ========== THEME PALETTES ==========

        struct ThemeDarkPalette
        {
            // Neon/Cyberpunk style
            static const juce::Colour backgroundDark;      // #0a0a0a (deep black)
            static const juce::Colour backgroundMedium;    // #1a1a1a
            static const juce::Colour backgroundLight;     // #2a2a2a

            static const juce::Colour textColor;           // #e0e0e0 (bright white)
            static const juce::Colour textColorDim;        // #808080

            static const juce::Colour accentOrange;        // #ff6600 (neon orange)
            static const juce::Colour accentCyan;          // #00ffff (neon cyan)

            static const juce::Colour mutedOrange;         // #ff6600
            static const juce::Colour soloYellow;          // #ffcc00
            static const juce::Colour armRed;              // #ff3333

            static const juce::Colour fxEmpty;             // #3a3a3a (dark gray)
            static const juce::Colour fxActive;            // #ff6600 (orange)
            static const juce::Colour fxBypass;            // #aa4400 (dim orange)

            static const juce::Colour vuGreen;             // #00ff00
            static const juce::Colour vuYellow;            // #ffff00
            static const juce::Colour vuRed;               // #ff0000

            static const juce::Colour borderColor;         // #404040
        };

        struct ThemeA4Palette
        {
            // Classic/Neumorphic style (warm, partition-inspired)
            static const juce::Colour backgroundWarm;      // #f5f5dc (beige)
            static const juce::Colour backgroundPaper;     // #ffffff (white paper)
            static const juce::Colour backgroundWood;      // #d2b48c (tan/wood)

            static const juce::Colour textColor;           // #2f2f2f (dark gray)
            static const juce::Colour textColorDim;        // #888888

            static const juce::Colour accentBrass;         // #b5a642 (brass)
            static const juce::Colour accentWood;          // #8b4513 (saddle brown)

            static const juce::Colour mutedBrown;          // #8b4513
            static const juce::Colour soloGold;            // #daa520 (goldenrod)
            static const juce::Colour armRed;              // #cd5c5c (indian red)

            static const juce::Colour fxEmpty;             // #e0e0e0 (light gray)
            static const juce::Colour fxActive;            // #b5a642 (brass)
            static const juce::Colour fxBypass;            // #c4b454 (pale brass)

            static const juce::Colour vuGreen;             // #228b22 (forest green)
            static const juce::Colour vuYellow;            // #ffd700 (gold)
            static const juce::Colour vuRed;               // #cd5c5c (indian red)

            static const juce::Colour borderColor;         // #a0a0a0
        };
    };
}
