#pragma once

#include <JuceHeader.h>

namespace FastDAW
{
    /**
     * ThemeManager - Modern token-based theme system
     *
     * Sprint UI-CP-01: Cyberpunk 2077 + Paper themes
     * - All colors accessed via ColorToken enum
     * - Two palettes: Paper (light, clean) and Cyberpunk (dark, yellow dominant)
     * - No hard-coded colors in components
     *
     * Sprint 52: Angular Cyberpunk Button Style
     * - Custom LookAndFeel for SHARP/ANGULAR buttons (no rounded corners)
     * - Cyberpunk 2077 aesthetic: hard edges, neon borders
     */

    // Theme identifiers
    enum class ThemeId
    {
        Paper,       // Light, clean, professional
        Cyberpunk    // Dark, yellow/cyan accents, Cyberpunk 2077 inspired
    };

    // Color tokens for all UI elements
    enum class ColorToken
    {
        WindowBackground,
        PanelBackground,
        PanelBorder,
        TextPrimary,
        TextSecondary,
        AccentPrimary,
        AccentSecondary,
        Warning,
        Record,
        MeterGreen,
        MeterYellow,
        MeterRed,
        LoopCellActive,
        LoopCellIdle,
        FaderTrack,
        FaderThumb,
        PianoRollBackground,
        PianoRollGridLine,
        PianoRollNote,
        PianoRollNoteBright,
        ButtonNormal,
        ButtonHover,
        ButtonActive,

        // Total count (must be last)
        Count
    };

    // Theme palette structure
    struct ThemePalette
    {
        juce::Colour colors[static_cast<int>(ColorToken::Count)];
    };

    /**
     * CyberpunkLookAndFeel - Custom LookAndFeel for ANGULAR buttons
     *
     * Sprint 52: Sharp/Angular corners (no rounded edges)
     * - Cyberpunk 2077 aesthetic
     * - Hard edges, neon borders
     * - Perfect rectangles with optional cut corners
     */
    class CyberpunkLookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        CyberpunkLookAndFeel();
        ~CyberpunkLookAndFeel() override = default;

        // Override button drawing for ANGULAR style
        void drawButtonBackground(juce::Graphics& g,
                                  juce::Button& button,
                                  const juce::Colour& backgroundColour,
                                  bool isMouseOverButton,
                                  bool isButtonDown) override;

        void drawButtonText(juce::Graphics& g,
                           juce::TextButton& button,
                           bool isMouseOverButton,
                           bool isButtonDown) override;

        // Override ComboBox for angular style
        void drawComboBox(juce::Graphics& g,
                         int width, int height,
                         bool isButtonDown,
                         int buttonX, int buttonY, int buttonW, int buttonH,
                         juce::ComboBox& box) override;

    private:
        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CyberpunkLookAndFeel)
    };

    /**
     * ThemeManager - Manages theme switching and color tokens
     */
    class ThemeManager
    {
    public:
        // Initialization
        static void initialise();

        // Theme selection
        static void setTheme(ThemeId theme);
        static ThemeId getTheme();

        // Color access
        static juce::Colour getColor(ColorToken token);

        // Sprint 52: Get global LookAndFeel
        static juce::LookAndFeel* getLookAndFeel();

    private:
        static ThemeId currentTheme;
        static ThemePalette paperPalette;
        static ThemePalette cyberpunkPalette;
        static std::unique_ptr<CyberpunkLookAndFeel> lookAndFeel;

        static void initialisePaperPalette();
        static void initialiseCyberpunkPalette();

        ThemeManager() = delete;  // Static class
    };

} // namespace FastDAW
