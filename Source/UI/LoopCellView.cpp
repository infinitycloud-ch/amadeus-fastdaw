#include "LoopCellView.h"
#include "ThemeManager.h"

namespace FastDAW
{
    LoopCellView::LoopCellView(int index)
        : cellIndex(index)
        , state(State::Stopped)
        , loopLength(LoopLength::Bars4)  // Default: 4 bars
        , quantization(Quantization::Q16) // Default: 1/16
        , isCountdown(false)
        , countdownValue(4)
        , currentBar(1)
        , totalBars(4)
        , beatPosition(0.0f)        // Clock needle position
        , isPressed(false)
        , isHovered(false)          // Sprint 16
        , flashActive(false)        // Sprint 16
        , altKeyHeld(false)         // Sprint 16
        , lastClickTime(0)          // Sprint 16
    {
        setSize(120, 60);  // HOTFIX: 60px height per spec

        // Sprint 16: Tooltip (using JUCE's Component::setHelpText)
        setHelpText("Click: Trigger/Stop | Alt+Click: Arm Record | Right-Click: Settings (Length, Quantization)");
    }

    void LoopCellView::paint(juce::Graphics& g)
    {
        drawBackground(g);
        // Header removed - cleaner UI
        drawClockCircle(g);  // NEW: Clock-style position indicator
    }

    void LoopCellView::resized()
    {
        // Layout is handled in paint (simple component)
    }

    // ========== RENDERING HELPERS ==========

    void LoopCellView::drawBackground(juce::Graphics& g)
    {
        auto bounds = getLocalBounds();

        // Get border/accent color based on state
        juce::Colour stateColor = getStateColor();

        // === GRADIENT BACKGROUND (like FX buttons but VIOLET) ===
        // Base violet colors for gradient - BRIGHTER for visibility
        juce::Colour violetDark(0xFF3D2A5A);   // Dark violet (brighter)
        juce::Colour violetMid(0xFF5A3D7A);    // Mid violet (brighter)
        juce::Colour violetLight(0xFF7A5A9A);  // Light violet (for active)

        // Adjust gradient intensity based on state - ALWAYS VISIBLE
        float gradientIntensity = (state == State::Stopped) ? 0.85f : 1.0f;
        if (state == State::Playing || state == State::Recording)
        {
            violetDark = violetDark.brighter(0.2f);
            violetMid = violetMid.brighter(0.3f);
        }

        // Draw gradient background
        juce::ColourGradient gradient(
            violetMid.withAlpha(gradientIntensity),
            0.0f, 0.0f,
            violetDark.withAlpha(gradientIntensity),
            0.0f, static_cast<float>(bounds.getHeight()),
            false
        );
        g.setGradientFill(gradient);
        g.fillRoundedRectangle(bounds.toFloat(), 4.0f);

        // Border color based on state
        juce::Colour borderColor = stateColor;

        // Calculate border alpha based on state animations
        float borderAlpha = 1.0f;

        // Sprint 16: Recording state - NO blink animation (user requested solid visuals)
        // The clock needle provides timing feedback, no need for border flash
        // (Removed blinking border as it was unsynchronized and distracting)

        // Sprint 16 P2.1: Pulsing animation for Armed state (1 Hz) - Apply to border alpha
        if (state == State::Armed)
        {
            int time = juce::Time::getMillisecondCounter();
            float phase = (time % 1000) / 1000.0f; // 0.0 → 1.0
            borderAlpha = 0.6f + 0.4f * std::sin(phase * juce::MathConstants<float>::twoPi);
        }

        // Sprint 16: Hover effect (brighten border)
        if (isHovered)
        {
            borderColor = borderColor.brighter(0.15f);
        }

        // NEW: Glow effect for active states (Playing, Recording, Armed)
        bool shouldGlow = (state == State::Playing || state == State::Recording || state == State::Armed);

        if (shouldGlow)
        {
            // Outer glow (expanded, soft)
            g.setColour(borderColor.withAlpha(0.25f * borderAlpha));
            g.drawRoundedRectangle(bounds.toFloat().expanded(3.0f), 4.0f, 2.0f);

            g.setColour(borderColor.withAlpha(0.4f * borderAlpha));
            g.drawRoundedRectangle(bounds.toFloat().expanded(1.5f), 4.0f, 1.5f);
        }

        // NEW: Thick border (3-4px) with state color - ALWAYS visible
        // Beat 1 flash: yellow neon when beatPosition is near 0 (start of bar)
        juce::Colour finalBorderColor = borderColor;
        if ((state == State::Playing || state == State::Recording) && beatPosition < 0.1f)
        {
            // Flash yellow neon on beat 1 (first 10% of bar)
            finalBorderColor = juce::Colour(0xFFFFFF00);  // Bright yellow neon
        }
        g.setColour(finalBorderColor.withAlpha(borderAlpha));
        g.drawRoundedRectangle(bounds.toFloat().reduced(2.0f), 4.0f, 3.5f);  // THICK border

        // Sprint 16: Alt+Click visual feedback (red outline when Alt held)
        if (altKeyHeld)
        {
            g.setColour(juce::Colours::red);
            g.drawRoundedRectangle(bounds.toFloat().reduced(2.0f), 4.0f, 3.5f);
        }

        // Sprint 16 P2.1: Scanline effect REMOVED (user requested)
        // The clock needle provides timing feedback, no need for additional sweep line
        // (Removed as it was unsynchronized and distracting)

        // Sprint 16: Click flash feedback (white overlay)
        if (flashActive)
        {
            g.setColour(juce::Colours::white.withAlpha(0.3f));
            g.fillRoundedRectangle(bounds.toFloat(), 4.0f);
        }

        // Sprint H: Scene Tag Badge (top-right corner)
        if (sceneTag > 0)
        {
            // Small circular badge with scene number
            int badgeSize = 16;
            auto badgeBounds = juce::Rectangle<int>(bounds.getRight() - badgeSize - 4, bounds.getY() + 4, badgeSize, badgeSize);

            // Badge background - cyan/teal color for visibility
            juce::Colour badgeColor(0xFF00CCCC);  // Cyan
            g.setColour(badgeColor.withAlpha(0.9f));
            g.fillEllipse(badgeBounds.toFloat());

            // Badge border
            g.setColour(juce::Colours::white.withAlpha(0.8f));
            g.drawEllipse(badgeBounds.toFloat().reduced(0.5f), 1.0f);

            // Scene number text
            g.setColour(juce::Colours::white);
            g.setFont(juce::FontOptions(12.0f).withStyle("Bold"));  // +2pt
            g.drawText(juce::String(sceneTag), badgeBounds, juce::Justification::centred);
        }
    }

    void LoopCellView::drawClockCircle(juce::Graphics& g)
    {
        // Layout: Clock on LEFT, big numbers on RIGHT
        auto bounds = getLocalBounds().reduced(6);

        // Clock takes left 44px, numbers take the rest
        auto clockArea = bounds.removeFromLeft(44);
        auto textArea = bounds;

        // === CLOCK CIRCLE (LEFT SIDE) ===
        int clockSize = juce::jmin(clockArea.getWidth(), clockArea.getHeight()) - 4;
        auto circleBounds = clockArea.withSizeKeepingCentre(clockSize, clockSize).toFloat();

        float centerX = circleBounds.getCentreX();
        float centerY = circleBounds.getCentreY();
        float radius = clockSize / 2.0f - 2.0f;

        // Get state color for the circle
        juce::Colour stateColor = getStateColor();

        // COUNTDOWN MODE: Use VIVID GREEN - NO FLASH/BLINK (cleaner UI)
        if (isCountdown)
        {
            // Vivid green for countdown
            juce::Colour countdownGreen(0xFF00FF66);  // Bright neon green

            // Solid green glow (no flashing - user requested)
            g.setColour(countdownGreen.withAlpha(0.3f));
            g.fillEllipse(circleBounds.expanded(2));  // Subtle glow

            g.setColour(countdownGreen);
            g.drawEllipse(circleBounds.reduced(2), 3.0f);  // Thick solid ring

            // 4 tick marks in green
            g.setColour(countdownGreen);
            for (int i = 0; i < 4; ++i)
            {
                float angle = (i * 0.25f) * juce::MathConstants<float>::twoPi - juce::MathConstants<float>::halfPi;
                float innerR = radius - 5.0f;
                float outerR = radius - 1.0f;

                float x1 = centerX + innerR * std::cos(angle);
                float y1 = centerY + innerR * std::sin(angle);
                float x2 = centerX + outerR * std::cos(angle);
                float y2 = centerY + outerR * std::sin(angle);

                g.drawLine(x1, y1, x2, y2, 2.0f);
            }

            // Needle at 12 o'clock (static during countdown)
            float needleLength = radius - 6.0f;
            float tickX = centerX;
            float tickY = centerY - needleLength;
            g.setColour(countdownGreen);
            g.drawLine(centerX, centerY, tickX, tickY, 2.5f);
        }
        else
        {
            // NORMAL MODE: Original color scheme
            // ALWAYS visible: outer circle ring - HIGHER ALPHA for visibility
            float circleAlpha = (state == State::Stopped) ? 0.85f : 1.0f;
            g.setColour(stateColor.withAlpha(circleAlpha));
            g.drawEllipse(circleBounds.reduced(2), 2.5f);

            // ALWAYS visible: 4 tick marks for beats (12, 3, 6, 9 o'clock positions)
            float tickAlpha = (state == State::Stopped) ? 0.75f : 1.0f;
            g.setColour(stateColor.withAlpha(tickAlpha));
            for (int i = 0; i < 4; ++i)
            {
                float angle = (i * 0.25f) * juce::MathConstants<float>::twoPi - juce::MathConstants<float>::halfPi;
                float innerR = radius - 5.0f;
                float outerR = radius - 1.0f;

                float x1 = centerX + innerR * std::cos(angle);
                float y1 = centerY + innerR * std::sin(angle);
                float x2 = centerX + outerR * std::cos(angle);
                float y2 = centerY + outerR * std::sin(angle);

                g.drawLine(x1, y1, x2, y2, 2.0f);
            }

            // Calculate needle angle based on beat position within the current bar
            float beatInBar = 0.0f;
            if (state == State::Playing || state == State::Recording)
            {
                beatInBar = beatPosition;  // 0.0 to 1.0 (position within current beat/bar)
            }

            // Needle angle: starts at 12 o'clock (top), goes clockwise
            float needleAngle = beatInBar * juce::MathConstants<float>::twoPi - juce::MathConstants<float>::halfPi;

            // Draw needle - FLAT LINE, always visible (pointing at 12 when stopped)
            float needleLength = radius - 6.0f;
            float needleX = centerX + needleLength * std::cos(needleAngle);
            float needleY = centerY + needleLength * std::sin(needleAngle);

            if (state == State::Playing || state == State::Recording)
            {
                // Glow effect when active
                g.setColour(stateColor.withAlpha(0.5f));
                g.drawLine(centerX, centerY, needleX, needleY, 4.0f);

                // Main needle - FLAT LINE
                g.setColour(stateColor);
                g.drawLine(centerX, centerY, needleX, needleY, 2.5f);
            }
            else
            {
                // When stopped, show needle pointing at 12 o'clock - MORE VISIBLE
                float tickX = centerX;
                float tickY = centerY - needleLength;
                g.setColour(stateColor.withAlpha(0.7f));
                g.drawLine(centerX, centerY, tickX, tickY, 2.0f);
            }
        }

        // === BIG NUMBERS (RIGHT SIDE) - ALWAYS VISIBLE ===
        juce::String barText;
        juce::Colour textColor;

        if (isCountdown)
        {
            // Countdown mode: show "4/4", "3/4", "2/4", "1/4" format (countdown bar / total)
            barText = juce::String(countdownValue) + "/4";
            textColor = juce::Colour(0xFF00FF66);  // Vivid green for countdown
        }
        else
        {
            // Bar position: "1/4" format
            barText = juce::String(currentBar) + "/" + juce::String(totalBars);
            textColor = stateColor;
        }

        // Split text area: main number + length indicator at bottom
        auto mainTextArea = textArea.removeFromTop(textArea.getHeight() - 14);
        auto lengthArea = textArea;  // Bottom 14px for length indicator

        // Draw big text with glow - ALWAYS VISIBLE
        g.setFont(juce::FontOptions(24.0f).withStyle("Bold"));  // +2pt

        float textAlpha = (state == State::Stopped && !isCountdown) ? 0.85f : 1.0f;

        // Glow/shadow effect - NO FLASH for countdown (cleaner UI)
        if (isCountdown)
        {
            // Solid glow - no flashing
            g.setColour(textColor.withAlpha(0.4f));
            g.drawText(barText, mainTextArea.translated(1, 1), juce::Justification::centred);

            g.setColour(textColor);
            g.drawText(barText, mainTextArea, juce::Justification::centred);
        }
        else
        {
            // Normal glow
            g.setColour(textColor.withAlpha(0.3f * textAlpha));
            g.drawText(barText, mainTextArea.translated(1, 1), juce::Justification::centred);

            g.setColour(textColor.withAlpha(textAlpha));
            g.drawText(barText, mainTextArea, juce::Justification::centred);
        }

        // === LENGTH INDICATOR (bottom right) ===
        // Shows loop length and quantization: "4b Q16"
        juce::String lengthStr;
        switch (loopLength)
        {
            case LoopLength::Bars4:  lengthStr = "4b"; break;
            case LoopLength::Bars8:  lengthStr = "8b"; break;
            case LoopLength::Bars16: lengthStr = "16b"; break;
            case LoopLength::Bars32: lengthStr = "32b"; break;
            default: lengthStr = "?b"; break;
        }

        // Add quantization info
        juce::String quantStr;
        switch (quantization)
        {
            case Quantization::Q16:  quantStr = "Q16"; break;
            case Quantization::Q32:  quantStr = "Q32"; break;
            case Quantization::Q64:  quantStr = "Q64"; break;
            case Quantization::Q128: quantStr = "Q128"; break;
            default: quantStr = "Q?"; break;
        }

        juce::String paramText = lengthStr + " " + quantStr;

        g.setFont(juce::FontOptions(12.0f));  // +2pt
        g.setColour(stateColor.withAlpha(0.75f));  // More visible
        g.drawText(paramText, lengthArea, juce::Justification::centred);
    }

    juce::Colour LoopCellView::getStateColor() const
    {
        // Sprint 16 + UI-CP-01: Use ThemeManager tokens for state colors
        switch (state)
        {
            case State::Stopped:
                // If cell has recorded content, show yellow (like Playing) to indicate "has content"
                // Otherwise show idle color (violet)
                if (hasRecordedContent)
                    return ThemeManager::getColor(ColorToken::LoopCellActive);  // Yellow = has content
                return ThemeManager::getColor(ColorToken::LoopCellIdle);  // Violet = empty

            case State::Armed:
                return ThemeManager::getColor(ColorToken::Record);  // Red for recording armed

            case State::Recording:
                return ThemeManager::getColor(ColorToken::Record);  // Red (blink in drawBackground)

            case State::Playing:
                return ThemeManager::getColor(ColorToken::LoopCellActive);  // Yellow/active

            case State::Waiting:
                return ThemeManager::getColor(ColorToken::LoopCellIdle).brighter(0.2f);  // Slightly brighter idle

            default:
                return ThemeManager::getColor(ColorToken::LoopCellIdle);
        }
    }

    juce::String LoopCellView::getCounterText() const
    {
        if (isCountdown)
        {
            // Pre-roll countdown: "4", "3", "2", "1"
            return juce::String(countdownValue);
        }
        else
        {
            // Bar position: "3 / 8"
            return juce::String(currentBar) + " / " + juce::String(totalBars);
        }
    }

    juce::String LoopCellView::getLengthText() const
    {
        switch (loopLength)
        {
            case LoopLength::Bars4:  return "[4b]";
            case LoopLength::Bars8:  return "[8b]";
            case LoopLength::Bars16: return "[16b]";
            case LoopLength::Bars32: return "[32b]";
            default: return "[?]";
        }
    }

    // ========== MOUSE INTERACTION ==========

    void LoopCellView::mouseDown(const juce::MouseEvent& e)
    {
        if (e.mods.isPopupMenu())
        {
            // Right-click: Show settings menu
            showSettingsMenu();
            return;
        }

        // Sprint 16: Debounce protection (prevent double-click bugs)
        static const int DEBOUNCE_MS = 100;
        juce::int64 now = juce::Time::currentTimeMillis();
        if (now - lastClickTime < DEBOUNCE_MS)
        {
            DBG("LoopCell " + juce::String(cellIndex) + ": Double-click ignored (debounce)");
            return;
        }
        lastClickTime = now;

        isPressed = true;
        startFlash();  // Sprint 16: Click flash feedback
        repaint();
    }

    void LoopCellView::mouseUp(const juce::MouseEvent& e)
    {
        isPressed = false;
        repaint();

        // IMPORTANT: Ignore right-click - it's handled by showSettingsMenu() in mouseDown
        if (e.mods.isPopupMenu())
            return;

        if (!getLocalBounds().contains(e.getPosition()))
            return;  // Mouse released outside

        if (e.mods.isAltDown())
        {
            // Alt+Click: Arm for record
            if (onArmRecord)
                onArmRecord(cellIndex);

            DBG("LoopCell " + juce::String(cellIndex) + ": Arm Record");
        }
        else
        {
            // Normal click: Trigger/Stop
            if (onTrigger)
                onTrigger(cellIndex);

            DBG("LoopCell " + juce::String(cellIndex) + ": Trigger/Stop");
        }
    }

    void LoopCellView::mouseEnter(const juce::MouseEvent& e)
    {
        // Sprint 16: Hover effect + Alt key detection
        isHovered = true;
        altKeyHeld = e.mods.isAltDown();

        if (altKeyHeld)
        {
            setMouseCursor(juce::MouseCursor::CrosshairCursor);
        }
        else
        {
            setMouseCursor(juce::MouseCursor::PointingHandCursor);
        }

        repaint();
    }

    void LoopCellView::mouseExit(const juce::MouseEvent& e)
    {
        // Sprint 16: Reset hover state
        isHovered = false;
        altKeyHeld = false;
        setMouseCursor(juce::MouseCursor::NormalCursor);
        repaint();
    }

    // ========== SETTINGS MENU ==========

    void LoopCellView::showSettingsMenu()
    {
        juce::PopupMenu menu;

        // ========== LENGTH SUBMENU ==========
        juce::PopupMenu lengthMenu;
        lengthMenu.addItem(1, "4 bars",  true, loopLength == LoopLength::Bars4);
        lengthMenu.addItem(2, "8 bars",  true, loopLength == LoopLength::Bars8);
        lengthMenu.addItem(3, "16 bars", true, loopLength == LoopLength::Bars16);
        lengthMenu.addItem(4, "32 bars", true, loopLength == LoopLength::Bars32);

        menu.addSubMenu("Loop Length", lengthMenu);

        // ========== QUANTIZATION SUBMENU ==========
        // Sprint 16: Enhanced descriptions for better discoverability
        juce::PopupMenu quantMenu;
        quantMenu.addItem(10, "1/16 (Default)",        true, quantization == Quantization::Q16);
        quantMenu.addItem(11, "1/32 (Precise)",        true, quantization == Quantization::Q32);
        quantMenu.addItem(12, "1/64 (Very Precise)",   true, quantization == Quantization::Q64);
        quantMenu.addItem(13, "1/128 (Sample Accurate)", true, quantization == Quantization::Q128);

        menu.addSubMenu("Quantization", quantMenu);

        // ========== SPRINT H: SCENE TAG SUBMENU ==========
        juce::PopupMenu sceneMenu;
        sceneMenu.addItem(30, "None", true, sceneTag == 0);
        for (int i = 1; i <= 8; ++i)
        {
            sceneMenu.addItem(30 + i, "Scene " + juce::String(i), true, sceneTag == i);
        }
        menu.addSubMenu("Scene Tag", sceneMenu);

        // ========== ACTIONS ==========
        menu.addSeparator();
        menu.addItem(20, "Export MIDI...", hasRecordedContent);  // Only enabled if has content
        menu.addItem(21, "Clear", hasRecordedContent);           // Clear recorded content

        // ========== SHOW MENU ==========
        menu.showMenuAsync(juce::PopupMenu::Options(),
            [this](int result)
            {
                if (result == 0)
                    return;  // Cancelled

                // Handle length change
                if (result >= 1 && result <= 4)
                {
                    LoopLength newLength = static_cast<LoopLength>(4 << (result - 1)); // 4, 8, 16, 32
                    setLoopLength(newLength);

                    if (onLengthChanged)
                        onLengthChanged(cellIndex, newLength);

                    DBG("LoopCell " + juce::String(cellIndex) + ": Length changed to " + getLengthText());
                }

                // Handle quantization change
                if (result >= 10 && result <= 13)
                {
                    Quantization newQuant = static_cast<Quantization>(16 << (result - 10)); // 16, 32, 64, 128
                    setQuantization(newQuant);

                    if (onQuantizationChanged)
                        onQuantizationChanged(cellIndex, newQuant);

                    DBG("LoopCell " + juce::String(cellIndex) + ": Quantization changed to 1/" + juce::String(static_cast<int>(newQuant)));
                }

                // Sprint F-bis: Handle Export MIDI
                if (result == 20)
                {
                    if (onExportMidi)
                        onExportMidi(cellIndex);

                    DBG("LoopCell " + juce::String(cellIndex) + ": Export MIDI requested");
                }

                // Handle Clear
                if (result == 21)
                {
                    if (onClear)
                        onClear(cellIndex);

                    DBG("LoopCell " + juce::String(cellIndex) + ": Clear requested");
                }

                // Sprint H: Handle Scene Tag change
                if (result >= 30 && result <= 38)
                {
                    int newTag = result - 30;  // 30=None(0), 31=Scene1, ..., 38=Scene8
                    setSceneTag(newTag);

                    if (onSceneTagChanged)
                        onSceneTagChanged(cellIndex, newTag);

                    DBG("LoopCell " + juce::String(cellIndex) + ": Scene tag changed to " + (newTag == 0 ? "None" : "Scene " + juce::String(newTag)));
                }
            });
    }

    // ========== STATE MANAGEMENT ==========

    void LoopCellView::setState(State newState)
    {
        if (state != newState)
        {
            state = newState;
            repaint();
        }
    }

    void LoopCellView::setCountdown(int count)
    {
        isCountdown = true;
        countdownValue = count;
        repaint();
    }

    void LoopCellView::setPosition(int bar, int bars, float beatPos)
    {
        isCountdown = false;
        currentBar = bar;
        totalBars = bars;
        beatPosition = beatPos;
        repaint();
    }

    void LoopCellView::setLoopLength(LoopLength length)
    {
        loopLength = length;
        totalBars = static_cast<int>(length);
        repaint();
    }

    void LoopCellView::setQuantization(Quantization quant)
    {
        quantization = quant;
        // No visual change needed
    }

    // ========== SPRINT 16: FLASH ANIMATION ==========

    void LoopCellView::startFlash()
    {
        flashActive = true;
        repaint();

        // FIX: Use juce::Timer::callAfterDelay instead of Timer inheritance
        // This avoids conflict with parent LoopCellsPanel's 60 FPS timer
        juce::Timer::callAfterDelay(100, [this]() {
            flashActive = false;
            repaint();
        });
    }
}
