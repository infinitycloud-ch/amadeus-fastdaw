#include "GridRenderer.h"

namespace FastDAW
{
    GridRenderer::GridRenderer(PianoRollStaffRenderer* staff)
        : staffRenderer(staff)
        , currentDivision(GridDivision::Off)
        , tripletMode(false)
        , windowBeatStart(0.0)
        , windowBeatEnd(16.0)
        , zoomLevel(1.0f)  // Sprint 14: Default zoom
        , customBackgroundColor(juce::Colours::black)
        , useCustomBackground(false)
        , showTrack2Grid(true)
        , showTrack3Grid(true)
    {
        setInterceptsMouseClicks(false, false); // Transparent to mouse events

        // SPRINT 48B: Make component non-opaque to allow true window transparency
        setOpaque(false);
    }

    void GridRenderer::paint(juce::Graphics& g)
    {
        // SPRINT 48B: TRUE WINDOW TRANSPARENCY
        // When opacity is 0, don't draw anything - let the macOS desktop show through
        // This requires the window and parent components to also be transparent

        if (backgroundOpacity <= 0.01f && !backgroundImage.isValid())
        {
            // FULLY TRANSPARENT: Don't draw any background at all
            // The desktop will show through if the window is properly configured
            // (falls through to draw measure bars and grid lines only)
        }
        else if (backgroundImage.isValid())
        {
            // SPRINT 48C: Background Image with zoom and aspect ratio preservation
            // SPRINT 48D: Apply brightness/contrast adjustments
            g.setOpacity(backgroundOpacity);

            // Apply brightness/contrast if needed
            juce::Image imageToDraw = applyBrightnessContrast(backgroundImage, backgroundBrightness, backgroundContrast);

            // Calculate scaled image dimensions maintaining aspect ratio
            float imgWidth = static_cast<float>(imageToDraw.getWidth());
            float imgHeight = static_cast<float>(imageToDraw.getHeight());
            float compWidth = static_cast<float>(getWidth());
            float compHeight = static_cast<float>(getHeight());

            // First, calculate the "fit" size (so image fits entirely in component)
            float scaleToFit = std::min(compWidth / imgWidth, compHeight / imgHeight);

            // Apply user zoom on top of fit scale
            float finalScale = scaleToFit * backgroundImageZoom;

            // Calculate final image dimensions
            float scaledWidth = imgWidth * finalScale;
            float scaledHeight = imgHeight * finalScale;

            // Center the image in the component
            float x = (compWidth - scaledWidth) * 0.5f;
            float y = (compHeight - scaledHeight) * 0.5f;

            // Draw the image with proper scaling and centering
            g.drawImage(imageToDraw,
                        x, y, scaledWidth, scaledHeight,  // Destination rect
                        0, 0, static_cast<int>(imgWidth), static_cast<int>(imgHeight));  // Source rect

            g.setOpacity(1.0f);  // Reset opacity for other drawing
        }
        else if (backgroundOpacity < 1.0f)
        {
            // SPRINT 48: Semi-transparent mode
            // Draw background color with reduced alpha for see-through effect
            juce::Colour bgColor = useCustomBackground ? customBackgroundColor : Theme::getPianoRollBackground();
            g.fillAll(bgColor.withAlpha(backgroundOpacity));
        }
        else
        {
            // 1. Background: Uniform Dark Matte (Cyberpunk style) OR Custom (MOZART papier ancien)
            if (useCustomBackground) {
                g.fillAll(customBackgroundColor);  // NEW: Custom background (papier ancien)
            } else {
                g.fillAll(Theme::getPianoRollBackground());  // Default: Cyberpunk dark
            }
        }

        // SPRINT 29: ALWAYS draw measure bars (even when grid is off)
        drawMeasureBars(g);

        // Draw grid lines only if grid is enabled
        if (currentDivision != GridDivision::Off)
        {
            drawGridLines(g);
        }

        // Sprint 20: Debug Window Bounds
        if (showDebugWindowBounds && staffRenderer)
        {
            g.setColour(juce::Colours::magenta.withAlpha(0.5f));
            
            // Start line (should be 0)
            int xStart = staffRenderer->getXAtBeat(windowBeatStart);
            g.drawVerticalLine(xStart, 0.0f, (float)getHeight());

            // End line (should be width)
            int xEnd = staffRenderer->getXAtBeat(windowBeatEnd);
            g.drawVerticalLine(xEnd, 0.0f, (float)getHeight());
            
            // Draw a diagonal cross to show it's debug mode
            g.drawLine(0.0f, 0.0f, (float)getWidth(), (float)getHeight(), 0.5f);
        }
    }

    void GridRenderer::drawMeasureBars(juce::Graphics& g)
    {
        // SPRINT 29: Barres de mesure style MuseScore (MEASURE BARS ONLY + Numbers)
        if (!staffRenderer)
            return;

        // Calculate measure positions (4/4 time signature = 4 beats per measure)
        const double beatsPerMeasure = 4.0;

        // Find first measure in window
        double firstMeasureBeat = std::floor(windowBeatStart / beatsPerMeasure) * beatsPerMeasure;
        double lastMeasureBeat = std::ceil(windowBeatEnd / beatsPerMeasure) * beatsPerMeasure;

        // Draw measure bars + numbers (MuseScore style)
        for (double beat = firstMeasureBeat; beat <= lastMeasureBeat; beat += beatsPerMeasure)
        {
            int x = staffRenderer->getXAtBeat(beat);

            if (x >= 0 && x < getWidth())
            {
                // SPRINT 34: Strict Staves-Only Bar Lines (No "lines sticking out")
                
                // TREBLE STAFF (F5=77 top, E4=64 bottom)
                float yTrebleTop = (float)staffRenderer->getNoteYPosition(77);
                float yTrebleBot = (float)staffRenderer->getNoteYPosition(64);
                
                // BASS STAFF (A3=57 top, G2=43 bottom)
                float yBassTop = (float)staffRenderer->getNoteYPosition(57);
                float yBassBot = (float)staffRenderer->getNoteYPosition(43);

                g.setColour(juce::Colour(0xFF666666).withAlpha(0.8f));
                
                // Draw Treble Segment
                g.drawLine(static_cast<float>(x), yTrebleTop,
                          static_cast<float>(x), yTrebleBot,
                          1.5f);

                // Draw Bass Segment
                g.drawLine(static_cast<float>(x), yBassTop,
                          static_cast<float>(x), yBassBot,
                          1.5f);

                // SPRINT 39: Extra Staves Measure Bars
                // Track 2
                if (showTrack2Grid) {
                    float yTr2Top = (float)staffRenderer->getNoteYPositionForTrack(77, 1); // F5
                    float yTr2Bot = (float)staffRenderer->getNoteYPositionForTrack(64, 1); // E4
                    g.drawLine(static_cast<float>(x), yTr2Top, static_cast<float>(x), yTr2Bot, 1.5f);
                }

                // Track 3
                if (showTrack3Grid) {
                    float yTr3Top = (float)staffRenderer->getNoteYPositionForTrack(77, 2);
                    float yTr3Bot = (float)staffRenderer->getNoteYPositionForTrack(64, 2);
                    g.drawLine(static_cast<float>(x), yTr3Top, static_cast<float>(x), yTr3Bot, 1.5f);
                }

                // Measure number slightly above Treble (REMOVED SPRINT 41: Cleaner look)
            }
        }
    }
    
    void GridRenderer::setShowTrack2Grid(bool show) {
        showTrack2Grid = show;
        repaint();
    }
    void GridRenderer::setShowTrack3Grid(bool show) {
        showTrack3Grid = show;
        repaint();
    }

    void GridRenderer::drawGridLines(juce::Graphics& g)
    {
        // SPRINT 31: CLEAN SHEET MUSIC LOOK
        // No vertical grid lines (user request: "enlever les barre verticale jaune")
        // We only draw the background color in paint().
        
        // Optional: We could draw discreet measure numbers at the top if needed, 
        // but for a "clean design", let's remove everything vertical.
        
        /*
        // Calculate measure positions (4/4 time signature = 4 beats per measure)
        const double beatsPerMeasure = 4.0;

        // Find first measure in window
        double firstMeasureBeat = std::floor(windowBeatStart / beatsPerMeasure) * beatsPerMeasure;
        double lastMeasureBeat = std::ceil(windowBeatEnd / beatsPerMeasure) * beatsPerMeasure;

        // Draw measure bars + numbers (MuseScore style)
        for (double beat = firstMeasureBeat; beat <= lastMeasureBeat; beat += beatsPerMeasure)
        {
            int x = staffRenderer->getXAtBeat(beat);

            if (x >= 0 && x < getWidth())
            {
                // Measure number above bar
                int measureNumber = static_cast<int>(beat / beatsPerMeasure) + 1;
                g.setColour(juce::Colour(0xFF999999));  // Light gray
                g.setFont(juce::FontOptions(12.0f));
                g.drawText(juce::String(measureNumber),
                          x + 5, 5, 40, 15,
                          juce::Justification::left);
            }
        }
        */
    }

    double GridRenderer::getGridInterval() const
    {
        // Base interval (in beats)
        double baseInterval = 0.0;

        switch (currentDivision)
        {
            case GridDivision::Off:
                return 0.0;

            case GridDivision::Q4:
                baseInterval = 1.0; // Quarter note = 1 beat
                break;

            case GridDivision::Q8:
                baseInterval = 0.5; // Eighth note = 0.5 beat
                break;

            case GridDivision::Q16:
                baseInterval = 0.25; // Sixteenth note = 0.25 beat
                break;

            case GridDivision::Q32:
                baseInterval = 0.125; // Thirty-second note = 0.125 beat
                break;
        }

        // Triplet mode: divide by 3 instead of 2
        if (tripletMode && baseInterval > 0.0)
        {
            // For triplets: 1 beat = 3 divisions
            // Q8 triplet = 1/3 beat per division
            baseInterval = baseInterval * (2.0 / 3.0);
        }

        return baseInterval;
    }

    void GridRenderer::setGridDivision(GridDivision division)
    {
        currentDivision = division;
        repaint();
    }

    void GridRenderer::setTripletMode(bool enabled)
    {
        tripletMode = enabled;
        repaint();
    }

    void GridRenderer::setWindowBeatStart(double beat)
    {
        windowBeatStart = beat;
        repaint();
    }

    void GridRenderer::setWindowBeatEnd(double beat)
    {
        windowBeatEnd = beat;
        repaint();
    }

    // ========== SPRINT 14: PRO FEATURES ==========

    void GridRenderer::setZoomLevel(float zoom)
    {
        zoomLevel = zoom;
        repaint();
    }

    void GridRenderer::setBackgroundColor(juce::Colour color)
    {
        customBackgroundColor = color;
        useCustomBackground = true;
        repaint();
    }

    // ========== SPRINT 48: BACKGROUND IMAGE & TRANSPARENCY ==========

    void GridRenderer::setBackgroundImage(const juce::Image& image)
    {
        backgroundImage = image;
        repaint();
        DBG("GridRenderer: Background image loaded (" + juce::String(image.getWidth()) + "x" + juce::String(image.getHeight()) + ")");
    }

    void GridRenderer::clearBackgroundImage()
    {
        backgroundImage = juce::Image();
        repaint();
        DBG("GridRenderer: Background image cleared");
    }

    void GridRenderer::setBackgroundOpacity(float opacity)
    {
        backgroundOpacity = juce::jlimit(0.0f, 1.0f, opacity);
        repaint();
    }

    void GridRenderer::setBackgroundImageZoom(float zoom)
    {
        backgroundImageZoom = juce::jlimit(0.1f, 5.0f, zoom);  // 10% to 500%
        repaint();
        DBG("GridRenderer: Background image zoom set to " + juce::String(backgroundImageZoom * 100.0f, 0) + "%");
    }

    // ========== SPRINT 48D: BRIGHTNESS & CONTRAST ==========

    void GridRenderer::setBackgroundBrightness(float brightness)
    {
        backgroundBrightness = juce::jlimit(0.0f, 2.0f, brightness);  // 0 = dark, 1 = normal, 2 = bright
        repaint();
    }

    void GridRenderer::setBackgroundContrast(float contrast)
    {
        backgroundContrast = juce::jlimit(0.0f, 2.0f, contrast);  // 0 = flat, 1 = normal, 2 = high
        repaint();
    }

    juce::Image GridRenderer::applyBrightnessContrast(const juce::Image& src, float brightness, float contrast) const
    {
        if (!src.isValid())
            return src;

        // If both are at default (1.0), return original
        if (std::abs(brightness - 1.0f) < 0.01f && std::abs(contrast - 1.0f) < 0.01f)
            return src;

        juce::Image result = src.createCopy();
        juce::Image::BitmapData data(result, juce::Image::BitmapData::readWrite);

        for (int y = 0; y < data.height; ++y)
        {
            for (int x = 0; x < data.width; ++x)
            {
                juce::Colour pixel = data.getPixelColour(x, y);

                // Apply brightness and contrast
                float r = pixel.getFloatRed();
                float g = pixel.getFloatGreen();
                float b = pixel.getFloatBlue();

                // Brightness: multiply by factor
                r *= brightness;
                g *= brightness;
                b *= brightness;

                // Contrast: adjust around midpoint (0.5)
                r = (r - 0.5f) * contrast + 0.5f;
                g = (g - 0.5f) * contrast + 0.5f;
                b = (b - 0.5f) * contrast + 0.5f;

                // Clamp to valid range
                r = juce::jlimit(0.0f, 1.0f, r);
                g = juce::jlimit(0.0f, 1.0f, g);
                b = juce::jlimit(0.0f, 1.0f, b);

                data.setPixelColour(x, y, juce::Colour::fromFloatRGBA(r, g, b, pixel.getFloatAlpha()));
            }
        }

        return result;
    }

    GridRenderer::LineType GridRenderer::getLineType(double beat, double interval) const
    {
        // Check if downbeat (beat 0 or multiple of 4 beats in 4/4 time)
        constexpr double epsilon = 0.001;

        // Downbeat: beat 0 (measure 1)
        if (std::abs(beat) < epsilon)
        {
            return LineType::Downbeat;
        }

        // Major: measure boundaries (every 4 beats in 4/4)
        if (std::abs(std::fmod(beat, 4.0)) < epsilon)
        {
            return LineType::Major;
        }

        // Beat: quarter note boundaries
        if (std::abs(std::fmod(beat, 1.0)) < epsilon)
        {
            return LineType::Beat;
        }

        // Minor: subdivisions (eighth, sixteenth, thirty-second notes)
        return LineType::Minor;
    }

    float GridRenderer::getLineThickness(LineType type) const
    {
        switch (type)
        {
            case LineType::Downbeat:
                return 2.5f;  // Strongest (was 3.0)

            case LineType::Major:
                return 2.0f;  // Strong (was 2.0)

            case LineType::Beat:
                return 1.0f;  // Medium (was 1.5)

            case LineType::Minor:
                return 0.8f;  // Thin (was 1.0)

            default:
                return 0.8f;
        }
    }

    float GridRenderer::getLineAlpha(LineType type) const
    {
        switch (type)
        {
            case LineType::Downbeat:
                return 0.8f;  // Very visible

            case LineType::Major:
                return 0.6f;  // Visible

            case LineType::Beat:
                return 0.3f;  // Subtle

            case LineType::Minor:
                return 0.15f; // Very subtle

            default:
                return 0.15f;
        }
    }
}
