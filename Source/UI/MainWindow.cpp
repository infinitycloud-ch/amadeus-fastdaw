#include "MainWindow.h"
#include "ThemeManager.h"
#include "../AudioEngine/Mixer.h"       // SPRINT 44 FIX
#include "../AudioEngine/TrackEngine.h" // SPRINT 44 FIX
#include "../AudioEngine/ProjectManager.h" // Sprint Save: Project management
#include "AudioSettingsPanel.h" // SPRINT 42: Custom Settings Panel
#include "../Exporter.h"

namespace FastDAW
{
    //==============================================================================
    // ContentComponent Implementation
    //==============================================================================

    MainWindow::ContentComponent::ContentComponent(Track* track, AudioEngine* engine)
        : audioEngine(engine)  // Sprint 11: Store for transport callbacks
    {
        // Sprint UI-CP-01: Initialize ThemeManager with default Cyberpunk theme
        ThemeManager::initialise();
        ThemeManager::setTheme(ThemeId::Cyberpunk);  // Default: Cyberpunk 2077

        // Layout containers (no slider - diagonal resize works well)
        addAndMakeVisible(topContainer);
        addAndMakeVisible(bottomContainer);

        // SPRINT 48B: Make topContainer non-opaque for true window transparency
        topContainer.setOpaque(false);

        // Sprint 10: Piano Roll Component with backend connection
        pianoRoll = std::make_unique<PianoRollComponent>(engine);
        topContainer.addAndMakeVisible(pianoRoll.get());  // Add to top container

        // Sprint 16: Track Grid View (grid of 6 TrackPanels)
        trackGridView = std::make_unique<TrackGridView>(engine);
        bottomContainer.addAndMakeVisible(trackGridView.get());  // Add to bottom container

        // Sprint 11: Transport Bar (hidden, used for state/callbacks only)
        transportBar = std::make_unique<TransportBar>();
        // NOT added to visible hierarchy - we use inline buttons instead

        // === TRANSPORT BUTTONS (inline, same style as other buttons) ===

        // Play button - green accent (text only, no unicode)
        playButton.setButtonText("Play");
        playButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xFF00AA44));
        playButton.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
        playButton.onClick = [this, engine]() {
            if (engine)
            {
                if (engine->isPaused())
                {
                    engine->resumePlay();
                    DBG("Transport: Resume playback");
                }
                else
                {
                    engine->startPlay();
                    DBG("Transport: Start playback");
                }
                updateTransportButtonStates();
            }
        };
        addAndMakeVisible(playButton);

        // Stop button - red accent (text only, no unicode)
        stopButton.setButtonText("Stop");
        stopButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xFFCC2222));
        stopButton.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
        stopButton.onClick = [this, engine]() {
            if (engine)
            {
                engine->stopPlay();
                pianoRoll->setPlayheadBeat(0.0);
                DBG("Transport: Stop (playhead reset to 0)");
                updateTransportButtonStates();
            }
        };
        addAndMakeVisible(stopButton);

        // Pause button - yellow/orange accent (text only, no unicode)
        pauseButton.setButtonText("Pause");
        pauseButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xFFCC8800));
        pauseButton.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
        pauseButton.onClick = [this, engine]() {
            if (engine)
            {
                engine->pausePlay();
                DBG("Transport: Pause at beat " + juce::String(engine->getCurrentBeat(), 1));
                updateTransportButtonStates();
            }
        };
        addAndMakeVisible(pauseButton);

        // === TEMPO DISPLAY (inline) ===
        tempoLabel.setText("95 BPM", juce::dontSendNotification);
        tempoLabel.setFont(juce::FontOptions(16.0f, juce::Font::bold));
        tempoLabel.setColour(juce::Label::textColourId, juce::Colour(0xFFFFDD00));
        tempoLabel.setColour(juce::Label::backgroundColourId, juce::Colour(0xFF1A1A1A));
        tempoLabel.setJustificationType(juce::Justification::centred);
        tempoLabel.setEditable(false, true);  // Double-click to edit
        tempoLabel.onTextChange = [this, engine]() {
            juce::String text = tempoLabel.getText().replace("BPM", "").trim();
            double bpm = text.getDoubleValue();
            if (bpm >= 40.0 && bpm <= 240.0 && engine)
            {
                engine->setTempo(bpm);
                tempoSlider.setValue(bpm, juce::dontSendNotification);
            }
        };
        addAndMakeVisible(tempoLabel);

        tempoSlider.setRange(40.0, 240.0, 1.0);
        tempoSlider.setValue(95.0, juce::dontSendNotification);
        tempoSlider.setSliderStyle(juce::Slider::LinearHorizontal);
        tempoSlider.setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
        tempoSlider.setColour(juce::Slider::thumbColourId, juce::Colour(0xFFFFDD00));
        tempoSlider.setColour(juce::Slider::trackColourId, juce::Colour(0xFF333333));
        tempoSlider.onValueChange = [this, engine]() {
            double bpm = tempoSlider.getValue();
            tempoLabel.setText(juce::String((int)bpm) + " BPM", juce::dontSendNotification);
            if (engine) engine->setTempo(bpm);
        };
        addAndMakeVisible(tempoSlider);

        // === SCENE SELECTOR (inline) ===
        for (int i = 1; i <= 8; ++i)
            sceneSelector.addItem("Scene " + juce::String(i), i);
        sceneSelector.setSelectedId(1, juce::dontSendNotification);
        sceneSelector.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xFF1A1A1A));
        sceneSelector.setColour(juce::ComboBox::textColourId, juce::Colour(0xFF00FFFF));
        addAndMakeVisible(sceneSelector);

        launchSceneButton.setButtonText("GO");
        launchSceneButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xFF00FFFF).withAlpha(0.3f));
        launchSceneButton.setColour(juce::TextButton::textColourOffId, juce::Colour(0xFF00FFFF));
        launchSceneButton.onClick = [this, engine]() {
            int selectedScene = sceneSelector.getSelectedId();
            if (engine && selectedScene > 0)
            {
                engine->launchScene(selectedScene);
                DBG("Transport: Launch Scene " + juce::String(selectedScene));
            }
        };
        addAndMakeVisible(launchSceneButton);

        // === TIME SIGNATURE SELECTOR (inline) - Sprint 53 ===
        timeSigSelector.addItem("4/4", 1);
        timeSigSelector.addItem("3/4", 2);
        timeSigSelector.addItem("6/8", 3);
        timeSigSelector.addItem("5/4", 4);
        timeSigSelector.setSelectedId(1, juce::dontSendNotification);
        timeSigSelector.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xFF1A1A1A));
        timeSigSelector.setColour(juce::ComboBox::textColourId, juce::Colour(0xFFFFDD00));  // Yellow like tempo
        timeSigSelector.onChange = [this, engine]() {
            int timeSigNumerator = 4;
            int id = timeSigSelector.getSelectedId();
            if (id == 1) timeSigNumerator = 4;
            else if (id == 2) timeSigNumerator = 3;
            else if (id == 3) timeSigNumerator = 6;
            else if (id == 4) timeSigNumerator = 5;
            // Update TempoCircle with new time signature
            if (tempoCircle)
                tempoCircle->setTimeSigNumerator(timeSigNumerator);
            DBG("Time signature changed to: " + timeSigSelector.getText());
        };
        addAndMakeVisible(timeSigSelector);

        // Keep TransportBar callbacks for compatibility (loop state, etc.)
        transportBar->onTempoChanged = [engine](double bpm) {
            if (engine) engine->setTempo(bpm);
        };

        transportBar->onLaunchScene = [engine](int sceneTag) {
            if (engine)
            {
                engine->launchScene(sceneTag);
                DBG("Transport: Launch Scene " + juce::String(sceneTag));
            }
        };

        // Sprint 12: Connect LoopControlsBar callbacks to backend
        auto* loopControlsBar = pianoRoll->getLoopControlsBar();
        if (loopControlsBar)
        {
            // Sprint 14.1: Toggle capture mode (not immediate capture)
            loopControlsBar->onSetLoopStart = [this](bool active) {
                pianoRoll->setLoopStartMode(active);
                DBG("MainWindow: Loop Start capture mode " + juce::String(active ? "ACTIVE" : "INACTIVE"));
            };

            loopControlsBar->onSetLoopEnd = [this](bool active) {
                pianoRoll->setLoopEndMode(active);
                DBG("MainWindow: Loop End capture mode " + juce::String(active ? "ACTIVE" : "INACTIVE"));
            };

            loopControlsBar->onClearLoop = [this, engine]() {
                if (engine)
                {
                    // Future: Call backend LoopEngine API
                    // engine->getLoopEngine().clearLoop();
                    DBG("Loop: Clear Loop Region");

                    // Update UI to remove loop region
                    pianoRoll->updateLoopRegion(0.0, 0.0, false);
                }
            };

            loopControlsBar->onLoopToggled = [this, engine](bool enabled) {
                if (engine)
                {
                    // Future: Call backend LoopEngine API
                    // engine->getLoopEngine().setLoopEnabled(enabled);
                    DBG("Loop: Toggled " + juce::String(enabled ? "Enabled" : "Disabled"));

                    // Sprint 17: Update TransportBar loop bubble indicator
                    transportBar->setLoopEnabled(enabled);
                }
            };
        }

        // Title label REMOVED (User request: place for Logo)
        // Ideal Logo Size: 400px width x 60px height (Centered)

        // Version label REMOVED (User request: clean look)

        // Sprint 6: Left sidebar - Audio Device Panel
        // SPRINT 1: Removed sidebar left panels (Audio Device + Loop)
        // audioDevicePanel = std::make_unique<AudioDevicePanel>();
        // addAndMakeVisible(audioDevicePanel.get());

        // Sprint 6: Left sidebar - Loop Panel
        // SPRINT 1: Removed sidebar left panels
        // loopPanel = std::make_unique<LoopPanel>();
        // addAndMakeVisible(loopPanel.get());

        // Sprint 16: Mixer Architecture - TrackMixerView embedded in each TrackPanel
        // (Final architecture - no global MixerView needed)
        // Each TrackPanel contains its own TrackMixerView component for volume/pan/FX controls
        // See TrackPanel.cpp for implementation

        // Sprint 6: Right sidebar - Master Section
        // UI Mixer Integration: Pass AudioEngine for backend connection
        masterSection = std::make_unique<MasterSection>(engine);
        bottomContainer.addAndMakeVisible(masterSection.get());

        // Sprint 51: Large Tempo Circle (Cyberpunk style)
        tempoCircle = std::make_unique<TempoCircle>(engine);
        tempoCircle->onTempoChanged = [this](double bpm) {
            tempoSlider.setValue(bpm, juce::dontSendNotification);
            tempoLabel.setText(juce::String((int)bpm) + " BPM", juce::dontSendNotification);
        };
        bottomContainer.addAndMakeVisible(tempoCircle.get());  // Add to bottom container

        // Plugin Browser button - Sprint UI-CP-01: Use button tokens
        pluginBrowserButton.setButtonText("Plugin Browser");
        pluginBrowserButton.setColour(juce::TextButton::buttonColourId, ThemeManager::getColor(ColorToken::ButtonNormal));
        pluginBrowserButton.setColour(juce::TextButton::textColourOffId, ThemeManager::getColor(ColorToken::TextPrimary));
        pluginBrowserButton.onClick = [this]() { pluginBrowserButtonClicked(); };
        addAndMakeVisible(pluginBrowserButton);

        // Audio Settings button - Sprint 22
        audioSettingsButton.setButtonText("Audio Settings");
        audioSettingsButton.setColour(juce::TextButton::buttonColourId, ThemeManager::getColor(ColorToken::ButtonNormal));
        audioSettingsButton.setColour(juce::TextButton::textColourOffId, ThemeManager::getColor(ColorToken::TextPrimary));
        audioSettingsButton.onClick = [this]() { audioSettingsButtonClicked(); };
        addAndMakeVisible(audioSettingsButton);

        // Theme switcher button - Sprint UI-CP-01: Use button tokens
        themeSwitcherButton.setButtonText("Switch Theme");
        themeSwitcherButton.setColour(juce::TextButton::buttonColourId, ThemeManager::getColor(ColorToken::ButtonNormal));
        themeSwitcherButton.setColour(juce::TextButton::textColourOffId, ThemeManager::getColor(ColorToken::TextPrimary));
        themeSwitcherButton.onClick = [this]() { themeSwitcherButtonClicked(); };
        addAndMakeVisible(themeSwitcherButton);

        // SPRINT UI: Custom Banner Image Zone (in Piano Roll area - Sprint 53)
        // Recommended size: 300x80 pixels (or 400x100 for larger displays)
        bannerImageComponent.setImagePlacement(juce::RectanglePlacement::centred | juce::RectanglePlacement::onlyReduceInSize);
        topContainer.addAndMakeVisible(bannerImageComponent);  // Add to Piano Roll container

        loadBannerButton.setButtonText("Load Banner");
        loadBannerButton.setColour(juce::TextButton::buttonColourId, ThemeManager::getColor(ColorToken::ButtonNormal));
        loadBannerButton.setColour(juce::TextButton::textColourOffId, ThemeManager::getColor(ColorToken::TextPrimary));
        loadBannerButton.onClick = [this]() { loadBannerButtonClicked(); };
        addAndMakeVisible(loadBannerButton);

        // Sprint Save: Initialize ProjectManager
        projectManager = std::make_unique<ProjectManager>(engine);

        // Sprint Default Session: Auto-restore previous state on startup
        if (projectManager->loadDefaultSession())
        {
            DBG("Default session restored on startup");
            // Refresh UI to show loaded plugins
            if (trackGridView)
                trackGridView->repaint();
        }
        else
        {
            DBG("No default session found, starting fresh");
        }

        // Sprint Save: Project Save button (Row 2)
        saveProjectButton.setButtonText("Save Project");
        saveProjectButton.setColour(juce::TextButton::buttonColourId, ThemeManager::getColor(ColorToken::ButtonNormal));
        saveProjectButton.setColour(juce::TextButton::textColourOffId, ThemeManager::getColor(ColorToken::TextPrimary));
        saveProjectButton.onClick = [this]() { saveProjectButtonClicked(); };
        addAndMakeVisible(saveProjectButton);

        // Sprint Save: Project Load button (Row 2)
        loadProjectButton.setButtonText("Load Project");
        loadProjectButton.setColour(juce::TextButton::buttonColourId, ThemeManager::getColor(ColorToken::ButtonNormal));
        loadProjectButton.setColour(juce::TextButton::textColourOffId, ThemeManager::getColor(ColorToken::TextPrimary));
        loadProjectButton.onClick = [this]() { loadProjectButtonClicked(); };
        addAndMakeVisible(loadProjectButton);

        // Sprint Save: Template Save button (Row 2)
        saveTemplateButton.setButtonText("Save Template");
        saveTemplateButton.setColour(juce::TextButton::buttonColourId, ThemeManager::getColor(ColorToken::ButtonNormal));
        saveTemplateButton.setColour(juce::TextButton::textColourOffId, ThemeManager::getColor(ColorToken::TextPrimary));
        saveTemplateButton.onClick = [this]() { saveTemplateButtonClicked(); };
        addAndMakeVisible(saveTemplateButton);

        // Sprint Save: Template Load button (Row 2)
        loadTemplateButton.setButtonText("Load Template");
        loadTemplateButton.setColour(juce::TextButton::buttonColourId, ThemeManager::getColor(ColorToken::ButtonNormal));
        loadTemplateButton.setColour(juce::TextButton::textColourOffId, ThemeManager::getColor(ColorToken::TextPrimary));
        loadTemplateButton.onClick = [this]() { loadTemplateButtonClicked(); };
        addAndMakeVisible(loadTemplateButton);

        // DISABLED: Horizontal slider removed (diagonal resize works better)
        // Simple 50/50 split between Piano Roll and Tracks

        setSize(1600, 1600);  // Sprint 9: Increased height for piano roll (900→1600)

        // Sprint 13: Start timer for transport sync (60 FPS)
        startTimerHz(60);
    }

    MainWindow::ContentComponent::~ContentComponent()
    {
        // Sprint 13: Stop timer
        stopTimer();

        // Sprint Default Session: Auto-save state on quit
        if (projectManager)
        {
            projectManager->saveDefaultSession();
            DBG("Default session auto-saved on quit");
        }
    }

    void MainWindow::ContentComponent::resized()
    {
        auto bounds = getLocalBounds();
        const int bottomUIHeight = 90;  // 2 rows of buttons (80) + minimal padding (10) - NO banner gap

        // ========== BOTTOM SECTION: Buttons + Banner (Fixed) ==========
        auto bottomSection = bounds.removeFromBottom(bottomUIHeight);

        // BOTTOM ROW 1: Control buttons (40px height) - VERY BOTTOM
        auto buttonBounds1 = bottomSection.removeFromBottom(40).reduced(10, 2);
        int buttonWidth = 110;  // Smaller buttons to fit more
        int smallButtonWidth = 65;
        int spacing = 6;

        pluginBrowserButton.setBounds(buttonBounds1.removeFromLeft(buttonWidth));
        buttonBounds1.removeFromLeft(spacing);

        audioSettingsButton.setBounds(buttonBounds1.removeFromLeft(buttonWidth));
        buttonBounds1.removeFromLeft(spacing);

        themeSwitcherButton.setBounds(buttonBounds1.removeFromLeft(buttonWidth));
        buttonBounds1.removeFromLeft(spacing);

        loadBannerButton.setBounds(buttonBounds1.removeFromLeft(buttonWidth));

        // BOTTOM ROW 2: Transport + Project buttons (40px height)
        auto buttonBounds2 = bottomSection.removeFromBottom(40).reduced(10, 2);

        // Transport controls (compact)
        playButton.setBounds(buttonBounds2.removeFromLeft(smallButtonWidth));
        buttonBounds2.removeFromLeft(4);
        stopButton.setBounds(buttonBounds2.removeFromLeft(smallButtonWidth));
        buttonBounds2.removeFromLeft(4);
        pauseButton.setBounds(buttonBounds2.removeFromLeft(smallButtonWidth));
        buttonBounds2.removeFromLeft(spacing);

        // Tempo display
        tempoLabel.setBounds(buttonBounds2.removeFromLeft(60));
        buttonBounds2.removeFromLeft(4);
        tempoSlider.setBounds(buttonBounds2.removeFromLeft(80));
        buttonBounds2.removeFromLeft(4);

        // Time signature selector (Sprint 53) - increased width for visibility
        timeSigSelector.setBounds(buttonBounds2.removeFromLeft(60));
        buttonBounds2.removeFromLeft(spacing);

        // Scene launcher
        sceneSelector.setBounds(buttonBounds2.removeFromLeft(80));
        buttonBounds2.removeFromLeft(4);
        launchSceneButton.setBounds(buttonBounds2.removeFromLeft(35));
        buttonBounds2.removeFromLeft(spacing * 2);

        // Project buttons (remaining space)
        saveProjectButton.setBounds(buttonBounds2.removeFromLeft(100));
        buttonBounds2.removeFromLeft(spacing);
        loadProjectButton.setBounds(buttonBounds2.removeFromLeft(100));
        buttonBounds2.removeFromLeft(spacing);
        saveTemplateButton.setBounds(buttonBounds2.removeFromLeft(100));
        buttonBounds2.removeFromLeft(spacing);
        loadTemplateButton.setBounds(buttonBounds2.removeFromLeft(100));

        // Banner Image Zone - now positioned in updateLayout() inside Piano Roll area

        // ========== SIMPLE 50/50 SPLIT: Piano Roll (top) / Tracks (bottom) ==========
        int halfHeight = bounds.getHeight() / 2;

        // Top half: Piano Roll
        topContainer.setBounds(bounds.removeFromTop(halfHeight));

        // Bottom half: Tracks + Transport
        bottomContainer.setBounds(bounds);

        // Update internal layouts
        updateLayout();
    }

    void MainWindow::ContentComponent::pluginBrowserButtonClicked()
    {
        // SPRINT 44: RESTORED Plugin Browser (Manual Loading - HARDCODED MODE)
        if (!pluginBrowser)
        {
            // Create Plugin Browser (floating window)
            pluginBrowser = std::make_unique<PluginBrowser>();

            // SPRINT 44: HARDCODED LIST (No Scanning)
            // User request: "oublier le scan met en dur"
            // We populate the browser instantly with known valid plugins.
            juce::StringArray hardcodedPlugins;
            hardcodedPlugins.add("Pianoteq 8");
            hardcodedPlugins.add("Opus");
            hardcodedPlugins.add("Kontakt 8");
            hardcodedPlugins.add("LA-2 Compressor");
            hardcodedPlugins.add("ValhallaRoom");
            hardcodedPlugins.add("LA-2A Silver");
            
            // Initial population
            pluginBrowser->setAvailablePlugins(hardcodedPlugins);

            // "Rescan" just resets the hardcoded list (instant)
            pluginBrowser->onScanRequested = [this, hardcodedPlugins]() {
                if (pluginBrowser) {
                    pluginBrowser->setAvailablePlugins(hardcodedPlugins);
                    DBG("PluginBrowser: Reset to hardcoded list.");
                }
            };

            // Double-click handler: Load specific files based on name
            pluginBrowser->onPluginDoubleClicked = [this](const juce::String& pluginName) {
                DBG("[FX LOAD] Hardcoded Request: " + pluginName);
                
                juce::String path;
                bool isInstrument = true;
                
                // MAP NAME -> PATH
                if (pluginName == "Pianoteq 8") path = "/Library/Audio/Plug-Ins/Components/Pianoteq 8.component";
                else if (pluginName == "Opus") path = "/Library/Audio/Plug-Ins/VST3/Opus.vst3";
                else if (pluginName == "Kontakt 8") path = "/Library/Audio/Plug-Ins/VST3/Kontakt 8.vst3";
                else if (pluginName == "LA-2 Compressor") { path = "/Library/Audio/Plug-Ins/VST3/uaudio_teletronix_la-2.vst3"; isInstrument = false; }
                else if (pluginName == "ValhallaRoom") { path = "/Library/Audio/Plug-Ins/VST3/ValhallaRoom.vst3"; isInstrument = false; }
                else if (pluginName == "LA-2A Silver") { path = "/Library/Audio/Plug-Ins/VST3/uaudio_teletronix_la-2a_silver.vst3"; isInstrument = false; }
                
                if (path.isEmpty()) return;
                
                // Helper to load file directly (Bypassing Scanner)
                juce::AudioPluginFormatManager formatManager;
                formatManager.addDefaultFormats();
                
                juce::File file(path);
                if (!file.exists()) {
                    juce::AlertWindow::showMessageBoxAsync(juce::AlertWindow::WarningIcon, "Load Error", "File not found: " + path);
                    return;
                }
                
                juce::OwnedArray<juce::PluginDescription> descriptions;
                for (int i = 0; i < formatManager.getNumFormats(); ++i) {
                    formatManager.getFormat(i)->findAllTypesForFile(descriptions, file.getFullPathName());
                    if (descriptions.size() > 0) break;
                }
                
                if (descriptions.isEmpty()) {
                    juce::AlertWindow::showMessageBoxAsync(juce::AlertWindow::WarningIcon, "Load Error", "No plugin types found in file.");
                    return;
                }
                
                // Create Instance
                juce::String error;
                auto instance = formatManager.createPluginInstance(*descriptions.getFirst(), 48000.0, 512, error);
                
                if (instance) {
                    if (audioEngine) {
                        // DEFAULT: Load into Track 1 (Index 0)
                        auto* track = audioEngine->getMixer().getTrack(0);
                        if (isInstrument) track->setInstrument(std::move(instance));
                        else track->setFX(1, std::move(instance)); // Slot 1 for FX
                        
                        audioEngine->getMixer().rebuildGraph();
                        DBG("[FX LOAD] SUCCESS: Loaded " + pluginName);
                    }
                } else {
                    juce::AlertWindow::showMessageBoxAsync(juce::AlertWindow::WarningIcon, "Load Error", "Failed to instantiate: " + error);
                }
            };
        }
        else
        {
            // Toggle visibility
            pluginBrowser->setVisible(!pluginBrowser->isVisible());
            if (pluginBrowser->isVisible()) {
                pluginBrowser->toFront(true);
            }
        }
    }

    void MainWindow::ContentComponent::audioSettingsButtonClicked()
    {
        if (!audioEngine) return;

        juce::DialogWindow::LaunchOptions opt;
        
        // SPRINT 42: Use custom panel with Pitch Detection toggle
        opt.content.setOwned(new AudioSettingsPanel(audioEngine));
        
        opt.content->setSize(500, 600);
        opt.dialogTitle = "Audio Settings";
        opt.dialogBackgroundColour = ThemeManager::getColor(ColorToken::WindowBackground);
        opt.escapeKeyTriggersCloseButton = true;
        opt.useNativeTitleBar = true;
        opt.resizable = false;
        
        opt.launchAsync();
    }

    void MainWindow::ContentComponent::themeSwitcherButtonClicked()
    {
        // Sprint UI-CP-01: Toggle between Cyberpunk and Paper themes
        auto currentTheme = ThemeManager::getTheme();

        if (currentTheme == ThemeId::Cyberpunk)
        {
            ThemeManager::setTheme(ThemeId::Paper);
            DBG("Theme switched to: Paper (Papier Ancien / Mozart)");
        }
        else
        {
            ThemeManager::setTheme(ThemeId::Cyberpunk);
            DBG("Theme switched to: Cyberpunk (Dark/Yellow)");
        }

        // Sprint 22: Sync Piano Roll theme
        if (pianoRoll)
            pianoRoll->updateThemeFromGlobal();

        // Repaint everything
        getTopLevelComponent()->repaint();
    }

    void MainWindow::ContentComponent::loadBannerButtonClicked()
    {
        // SPRINT UI: Load custom banner image
        // Recommended size: 300x80 pixels (or 400x100 for larger displays)
        auto fileChooser = std::make_shared<juce::FileChooser>(
            "Select Banner Image",
            juce::File::getSpecialLocation(juce::File::userPicturesDirectory),
            "*.png;*.jpg;*.jpeg;*.gif;*.bmp"
        );

        fileChooser->launchAsync(
            juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [this, fileChooser](const juce::FileChooser& fc)
            {
                auto result = fc.getResult();
                if (result.existsAsFile())
                {
                    bannerImage = juce::ImageFileFormat::loadFrom(result);
                    if (bannerImage.isValid())
                    {
                        bannerImageComponent.setImage(bannerImage);
                        DBG("Banner image loaded: " + result.getFullPathName());
                        DBG("Image size: " + juce::String(bannerImage.getWidth()) + "x" + juce::String(bannerImage.getHeight()));
                    }
                    else
                    {
                        DBG("Failed to load banner image: " + result.getFullPathName());
                    }
                }
            }
        );
    }

    void MainWindow::ContentComponent::paint(juce::Graphics& g)
    {
        // SPRINT 48B: Conditional background for true window transparency
        // When piano roll opacity is low, don't fill topContainer area to allow desktop to show through
        float pianoRollOpacity = pianoRoll ? pianoRoll->getBackgroundOpacity() : 1.0f;

        if (pianoRollOpacity <= 0.01f)
        {
            // Only fill bottomContainer area (tracks/mixer) - leave topContainer transparent
            g.setColour(ThemeManager::getColor(ColorToken::WindowBackground));
            g.fillRect(bottomContainer.getBounds());
        }
        else
        {
            // Sprint UI-CP-01: Fill entire window with WindowBackground token
            g.fillAll(ThemeManager::getColor(ColorToken::WindowBackground));
        }
    }

    void MainWindow::ContentComponent::timerCallback()
    {
        // Sprint 13: Sync transport state with backend (60 FPS)
        if (!audioEngine)
            return;

        // Update beat position display (Live Sync)
        double currentBeat = audioEngine->isPlaying() ? audioEngine->getCurrentBeat() : audioEngine->getCurrentBeatFromTime();
        transportBar->setPlaybackPosition(currentBeat);

        // Update BPM display (sync slider and label)
        double currentBPM = audioEngine->getTempo();
        transportBar->setBPM(currentBPM);

        // Sprint 51: Sync TempoCircle with beat position
        if (tempoCircle)
        {
            tempoCircle->setBeatPosition(currentBeat);
            tempoCircle->setTempo(currentBPM);
        }

        // Sync tempo UI
        if (std::abs(tempoSlider.getValue() - currentBPM) > 0.5)
        {
            tempoSlider.setValue(currentBPM, juce::dontSendNotification);
            tempoLabel.setText(juce::String((int)currentBPM) + " BPM", juce::dontSendNotification);
        }

        // Update transport button states
        updateTransportButtonStates();
    }

    void MainWindow::ContentComponent::updateTransportButtonStates()
    {
        if (!audioEngine) return;

        bool isPlaying = audioEngine->isPlaying();
        bool isPaused = audioEngine->isPaused();

        // Enable/disable based on state
        playButton.setEnabled(!isPlaying);
        stopButton.setEnabled(isPlaying || isPaused);
        pauseButton.setEnabled(isPlaying);

        // Visual feedback - highlight active state
        if (isPlaying)
        {
            playButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xFF00FF66).withAlpha(0.5f));
        }
        else
        {
            playButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xFF1A3A1A));
        }
    }

    // Sprint Save: Project Save callback
    // If a project is already open, save directly. Otherwise, show Save As dialog.
    void MainWindow::ContentComponent::saveProjectButtonClicked()
    {
        if (!projectManager) return;

        // Check if we already have a project path (previously saved or loaded)
        juce::String currentPath = projectManager->getCurrentProjectPath();

        if (currentPath.isNotEmpty())
        {
            // Direct save to existing file
            juce::File existingFile(currentPath);
            if (projectManager->saveProject(existingFile))
            {
                DBG("Project saved: " + currentPath);
                // Silent save - no popup for quick workflow
            }
            else
            {
                juce::AlertWindow::showMessageBoxAsync(
                    juce::AlertWindow::WarningIcon,
                    "Save Error",
                    "Failed to save project."
                );
            }
        }
        else
        {
            // No existing project - show Save As dialog
            auto fileChooser = std::make_shared<juce::FileChooser>(
                "Save Project As",
                projectManager->getProjectsFolder(),
                "*" + ProjectManager::getProjectExtension()
            );

            fileChooser->launchAsync(
                juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
                [this, fileChooser](const juce::FileChooser& fc)
                {
                    auto result = fc.getResult();
                    if (result != juce::File())
                    {
                        // Ensure .fdaw extension
                        juce::File saveFile = result;
                        if (!saveFile.hasFileExtension(ProjectManager::getProjectExtension()))
                        {
                            saveFile = saveFile.withFileExtension(ProjectManager::getProjectExtension().substring(1));
                        }

                        if (projectManager->saveProject(saveFile))
                        {
                            juce::AlertWindow::showMessageBoxAsync(
                                juce::AlertWindow::InfoIcon,
                                "Project Saved",
                                "Project saved successfully:\n" + saveFile.getFileName()
                            );
                        }
                        else
                        {
                            juce::AlertWindow::showMessageBoxAsync(
                                juce::AlertWindow::WarningIcon,
                                "Save Error",
                                "Failed to save project."
                            );
                        }
                    }
                }
            );
        }
    }

    // Sprint Save: Project Load callback
    void MainWindow::ContentComponent::loadProjectButtonClicked()
    {
        if (!projectManager) return;

        auto fileChooser = std::make_shared<juce::FileChooser>(
            "Load Project",
            projectManager->getProjectsFolder(),
            "*" + ProjectManager::getProjectExtension()
        );

        fileChooser->launchAsync(
            juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [this, fileChooser](const juce::FileChooser& fc)
            {
                auto result = fc.getResult();
                if (result.existsAsFile())
                {
                    if (projectManager->loadProject(result))
                    {
                        // Refresh UI after loading
                        if (trackGridView) trackGridView->repaint();
                        if (masterSection) masterSection->repaint();
                        if (pianoRoll) pianoRoll->repaint();

                        juce::AlertWindow::showMessageBoxAsync(
                            juce::AlertWindow::InfoIcon,
                            "Project Loaded",
                            "Project loaded successfully:\n" + result.getFileName()
                        );
                    }
                    else
                    {
                        juce::AlertWindow::showMessageBoxAsync(
                            juce::AlertWindow::WarningIcon,
                            "Load Error",
                            "Failed to load project."
                        );
                    }
                }
            }
        );
    }

    // Sprint Save: Template Save callback
    void MainWindow::ContentComponent::saveTemplateButtonClicked()
    {
        if (!projectManager) return;

        // Show input dialog for template name
        auto* alertWindow = new juce::AlertWindow(
            "Save Template",
            "Enter a name for this template:",
            juce::AlertWindow::QuestionIcon
        );

        alertWindow->addTextEditor("templateName", "", "Template Name:");
        alertWindow->addButton("Save", 1, juce::KeyPress(juce::KeyPress::returnKey));
        alertWindow->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));

        alertWindow->enterModalState(true, juce::ModalCallbackFunction::create(
            [this, alertWindow](int result)
            {
                if (result == 1)
                {
                    juce::String templateName = alertWindow->getTextEditorContents("templateName").trim();
                    if (templateName.isNotEmpty())
                    {
                        if (projectManager->saveAsTemplate(templateName))
                        {
                            juce::AlertWindow::showMessageBoxAsync(
                                juce::AlertWindow::InfoIcon,
                                "Template Saved",
                                "Template '" + templateName + "' saved successfully."
                            );
                        }
                        else
                        {
                            juce::AlertWindow::showMessageBoxAsync(
                                juce::AlertWindow::WarningIcon,
                                "Save Error",
                                "Failed to save template."
                            );
                        }
                    }
                }
                delete alertWindow;
            }
        ), true);
    }

    // Sprint Save: Template Load callback
    void MainWindow::ContentComponent::loadTemplateButtonClicked()
    {
        if (!projectManager) return;

        juce::StringArray templates = projectManager->getAvailableTemplates();

        if (templates.isEmpty())
        {
            juce::AlertWindow::showMessageBoxAsync(
                juce::AlertWindow::InfoIcon,
                "No Templates",
                "No templates found.\nSave a template first using 'Save Template'."
            );
            return;
        }

        // Show popup menu with available templates
        juce::PopupMenu menu;
        menu.addSectionHeader("Available Templates");

        for (int i = 0; i < templates.size(); ++i)
        {
            menu.addItem(i + 1, templates[i]);
        }

        menu.showMenuAsync(juce::PopupMenu::Options(),
            [this, templates](int result)
            {
                if (result > 0 && result <= templates.size())
                {
                    juce::String templateName = templates[result - 1];

                    if (projectManager->loadTemplate(templateName))
                    {
                        // Refresh UI after loading
                        if (trackGridView) trackGridView->repaint();
                        if (masterSection) masterSection->repaint();
                        if (pianoRoll) pianoRoll->repaint();

                        juce::AlertWindow::showMessageBoxAsync(
                            juce::AlertWindow::InfoIcon,
                            "Template Loaded",
                            "Template '" + templateName + "' loaded successfully.\n\nThis is a new project based on the template."
                        );
                    }
                    else
                    {
                        juce::AlertWindow::showMessageBoxAsync(
                            juce::AlertWindow::WarningIcon,
                            "Load Error",
                            "Failed to load template."
                        );
                    }
                }
            }
        );
    }

    // File Association: Load project from file
    bool MainWindow::ContentComponent::loadProjectFromFile(const juce::File& file)
    {
        if (!projectManager) return false;

        if (projectManager->loadProject(file))
        {
            // Refresh UI after loading
            if (trackGridView) trackGridView->repaint();
            if (masterSection) masterSection->repaint();
            if (pianoRoll) pianoRoll->repaint();

            DBG("Project loaded from file association: " + file.getFullPathName());
            return true;
        }
        return false;
    }

    void MainWindow::ContentComponent::updateLayout()
    {
        // SLIDER PIANOROLL/MIXER: Update internal layouts when resized

        // ========== TOP CONTAINER: Piano Roll + Banner ==========
        auto topBounds = topContainer.getLocalBounds();

        // Banner Image Zone in Piano Roll area (Sprint 53)
        // Positioned at center-bottom of Piano Roll
        const int bannerWidth = 400;
        const int bannerHeight = 100;
        if (bannerImage.isValid())
        {
            // Show banner centered at bottom of Piano Roll area
            int bannerX = (topBounds.getWidth() - bannerWidth) / 2;
            int bannerY = topBounds.getHeight() - bannerHeight - 20;  // 20px margin from bottom
            bannerImageComponent.setBounds(bannerX, bannerY, bannerWidth, bannerHeight);
        }
        else
        {
            // Hide when no image loaded
            bannerImageComponent.setBounds(0, 0, 0, 0);
        }

        pianoRoll->setBounds(topBounds);

        // ========== BOTTOM CONTAINER: Mixer Only (Transport is now at very bottom) ==========
        auto mixerBounds = bottomContainer.getLocalBounds();

        // MASTER LARGEUR: Flexible (can compact more than tracks)
        const int minMasterWidth = 120;   // Minimum for compact layout
        const int maxMasterWidth = 180;   // Maximum (smaller than track width)
        const int numTracks = 6;

        // Calculate proportional width (1/7th of available space)
        int availableWidth = mixerBounds.getWidth();
        int masterWidth = availableWidth / (numTracks + 1);

        // Clamp to min/max
        masterWidth = juce::jlimit(minMasterWidth, maxMasterWidth, masterWidth);

        // Sprint 51: Master Section + Tempo Circle stacked vertically on the right
        auto rightSideArea = mixerBounds.removeFromRight(masterWidth);

        // TempoCircle takes bottom portion (square based on width)
        int tempoCircleHeight = masterWidth;  // Square shape
        auto tempoArea = rightSideArea.removeFromBottom(tempoCircleHeight);
        tempoCircle->setBounds(tempoArea);

        // MasterSection takes remaining top portion
        masterSection->setBounds(rightSideArea);

        // Track Grid View takes remaining area
        trackGridView->setBounds(mixerBounds);
    }

    //==============================================================================
    // MainWindow Implementation
    //==============================================================================

    MainWindow::MainWindow(const juce::String& name, Track* track, AudioEngine* engine)
        : DocumentWindow(name,
                        ThemeManager::getColor(ColorToken::WindowBackground),  // Sprint UI-CP-01
                        DocumentWindow::allButtons)
        , audioTrack(track)
    {
        setUsingNativeTitleBar(true);

        // SPRINT 48B: Enable true window transparency on macOS
        // This allows the desktop to show through when opacity is 0
        setOpaque(false);

        // Sprint 10: Pass Track + AudioEngine to ContentComponent
        content = std::make_unique<ContentComponent>(track, engine);
        setContentOwned(content.get(), true);

        // SPRINT 48B: Make content component non-opaque for transparency chain
        content->setOpaque(false);

        #if JUCE_IOS || JUCE_ANDROID
            setFullScreen(true);
        #else
            setResizable(true, true);  // Resizable for Sprint 5
            centreWithSize(getWidth(), getHeight());
        #endif

        setVisible(true);

        DBG("MainWindow created with full UI assembly (Sprint 6)");
    }

    MainWindow::~MainWindow()
    {
        // Cleanup
    }

    void MainWindow::closeButtonPressed()
    {
        juce::JUCEApplication::getInstance()->systemRequestedQuit();
    }

    // File Association: Load project from file path (called when app opens .fdaw file)
    bool MainWindow::loadProjectFile(const juce::File& file)
    {
        if (content)
        {
            return content->loadProjectFromFile(file);
        }
        return false;
    }
}
