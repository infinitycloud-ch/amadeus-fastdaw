#pragma once

#include <JuceHeader.h>
#include <vector>
#include <functional>

namespace FastDAW {

/**
 * SmartExportService - Sprint 50: AI-powered export metadata generation
 *
 * Features:
 * - Collects track context (active instruments, tempo, duration)
 * - Calls OpenAI GPT-4 for title/description/tags generation
 * - Calls DALL-E 3 HD for cover art generation
 * - Upscales to 3000x3000 for SoundCloud
 * - Organizes exports in timestamped folders
 */

struct ExportMetadata {
    juce::String title;
    juce::String description;
    juce::StringArray tags;  // 5 tags for SoundCloud
    juce::String imagePrompt;  // Generated prompt for DALL-E
    juce::Image coverArt;      // Generated cover (3000x3000)
    juce::File audioFile;
    juce::File exportFolder;
    double durationSeconds = 0.0;
    double tempo = 120.0;
    juce::StringArray activeInstruments;
};

class SmartExportService : private juce::Thread {
public:
    SmartExportService();
    ~SmartExportService() override;

    // Set OpenAI API key
    void setApiKey(const juce::String& key) { apiKey = key; }

    // Collect context from tracks
    void collectTrackContext(const juce::StringArray& instrumentNames,
                             double tempo,
                             double durationSec);

    // Start async generation (title, description, tags, cover art)
    void startGeneration(std::function<void(const ExportMetadata&)> onComplete,
                         std::function<void(const juce::String&)> onError);

    // Cancel ongoing generation
    void cancelGeneration();

    // Check if generation is in progress
    bool isGenerating() const { return isThreadRunning(); }

    // Get progress status
    juce::String getProgressStatus() const { return progressStatus; }

    // Set the audio file to include in metadata
    void setAudioFile(const juce::File& file) { audioFile = file; }

private:
    void run() override;

    // API calls
    juce::String callGPT4(const juce::String& prompt);
    juce::String callDALLE3(const juce::String& prompt);
    juce::Image downloadImage(const juce::String& url);
    juce::Image upscaleImage(const juce::Image& source, int targetSize);

    // Parse GPT response
    ExportMetadata parseGPTResponse(const juce::String& response);

    // Create export folder structure
    juce::File createExportFolder(const juce::String& title);

    // Save metadata to JSON
    void saveMetadataJson(const ExportMetadata& metadata);

    // Member variables
    juce::String apiKey;
    juce::StringArray instrumentNames;
    double tempo = 120.0;
    double durationSeconds = 0.0;
    juce::File audioFile;

    juce::String progressStatus;
    std::function<void(const ExportMetadata&)> completionCallback;
    std::function<void(const juce::String&)> errorCallback;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SmartExportService)
};

} // namespace FastDAW
