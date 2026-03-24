#include "LoopCellsPanel.h"
#include "AudioEngine/AudioEngine.h"
#include "AudioEngine/LoopCellTypes.h"
#include "AudioEngine/LoopDatabase.h"
#include "ThemeManager.h"
#include <cmath>

namespace FastDAW
{
    LoopCellsPanel::LoopCellsPanel(int index, AudioEngine* engine)
        : trackIndex(index)
        , audioEngine(engine)
    {
        // Initialize UI countdown arrays
        for (int i = 0; i < 4; ++i)
        {
            uiCountdown[i] = 0;
            countdownStartBeat[i] = -1.0;  // -1 = not active (using global beat)
            countdownEndBeat[i] = -1.0;    // -1 = no grace period active
            pendingTrigger[i] = false;     // No pending triggers
            previousStates[i] = LoopCellView::State::Stopped;
        }

        // Create 4 cells (index 1-4)
        for (int i = 0; i < 4; ++i)
        {
            cells[i] = std::make_unique<LoopCellView>(i + 1);

            // Connect callbacks
            cells[i]->onTrigger = [this](int cellIndex) {
                onCellTriggered(cellIndex);
            };

            cells[i]->onArmRecord = [this](int cellIndex) {
                onCellArmRecord(cellIndex);
            };

            cells[i]->onLengthChanged = [this](int cellIndex, LoopCellView::LoopLength length) {
                onCellLengthChanged(cellIndex, length);
            };

            cells[i]->onQuantizationChanged = [this](int cellIndex, LoopCellView::Quantization quant) {
                onCellQuantizationChanged(cellIndex, quant);
            };

            // Sprint F-bis: Export MIDI callback
            cells[i]->onExportMidi = [this](int cellIndex) {
                onCellExportMidi(cellIndex);
            };

            // Clear recorded content callback
            cells[i]->onClear = [this](int cellIndex) {
                onCellClear(cellIndex);
            };

            // Sprint H: Scene Tag callback
            cells[i]->onSceneTagChanged = [this](int cellIndex, int sceneTag) {
                onCellSceneTagChanged(cellIndex, sceneTag);
            };

            addAndMakeVisible(cells[i].get());
        }

        // Start 60 FPS timer for position updates
        startTimerHz(60);
    }

    LoopCellsPanel::~LoopCellsPanel()
    {
        stopTimer();
    }

    void LoopCellsPanel::paint(juce::Graphics& g)
    {
        // Background - UI-CP-01: Use PanelBackground token
        g.fillAll(ThemeManager::getColor(ColorToken::PanelBackground));

        // Border - UI-CP-01: Use PanelBorder token
        g.setColour(ThemeManager::getColor(ColorToken::PanelBorder));
        g.drawRect(getLocalBounds(), 1);
    }

    void LoopCellsPanel::resized()
    {
        // HOTFIX: Vertical layout - 4 cells stacked (60px each)
        auto bounds = getLocalBounds().reduced(2);
        const int cellHeight = 60;  // HOTFIX: Fixed 60px per cell

        for (int i = 0; i < 4; ++i)
        {
            auto cellBounds = bounds.removeFromTop(cellHeight).reduced(0, 1);  // 1px vertical spacing
            cells[i]->setBounds(cellBounds);
        }
    }

    // ========== TIMER (60 FPS) ==========

    void LoopCellsPanel::timerCallback()
    {
        // Sprint 15: Poll backend for cell states and positions
        updateCellStates();
        updateCellPositions();
    }

    void LoopCellsPanel::updateCellStates()
    {
        // Sprint 16: Null check with assertion
        if (!audioEngine)
        {
            jassertfalse;
            return;
        }

        // Get current beat from global clock (synchronized)
        // Sprint 54 FIX: Use same clock source as MainWindow/TempoCircle
        // When playing: use sample-based getCurrentBeat()
        // When stopped: use time-based getCurrentBeatFromTime() to keep UI animated
        double currentBeat = audioEngine->isPlaying() ?
            audioEngine->getCurrentBeat() :
            audioEngine->getCurrentBeatFromTime();

        // Poll backend for each cell (0-3, backend 0-indexed)
        for (int cellIndex = 0; cellIndex < 4; ++cellIndex)
        {
            // ========== UI COUNTDOWN MODE (SYNCED TO GLOBAL CLOCK) ==========
            // countdownStartBeat stores a synced start time aligned to the global beat
            // This ensures the countdown flashes in sync with the real tempo/metronome
            if (countdownStartBeat[cellIndex] > 0.0)
            {
                // Get tempo for timing calculation
                double tempo = audioEngine->getTempo();
                double msPerBeat = 60000.0 / tempo;  // Milliseconds per beat

                // Calculate elapsed time since countdown started
                double currentTime = static_cast<double>(juce::Time::getMillisecondCounter());
                double msElapsed = currentTime - countdownStartBeat[cellIndex];

                // Convert to beats elapsed (synced to global clock)
                double beatsElapsed = msElapsed / msPerBeat;
                int beatIndex = static_cast<int>(beatsElapsed);  // 0, 1, 2, 3, 4...
                int remaining = 4 - beatIndex;  // 4, 3, 2, 1, 0...

                // Calculate beat phase for smooth needle animation during countdown
                double beatPhase = std::fmod(beatsElapsed, 1.0);  // 0.0 to 1.0 within each beat

                if (remaining > 0)
                {
                    // Still counting down
                    uiCountdown[cellIndex] = remaining;
                    cells[cellIndex]->setCountdown(remaining);
                    cells[cellIndex]->setState(LoopCellView::State::Waiting);
                    // Skip backend state check - UI countdown has priority
                    continue;
                }
                else
                {
                    // Countdown finished - NOW trigger the backend!
                    uiCountdown[cellIndex] = 0;
                    countdownStartBeat[cellIndex] = 0.0;
                    countdownEndBeat[cellIndex] = currentTime;  // Record when countdown ended

                    // Trigger backend recording NOW (after countdown)
                    if (pendingTrigger[cellIndex])
                    {
                        audioEngine->triggerLoopCell(trackIndex, cellIndex);
                        pendingTrigger[cellIndex] = false;
                        DBG("LoopCellsPanel: Cell " + juce::String(cellIndex + 1) + " countdown FINISHED - TRIGGERING BACKEND NOW");
                    }

                    // Force display to "1/4" immediately after countdown
                    cells[cellIndex]->setPosition(1, 4, 0.0f);
                    cells[cellIndex]->setState(LoopCellView::State::Recording);

                    continue;  // Skip backend state check this frame
                }
            }

            // ========== GRACE PERIOD (force 1/4 for one beat after countdown) ==========
            if (countdownEndBeat[cellIndex] > 0.0)
            {
                double tempo = audioEngine->getTempo();
                double msPerBeat = 60000.0 / tempo;
                double currentTime = static_cast<double>(juce::Time::getMillisecondCounter());
                double msElapsed = currentTime - countdownEndBeat[cellIndex];

                // Force "1/4" display for the first beat
                if (msElapsed < msPerBeat)
                {
                    float progress = static_cast<float>(msElapsed / msPerBeat);
                    cells[cellIndex]->setPosition(1, 4, progress);
                    cells[cellIndex]->setState(LoopCellView::State::Recording);
                    continue;  // Skip backend state check
                }
                else
                {
                    // Grace period over, switch to backend position
                    countdownEndBeat[cellIndex] = 0.0;
                    DBG("LoopCellsPanel: Cell " + juce::String(cellIndex + 1) + " grace period ended, using backend position");
                }
            }

            // ========== BACKEND STATE MODE ==========
            // Query backend state
            LoopCellState backendState = audioEngine->getLoopCellState(trackIndex, cellIndex);

            // Convert backend state to UI state
            LoopCellView::State uiState;
            switch (backendState)
            {
                case LoopCellState::Stopped:   uiState = LoopCellView::State::Stopped; break;
                case LoopCellState::Armed:     uiState = LoopCellView::State::Armed; break;
                case LoopCellState::Waiting:   uiState = LoopCellView::State::Waiting; break;
                case LoopCellState::Recording: uiState = LoopCellView::State::Recording; break;
                case LoopCellState::Playing:   uiState = LoopCellView::State::Playing; break;
                default: uiState = LoopCellView::State::Stopped;
            }

            // Track previous state for next iteration
            previousStates[cellIndex] = uiState;

            // Update UI cell state
            cells[cellIndex]->setState(uiState);

            // Sprint F-bis: Update hasContent flag for export menu
            bool hasContent = audioEngine->hasLoopCellContent(trackIndex, cellIndex);
            cells[cellIndex]->setHasContent(hasContent);

            // Sprint H: Sync scene tag from backend
            int backendSceneTag = audioEngine->getLoopCellSceneTag(trackIndex, cellIndex);
            if (cells[cellIndex]->getSceneTag() != backendSceneTag)
            {
                cells[cellIndex]->setSceneTag(backendSceneTag);
            }
        }
    }

    void LoopCellsPanel::updateCellPositions()
    {
        // Sprint 16: Null check with assertion
        if (!audioEngine)
        {
            jassertfalse;
            return;
        }

        // Poll backend for each cell (0-3, backend 0-indexed)
        for (int cellIndex = 0; cellIndex < 4; ++cellIndex)
        {
            // Skip position update if we're showing UI countdown
            // countdownStartBeat > 0 means we're in UI countdown mode
            if (countdownStartBeat[cellIndex] > 0.0)
            {
                continue;
            }

            // Query backend position
            LoopCellPosition backendPos = audioEngine->getLoopCellPosition(trackIndex, cellIndex);

            // Check if in countdown mode from backend (waiting for recording to start)
            if (backendPos.isCountdown && backendPos.countdownBars > 0)
            {
                // Countdown mode: show "4", "3", "2", "1"
                cells[cellIndex]->setCountdown(backendPos.countdownBars);
            }
            else
            {
                // Normal mode: show bar position "currentBar / totalBars"
                // Pass phase (0.0-1.0) as beatPos for clock needle animation
                cells[cellIndex]->setPosition(backendPos.currentBar + 1, backendPos.totalBars,
                                              static_cast<float>(backendPos.phase));
            }
        }
    }

    void LoopCellsPanel::setTrackIndex(int index)
    {
        trackIndex = index;
    }

    // ========== CALLBACKS ==========

    void LoopCellsPanel::onCellTriggered(int cellIndex)
    {
        // Sprint 16: Null check + bounds validation
        if (!audioEngine)
        {
            DBG("ERROR: LoopCellsPanel audioEngine is null");
            jassertfalse;
            return;
        }

        if (cellIndex < 1 || cellIndex > 4)
        {
            DBG("ERROR: LoopCellsPanel::onCellTriggered - Invalid cellIndex " + juce::String(cellIndex));
            jassertfalse;
            return;
        }

        int backendIndex = cellIndex - 1;  // 1-indexed → 0-indexed

        // === PRIORITY 1: Check if we're in UI countdown mode (before backend was triggered) ===
        // If countdown is active, clicking should CANCEL the countdown without calling backend
        if (pendingTrigger[backendIndex] || countdownStartBeat[backendIndex] > 0.0)
        {
            // UI Countdown active → Cancel it (do NOT call stopLoopCell - backend hasn't started yet)
            uiCountdown[backendIndex] = 0;
            countdownStartBeat[backendIndex] = 0.0;
            countdownEndBeat[backendIndex] = 0.0;
            pendingTrigger[backendIndex] = false;
            cells[backendIndex]->setState(LoopCellView::State::Stopped);
            cells[backendIndex]->setPosition(1, 4, 0.0f);  // Reset position display

            DBG("LoopCellsPanel [Track " + juce::String(trackIndex) + "]: Cell " + juce::String(cellIndex) + " COUNTDOWN CANCELLED (UI only)");
            return;
        }

        // Get current backend state to determine action
        LoopCellState currentState = audioEngine->getLoopCellState(trackIndex, backendIndex);

        if (currentState == LoopCellState::Stopped)
        {
            // Check if cell has recorded content
            bool hasContent = audioEngine->hasLoopCellContent(trackIndex, backendIndex);

            if (hasContent)
            {
                // Has content → Play existing content (preserves MIDI, no countdown)
                audioEngine->playLoopCell(trackIndex, backendIndex);
                DBG("LoopCellsPanel [Track " + juce::String(trackIndex) + "]: Cell " + juce::String(cellIndex) + " PLAY (has content)");
            }
            else
            {
                // No content → Start UI countdown for recording
                // Backend trigger will happen AFTER countdown finishes

                // GLOBAL CLOCK SYNC: Use same clock source as MainWindow/TempoCircle
                // Sprint 54 FIX: When playing use sample-based, when stopped use time-based
                double currentBeat = audioEngine->isPlaying() ?
                    audioEngine->getCurrentBeat() :
                    audioEngine->getCurrentBeatFromTime();
                double tempo = audioEngine->getTempo();

                // Calculate time until next beat boundary (sync with global clock)
                double beatFraction = std::fmod(currentBeat, 1.0);  // 0.0 to 1.0
                double msPerBeat = 60000.0 / tempo;
                double msUntilNextBeat = msPerBeat * (1.0 - beatFraction);

                // Store the start time adjusted to align with next beat
                double currentTime = static_cast<double>(juce::Time::getMillisecondCounter());
                double syncedStartTime = currentTime - (beatFraction * msPerBeat);  // Align to last beat

                // Countdown starts synced to global beat
                uiCountdown[backendIndex] = 4;
                countdownStartBeat[backendIndex] = syncedStartTime;  // Store synced time
                pendingTrigger[backendIndex] = true;  // Will trigger backend when countdown ends
                cells[backendIndex]->setCountdown(4);
                cells[backendIndex]->setState(LoopCellView::State::Waiting);

                DBG("LoopCellsPanel [Track " + juce::String(trackIndex) + "]: Cell " + juce::String(cellIndex) + " COUNTDOWN STARTED (synced to beat " + juce::String(currentBeat, 2) + ")");
            }
        }
        else if (currentState == LoopCellState::Playing || currentState == LoopCellState::Recording)
        {
            // Playing/Recording → Stop (preserves MIDI content)
            // Check hasContent BEFORE stopping for debug
            bool hasContentBefore = audioEngine->hasLoopCellContent(trackIndex, backendIndex);

            audioEngine->stopLoopCell(trackIndex, backendIndex);

            // Check hasContent AFTER stopping for debug
            bool hasContentAfter = audioEngine->hasLoopCellContent(trackIndex, backendIndex);

            // Reset UI state (but backend preserves MIDI)
            uiCountdown[backendIndex] = 0;
            countdownStartBeat[backendIndex] = 0.0;
            countdownEndBeat[backendIndex] = 0.0;
            pendingTrigger[backendIndex] = false;

            DBG("LoopCellsPanel [Track " + juce::String(trackIndex) + "]: Cell " + juce::String(cellIndex) + " STOP - hasContent before=" + juce::String(hasContentBefore ? "YES" : "NO") + ", after=" + juce::String(hasContentAfter ? "YES" : "NO"));
        }
        else if (currentState == LoopCellState::Waiting)
        {
            // Backend Waiting state → Cancel
            audioEngine->stopLoopCell(trackIndex, backendIndex);

            // Reset UI state
            uiCountdown[backendIndex] = 0;
            countdownStartBeat[backendIndex] = 0.0;
            countdownEndBeat[backendIndex] = 0.0;
            pendingTrigger[backendIndex] = false;
            cells[backendIndex]->setState(LoopCellView::State::Stopped);

            DBG("LoopCellsPanel [Track " + juce::String(trackIndex) + "]: Cell " + juce::String(cellIndex) + " CANCEL (backend waiting)");
        }
        else
        {
            // Armed or other → trigger
            audioEngine->triggerLoopCell(trackIndex, backendIndex);
            DBG("LoopCellsPanel [Track " + juce::String(trackIndex) + "]: Cell " + juce::String(cellIndex) + " triggered");
        }
    }

    void LoopCellsPanel::onCellArmRecord(int cellIndex)
    {
        // Sprint 16: Bounds validation (cellIndex 1-4, backend 0-3)
        if (cellIndex < 1 || cellIndex > 4)
        {
            DBG("ERROR: LoopCellsPanel::onCellArmRecord - Invalid cellIndex " + juce::String(cellIndex));
            jassertfalse;  // Debug builds only
            return;
        }

        DBG("LoopCellsPanel [Track " + juce::String(trackIndex) + "]: Cell " + juce::String(cellIndex) + " armed for record");

        // Sprint 15: Arm mode handled UI-side (no backend API)
        // Backend will detect Armed state when cell is triggered
        cells[cellIndex - 1]->setState(LoopCellView::State::Armed);
    }

    void LoopCellsPanel::onCellLengthChanged(int cellIndex, LoopCellView::LoopLength length)
    {
        // Sprint 16: Null check + bounds validation
        if (!audioEngine)
        {
            DBG("ERROR: LoopCellsPanel audioEngine is null");
            jassertfalse;
            return;
        }

        if (cellIndex < 1 || cellIndex > 4)
        {
            DBG("ERROR: LoopCellsPanel::onCellLengthChanged - Invalid cellIndex " + juce::String(cellIndex));
            jassertfalse;
            return;
        }

        // Convert UI enum to backend enum
        LoopCellLength backendLength;
        switch (length)
        {
            case LoopCellView::LoopLength::Bars4:  backendLength = LoopCellLength::Bars4; break;
            case LoopCellView::LoopLength::Bars8:  backendLength = LoopCellLength::Bars8; break;
            case LoopCellView::LoopLength::Bars16: backendLength = LoopCellLength::Bars16; break;
            case LoopCellView::LoopLength::Bars32: backendLength = LoopCellLength::Bars32; break;
            default: backendLength = LoopCellLength::Bars4;
        }

        // Backend call (cellIndex 1-indexed → 0-indexed for backend)
        audioEngine->setLoopCellLength(trackIndex, cellIndex - 1, backendLength);

        DBG("LoopCellsPanel [Track " + juce::String(trackIndex) + "]: Cell " + juce::String(cellIndex) + " length changed to " + juce::String(static_cast<int>(length)) + " bars");
    }

    void LoopCellsPanel::onCellQuantizationChanged(int cellIndex, LoopCellView::Quantization quant)
    {
        // Sprint 16: Null check + bounds validation
        if (!audioEngine)
        {
            DBG("ERROR: LoopCellsPanel audioEngine is null");
            jassertfalse;
            return;
        }

        if (cellIndex < 1 || cellIndex > 4)
        {
            DBG("ERROR: LoopCellsPanel::onCellQuantizationChanged - Invalid cellIndex " + juce::String(cellIndex));
            jassertfalse;
            return;
        }

        // Convert UI enum to backend enum
        LoopQuantization backendQuant;
        switch (quant)
        {
            case LoopCellView::Quantization::Q16:  backendQuant = LoopQuantization::Q16; break;
            case LoopCellView::Quantization::Q32:  backendQuant = LoopQuantization::Q32; break;
            case LoopCellView::Quantization::Q64:  backendQuant = LoopQuantization::Q64; break;
            case LoopCellView::Quantization::Q128: backendQuant = LoopQuantization::Q128; break;
            default: backendQuant = LoopQuantization::Q16;
        }

        // Backend call (cellIndex 1-indexed → 0-indexed for backend)
        audioEngine->setLoopCellQuantization(trackIndex, cellIndex - 1, backendQuant);

        DBG("LoopCellsPanel [Track " + juce::String(trackIndex) + "]: Cell " + juce::String(cellIndex) + " quantization changed to 1/" + juce::String(static_cast<int>(quant)));
    }

    // Sprint F-bis: Export MIDI
    void LoopCellsPanel::onCellExportMidi(int cellIndex)
    {
        if (!audioEngine)
        {
            DBG("ERROR: LoopCellsPanel audioEngine is null");
            return;
        }

        if (cellIndex < 1 || cellIndex > 4)
        {
            DBG("ERROR: LoopCellsPanel::onCellExportMidi - Invalid cellIndex " + juce::String(cellIndex));
            return;
        }

        int backendCellIndex = cellIndex - 1;  // 1-indexed → 0-indexed

        // Get MIDI buffer from backend
        const juce::MidiBuffer* midiBuffer = audioEngine->getLoopCellMidiBuffer(trackIndex, backendCellIndex);
        if (!midiBuffer || midiBuffer->isEmpty())
        {
            DBG("LoopCellsPanel: No MIDI content to export");
            return;
        }

        // Get loop parameters
        double tempo = audioEngine->getTempo();
        double sampleRate = audioEngine->getSampleRate();
        int lengthBars = audioEngine->getLoopCellLengthBars(trackIndex, backendCellIndex);

        // File chooser for export
        auto chooser = std::make_shared<juce::FileChooser>(
            "Export Loop as MIDI",
            juce::File::getSpecialLocation(juce::File::userDesktopDirectory)
                .getChildFile("Loop_Track" + juce::String(trackIndex + 1) + "_Cell" + juce::String(cellIndex) + ".mid"),
            "*.mid"
        );

        chooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
            [this, midiBuffer, tempo, sampleRate, lengthBars, cellIndex, chooser](const juce::FileChooser& fc) {
                auto file = fc.getResult();
                if (file != juce::File{})
                {
                    if (LoopDatabase::exportMidiBufferToFile(*midiBuffer, tempo, sampleRate, lengthBars, file))
                    {
                        DBG("LoopCellsPanel: Exported MIDI to " + file.getFullPathName());
                    }
                    else
                    {
                        DBG("LoopCellsPanel: Failed to export MIDI");
                    }
                }
            });

        DBG("LoopCellsPanel [Track " + juce::String(trackIndex) + "]: Cell " + juce::String(cellIndex) + " export MIDI requested");
    }

    // Clear recorded content
    void LoopCellsPanel::onCellClear(int cellIndex)
    {
        if (!audioEngine)
        {
            DBG("ERROR: LoopCellsPanel audioEngine is null");
            return;
        }

        if (cellIndex < 1 || cellIndex > 4)
        {
            DBG("ERROR: LoopCellsPanel::onCellClear - Invalid cellIndex " + juce::String(cellIndex));
            return;
        }

        int backendCellIndex = cellIndex - 1;  // 1-indexed → 0-indexed

        // Backend call to clear the loop cell
        audioEngine->clearLoopCell(trackIndex, backendCellIndex);

        // Update UI immediately
        cells[backendCellIndex]->setHasContent(false);
        cells[backendCellIndex]->setState(LoopCellView::State::Stopped);

        DBG("LoopCellsPanel [Track " + juce::String(trackIndex) + "]: Cell " + juce::String(cellIndex) + " cleared");
    }

    // Sprint H: Scene Tag changed
    void LoopCellsPanel::onCellSceneTagChanged(int cellIndex, int sceneTag)
    {
        if (!audioEngine)
        {
            DBG("ERROR: LoopCellsPanel audioEngine is null");
            return;
        }

        if (cellIndex < 1 || cellIndex > 4)
        {
            DBG("ERROR: LoopCellsPanel::onCellSceneTagChanged - Invalid cellIndex " + juce::String(cellIndex));
            return;
        }

        int backendCellIndex = cellIndex - 1;  // 1-indexed → 0-indexed

        // Backend call to set the scene tag
        audioEngine->setLoopCellSceneTag(trackIndex, backendCellIndex, sceneTag);

        DBG("LoopCellsPanel [Track " + juce::String(trackIndex) + "]: Cell " + juce::String(cellIndex) + " scene tag set to " + (sceneTag == 0 ? "None" : "Scene " + juce::String(sceneTag)));
    }
}
