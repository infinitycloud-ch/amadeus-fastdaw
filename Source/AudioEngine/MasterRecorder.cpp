#include "MasterRecorder.h"

namespace FastDAW {

MasterRecorder::MasterRecorder() {
    // Pre-allocate for ~10 minutes at 48kHz stereo
    // 48000 * 60 * 10 * 2 = 57,600,000 samples
    recordedData.reserve(48000 * 60 * 10 * 2);
}

MasterRecorder::~MasterRecorder() {
    stopRecording();
}

void MasterRecorder::prepare(double newSampleRate, int newMaxBufferSize) {
    sampleRate = newSampleRate;
    maxBufferSize = newMaxBufferSize;
}

void MasterRecorder::startRecording() {
    if (recording.load(std::memory_order_relaxed)) {
        return; // Already recording
    }

    {
        const juce::ScopedLock lock(recordLock);
        recordedData.clear();
        recordedSamples.store(0, std::memory_order_relaxed);
    }

    recording.store(true, std::memory_order_release);
    DBG("MasterRecorder: Recording started");
}

void MasterRecorder::stopRecording() {
    if (!recording.load(std::memory_order_relaxed)) {
        return; // Not recording
    }

    recording.store(false, std::memory_order_release);

    int64_t samples = recordedSamples.load(std::memory_order_relaxed);
    double duration = static_cast<double>(samples) / sampleRate;
    DBG("MasterRecorder: Recording stopped. Duration: " << duration << " seconds (" << samples << " samples)");
}

void MasterRecorder::process(const juce::AudioBuffer<float>& buffer) {
    if (!recording.load(std::memory_order_acquire)) {
        return;
    }

    const int numSamples = buffer.getNumSamples();
    const int numChannels = juce::jmin(buffer.getNumChannels(), 2); // Max stereo

    // Lock for thread-safe append
    const juce::ScopedLock lock(recordLock);

    // Append interleaved stereo samples
    for (int i = 0; i < numSamples; ++i) {
        for (int ch = 0; ch < 2; ++ch) {
            if (ch < numChannels) {
                recordedData.push_back(buffer.getSample(ch, i));
            } else {
                recordedData.push_back(0.0f); // Pad mono to stereo
            }
        }
    }

    recordedSamples.fetch_add(numSamples, std::memory_order_relaxed);
}

bool MasterRecorder::exportToWav(const juce::File& outputFile) {
    const juce::ScopedLock lock(recordLock);

    if (recordedData.empty()) {
        DBG("MasterRecorder: No data to export");
        return false;
    }

    // Create WAV file
    outputFile.deleteFile();
    std::unique_ptr<juce::FileOutputStream> outStream(outputFile.createOutputStream());

    if (!outStream) {
        DBG("MasterRecorder: Failed to create output file");
        return false;
    }

    // WAV format: 48kHz, 32-bit float, stereo
    juce::WavAudioFormat wavFormat;
    std::unique_ptr<juce::AudioFormatWriter> writer(
        wavFormat.createWriterFor(outStream.get(),
                                   sampleRate,
                                   2,        // Stereo
                                   32,       // 32-bit
                                   {},       // No metadata
                                   0));      // Quality (ignored for WAV)

    if (!writer) {
        DBG("MasterRecorder: Failed to create WAV writer");
        return false;
    }

    outStream.release(); // Writer takes ownership

    // Convert interleaved data to AudioBuffer
    int64_t totalSamples = recordedSamples.load(std::memory_order_relaxed);
    juce::AudioBuffer<float> exportBuffer(2, static_cast<int>(totalSamples));

    for (int64_t i = 0; i < totalSamples; ++i) {
        exportBuffer.setSample(0, static_cast<int>(i), recordedData[i * 2]);
        exportBuffer.setSample(1, static_cast<int>(i), recordedData[i * 2 + 1]);
    }

    // Write to file
    bool success = writer->writeFromAudioSampleBuffer(exportBuffer, 0, static_cast<int>(totalSamples));

    if (success) {
        DBG("MasterRecorder: Exported " << totalSamples << " samples to " << outputFile.getFullPathName());
    } else {
        DBG("MasterRecorder: Export failed");
    }

    return success;
}

double MasterRecorder::getRecordedDuration() const {
    int64_t samples = recordedSamples.load(std::memory_order_relaxed);
    return static_cast<double>(samples) / sampleRate;
}

int64_t MasterRecorder::getRecordedSampleCount() const {
    return recordedSamples.load(std::memory_order_relaxed);
}

void MasterRecorder::clearRecording() {
    const juce::ScopedLock lock(recordLock);
    recordedData.clear();
    recordedSamples.store(0, std::memory_order_relaxed);
    DBG("MasterRecorder: Recording cleared");
}

} // namespace FastDAW
