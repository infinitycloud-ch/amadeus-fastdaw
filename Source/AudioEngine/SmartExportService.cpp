#include "SmartExportService.h"

namespace FastDAW {

SmartExportService::SmartExportService()
    : Thread("SmartExportService")
{
    // Default API key (can be overridden via setApiKey() or environment variable)
    apiKey = "YOUR_OPENAI_API_KEY";

    // Check for environment variable override
    const char* envKey = std::getenv("OPENAI_API_KEY");
    if (envKey && juce::String(envKey).isNotEmpty()) {
        apiKey = envKey;
        DBG("SmartExportService: Using API key from environment");
    } else {
        DBG("SmartExportService: Using default API key");
    }
}

SmartExportService::~SmartExportService()
{
    stopThread(5000);
}

void SmartExportService::collectTrackContext(const juce::StringArray& instruments,
                                              double bpm,
                                              double duration)
{
    instrumentNames = instruments;
    tempo = bpm;
    durationSeconds = duration;
}

void SmartExportService::startGeneration(std::function<void(const ExportMetadata&)> onComplete,
                                          std::function<void(const juce::String&)> onError)
{
    if (isThreadRunning()) {
        if (onError) onError("Generation already in progress");
        return;
    }

    if (apiKey.isEmpty()) {
        if (onError) onError("OpenAI API key not set");
        return;
    }

    completionCallback = onComplete;
    errorCallback = onError;
    startThread();
}

void SmartExportService::cancelGeneration()
{
    signalThreadShouldExit();
}

void SmartExportService::run()
{
    try {
        progressStatus = "Generating title and description...";

        // Build the GPT prompt based on track context
        juce::String instrumentList = instrumentNames.joinIntoString(", ");
        if (instrumentList.isEmpty()) instrumentList = "piano";

        int minutes = static_cast<int>(durationSeconds / 60.0);
        int seconds = static_cast<int>(durationSeconds) % 60;
        juce::String durationStr = juce::String::formatted("%d:%02d", minutes, seconds);

        juce::String gptPrompt = juce::String(
            "You are helping a musician publish their piano improvisation on SoundCloud.\n\n"
            "Session details:\n"
            "- Instruments used: ") + instrumentList + "\n"
            "- Tempo: " + juce::String(tempo, 0) + " BPM\n"
            "- Duration: " + durationStr + "\n\n"
            "The musician creates spontaneous piano improvisations, sometimes layering orchestral "
            "sounds, bass (Kontakt), and other virtual instruments.\n\n"
            "Please generate:\n"
            "1. A creative, evocative TITLE (in French or English, poetic style)\n"
            "2. A SHORT DESCRIPTION (2-3 sentences, describing the mood/atmosphere)\n"
            "3. Exactly 5 HASHTAGS for SoundCloud (without the # symbol)\n"
            "4. An IMAGE_PROMPT for DALL-E to generate album artwork (abstract, artistic, matching the mood)\n\n"
            "Respond in this exact JSON format:\n"
            "{\n"
            "  \"title\": \"...\",\n"
            "  \"description\": \"...\",\n"
            "  \"tags\": [\"tag1\", \"tag2\", \"tag3\", \"tag4\", \"tag5\"],\n"
            "  \"image_prompt\": \"...\"\n"
            "}";

        if (threadShouldExit()) return;

        // Call GPT-4
        juce::String gptResponse = callGPT4(gptPrompt);
        if (gptResponse.isEmpty()) {
            if (errorCallback) {
                juce::MessageManager::callAsync([this]() {
                    if (errorCallback) errorCallback("Failed to get GPT response");
                });
            }
            return;
        }

        if (threadShouldExit()) return;

        // Parse GPT response
        ExportMetadata metadata = parseGPTResponse(gptResponse);
        metadata.activeInstruments = instrumentNames;
        metadata.durationSeconds = durationSeconds;
        metadata.tempo = tempo;

        if (threadShouldExit()) return;

        // Generate cover art with DALL-E 3 (with retry)
        progressStatus = "Generating cover art...";
        juce::String imageUrl;

        // Try up to 2 times if DALL-E fails
        for (int attempt = 0; attempt < 2 && imageUrl.isEmpty() && !threadShouldExit(); ++attempt) {
            if (attempt > 0) {
                progressStatus = "Retrying cover art generation...";
                juce::Thread::sleep(2000);  // Wait 2 seconds before retry
            }
            imageUrl = callDALLE3(metadata.imagePrompt);
        }

        if (!imageUrl.isEmpty() && !threadShouldExit()) {
            progressStatus = "Downloading and upscaling image...";
            juce::Image originalImage = downloadImage(imageUrl);

            // Retry download if failed
            if (!originalImage.isValid() && !threadShouldExit()) {
                juce::Thread::sleep(1000);
                originalImage = downloadImage(imageUrl);
            }

            if (originalImage.isValid()) {
                // Upscale to 3000x3000 for SoundCloud
                metadata.coverArt = upscaleImage(originalImage, 3000);
            }
        }

        if (threadShouldExit()) return;

        // Create export folder
        progressStatus = "Creating export folder...";
        metadata.exportFolder = createExportFolder(metadata.title);
        metadata.audioFile = audioFile;

        // Save metadata JSON
        saveMetadataJson(metadata);

        // Save cover art
        if (metadata.coverArt.isValid()) {
            juce::File coverFile = metadata.exportFolder.getChildFile("cover.png");
            juce::FileOutputStream stream(coverFile);
            if (stream.openedOk()) {
                juce::PNGImageFormat png;
                png.writeImageToStream(metadata.coverArt, stream);
            }
        }

        // MOVE audio file to export folder (not copy - avoids duplicates)
        if (audioFile.existsAsFile()) {
            juce::String safeName = metadata.title.replaceCharacters(" /\\:*?\"<>|", "_________");
            juce::File destAudio = metadata.exportFolder.getChildFile(safeName + ".wav");

            // Move the file (rename if same volume, otherwise copy+delete)
            if (audioFile.moveFileTo(destAudio)) {
                metadata.audioFile = destAudio;
                DBG("SmartExportService: Moved audio to " + destAudio.getFullPathName());
            } else {
                // Fallback to copy if move fails
                audioFile.copyFileTo(destAudio);
                audioFile.deleteFile();  // Delete original after copy
                metadata.audioFile = destAudio;
                DBG("SmartExportService: Copied and deleted original audio");
            }
        }

        progressStatus = "Done!";

        // Call completion callback on message thread
        if (completionCallback) {
            juce::MessageManager::callAsync([this, metadata]() {
                if (completionCallback) completionCallback(metadata);
            });
        }

    } catch (const std::exception& e) {
        if (errorCallback) {
            juce::String errorMsg = e.what();
            juce::MessageManager::callAsync([this, errorMsg]() {
                if (errorCallback) errorCallback(errorMsg);
            });
        }
    }
}

juce::String SmartExportService::callGPT4(const juce::String& prompt)
{
    juce::URL url("https://api.openai.com/v1/chat/completions");

    // Build JSON request body
    juce::DynamicObject::Ptr requestBody = new juce::DynamicObject();
    requestBody->setProperty("model", "gpt-5-mini");  // Use GPT-5-mini (fast, cheap, no temperature)
    requestBody->setProperty("max_completion_tokens", 1000);
    // Note: temperature parameter NOT included as requested

    juce::Array<juce::var> messages;
    juce::DynamicObject::Ptr message = new juce::DynamicObject();
    message->setProperty("role", "user");
    message->setProperty("content", prompt);
    messages.add(juce::var(message.get()));

    requestBody->setProperty("messages", messages);

    juce::String jsonBody = juce::JSON::toString(juce::var(requestBody.get()));

    // Make HTTP request
    url = url.withPOSTData(jsonBody);

    // Build headers string properly for HTTP
    juce::String headersStr = "Content-Type: application/json\r\nAuthorization: Bearer " + apiKey;

    int statusCode = 0;
    juce::String response;

    DBG("SmartExportService: Calling GPT API...");
    DBG("SmartExportService: JSON body length = " + juce::String(jsonBody.length()));

    std::unique_ptr<juce::InputStream> stream(
        url.createInputStream(juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inPostData)
            .withExtraHeaders(headersStr)
            .withConnectionTimeoutMs(30000)
            .withStatusCode(&statusCode)));

    DBG("SmartExportService: HTTP status = " + juce::String(statusCode));

    if (stream != nullptr && statusCode == 200) {
        response = stream->readEntireStreamAsString();

        // Parse response to extract content
        juce::var jsonResponse = juce::JSON::parse(response);
        if (jsonResponse.isObject()) {
            auto choices = jsonResponse["choices"];
            if (choices.isArray() && choices.size() > 0) {
                auto firstChoice = choices[0];
                auto messageObj = firstChoice["message"];
                if (messageObj.isObject()) {
                    return messageObj["content"].toString();
                }
            }
        }
    } else {
        DBG("GPT-4 API call failed. Status: " + juce::String(statusCode));
        if (stream) {
            DBG("Response: " + stream->readEntireStreamAsString());
        }
    }

    return {};
}

juce::String SmartExportService::callDALLE3(const juce::String& prompt)
{
    juce::URL url("https://api.openai.com/v1/images/generations");

    // Build JSON request body
    juce::DynamicObject::Ptr requestBody = new juce::DynamicObject();
    requestBody->setProperty("model", "dall-e-3");
    requestBody->setProperty("prompt", prompt);
    requestBody->setProperty("n", 1);
    requestBody->setProperty("size", "1024x1024");  // DALL-E 3 HD
    requestBody->setProperty("quality", "hd");       // HD quality

    juce::String jsonBody = juce::JSON::toString(juce::var(requestBody.get()));

    url = url.withPOSTData(jsonBody);

    // Build headers string properly for HTTP
    juce::String headersStr = "Content-Type: application/json\r\nAuthorization: Bearer " + apiKey;

    int statusCode = 0;
    DBG("SmartExportService: Calling DALL-E 3 API...");

    std::unique_ptr<juce::InputStream> stream(
        url.createInputStream(juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inPostData)
            .withExtraHeaders(headersStr)
            .withConnectionTimeoutMs(60000)  // DALL-E can be slow
            .withStatusCode(&statusCode)));

    DBG("SmartExportService: DALL-E HTTP status = " + juce::String(statusCode));

    if (stream != nullptr && statusCode == 200) {
        juce::String response = stream->readEntireStreamAsString();

        juce::var jsonResponse = juce::JSON::parse(response);
        if (jsonResponse.isObject()) {
            auto data = jsonResponse["data"];
            if (data.isArray() && data.size() > 0) {
                auto firstImage = data[0];
                return firstImage["url"].toString();
            }
        }
    } else {
        DBG("DALL-E 3 API call failed. Status: " + juce::String(statusCode));
        if (stream) {
            DBG("Response: " + stream->readEntireStreamAsString());
        }
    }

    return {};
}

juce::Image SmartExportService::downloadImage(const juce::String& imageUrl)
{
    juce::URL url(imageUrl);

    int statusCode = 0;
    std::unique_ptr<juce::InputStream> stream(
        url.createInputStream(juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inAddress)
            .withConnectionTimeoutMs(30000)
            .withStatusCode(&statusCode)));

    if (stream != nullptr && statusCode == 200) {
        juce::MemoryBlock data;
        stream->readIntoMemoryBlock(data);

        juce::MemoryInputStream memStream(data, false);
        return juce::ImageFileFormat::loadFrom(memStream);
    }

    return {};
}

juce::Image SmartExportService::upscaleImage(const juce::Image& source, int targetSize)
{
    if (!source.isValid()) return {};

    // Create target image at 3000x3000
    juce::Image result(juce::Image::ARGB, targetSize, targetSize, true);

    juce::Graphics g(result);
    g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);

    // Calculate scaling to maintain aspect ratio and fill
    float scale = static_cast<float>(targetSize) / static_cast<float>(
        juce::jmin(source.getWidth(), source.getHeight()));

    int scaledWidth = static_cast<int>(source.getWidth() * scale);
    int scaledHeight = static_cast<int>(source.getHeight() * scale);

    int x = (targetSize - scaledWidth) / 2;
    int y = (targetSize - scaledHeight) / 2;

    g.drawImage(source, x, y, scaledWidth, scaledHeight,
                0, 0, source.getWidth(), source.getHeight());

    return result;
}

ExportMetadata SmartExportService::parseGPTResponse(const juce::String& response)
{
    ExportMetadata metadata;

    // Try to parse as JSON
    juce::var json = juce::JSON::parse(response);

    if (json.isObject()) {
        metadata.title = json["title"].toString();
        metadata.description = json["description"].toString();
        metadata.imagePrompt = json["image_prompt"].toString();

        auto tags = json["tags"];
        if (tags.isArray()) {
            for (int i = 0; i < tags.size() && i < 5; ++i) {
                metadata.tags.add(tags[i].toString());
            }
        }
    } else {
        // Fallback: try to extract from text
        metadata.title = "Piano Improvisation " + juce::Time::getCurrentTime().formatted("%Y%m%d_%H%M");
        metadata.description = "A spontaneous piano improvisation session.";
        metadata.tags.add("piano");
        metadata.tags.add("improvisation");
        metadata.tags.add("ambient");
        metadata.tags.add("contemporary");
        metadata.tags.add("instrumental");
        metadata.imagePrompt = "Abstract artistic album cover, flowing piano keys, "
                               "ethereal atmosphere, dark background with colorful accents";
    }

    return metadata;
}

juce::File SmartExportService::createExportFolder(const juce::String& title)
{
    // Create base export directory
    juce::File musicDir = juce::File::getSpecialLocation(juce::File::userMusicDirectory);
    juce::File exportBase = musicDir.getChildFile("FastDAW Exports");

    if (!exportBase.exists()) {
        exportBase.createDirectory();
    }

    // Create timestamped folder with safe title
    juce::String timestamp = juce::Time::getCurrentTime().formatted("%Y-%m-%d_%H%M%S");
    juce::String safeTitle = title.replaceCharacters(" /\\:*?\"<>|", "_________")
                                   .substring(0, 50);  // Limit length

    juce::String folderName = timestamp + "_" + safeTitle;
    juce::File exportFolder = exportBase.getChildFile(folderName);

    if (!exportFolder.exists()) {
        exportFolder.createDirectory();
    }

    return exportFolder;
}

void SmartExportService::saveMetadataJson(const ExportMetadata& metadata)
{
    juce::DynamicObject::Ptr json = new juce::DynamicObject();

    json->setProperty("title", metadata.title);
    json->setProperty("description", metadata.description);

    juce::Array<juce::var> tagsArray;
    for (const auto& tag : metadata.tags) {
        tagsArray.add(tag);
    }
    json->setProperty("tags", tagsArray);

    json->setProperty("image_prompt", metadata.imagePrompt);
    json->setProperty("duration_seconds", metadata.durationSeconds);
    json->setProperty("tempo", metadata.tempo);

    juce::Array<juce::var> instrumentsArray;
    for (const auto& inst : metadata.activeInstruments) {
        instrumentsArray.add(inst);
    }
    json->setProperty("instruments", instrumentsArray);

    json->setProperty("export_date", juce::Time::getCurrentTime().toISO8601(true));

    // Write to file
    juce::File metadataFile = metadata.exportFolder.getChildFile("metadata.json");
    metadataFile.replaceWithText(juce::JSON::toString(juce::var(json.get()), true));

    // Also create SoundCloud-ready text file
    juce::File soundcloudFile = metadata.exportFolder.getChildFile("soundcloud_ready.txt");
    juce::String soundcloudText;
    soundcloudText += "TITLE:\n" + metadata.title + "\n\n";
    soundcloudText += "DESCRIPTION:\n" + metadata.description + "\n\n";
    soundcloudText += "TAGS:\n";
    for (const auto& tag : metadata.tags) {
        soundcloudText += "#" + tag + " ";
    }
    soundcloudText += "\n";

    soundcloudFile.replaceWithText(soundcloudText);
}

} // namespace FastDAW
