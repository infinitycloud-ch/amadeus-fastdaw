#include <JuceHeader.h>
#include "UI/MainWindow.h"
#include "AudioEngine/AudioEngine.h"
#include "AudioEngine/Mixer.h"  // For getMixer().getTrack()

/**
 * FastDAW - Sprint 10
 *
 * Entry point for standalone JUCE application
 * Piano Roll Live with backend integration
 */
class FastDAWApplication : public juce::JUCEApplication
{
public:
    FastDAWApplication() = default;

    const juce::String getApplicationName() override
    {
        return "FastDAW";
    }

    const juce::String getApplicationVersion() override
    {
        return "0.10.0-sprint10";
    }

    bool moreThanOneInstanceAllowed() override
    {
        return false;
    }

    void initialise(const juce::String& commandLine) override
    {
        // File Association: Check if launched with a .fdaw file
        juce::File fileToOpen;
        if (commandLine.isNotEmpty())
        {
            // Parse command line - first argument might be a file path
            juce::String path = commandLine.unquoted().trim();
            juce::File potentialFile(path);
            if (potentialFile.existsAsFile() && potentialFile.hasFileExtension("fdaw"))
            {
                fileToOpen = potentialFile;
                DBG("File Association: Will open " + fileToOpen.getFullPathName());
            }
        }

        DBG("=== FastDAW Sprint 10 - Initializing ===");

        // Create audio engine backend (DUPONT1 - Sprint 6+)
        audioEngine = std::make_unique<FastDAW::AudioEngine>();

        // Setup GoldenGraph FIRST (creates goldenPlayer)
        // DBG("Setting up GoldenGraph...");
        // audioEngine->setupGoldenGraph(); // SPRINT 44: DISABLED

        // THEN initialize audio device (will register goldenPlayer as callback because isGoldenMode = true)
        if (!audioEngine->initializeAudioDevice()) {
            DBG("ERROR: Failed to initialize audio device!");
            juce::AlertWindow::showMessageBoxAsync(
                juce::AlertWindow::WarningIcon,
                "Audio Device Error",
                "Failed to initialize audio device. Audio will not work.",
                "OK"
            );
        } else {
            DBG("Audio device initialized successfully");
        }

        // SPRINT 44: Manual Loading Strategy (User Request)
        // Instead of auto-loading demo tracks (which causes freezes/crashes),
        // we start empty and ensure the Plugin Browser is populated.
        DBG("Backend: Skipping Auto-Load. Populating Plugin Browser...");
        
        // Ensure Plugin Scanner has data (load cache or scan)
        // Note: PluginScanner::loadCache() is usually called in AudioEngine constructor or prepare.
        // We trigger a background scan if empty?
        // Actually, let's just let the user click "Rescan" if needed, 
        // but ensure the engine is ready.

        audioEngine->start();  // Start audio processing (Empty state)

        DBG("Backend: AudioEngine initialized and started (Empty)");

        // Sprint 10: Create UI with Piano Roll + backend integration
        // Note: MainWindow still expects Track* (Sprint 1) for legacy UI, pass nullptr
        // PianoRoll uses AudioEngine* directly
        mainWindow = std::make_unique<FastDAW::MainWindow>(
            getApplicationName(),
            nullptr,  // Track* - legacy parameter, not used with AudioEngine
            audioEngine.get()  // Sprint 10: Pass AudioEngine pointer
        );

        DBG("UI: MainWindow created with Piano Roll + backend connection");

        // SPRINT 44: Cleaned up delayed loaders (now handled synchronously in loadStandardDemoSetup)

        // File Association: If launched with a .fdaw file, load it now (after UI is created)
        if (fileToOpen.existsAsFile())
        {
            // Delay loading slightly to ensure UI is fully initialized
            juce::Timer::callAfterDelay(500, [this, fileToOpen]() {
                if (mainWindow && mainWindow->loadProjectFile(fileToOpen))
                {
                    DBG("File Association: Successfully loaded " + fileToOpen.getFullPathName());
                }
                else
                {
                    DBG("File Association: Failed to load " + fileToOpen.getFullPathName());
                }
            });
        }

        DBG("=== FastDAW Sprint 10 - Ready ===");
        DBG("Features: Piano Roll Live, 60 FPS, Playhead, Follow mode, Backend integration");
    }

    void shutdown() override
    {
        DBG("=== FastDAW Sprint 10 - Shutting down ===");
        mainWindow = nullptr;
        audioEngine = nullptr;
    }

    void systemRequestedQuit() override
    {
        quit();
    }

    void anotherInstanceStarted(const juce::String& commandLine) override
    {
        // File Association: Handle .fdaw file opened while app is already running
        if (commandLine.isNotEmpty())
        {
            juce::String path = commandLine.unquoted().trim();
            juce::File potentialFile(path);
            if (potentialFile.existsAsFile() && potentialFile.hasFileExtension("fdaw"))
            {
                DBG("File Association: Another instance requested with " + potentialFile.getFullPathName());

                if (mainWindow && mainWindow->loadProjectFile(potentialFile))
                {
                    DBG("File Association: Successfully loaded " + potentialFile.getFullPathName());
                    // Bring window to front
                    mainWindow->toFront(true);
                }
                else
                {
                    DBG("File Association: Failed to load " + potentialFile.getFullPathName());
                }
            }
        }
    }

private:
    std::unique_ptr<FastDAW::MainWindow> mainWindow;
    std::unique_ptr<FastDAW::AudioEngine> audioEngine;  // Sprint 6+: Backend with MidiTimeline
};

// This macro generates the main() routine that launches the app.
START_JUCE_APPLICATION(FastDAWApplication)
