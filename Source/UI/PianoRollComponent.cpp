#include "PianoRollComponent.h"
#include "AudioEngine/AudioEngine.h"
#include "AudioEngine/TrackEngine.h"  // For ActiveNote complete definition
#include "ThemeManager.h"
#include "../Core/PianoRollNote.h"

namespace FastDAW
{
    PianoRollComponent::PianoRollComponent(AudioEngine* engine)
        : windowBeatStart(0.0)
        , windowBeatEnd(16.0)
        , currentZoom(1.0f)
        , followModeEnabled(true)       // Sprint 10: Follow enabled by default
        , audioEngine(engine)           // Sprint 10: Backend connection
        , liveModeStartTime(juce::Time::getMillisecondCounterHiRes() / 1000.0)  // Live mode clock start
        , mainTrackIndex(0)
        , isHeaderCollapsed(true) // SPRINT 40: Collapsed by default (Live Mode)
    {
        // ========== HEADER CONTROLS ==========
        
        // SPRINT 36: Collapse Button (Chevron)
        collapseButton.setButtonText(juce::CharPointer_UTF8("\xe2\x96\xbc")); // ▼ (Expand)
        collapseButton.onClick = [this] {
            isHeaderCollapsed = !isHeaderCollapsed;
            // Update text: ▼ when collapsed (to expand), ▲ when open (to collapse)
            collapseButton.setButtonText(isHeaderCollapsed ? juce::CharPointer_UTF8("\xe2\x96\xbc") : juce::CharPointer_UTF8("\xe2\x96\xb2"));
            resized();
        };
        collapseButton.setColour(juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
        collapseButton.setColour(juce::TextButton::textColourOffId, ThemeManager::getColor(ColorToken::AccentPrimary)); // Yellow/Orange
        collapseButton.setColour(juce::TextButton::textColourOnId, ThemeManager::getColor(ColorToken::AccentSecondary));
        addAndMakeVisible(collapseButton);

        // Zoom label - UI-CP-01: Use TextPrimary token
        zoomLabel.setText("Zoom:", juce::dontSendNotification);
        zoomLabel.setFont(juce::FontOptions(Theme::fontSizeMedium));
        zoomLabel.setColour(juce::Label::textColourId, ThemeManager::getColor(ColorToken::TextPrimary));
        addAndMakeVisible(zoomLabel);

        // Zoom slider
        zoomSlider.setRange(Theme::minZoom, Theme::maxZoom, 0.1);
        zoomSlider.setValue(1.5, juce::dontSendNotification);  // SPRINT 1: Default zoom 1.5× (better readability)
        zoomSlider.setSliderStyle(juce::Slider::LinearHorizontal);
        zoomSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 50, 20);
        zoomSlider.onValueChange = [this]() { zoomSliderChanged(); };
        addAndMakeVisible(zoomSlider);

        // Tracks label - UI-CP-01: Use TextPrimary token
        tracksLabel.setText("Main Track:", juce::dontSendNotification);
        tracksLabel.setFont(juce::FontOptions(Theme::fontSizeMedium));
        tracksLabel.setColour(juce::Label::textColourId, ThemeManager::getColor(ColorToken::TextPrimary));
        addAndMakeVisible(tracksLabel);

        // Main track selector
        for (int i = 0; i < 6; ++i)
        {
            mainTrackSelector.addItem("Track " + juce::String(i + 1), i + 1);
        }
        mainTrackSelector.setSelectedId(1, juce::dontSendNotification);
        mainTrackSelector.onChange = [this]() { mainTrackSelectorChanged(); };
        addAndMakeVisible(mainTrackSelector);

        // Overlay track checkboxes
        overlayTrack1.setButtonText("Overlay 2");
        overlayTrack1.onClick = [this]() { overlayTrackToggled(); };
        overlayTrack1.setToggleState(true, juce::dontSendNotification);  // DEFAULT: Track 2 enabled
        addAndMakeVisible(overlayTrack1);

        overlayTrack2.setButtonText("Overlay 3");
        overlayTrack2.onClick = [this]() { overlayTrackToggled(); };
        overlayTrack2.setToggleState(true, juce::dontSendNotification);  // DEFAULT: Track 3 enabled
        addAndMakeVisible(overlayTrack2);

        overlayTrack3.setButtonText("Overlay 4");
        overlayTrack3.onClick = [this]() { overlayTrackToggled(); };
        overlayTrack3.setToggleState(true, juce::dontSendNotification);  // DEFAULT: Track 4 enabled
        addAndMakeVisible(overlayTrack3);

        // Sprint 10: Follow mode selector (OFF/Center/Right/Page/MIDI)
        followModeSelector.addItem("Follow: OFF", 1);
        followModeSelector.addItem("Follow: Center", 2);
        followModeSelector.addItem("Follow: Right", 3);
        followModeSelector.addItem("Follow: Page", 4); // SPRINT 36: Page Scrolling
        followModeSelector.addItem("Follow: MIDI", 5); // SPRINT 49: MIDI-triggered scroll
        followModeSelector.setSelectedId(4, juce::dontSendNotification);  // Page mode by default
        followModeSelector.onChange = [this]() { followModeToggled(); };
        addAndMakeVisible(followModeSelector);

        // NEW: Theme selector
        themeLabel.setText("Theme:", juce::dontSendNotification);
        themeLabel.setFont(juce::FontOptions(Theme::fontSizeMedium));
        themeLabel.setColour(juce::Label::textColourId, ThemeManager::getColor(ColorToken::TextPrimary));
        addAndMakeVisible(themeLabel);

        themeSelector.addItem("FIRE (Rouge/Orange)", 1);
        themeSelector.addItem("CYBER (Cyan/Violet)", 2);
        themeSelector.addItem("MATRIX (Vert)", 3);
        themeSelector.addItem("OCEAN (Bleu/Jaune)", 4);
        themeSelector.addItem("MOZART (Papier Ancien)", 5);
        themeSelector.setSelectedId(1, juce::dontSendNotification);  // FIRE by default
        themeSelector.onChange = [this]() { themeSelectorChanged(); };
        // Cyberpunk Styling
        themeSelector.setColour(juce::ComboBox::backgroundColourId, ThemeManager::getColor(ColorToken::PanelBackground));
        themeSelector.setColour(juce::ComboBox::textColourId, ThemeManager::getColor(ColorToken::TextPrimary));
        themeSelector.setColour(juce::ComboBox::outlineColourId, ThemeManager::getColor(ColorToken::PanelBorder));
        themeSelector.setColour(juce::ComboBox::arrowColourId, ThemeManager::getColor(ColorToken::AccentPrimary));
        addAndMakeVisible(themeSelector);

        // SPRINT 36: Ruler Toggle (Cyberpunk)
        rulerToggle.setButtonText("Ruler");
        rulerToggle.setToggleState(false, juce::dontSendNotification); // SPRINT 40: Hidden by default
        rulerToggle.onClick = [this]() { 
            if (ruler) {
                ruler->setVisible(rulerToggle.getToggleState()); 
                resized(); // Trigger layout update to show/hide ruler space
            }
        };
        rulerToggle.setColour(juce::ToggleButton::textColourId, ThemeManager::getColor(ColorToken::TextPrimary));
        rulerToggle.setColour(juce::ToggleButton::tickColourId, ThemeManager::getColor(ColorToken::AccentPrimary));
        addAndMakeVisible(rulerToggle);

        holdLinesToggle.setButtonText("Hold Lines");
        holdLinesToggle.setToggleState(showHoldLines, juce::dontSendNotification);
        holdLinesToggle.onClick = [this]() {
            showHoldLines = holdLinesToggle.getToggleState();
            if (notesRenderer)
                notesRenderer->setShowHoldLines(showHoldLines);
        };
        holdLinesToggle.setColour(juce::ToggleButton::textColourId, ThemeManager::getColor(ColorToken::TextPrimary));
        holdLinesToggle.setColour(juce::ToggleButton::tickColourId, ThemeManager::getColor(ColorToken::AccentPrimary));
        addAndMakeVisible(holdLinesToggle);

        // SPRINT 48: Opacity Slider (transparency control)
        opacityLabel.setText("Opacity:", juce::dontSendNotification);
        opacityLabel.setFont(juce::FontOptions(Theme::fontSizeMedium));
        opacityLabel.setColour(juce::Label::textColourId, ThemeManager::getColor(ColorToken::TextPrimary));
        addAndMakeVisible(opacityLabel);

        opacitySlider.setRange(0.0, 1.0, 0.05);
        opacitySlider.setValue(1.0, juce::dontSendNotification);  // Default: fully opaque
        opacitySlider.setSliderStyle(juce::Slider::LinearHorizontal);
        opacitySlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 40, 20);
        opacitySlider.onValueChange = [this]() {
            if (gridRenderer)
                gridRenderer->setBackgroundOpacity(static_cast<float>(opacitySlider.getValue()));
        };
        opacitySlider.setColour(juce::Slider::trackColourId, ThemeManager::getColor(ColorToken::PanelBackground));
        opacitySlider.setColour(juce::Slider::thumbColourId, ThemeManager::getColor(ColorToken::AccentPrimary));
        addAndMakeVisible(opacitySlider);

        // SPRINT 48: Load Background Button
        loadBgButton.setButtonText("Load BG");
        loadBgButton.onClick = [this]() {
            // Open file chooser for image files
            auto chooser = std::make_shared<juce::FileChooser>(
                "Select Background Image",
                juce::File::getSpecialLocation(juce::File::userPicturesDirectory),
                "*.png;*.jpg;*.jpeg;*.gif;*.bmp"
            );

            chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                [this, chooser](const juce::FileChooser& fc) {
                    auto file = fc.getResult();
                    if (file.existsAsFile())
                    {
                        auto image = juce::ImageFileFormat::loadFrom(file);
                        if (image.isValid() && gridRenderer)
                        {
                            gridRenderer->setBackgroundImage(image);
                            DBG("PianoRoll: Loaded background image: " + file.getFullPathName());
                        }
                    }
                });
        };
        loadBgButton.setColour(juce::TextButton::buttonColourId, ThemeManager::getColor(ColorToken::PanelBackground));
        loadBgButton.setColour(juce::TextButton::textColourOffId, ThemeManager::getColor(ColorToken::AccentPrimary));
        addAndMakeVisible(loadBgButton);

        // SPRINT 48B: Clear Background Button
        clearBgButton.setButtonText("Clear BG");
        clearBgButton.onClick = [this]() {
            if (gridRenderer)
            {
                gridRenderer->clearBackgroundImage();
                DBG("PianoRoll: Background image cleared");
            }
        };
        clearBgButton.setColour(juce::TextButton::buttonColourId, ThemeManager::getColor(ColorToken::PanelBackground));
        clearBgButton.setColour(juce::TextButton::textColourOffId, juce::Colours::red.withBrightness(0.8f));  // Red tint for "clear/delete"
        addAndMakeVisible(clearBgButton);

        // SPRINT 48C: BG Zoom Slider (background image zoom with aspect ratio preservation)
        bgZoomLabel.setText("BG Zoom:", juce::dontSendNotification);
        bgZoomLabel.setFont(juce::FontOptions(Theme::fontSizeMedium));
        bgZoomLabel.setColour(juce::Label::textColourId, ThemeManager::getColor(ColorToken::TextPrimary));
        addAndMakeVisible(bgZoomLabel);

        bgZoomSlider.setRange(0.1, 5.0, 0.1);  // 10% to 500%
        bgZoomSlider.setValue(1.0, juce::dontSendNotification);  // Default: fit to component
        bgZoomSlider.setSliderStyle(juce::Slider::LinearHorizontal);
        bgZoomSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 40, 20);
        bgZoomSlider.onValueChange = [this]() {
            if (gridRenderer)
                gridRenderer->setBackgroundImageZoom(static_cast<float>(bgZoomSlider.getValue()));
        };
        bgZoomSlider.setColour(juce::Slider::trackColourId, ThemeManager::getColor(ColorToken::PanelBackground));
        bgZoomSlider.setColour(juce::Slider::thumbColourId, ThemeManager::getColor(ColorToken::AccentPrimary));
        addAndMakeVisible(bgZoomSlider);

        // SPRINT 48D: Brightness Slider (background image brightness control)
        brightnessLabel.setText("Bright:", juce::dontSendNotification);
        brightnessLabel.setFont(juce::FontOptions(Theme::fontSizeMedium));
        brightnessLabel.setColour(juce::Label::textColourId, ThemeManager::getColor(ColorToken::TextPrimary));
        addAndMakeVisible(brightnessLabel);

        brightnessSlider.setRange(0.2, 2.0, 0.05);  // 20% to 200%
        brightnessSlider.setValue(1.0, juce::dontSendNotification);  // Default: normal brightness
        brightnessSlider.setSliderStyle(juce::Slider::LinearHorizontal);
        brightnessSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 35, 20);
        brightnessSlider.onValueChange = [this]() {
            if (gridRenderer)
                gridRenderer->setBackgroundBrightness(static_cast<float>(brightnessSlider.getValue()));
        };
        brightnessSlider.setColour(juce::Slider::trackColourId, ThemeManager::getColor(ColorToken::PanelBackground));
        brightnessSlider.setColour(juce::Slider::thumbColourId, ThemeManager::getColor(ColorToken::AccentPrimary));
        addAndMakeVisible(brightnessSlider);

        // SPRINT 48D: Contrast Slider (background image contrast control)
        contrastLabel.setText("Contr:", juce::dontSendNotification);
        contrastLabel.setFont(juce::FontOptions(Theme::fontSizeMedium));
        contrastLabel.setColour(juce::Label::textColourId, ThemeManager::getColor(ColorToken::TextPrimary));
        addAndMakeVisible(contrastLabel);

        contrastSlider.setRange(0.2, 2.0, 0.05);  // 20% to 200%
        contrastSlider.setValue(1.0, juce::dontSendNotification);  // Default: normal contrast
        contrastSlider.setSliderStyle(juce::Slider::LinearHorizontal);
        contrastSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 35, 20);
        contrastSlider.onValueChange = [this]() {
            if (gridRenderer)
                gridRenderer->setBackgroundContrast(static_cast<float>(contrastSlider.getValue()));
        };
        contrastSlider.setColour(juce::Slider::trackColourId, ThemeManager::getColor(ColorToken::PanelBackground));
        contrastSlider.setColour(juce::Slider::thumbColourId, ThemeManager::getColor(ColorToken::AccentPrimary));
        addAndMakeVisible(contrastSlider);

        // SPRINT 48E: Staff Lines Opacity Slider
        staffOpacityLabel.setText("Staff:", juce::dontSendNotification);
        staffOpacityLabel.setFont(juce::FontOptions(Theme::fontSizeMedium));
        staffOpacityLabel.setColour(juce::Label::textColourId, ThemeManager::getColor(ColorToken::TextPrimary));
        addAndMakeVisible(staffOpacityLabel);

        staffOpacitySlider.setRange(0.0, 3.0, 0.1);  // 0% to 300% (allows BRIGHTER lines)
        staffOpacitySlider.setValue(1.0, juce::dontSendNotification);  // Default: 100% (normal)
        staffOpacitySlider.setSliderStyle(juce::Slider::LinearHorizontal);
        staffOpacitySlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 35, 20);
        staffOpacitySlider.onValueChange = [this]() {
            if (staffRenderer)
                staffRenderer->setStaffLineOpacity(static_cast<float>(staffOpacitySlider.getValue()));
        };
        staffOpacitySlider.setColour(juce::Slider::trackColourId, ThemeManager::getColor(ColorToken::PanelBackground));
        staffOpacitySlider.setColour(juce::Slider::thumbColourId, ThemeManager::getColor(ColorToken::AccentPrimary));
        addAndMakeVisible(staffOpacitySlider);

        // Style other controls
        auto styleCombo = [](juce::ComboBox& box) {
            box.setColour(juce::ComboBox::backgroundColourId, ThemeManager::getColor(ColorToken::PanelBackground));
            box.setColour(juce::ComboBox::textColourId, ThemeManager::getColor(ColorToken::TextPrimary));
            box.setColour(juce::ComboBox::outlineColourId, ThemeManager::getColor(ColorToken::PanelBorder));
            box.setColour(juce::ComboBox::arrowColourId, ThemeManager::getColor(ColorToken::AccentPrimary));
        };
        styleCombo(mainTrackSelector);
        styleCombo(followModeSelector);
        
        auto styleToggle = [](juce::ToggleButton& btn) {
            btn.setColour(juce::ToggleButton::textColourId, ThemeManager::getColor(ColorToken::TextPrimary));
            btn.setColour(juce::ToggleButton::tickColourId, ThemeManager::getColor(ColorToken::AccentSecondary));
        };
        styleToggle(overlayTrack1);
        styleToggle(overlayTrack2);
        styleToggle(overlayTrack3);

        // ========== RENDERERS ==========

        // 1. Initialize Staff Renderer FIRST (dependency for others)
        staffRenderer = std::make_unique<PianoRollStaffRenderer>();
        staffRenderer->setZoomFactor(currentZoom);
        staffRenderer->setWindowBeatStart(windowBeatStart);
        staffRenderer->setWindowBeatEnd(windowBeatEnd);

        // 2. Initialize Grid Renderer (Background layer, depends on Staff)
        // Sprint 12: Grid Renderer (quantization overlay) - Moved to bottom (background layer)
        gridRenderer = std::make_unique<GridRenderer>(staffRenderer.get());
        gridRenderer->setWindowBeatStart(windowBeatStart);
        gridRenderer->setWindowBeatEnd(windowBeatEnd);
        gridRenderer->setGridDivision(GridRenderer::GridDivision::Q16); // Default: sixteenth notes

        // 3. Initialize Notes Renderer (Depends on Staff)
        notesRenderer = std::make_unique<PianoRollNotesRenderer>(staffRenderer.get());
        notesRenderer->setMainTrackIndex(mainTrackIndex);

        // NEW: Set staff line color to match FIRE theme (default)
        // FIRE theme uses SUBTLE yellow staff lines (0xFF665500 - not vivid)
        staffRenderer->setStaffLineColor(juce::Colour(0xFF665500));

        // 4. Initialize Playhead Renderer (Top layer, depends on Staff)
        // Sprint 11: PlayheadRenderer (dedicated component)
        playheadRenderer = std::make_unique<PlayheadRenderer>(staffRenderer.get());
        playheadRenderer->setWindowBeatStart(windowBeatStart);
        playheadRenderer->setWindowBeatEnd(windowBeatEnd);
        playheadRenderer->setPlayheadBeat(0.0);

        // 5. Initialize Loop Controls & Ruler
        // Sprint 12: Loop Controls Bar
        loopControlsBar = std::make_unique<LoopControlsBar>();
        addAndMakeVisible(loopControlsBar.get());

        // Sprint 12: Piano Roll Ruler (measures, beats, loop region)
        ruler = std::make_unique<PianoRollRuler>(staffRenderer.get());
        ruler->setWindowBeatStart(windowBeatStart);
        ruler->setWindowBeatEnd(windowBeatEnd);
        addAndMakeVisible(ruler.get());

        // Sprint 14.1: Connect ruler click callback for loop capture
        ruler->onLoopRegionChanged = [this](double startBeat, double endBeat) {
            // User dragged handles - update loop
            updateLoopRegion(startBeat, endBeat, true);
            DBG("PianoRoll: Loop region changed via drag to " + juce::String(startBeat, 2) + " → " + juce::String(endBeat, 2));
        };

        // ========== Z-ORDER COMPOSITION ==========
        // Add components in order: Bottom -> Top

        addAndMakeVisible(gridRenderer.get());      // Layer 0: Background + Grid
        addAndMakeVisible(staffRenderer.get());     // Layer 1: Staff Lines
        addAndMakeVisible(notesRenderer.get());     // Layer 2: Notes
        addAndMakeVisible(playheadRenderer.get());  // Layer 3: Playhead

        // ========== TIMER ==========

        startTimerHz(60);  // Sprint 10: 60 FPS refresh (was 30 FPS)

        // DEFAULT: Apply overlay tracks 2, 3, 4 at startup
        overlayTrackToggled();

        // Sprint 10: Test backend connection
        if (audioEngine)
        {
            DBG("PianoRollComponent created - Backend connected: YES");
        }
        else
        {
            DBG("PianoRollComponent created - Backend connected: NO (WARNING!)");
        }

        DBG("Sprint 10: 60 FPS, Follow mode, Playhead, Backend integration");

        // Sprint 22: Initial theme sync
        updateThemeFromGlobal();

        // SPRINT 48B: Make this component non-opaque to support window transparency
        setOpaque(false);
    }

    PianoRollComponent::~PianoRollComponent()
    {
        stopTimer();
    }

    void PianoRollComponent::paint(juce::Graphics& g)
    {
        // Sprint 11: Background and playhead drawn by child components
        // staffRenderer: staff notation
        // notesRenderer: notes rendering
        // playheadRenderer: playhead line + triangle
    }

    void PianoRollComponent::resized()
    {
        auto bounds = getLocalBounds();

        // SPRINT 36: Collapse Button (Top Left)
        collapseButton.setBounds(0, 0, 30, 25);
        collapseButton.toFront(true); // Ensure on top

        bool showHeader = !isHeaderCollapsed;
        
        // Toggle visibility of header controls
        zoomLabel.setVisible(showHeader);
        zoomSlider.setVisible(showHeader);
        tracksLabel.setVisible(showHeader);
        mainTrackSelector.setVisible(showHeader);
        overlayTrack1.setVisible(showHeader);
        overlayTrack2.setVisible(showHeader);
        overlayTrack3.setVisible(showHeader);
        followModeSelector.setVisible(showHeader);
        themeLabel.setVisible(showHeader);
        themeSelector.setVisible(showHeader);
        rulerToggle.setVisible(showHeader);
        holdLinesToggle.setVisible(showHeader);
        opacityLabel.setVisible(showHeader);
        opacitySlider.setVisible(showHeader);
        loadBgButton.setVisible(showHeader);
        clearBgButton.setVisible(showHeader);
        bgZoomLabel.setVisible(showHeader);
        bgZoomSlider.setVisible(showHeader);
        brightnessLabel.setVisible(showHeader);
        brightnessSlider.setVisible(showHeader);
        contrastLabel.setVisible(showHeader);
        contrastSlider.setVisible(showHeader);
        staffOpacityLabel.setVisible(showHeader);
        staffOpacitySlider.setVisible(showHeader);

        // Header Layout - ROW 1 (Main controls)
        int headerH = showHeader ? 40 : 0;
        auto headerBounds = bounds.removeFromTop(headerH);

        if (showHeader) {
            headerBounds.reduce(10, 5);
            headerBounds.removeFromLeft(25); // Space for collapse button

            zoomLabel.setBounds(headerBounds.removeFromLeft(50));
            zoomSlider.setBounds(headerBounds.removeFromLeft(150));
            headerBounds.removeFromLeft(20);  // Spacing

            tracksLabel.setBounds(headerBounds.removeFromLeft(90));
            mainTrackSelector.setBounds(headerBounds.removeFromLeft(100));
            headerBounds.removeFromLeft(20);  // Spacing

            overlayTrack1.setBounds(headerBounds.removeFromLeft(90));
            overlayTrack2.setBounds(headerBounds.removeFromLeft(90));
            overlayTrack3.setBounds(headerBounds.removeFromLeft(90));
            headerBounds.removeFromLeft(20);  // Spacing

            // Sprint 10: Follow mode selector
            followModeSelector.setBounds(headerBounds.removeFromLeft(120));  // Wider for text
            headerBounds.removeFromLeft(10);  // Spacing

            // NEW: Theme selector
            themeLabel.setBounds(headerBounds.removeFromLeft(50));
            themeSelector.setBounds(headerBounds.removeFromLeft(180));  // Wide for theme names
            headerBounds.removeFromLeft(20);

            // SPRINT 36: Ruler Toggle & Hold Lines
            rulerToggle.setBounds(headerBounds.removeFromLeft(70));
            headerBounds.removeFromLeft(10);
            holdLinesToggle.setBounds(headerBounds.removeFromLeft(100));
        }

        // ROW 2: Loop Controls Bar + Background Controls (on the same line)
        if (showHeader) {
            loopControlsBar->setVisible(true);

            // Take 28px for the second row
            auto row2Bounds = bounds.removeFromTop(28);

            // LoopControlsBar takes the LEFT part (its normal content)
            auto loopBarWidth = 400;  // Give fixed space to loop controls
            loopControlsBar->setBounds(row2Bounds.removeFromLeft(loopBarWidth));

            row2Bounds.removeFromLeft(20);  // Spacing

            // SPRINT 48: Background Controls on the RIGHT of row 2
            opacityLabel.setBounds(row2Bounds.removeFromLeft(55));
            opacitySlider.setBounds(row2Bounds.removeFromLeft(80));
            row2Bounds.removeFromLeft(10);
            loadBgButton.setBounds(row2Bounds.removeFromLeft(65));
            row2Bounds.removeFromLeft(5);
            clearBgButton.setBounds(row2Bounds.removeFromLeft(60));
            row2Bounds.removeFromLeft(10);

            // SPRINT 48C: Background Image Zoom
            bgZoomLabel.setBounds(row2Bounds.removeFromLeft(60));
            bgZoomSlider.setBounds(row2Bounds.removeFromLeft(80));
            row2Bounds.removeFromLeft(10);

            // SPRINT 48D: Brightness & Contrast
            brightnessLabel.setBounds(row2Bounds.removeFromLeft(45));
            brightnessSlider.setBounds(row2Bounds.removeFromLeft(70));
            row2Bounds.removeFromLeft(5);
            contrastLabel.setBounds(row2Bounds.removeFromLeft(45));
            contrastSlider.setBounds(row2Bounds.removeFromLeft(70));
            row2Bounds.removeFromLeft(10);

            // SPRINT 48E: Staff Lines Opacity
            staffOpacityLabel.setBounds(row2Bounds.removeFromLeft(40));
            staffOpacitySlider.setBounds(row2Bounds.removeFromLeft(70));
        } else {
            loopControlsBar->setVisible(false);
        }

        // Sprint 12: Piano Roll Ruler (40px)
        // If Ruler Toggle is OFF, we hide it (0 height)
        if (rulerToggle.getToggleState()) {
            ruler->setVisible(true);
            ruler->setBounds(bounds.removeFromTop(40));
        } else {
            ruler->setVisible(false);
        }

        // Sprint 12: Grid, Staff, notes, and playhead renderers (remaining space, overlayed)
        // STRICT ALIGNMENT: All renderers share the exact same bounds
        auto pianoBounds = bounds;

        gridRenderer->setBounds(pianoBounds);        // Sprint 12: Grid behind notes
        staffRenderer->setBounds(pianoBounds);
        notesRenderer->setBounds(pianoBounds);
        playheadRenderer->setBounds(pianoBounds);    // Sprint 11: Playhead on top

        // SPRINT 20 FIX: Recalculate window size to fill the component width
        if (currentZoom > 0.001f && pianoBounds.getWidth() > 0)
        {
            double pixelsPerBeat = Theme::pixelsPerBeat * currentZoom;
            double newWindowSize = static_cast<double>(pianoBounds.getWidth()) / pixelsPerBeat;
            
            // Maintain current center or start? 
            windowBeatEnd = windowBeatStart + newWindowSize;

            // Update renderers
            staffRenderer->setWindowBeatEnd(windowBeatEnd);
            playheadRenderer->setWindowBeatEnd(windowBeatEnd);
            ruler->setWindowBeatEnd(windowBeatEnd);
            gridRenderer->setWindowBeatEnd(windowBeatEnd);
            
            updateRenderers();
        }
    }

    void PianoRollComponent::mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel)
    {
        // Vertical scroll (change beat window)
        if (!event.mods.isCtrlDown())
        {
            double scrollAmount = wheel.deltaY * 2.0;  // Beats to scroll
            windowBeatStart -= scrollAmount;
            windowBeatEnd -= scrollAmount;

            // Clamp to positive beats
            if (windowBeatStart < 0.0)
            {
                windowBeatStart = 0.0;
                windowBeatEnd = 16.0 * currentZoom;
            }

            staffRenderer->setWindowBeatStart(windowBeatStart);
            staffRenderer->setWindowBeatEnd(windowBeatEnd);

            // Sprint 11: Update playhead renderer window
            playheadRenderer->setWindowBeatStart(windowBeatStart);
            playheadRenderer->setWindowBeatEnd(windowBeatEnd);

            // Sprint 12: Update ruler and grid renderer window
            ruler->setWindowBeatStart(windowBeatStart);
            ruler->setWindowBeatEnd(windowBeatEnd);

            gridRenderer->setWindowBeatStart(windowBeatStart);
            gridRenderer->setWindowBeatEnd(windowBeatEnd);

            updateRenderers();
        }
    }

    void PianoRollComponent::refreshFromBackend()
    {
        // MODE 1 (LIVE): Get real-time MIDI notes from AudioEngine
        // MODE 2 (RECORDING): Get recorded notes from TrackEngine (future)

        if (!audioEngine) return;
        
        // SPRINT 38: Dynamic Overlay Buttons (Show Instrument Name & State)
        auto updateOverlayButton = [&](juce::ToggleButton& btn, int trackIdx, juce::String defaultName) {
            // Slot 0 = Instrument
            // Use isFXSlotOccupied to check presence (faster than getting pointer)
            bool occupied = audioEngine->isFXSlotOccupied(trackIdx, 0);
            
            if (occupied) {
                // Get name
                auto* plugin = audioEngine->getFXPlugin(trackIdx, 0);
                if (plugin) {
                    btn.setButtonText(plugin->getName());
                } else {
                    btn.setButtonText(defaultName + " (Loaded)");
                }
                
                // Visual Feedback: Green for Active
                // (Bypass detection not fully implemented for GoldenGraph yet, assuming Active)
                btn.setColour(juce::ToggleButton::textColourId, juce::Colours::green);
                btn.setColour(juce::ToggleButton::tickColourId, juce::Colours::green);
            } else {
                btn.setButtonText(defaultName);
                btn.setColour(juce::ToggleButton::textColourId, ThemeManager::getColor(ColorToken::TextPrimary));
                btn.setColour(juce::ToggleButton::tickColourId, ThemeManager::getColor(ColorToken::AccentSecondary));
            }
        };
        
        updateOverlayButton(overlayTrack1, 1, "Overlay 2");
        updateOverlayButton(overlayTrack2, 2, "Overlay 3");
        updateOverlayButton(overlayTrack3, 3, "Overlay 4");

        std::vector<PianoRollNote> allNotes;

        // =========================================================
        // MODE 1: LIVE MIDI NOTES (Tape Recorder Style)
        // =========================================================
        
        // SPRINT 37: Check active instruments for visual layering
        // bool track2Active = audioEngine->isFXSlotOccupied(1, 0); // Opus (Removed unused)
        // bool track3Active = audioEngine->isFXSlotOccupied(2, 0); // Kontakt (Removed unused)

        auto liveNotes = audioEngine->getLiveNotes();
        for (const auto& liveNote : liveNotes) {
            PianoRollNote note;
            note.noteId = 0;                                    // Not used for live notes
            note.noteNumber = liveNote.midiNote;                // MIDI note (0-127)
            note.startBeat = liveNote.beatStart;                // Start position in beats
            note.durationBeats = liveNote.beatEnd - liveNote.beatStart;  // Duration
            note.velocity = liveNote.velocity;                  // MIDI velocity
            note.isActive = liveNote.isActive;                  // SPRINT 42: Active status
            
            // Main Track Note (Track 1)
            note.trackIndex = 0;
            allNotes.push_back(note);
            
            // SPRINT 37: Visual Layering (Overlay Tracks) - REMOVED to fix double-layering/phasing artifacts
            // The overlay tracks should only show if they have distinct content (e.g. from backend),
            // not by duplicating the live input.
            /*
            if (track2Active) {
                PianoRollNote overlay = note;
                overlay.trackIndex = 1; // Track 2
                allNotes.push_back(overlay);
            }
            if (track3Active) {
                PianoRollNote overlay = note;
                overlay.trackIndex = 2; // Track 3
                allNotes.push_back(overlay);
            }
            */
        }

        // =========================================================
        // MODE 1B: DETECTED NOTES (Pitch detection from audio - overlay tracks)
        // =========================================================
        auto detectedNotes = audioEngine->getDetectedNotes();
        
        // SPRINT 43: Pitch Detection Smoothing (Prevent Blink)
        // 1. Mark which tracks have a note this frame
        std::set<int> tracksWithNote;
        
        for (const auto& detectedNote : detectedNotes) {
            tracksWithNote.insert(detectedNote.trackIdx);
            
            PianoRollNote note;
            note.noteId = 0;                                    // Not used for detected notes
            note.noteNumber = detectedNote.midiNote;            // Detected pitch as MIDI (0-127)
            note.startBeat = detectedNote.beatStart;            // Start position in beats
            note.durationBeats = detectedNote.beatEnd - detectedNote.beatStart;  // Duration
            note.velocity = static_cast<int>(detectedNote.confidence * 127.0f);  // Map confidence to velocity
            note.trackIndex = detectedNote.trackIdx;            // Track index (2, 3, 4 for overlays)
            
            // Update smoothed state
            smoothedOverlayNotes[note.trackIndex] = note;
            overlayNoteDropoutFrames[note.trackIndex] = 0; // Reset dropout counter
            
            allNotes.push_back(note);
        }

        // 2. Handle dropouts for active tracks that missed a note this frame
        // Iterate over previously known notes
        for (auto it = smoothedOverlayNotes.begin(); it != smoothedOverlayNotes.end(); ) {
            int trackIdx = it->first;
            
            if (tracksWithNote.find(trackIdx) == tracksWithNote.end()) {
                // Note missing this frame!
                overlayNoteDropoutFrames[trackIdx]++;
                
                // Dropout threshold: 12 frames @ 60fps = ~200ms
                if (overlayNoteDropoutFrames[trackIdx] < 12) {
                    // KEEP ALIVE: Push the last known note
                    // We must extend its duration so it looks continuous
                    // But 'durationBeats' is static in the struct.
                    // We can't easily extend 'beatEnd' without access to current time.
                    // However, for visual continuity, just showing the last frame's state is usually enough 
                    // to prevent the "black frame" blink.
                    // Or ideally, we verify if it matches 'audioEngine->getCurrentBeatFromTime()'.
                    
                    // Simple hold: Just re-add the note.
                    allNotes.push_back(it->second);
                    ++it;
                } else {
                    // Timeout -> Remove note
                    it = smoothedOverlayNotes.erase(it);
                }
            } else {
                ++it;
            }
        }

        // =========================================================
        // SPRINT 20: RICH DEMO PATTERN GENERATOR (DISABLED - Using live MIDI)
        // =========================================================
        /*
        std::vector<PianoRollNote> mockNotes;

        // --- Track 0 (Main): Rhythmic Scale Variations ---
        // Bar 1 (Beat 1.0): C Major Scale (Part 1) - QUARTERS
        mockNotes.push_back({ 0, 60, 1.0, 1.0, 100, 0 }); // C4
        mockNotes.push_back({ 0, 62, 2.0, 1.0, 100, 0 }); // D4
        mockNotes.push_back({ 0, 64, 3.0, 1.0, 100, 0 }); // E4
        mockNotes.push_back({ 0, 65, 4.0, 1.0, 100, 0 }); // F4

        // Bar 2 (Beat 5.0): Full C Major Scale - EIGHTHS
        double b = 5.0;
        int scale[] = { 60, 62, 64, 65, 67, 69, 71, 72 }; // C4..C5
        for (int note : scale) {
            mockNotes.push_back({ 0, note, b, 0.5, 100, 0 });
            b += 0.5;
        }

        // Bar 3 (Beat 9.0): Scale Up & Down - SIXTEENTHS
        b = 9.0;
        int fastScale[] = { 60, 62, 64, 65, 67, 69, 71, 72, 71, 69, 67, 65, 64, 62, 60, 60 }; 
        for (int note : fastScale) {
            mockNotes.push_back({ 0, note, b, 0.25, 100, 0 });
            b += 0.25;
        }

        // Bar 4 (Beat 13.0): Long Tones - WHOLE NOTES
        mockNotes.push_back({ 0, 60, 13.0, 4.0, 100, 0 }); // C4
        mockNotes.push_back({ 0, 72, 13.0, 4.0, 100, 0 }); // C5 (Octave)

        // --- Track 1 (Overlay 1): Chords (Half Notes) ---
        // C Major (Beat 1.0)
        mockNotes.push_back({ 0, 60, 1.0, 2.0, 90, 1 }); // C4
        mockNotes.push_back({ 0, 64, 1.0, 2.0, 90, 1 }); // E4
        mockNotes.push_back({ 0, 67, 1.0, 2.0, 90, 1 }); // G4

        // F Major (Beat 3.0)
        mockNotes.push_back({ 0, 65, 3.0, 2.0, 90, 1 }); // F4
        mockNotes.push_back({ 0, 69, 3.0, 2.0, 90, 1 }); // A4
        mockNotes.push_back({ 0, 72, 3.0, 2.0, 90, 1 }); // C5

        // G Major (Beat 5.0)
        mockNotes.push_back({ 0, 67, 5.0, 2.0, 90, 1 }); // G4
        mockNotes.push_back({ 0, 71, 5.0, 2.0, 90, 1 }); // B4
        mockNotes.push_back({ 0, 74, 5.0, 2.0, 90, 1 }); // D5

        // --- Track 2 (Overlay 2): High Melody (Irregular Rhythm) ---
        mockNotes.push_back({ 0, 76, 1.0, 1.5, 95, 2 });  // E5 (Dotted Quarter)
        mockNotes.push_back({ 0, 79, 2.5, 0.5, 95, 2 });  // G5 (Eighth)
        mockNotes.push_back({ 0, 74, 3.0, 0.25, 95, 2 }); // D5 (16th)
        mockNotes.push_back({ 0, 76, 3.25, 0.25, 95, 2 });// E5 (16th)
        mockNotes.push_back({ 0, 72, 3.5, 0.5, 95, 2 });  // C5 (Eighth)
        mockNotes.push_back({ 0, 84, 5.0, 2.0, 95, 2 });  // C6 (Half)

        // --- Track 3 (Overlay 3): Bass Line (Low Register) ---
        mockNotes.push_back({ 0, 36, 1.0, 4.0, 110, 3 }); // C2 (Whole)
        mockNotes.push_back({ 0, 41, 5.0, 2.0, 110, 3 }); // F2 (Half)
        mockNotes.push_back({ 0, 43, 7.0, 1.0, 110, 3 }); // G2 (Quarter)
        mockNotes.push_back({ 0, 43, 8.0, 1.0, 110, 3 }); // G2 (Quarter)
        mockNotes.push_back({ 0, 36, 9.0, 4.0, 110, 3 }); // C2 (Whole)

        // Sprint 10 Phase 6: Viewport Culling - Only render visible notes
        // Filter notes to only include those within current window [windowBeatStart, windowBeatEnd]
        // A note is visible if: noteEnd > windowBeatStart AND noteStart < windowBeatEnd (Intersection)
        int totalMockNotes = static_cast<int>(mockNotes.size());
        int visibleNotes = 0;

        for (const auto& note : mockNotes)
        {
            double noteStart = note.startBeat;
            double noteEnd = note.startBeat + note.durationBeats;

            // Check if note overlaps with visible window
            if (noteEnd > windowBeatStart && noteStart < windowBeatEnd)
            {
                allNotes.push_back(note);
                visibleNotes++;
            }
        }

        // Debug: Show culling efficiency (only log when notes are culled)
        if (visibleNotes < totalMockNotes)
        {
            // Reduced logging frequency or log once per second could be better, but keeping simple
        }

        */

        // 2. LEGACY: Old active notes code (REMOVED - using getLiveNotes() instead)
        /*
        auto activeNotes = audioEngine->getActiveNotes(mainTrackIndex);
        for (const auto& activeNote : activeNotes)
        {
            // Convert ActiveNote to PianoRollNote
            // ActiveNote has: int note, float velocity, int channel
            // PianoRollNote needs: noteId, noteNumber, startBeat, durationBeats, velocity, trackIndex
            PianoRollNote liveNote{
                0,                                                  // noteId
                activeNote.note,                                    // noteNumber
                getPlayheadBeat(),                                  // startBeat
                0.1,                                                // durationBeats
                static_cast<int>(activeNote.velocity * 127.0f),     // velocity
                mainTrackIndex                                      // trackIndex
            };
            allNotes.push_back(liveNote);
        }
        */

        // 3. Set live notes to renderer
        notesRenderer->setNotes(allNotes);
    }

    // Sprint 20: Helper for explicit window positioning
    void PianoRollComponent::setWindowCenterBeat(double centerBeat, double windowLengthBeats)
    {
        double halfWindow = windowLengthBeats * 0.5;
        windowBeatStart = centerBeat - halfWindow;
        windowBeatEnd = centerBeat + halfWindow;

        // Clamp to 0 start
        if (windowBeatStart < 0.0)
        {
            windowBeatStart = 0.0;
            windowBeatEnd = windowLengthBeats;
        }

        // Propagate to all renderers
        staffRenderer->setWindowBeatStart(windowBeatStart);
        staffRenderer->setWindowBeatEnd(windowBeatEnd);

        playheadRenderer->setWindowBeatStart(windowBeatStart);
        playheadRenderer->setWindowBeatEnd(windowBeatEnd);

        ruler->setWindowBeatStart(windowBeatStart);
        ruler->setWindowBeatEnd(windowBeatEnd);

        gridRenderer->setWindowBeatStart(windowBeatStart);
        gridRenderer->setWindowBeatEnd(windowBeatEnd);

        refreshFromBackend(); // Recalculate notes
        updateRenderers();
    }

    void PianoRollComponent::setShowDebugWindowBounds(bool shouldShow)
    {
        gridRenderer->setShowDebugWindowBounds(shouldShow);
    }

    void PianoRollComponent::zoomSliderChanged()
    {
        // Store old center
        double oldCenter = (windowBeatStart + windowBeatEnd) * 0.5;
        
        currentZoom = static_cast<float>(zoomSlider.getValue());
        staffRenderer->setZoomFactor(currentZoom);

        // SPRINT 20 FIX: Calculate window size based on component width
        double pixelsPerBeat = Theme::pixelsPerBeat * currentZoom;
        double contentWidth = static_cast<double>(notesRenderer->getWidth());
        
        // Fallback if width is 0 (start-up)
        if (contentWidth <= 0.0) contentWidth = 1200.0; 

        double newWindowSize = contentWidth / pixelsPerBeat;

        // Apply new window centered on old center
        setWindowCenterBeat(oldCenter, newWindowSize);
    }

    void PianoRollComponent::mainTrackSelectorChanged()
    {
        mainTrackIndex = mainTrackSelector.getSelectedId() - 1;  // 0-based
        notesRenderer->setMainTrackIndex(mainTrackIndex);
        updateRenderers();
    }
    
    void PianoRollComponent::overlayTrackToggled()
    {
        overlayTrackIndices.clear();

        if (overlayTrack1.getToggleState())
            overlayTrackIndices.push_back(1);  // Track 2

        if (overlayTrack2.getToggleState())
            overlayTrackIndices.push_back(2);  // Track 3

        if (overlayTrack3.getToggleState())
            overlayTrackIndices.push_back(3);  // Track 4

        notesRenderer->setOverlayTracks(overlayTrackIndices);
        
        // SPRINT 42: Enable/Disable Pitch Detection in Audio Engine
        if (audioEngine) {
            bool shouldEnableDetection = !overlayTrackIndices.empty();
            audioEngine->setPitchDetectionEnabled(shouldEnableDetection);
        }

        updateRenderers();
    }

    void PianoRollComponent::timerCallback()
    {
        // Sprint 11: 60 FPS refresh + Follow mode + Playhead animation + Backend integration
        refreshFromBackend();

        // LIVE MODE (default): Playhead scrolls continuously in real-time (tape recorder mode)
        // TRANSPORT MODE: When Play pressed, follows timeline position
        if (audioEngine)
        {
            double playheadBeat;

            if (audioEngine->isPlayingTimeline())
            {
                // MODE 3: Follow transport when Play pressed
                playheadBeat = audioEngine->getCurrentBeat();
            }
            else
            {
                // MODE 1: LIVE real-time scrolling (artistic performance tool)
                // Use AudioEngine time to ensure sync with generated notes (Live/detected)
                double currentBeat = audioEngine->getCurrentBeatFromTime();
                double tempo = audioEngine->getTempo();  // BPM (default 120)
                staffRenderer->setTempo(tempo); // Pass current tempo to staff renderer

                // SPRINT 49: MIDI-triggered scroll mode
                // Only advance playhead when there's MIDI activity (notes playing)
                // With a grace period to keep scrolling briefly after notes stop
                if (midiScrollMode)
                {
                    // Check if any track has active notes
                    bool hasActiveNotes = false;
                    for (int trackIdx = 0; trackIdx < 4; ++trackIdx)
                    {
                        auto notes = audioEngine->getActiveNotes(trackIdx);
                        if (!notes.empty())
                        {
                            hasActiveNotes = true;
                            break;
                        }
                    }

                    double currentTime = juce::Time::getMillisecondCounterHiRes() / 1000.0;

                    if (hasActiveNotes)
                    {
                        // MIDI activity detected: update position and timestamp
                        lastMidiActivityBeat = currentBeat;
                        lastMidiActivityTime = currentTime;
                        playheadBeat = currentBeat;
                    }
                    else
                    {
                        // Check if we're still in the grace period
                        double timeSinceLastActivity = currentTime - lastMidiActivityTime;
                        if (timeSinceLastActivity < midiScrollGracePeriod)
                        {
                            // Still in grace period: keep scrolling
                            playheadBeat = currentBeat;
                        }
                        else
                        {
                            // Grace period expired: stop at last known position
                            playheadBeat = lastMidiActivityBeat;
                        }
                    }
                }
                else
                {
                    // Normal mode: continuous scrolling
                    playheadBeat = currentBeat;
                }
            }

            playheadRenderer->setPlayheadBeat(playheadBeat);

            // Sprint 12: Update LoopControlsBar with current playhead beat
            loopControlsBar->setCurrentPlayheadBeat(playheadBeat);
        }

        // Sprint 10: Auto-scroll if Follow mode enabled
        if (followModeEnabled)
        {
            updateFollowMode();
        }

        // Trigger repaint for playhead animation
        repaint();
    }

    void PianoRollComponent::updateRenderers()
    {
        bool t2 = overlayTrack1.getToggleState();
        bool t3 = overlayTrack2.getToggleState();
        
        staffRenderer->setShowTrack2Staff(t2);
        staffRenderer->setShowTrack3Staff(t3);
        
        gridRenderer->setShowTrack2Grid(t2);
        gridRenderer->setShowTrack3Grid(t3);
        
        staffRenderer->repaint();
        gridRenderer->repaint();
        notesRenderer->repaint();
    }

    void PianoRollComponent::setPlayheadBeat(double beat)
    {
        playheadRenderer->setPlayheadBeat(beat);
    }

    double PianoRollComponent::getPlayheadBeat() const
    {
        return playheadRenderer->getPlayheadBeat();
    }

    void PianoRollComponent::followModeToggled()
    {
        int mode = followModeSelector.getSelectedId();
        followModeEnabled = (mode != 1);  // OFF = 1, others = enabled

        // SPRINT 49: MIDI scroll mode is only active when Follow: MIDI (mode 5) is selected
        midiScrollMode = (mode == 5);

        switch (mode)
        {
            case 1: DBG("Follow mode: OFF"); break;
            case 2: DBG("Follow mode: Center"); break;
            case 3: DBG("Follow mode: Right"); break;
            case 4: DBG("Follow mode: Page"); break;
            case 5: DBG("Follow mode: MIDI (scroll only on MIDI activity)"); break;
            default: break;
        }
    }

    void PianoRollComponent::themeSelectorChanged()
    {
        int themeId = themeSelector.getSelectedId();
        PianoRollColorTheme theme;
        juce::Colour staffLineColor;

        switch (themeId)
        {
            case 1: // FIRE
                theme = PianoRollColorTheme::FIRE;
                staffLineColor = juce::Colour(0xFF665500);  // Jaune sombre
                DBG("Theme changed: FIRE (Rouge/Orange)");
                break;
            case 2: // CYBER
                theme = PianoRollColorTheme::CYBER;
                staffLineColor = juce::Colour(0xFF006666);  // Cyan sombre
                DBG("Theme changed: CYBER (Cyan/Violet)");
                break;
            case 3: // MATRIX
                theme = PianoRollColorTheme::MATRIX;
                staffLineColor = juce::Colour(0xFF004400);  // Vert sombre
                DBG("Theme changed: MATRIX (Vert)");
                break;
            case 4: // OCEAN
                theme = PianoRollColorTheme::OCEAN;
                staffLineColor = juce::Colour(0xFF003366);  // Bleu sombre
                DBG("Theme changed: OCEAN (Bleu/Jaune)");
                break;
            case 5: // MOZART
                theme = PianoRollColorTheme::MOZART;
                staffLineColor = juce::Colour(0xFF4A3C28);  // Marron sépia
                DBG("Theme changed: MOZART (Papier Ancien)");
                break;
            default:
                theme = PianoRollColorTheme::FIRE;
                staffLineColor = juce::Colour(0xFF665500);
                break;
        }

        // Apply theme to notes renderer
        notesRenderer->setColorTheme(theme);

        // Apply staff line color
        staffRenderer->setStaffLineColor(staffLineColor);

        // Apply background color for MOZART (papier ancien)
        if (themeId == 5) {
            // MOZART: Fond papier ancien (beige sépia vintage)
            gridRenderer->setBackgroundColor(juce::Colour(0xFFF5E6D3));  // Beige papier ancien
        } else {
            // Other themes: Reset to default Cyberpunk dark background
            gridRenderer->setBackgroundColor(Theme::getPianoRollBackground());
        }

        // Repaint all
        repaint();
    }

    void PianoRollComponent::updateFollowMode()
    {
        // Sprint 10: Multi-mode auto-scroll (Center/Right)
        int mode = followModeSelector.getSelectedId();
        if (mode == 1) return;  // OFF mode - no scroll

        double windowSize = windowBeatEnd - windowBeatStart;
        double currentBeat = getPlayheadBeat();  // Sprint 11: Use getter
        
        // Strategy parameters
        double triggerThreshold = 0.75; // Default forward trigger
        double targetPosition = 0.5;    // Default target position (0.0 = left, 0.5 = center)

        bool shouldScroll = false;

        // Determine target position and trigger threshold based on mode
        switch (mode)
        {
            case 2:  // Center mode
                targetPosition = 0.5;   // Keep Playhead at 50%
                triggerThreshold = 0.6;  // Scroll earlier (60%) for smoother center tracking
                // Actually, for "Center" mode, we usually want it *always* centered or lazily centered.
                // Let's check if it drifted too far from center.
                // If distance from center > 10% of window?
                if (std::abs(currentBeat - (windowBeatStart + windowSize * 0.5)) > (windowSize * 0.25))
                {
                    shouldScroll = true;
                }
                break;

            case 3:  // Right mode (Page turn or push)
                targetPosition = 0.75;
                triggerThreshold = 0.85;
                if (currentBeat > windowBeatStart + (windowSize * triggerThreshold))
                {
                    shouldScroll = true;
                }
                break;

            case 4: // Page Mode (Live Show)
            {
                // Align view to pages of 'windowSize' length
                // Page 0: 0-16, Page 1: 16-32, etc.
                double pageIndex = std::floor(currentBeat / windowSize);
                double newStart = pageIndex * windowSize;
                
                // If current view is not correct page, switch page
                if (std::abs(newStart - windowBeatStart) > 0.1) {
                    setWindowCenterBeat(newStart + windowSize * 0.5, windowSize);
                }
                return; // Custom logic complete
            }

            default:
                break;
        }

        // Also check for backward jump (Loop)
        if (currentBeat < windowBeatStart)
        {
            shouldScroll = true;
        }

        if (shouldScroll)
        {
            setWindowCenterBeat(currentBeat - (windowSize * (targetPosition - 0.5)), windowSize);
            // Wait, setWindowCenterBeat takes a center.
            // If we want playhead at targetPosition (e.g. 0.75):
            // Center of window is 0.5.
            // Beat at Center = Beat at Playhead - (targetPos - 0.5) * Size?
            // Example: Playhead at 10. Size 100. Target 0.75 (75).
            // Window Start should be 10 - 75 = -65. Center = -15.
            // Center = 10 - (0.75 - 0.5) * 100 = 10 - 25 = -15. Correct.
            
            double targetCenter = currentBeat - (windowSize * (targetPosition - 0.5));
            setWindowCenterBeat(targetCenter, windowSize);
        }
    }

    // Sprint 12: Grid and loop methods

    void PianoRollComponent::setGridDivision(GridRenderer::GridDivision division)
    {
        gridRenderer->setGridDivision(division);
    }

    void PianoRollComponent::setTripletMode(bool enabled)
    {
        gridRenderer->setTripletMode(enabled);
    }

    void PianoRollComponent::updateLoopRegion(double startBeat, double endBeat, bool enabled)
    {
        ruler->setLoopRegion(startBeat, endBeat);
        ruler->setLoopEnabled(enabled);
        loopControlsBar->setLoopRegion(startBeat, endBeat);
        loopControlsBar->setLoopEnabled(enabled);
    }

    // ========== SPRINT 14.1: LOOP CAPTURE MODES ==========

    void PianoRollComponent::setLoopStartMode(bool active)
    {
        // Sprint 14.1: Delegate to ruler (it has mouse click capture)
        if (ruler)
            ruler->setLoopStartCaptureMode(active);
    }

    void PianoRollComponent::setLoopEndMode(bool active)
    {
        // Sprint 14.1: Delegate to ruler (it has mouse click capture)
        if (ruler)
            ruler->setLoopEndCaptureMode(active);
    }

    void PianoRollComponent::updateThemeFromGlobal()
    {
        auto globalTheme = ThemeManager::getTheme();
        
        // Map global theme to local PianoRoll theme
        int targetId = 1; // Default: FIRE (Cyberpunk)

        if (globalTheme == ThemeId::Paper)
        {
            targetId = 5; // MOZART (Paper)
        }
        else
        {
            targetId = 1; // FIRE (Cyberpunk)
        }

        // Update selector (this will trigger onChange -> themeSelectorChanged)
        themeSelector.setSelectedId(targetId, juce::sendNotification);
    }

    void PianoRollComponent::mouseDown(const juce::MouseEvent& event)
    {
        // Sprint 14.1: Clicks are now handled by Ruler component
        // This method kept for future extensions (e.g., note editing)
    }

    // Sprint 11: drawPlayhead() removed - now handled by PlayheadRenderer component
}
