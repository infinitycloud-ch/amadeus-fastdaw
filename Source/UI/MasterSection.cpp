#include "MasterSection.h"
#include "../AudioEngine/AudioEngine.h"
#include "../AudioEngine/Mixer.h"
#include "../AudioEngine/MasterBus.h"
#include "../AudioEngine/MeteringProcessor.h"
#include "ThemeManager.h"
#include <cmath>

namespace FastDAW
{
    MasterSection::MasterSection(AudioEngine* engine)
        : audioEngine(engine)
        , isClipping(false)
    {
        // CYBERPUNK 2077: MASTER label in dominant YELLOW
        titleLabel.setText("MASTER", juce::dontSendNotification);
        titleLabel.setFont(juce::FontOptions(20.0f, juce::Font::bold));  // +2pt for readability
        titleLabel.setColour(juce::Label::textColourId, ThemeManager::getColor(ColorToken::AccentPrimary));  // JAUNE
        titleLabel.setJustificationType(juce::Justification::centred);
        addAndMakeVisible(titleLabel);

        // VU Meter
        vuMeter = std::make_unique<VUMeterComponent>();
        addAndMakeVisible(vuMeter.get());

        // Volume fader (vertical slider) - UI-CP-01: Use FaderThumb/FaderTrack tokens
        volumeFader.setSliderStyle(juce::Slider::LinearVertical);
        volumeFader.setRange(-60.0, 6.0, 0.1);  // dBFS
        volumeFader.setValue(0.0, juce::dontSendNotification);  // 0 dB default (use dontSendNotification)
        volumeFader.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        volumeFader.setColour(juce::Slider::trackColourId, ThemeManager::getColor(ColorToken::FaderTrack));
        volumeFader.onValueChange = [this]() { volumeSliderChanged(); };

        // Set the backend to 0 dB (matches slider)
        if (engine) {
            float linear = dbToLinear(0.0f);
            engine->setMasterVolume(linear);
        }
        
        addAndMakeVisible(volumeFader);

        // Sprint C: Record button (Cyberpunk RED when recording)
        recordButton.setButtonText("REC");
        recordButton.setColour(juce::TextButton::buttonColourId, ThemeManager::getColor(ColorToken::PanelBackground));
        recordButton.setColour(juce::TextButton::textColourOffId, juce::Colours::red);
        recordButton.onClick = [this]() { recordButtonClicked(); };
        addAndMakeVisible(recordButton);

        // Record duration label
        recordDurationLabel.setText("00:00", juce::dontSendNotification);
        recordDurationLabel.setFont(juce::FontOptions(12.0f));  // +2pt
        recordDurationLabel.setColour(juce::Label::textColourId, ThemeManager::getColor(ColorToken::TextSecondary));
        recordDurationLabel.setJustificationType(juce::Justification::centred);
        recordDurationLabel.setVisible(false);  // Only visible when recording
        addAndMakeVisible(recordDurationLabel);

        // Sprint 57: Single MASTERING button opens UnifiedMasteringDashboard
        masteringButton.setButtonText("MASTERING");
        masteringButton.setColour(juce::TextButton::buttonColourId, ThemeManager::getColor(ColorToken::AccentPrimary));  // Yellow
        masteringButton.setColour(juce::TextButton::textColourOffId, juce::Colours::black);
        masteringButton.setTooltip("Open Mastering & Exports Dashboard (Ozone 11 + Library)");
        masteringButton.onClick = [this]() { openUnifiedMasteringDashboard(); };
        addAndMakeVisible(masteringButton);

        // Volume label (dB value) - Visible and sized for 540px height
        volumeLabel.setText("0.0 dB", juce::dontSendNotification);
        volumeLabel.setFont(juce::FontOptions(13.0f));  // +2pt for readability
        volumeLabel.setColour(juce::Label::textColourId, ThemeManager::getColor(ColorToken::TextPrimary));
        volumeLabel.setJustificationType(juce::Justification::centred);
        addAndMakeVisible(volumeLabel);

        // Start timer for VU meter polling (120 Hz for ultra-smooth Cyberpunk animation)
        startTimerHz(120);

        DBG("MasterSection created");
    }

    MasterSection::~MasterSection()
    {
        stopTimer();
    }

    void MasterSection::paint(juce::Graphics& g)
    {
        auto bounds = getLocalBounds();

        // SPRINT 1 + UI-CP-01: Cyberpunk gradient background (vertical, dark to accent)
        juce::ColourGradient gradient(
            ThemeManager::getColor(ColorToken::PanelBackground),  // Top: Dark panel
            0.0f, 0.0f,
            ThemeManager::getColor(ColorToken::AccentPrimary).withAlpha(0.15f),  // Bottom: Subtle yellow glow
            0.0f, static_cast<float>(bounds.getHeight()),
            false
        );
        g.setGradientFill(gradient);
        g.fillAll();

        // CYBERPUNK 2077: JAUNE néon border (dominant color)
        auto yellow = ThemeManager::getColor(ColorToken::AccentPrimary);  // JAUNE

        // Outer glow
        g.setColour(yellow.withAlpha(0.2f));
        g.drawRect(bounds.toFloat().expanded(2), 2.0f);

        // Mid glow
        g.setColour(yellow.withAlpha(0.5f));
        g.drawRect(bounds.toFloat().expanded(1), 1.5f);

        // Main border - bright JAUNE
        g.setColour(yellow);
        g.drawRect(bounds.toFloat(), 2.0f);

        // Sprint 19: Clip indicator (red LED with 4-layer glow)
        if (isClipping && !clipIndicatorBounds.isEmpty()) {
            auto clipRect = clipIndicatorBounds.toFloat();

            // 4-layer glow (NeonBorder style)
            g.setColour(juce::Colours::red.withAlpha(0.2f));
            g.fillEllipse(clipRect.expanded(8.0f));

            g.setColour(juce::Colours::red.withAlpha(0.4f));
            g.fillEllipse(clipRect.expanded(5.0f));

            g.setColour(juce::Colours::red.withAlpha(0.7f));
            g.fillEllipse(clipRect.expanded(3.0f));

            // Core LED
            g.setColour(juce::Colours::red);
            g.fillEllipse(clipRect);
        }
    }

    void MasterSection::resized()
    {
        // FLEXIBLE WIDTH: Vertical Cyberpunk layout (120px - 180px)
        auto bounds = getLocalBounds();
        int width = bounds.getWidth();

        // Adaptive margins based on width
        int margin = juce::jmin(10, width / 12);  // 10px max, scales down for narrow widths
        bounds = bounds.reduced(margin);

        // Title at top (adaptive height)
        int titleHeight = juce::jmin(35, width / 4);  // Scales down for narrow widths
        auto titleBounds = bounds.removeFromTop(titleHeight);
        titleLabel.setBounds(titleBounds);
        bounds.removeFromTop(3);

        // Sprint C: Record button (below title)
        auto recBounds = bounds.removeFromTop(28);
        recordButton.setBounds(recBounds.reduced(10, 2));
        bounds.removeFromTop(2);

        // Record duration label (below REC button, only when recording)
        auto durationBounds = bounds.removeFromTop(16);
        recordDurationLabel.setBounds(durationBounds);
        bounds.removeFromTop(2);

        // Sprint 57: Single MASTERING button (full width)
        auto masterBounds = bounds.removeFromTop(32);
        masteringButton.setBounds(masterBounds.reduced(8, 2));
        bounds.removeFromTop(4);

        // Volume label at bottom (show only if width > 140px)
        if (width > 140) {
            volumeLabel.setVisible(true);
            auto labelBounds = bounds.removeFromBottom(20);
            volumeLabel.setBounds(labelBounds);
            bounds.removeFromBottom(3);
        } else {
            volumeLabel.setVisible(false);  // Hide for very compact layout
        }

        // Calculate remaining space for VU meter and fader
        int remainingHeight = bounds.getHeight();

        // VU meter takes 75% of remaining space
        int vuHeight = static_cast<int>(remainingHeight * 0.75);
        auto vuArea = bounds.removeFromTop(vuHeight);
        clipIndicatorBounds = vuArea.removeFromTop(15).withSizeKeepingCentre(12, 12);
        vuArea.removeFromTop(3);

        // Adaptive VU meter padding (scales with width)
        int vuPadding = juce::jmax(5, width / 10);  // Min 5px, scales up with width
        vuMeter->setBounds(vuArea.reduced(vuPadding, 0));

        bounds.removeFromTop(3);

        // Volume fader takes remaining space (25%)
        volumeFader.setSliderStyle(juce::Slider::LinearVertical);  // Vertical
        auto faderArea = bounds;

        // Adaptive fader padding (scales with width)
        int faderPadding = juce::jmax(30, width / 3);  // Min 30px, scales up with width
        volumeFader.setBounds(faderArea.reduced(faderPadding, 0));
    }

    float MasterSection::getVolume() const
    {
        // Convert dBFS to linear (0-1)
        float db = static_cast<float>(volumeFader.getValue());
        return dbToLinear(db);
    }

    float MasterSection::getVolumeDB() const
    {
        return static_cast<float>(volumeFader.getValue());
    }

    void MasterSection::volumeSliderChanged()
    {
        if (!audioEngine) return;

        float db = getVolumeDB();
        float linear = getVolume();

        // Update label with dB suffix
        volumeLabel.setText(juce::String(db, 1) + " dB", juce::dontSendNotification);

        // Sprint 23: Use unified API (works in both GoldenGraph and Mixer modes)
        audioEngine->setMasterVolume(linear);

        DBG("MasterSection: Volume = " + juce::String(db, 1) + " dB (" +
            juce::String(linear, 3) + " linear)");

        // Notify callback (backward compatibility)
        if (onVolumeChanged)
            onVolumeChanged(db);
    }

    void MasterSection::recordButtonClicked()
    {
        if (!audioEngine) return;

        auto& masterBus = audioEngine->getMixer().getMasterBus();

        if (masterBus.isRecording()) {
            // Stop recording
            masterBus.stopRecording();
            isRecordingState = false;

            // Reset button appearance
            recordButton.setButtonText("REC");
            recordButton.setColour(juce::TextButton::buttonColourId, ThemeManager::getColor(ColorToken::PanelBackground));
            recordDurationLabel.setVisible(false);

            // AUTO SAVE: Save directly to ~/Music/FastDAW Exports without dialog
            auto exportsFolder = juce::File::getSpecialLocation(juce::File::userMusicDirectory)
                .getChildFile("FastDAW Exports");

            // Create exports folder if it doesn't exist
            if (!exportsFolder.exists()) {
                exportsFolder.createDirectory();
            }

            // Generate unique filename with timestamp
            auto now = juce::Time::getCurrentTime();
            auto timestamp = now.formatted("%Y%m%d_%H%M%S");
            auto fileName = "Recording_" + timestamp + ".wav";
            auto exportFile = exportsFolder.getChildFile(fileName);

            // Export the recording
            if (masterBus.exportRecording(exportFile)) {
                DBG("MasterSection: Recording AUTO-SAVED to " + exportFile.getFullPathName());
            } else {
                DBG("MasterSection: Auto-save export failed");
            }

            DBG("MasterSection: Recording stopped");

            if (onRecordStateChanged)
                onRecordStateChanged(false);
        } else {
            // Start recording
            masterBus.startRecording();
            isRecordingState = true;

            // Update button appearance (bright red when recording)
            recordButton.setButtonText("STOP");
            recordButton.setColour(juce::TextButton::buttonColourId, juce::Colours::red);
            recordButton.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
            recordDurationLabel.setVisible(true);

            DBG("MasterSection: Recording started");

            if (onRecordStateChanged)
                onRecordStateChanged(true);
        }

        repaint();
    }

    void MasterSection::updateFromBackend()
    {
        if (!audioEngine) return;

        // Sprint C: Update recording duration display
        if (isRecordingState) {
            auto& masterBus = audioEngine->getMixer().getMasterBus();
            double duration = masterBus.getRecordedDuration();
            int minutes = static_cast<int>(duration) / 60;
            int seconds = static_cast<int>(duration) % 60;
            recordDurationLabel.setText(
                juce::String::formatted("%02d:%02d", minutes, seconds),
                juce::dontSendNotification
            );
        }

        float levelPeak = 0.0f;
        float levelRMS = 0.0f;

        // Read levels from GoldenGraph metering or Mixer depending on mode
        if (audioEngine->isGoldenGraphActive()) {
            // GoldenGraph mode: read from metering node
            auto meteringNode = audioEngine->getGoldenMeteringNode();
            if (meteringNode && meteringNode->getProcessor()) {
                auto* metering = dynamic_cast<MeteringProcessor*>(meteringNode->getProcessor());
                if (metering) {
                    levelPeak = metering->getLevelPeak();
                    levelRMS = metering->getLevelRMS();
                }
            }
        } else {
            // Mixer mode: read from MasterBus
            auto& masterBus = audioEngine->getMixer().getMasterBus();
            levelPeak = masterBus.getLevelPeak();
            levelRMS = masterBus.getLevelRMS();
        }

        // DEBUG - unconditional to see what's happening
        static int dbgUI = 0;
        if (++dbgUI % 60 == 0) {  // Every ~0.5 sec at 120Hz
            DBG("MasterSection UI: peak=" << levelPeak << " rms=" << levelRMS << " isGolden=" << (audioEngine->isGoldenGraphActive() ? 1 : 0));
        }

        vuMeter->setLevel(levelPeak, levelRMS);

        // Sprint 19: Detect clipping (peak >= 1.0 = 0 dBFS)
        bool wasClipping = isClipping;
        isClipping = (levelPeak >= 0.99f);  // 0.99 threshold for safety

        if (wasClipping != isClipping) {
            repaint();  // Redraw clip indicator
        }

        // Note: We don't read back volume from backend to avoid slider bounce
        // UI is the source of truth for volume slider position
    }

    void MasterSection::timerCallback()
    {
        // UI Mixer Integration: Poll backend at 30 FPS
        updateFromBackend();

        // Sync volume from backend once after startup/session load
        // We wait a few timer cycles to ensure session is fully restored
        static int syncDelayCounter = 0;
        if (!hasInitialVolumeSync && audioEngine) {
            syncDelayCounter++;
            // Wait ~0.5 seconds (60 cycles at 120Hz) for session to load
            if (syncDelayCounter >= 60) {
                syncVolumeFromBackend();
                hasInitialVolumeSync = true;
            }
        }
    }

    void MasterSection::syncVolumeFromBackend()
    {
        if (!audioEngine) return;

        // Read current master volume from backend (returns dB)
        float db = audioEngine->getMasterVolumeDB();

        // Update slider without triggering callback (to avoid sending value back to backend)
        volumeFader.setValue(db, juce::dontSendNotification);

        // Update label
        volumeLabel.setText(juce::String(db, 1) + " dB", juce::dontSendNotification);

        DBG("MasterSection: Synced volume from backend = " + juce::String(db, 1) + " dB");
    }

    float MasterSection::linearToDb(float linear) const
    {
        if (linear <= 0.0f)
            return -60.0f;
        return 20.0f * std::log10(linear);
    }

    float MasterSection::dbToLinear(float db) const
    {
        // -60 dB or below = silence (0.0 linear gain)
        if (db <= -60.0f)
            return 0.0f;

        return std::pow(10.0f, db / 20.0f);
    }

    void MasterSection::openUnifiedMasteringDashboard()
    {
        // Create unified mastering dashboard window if needed
        if (!unifiedMasteringWindow) {
            unifiedMasteringWindow = std::make_unique<UnifiedMasteringWindow>();
            unifiedMasteringWindow->getDashboard()->setAudioEngine(audioEngine);
        }

        // Refresh the library content
        unifiedMasteringWindow->getDashboard()->refreshLibrary();

        // Show and bring to front
        unifiedMasteringWindow->setVisible(true);
        unifiedMasteringWindow->toFront(true);

        DBG("MasterSection: Opening Unified Mastering & Exports Dashboard");
    }
}
