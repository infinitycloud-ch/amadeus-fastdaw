#pragma once

#include <JuceHeader.h>
#include "Theme.h"
#include "PianoRollStaffRenderer.h"

namespace FastDAW
{
    /**
     * GridRenderer - Quantization grid overlay for Piano Roll
     *
     * Sprint 12:
     * - Displays vertical lines for quantization divisions (Q4, Q8, Q16, Q32)
     * - Supports triplet mode (3 subdivisions per beat)
     * - Synchronized with Piano Roll window
     * - Transparent overlay (drawn behind notes, above staff)
     *
     * Sprint 14 Pro:
     * - Major/minor line distinction (thickness + alpha)
     * - Downbeat highlight (measure-1 stronger)
     * - Adaptive density with zoom (auto-hide dense grids)
     * - Triplet pattern distinctive (alternating alpha)
     */
    class GridRenderer : public juce::Component
    {
    public:
        GridRenderer(PianoRollStaffRenderer* staffRenderer);
        ~GridRenderer() override = default;

        // Grid division settings
        enum class GridDivision
        {
            Off,    // No grid
            Q4,     // Quarter notes (1 beat)
            Q8,     // Eighth notes (0.5 beat)
            Q16,    // Sixteenth notes (0.25 beat)
            Q32     // Thirty-second notes (0.125 beat)
        };

        // Component overrides
        void paint(juce::Graphics& g) override;

        // Grid settings (from backend)
        void setGridDivision(GridDivision division);
        void setTripletMode(bool enabled);

        GridDivision getGridDivision() const { return currentDivision; }
        bool isTripletMode() const { return tripletMode; }

        // Window synchronization
        void setWindowBeatStart(double beat);
        void setWindowBeatEnd(double beat);

        // Sprint 14: Zoom level for adaptive density
        void setZoomLevel(float zoom);
        void setBackgroundColor(juce::Colour color);
        void setShowDebugWindowBounds(bool shouldShow) { showDebugWindowBounds = shouldShow; repaint(); }
        void setShowTrack2Grid(bool show); // SPRINT 41: Dynamic Grid
        void setShowTrack3Grid(bool show); // SPRINT 41: Dynamic Grid

        // SPRINT 48: Background Image & Transparency
        void setBackgroundImage(const juce::Image& image);
        void clearBackgroundImage();
        bool hasBackgroundImage() const { return backgroundImage.isValid(); }
        void setBackgroundOpacity(float opacity);  // 0.0 = transparent, 1.0 = opaque
        float getBackgroundOpacity() const { return backgroundOpacity; }

        // SPRINT 48C: Background Image Zoom (preserve aspect ratio)
        void setBackgroundImageZoom(float zoom);  // 1.0 = fit, 2.0 = 200%, etc.
        float getBackgroundImageZoom() const { return backgroundImageZoom; }

        // SPRINT 48D: Background Image Brightness & Contrast
        void setBackgroundBrightness(float brightness);  // 0.0 = dark, 1.0 = normal, 2.0 = bright
        void setBackgroundContrast(float contrast);      // 0.0 = flat, 1.0 = normal, 2.0 = high
        float getBackgroundBrightness() const { return backgroundBrightness; }
        float getBackgroundContrast() const { return backgroundContrast; }

    private:
        PianoRollStaffRenderer* staffRenderer;
        GridDivision currentDivision;
        bool tripletMode;
        
        double windowBeatStart;
        double windowBeatEnd;
        float zoomLevel;
        
        juce::Colour customBackgroundColor;
        bool useCustomBackground;
        bool showDebugWindowBounds = false;
        
        bool showTrack2Grid;
        bool showTrack3Grid;

        // SPRINT 48: Background Image & Transparency
        juce::Image backgroundImage;
        float backgroundOpacity = 1.0f;  // Default: fully opaque
        float backgroundImageZoom = 1.0f; // SPRINT 48C: 1.0 = fit, 2.0 = 200%, etc.
        float backgroundBrightness = 1.0f; // SPRINT 48D: 0.0 = dark, 1.0 = normal, 2.0 = bright
        float backgroundContrast = 1.0f;   // SPRINT 48D: 0.0 = flat, 1.0 = normal, 2.0 = high

        // Helper to apply brightness/contrast to image
        juce::Image applyBrightnessContrast(const juce::Image& src, float brightness, float contrast) const;

        void drawGridLines(juce::Graphics& g);
        void drawMeasureBars(juce::Graphics& g);
        
        enum class LineType { Downbeat, Major, Beat, Minor };
        LineType getLineType(double beat, double interval) const;
        float getLineThickness(LineType type) const;
        float getLineAlpha(LineType type) const;
        double getGridInterval() const;
        
        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GridRenderer)
    };
}
