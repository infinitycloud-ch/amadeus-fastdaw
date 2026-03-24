#pragma once

#include <JuceHeader.h>
#include "LoopCellTypes.h"
#include <memory>
#include <vector>

namespace FastDAW {

/**
 * LoopRecord - Single loop stored in database
 *
 * Sprint F-bis: Loop Database
 */
struct LoopRecord {
    int64_t id = 0;              // Database ID (auto-increment)
    int trackIndex = 0;          // Track number (0-based)
    int cellIndex = 0;           // Cell number (0-3)
    juce::String timestamp;      // ISO 8601 timestamp
    double tempo = 120.0;        // BPM when recorded
    int lengthBars = 4;          // Length in bars (4, 8, 16, 32)
    int quantization = 16;       // Quantization (16, 32, 64, 128)
    juce::MemoryBlock midiData;  // Serialized MIDI buffer
    juce::String instrumentName; // Optional: instrument that was loaded
};

/**
 * LoopDatabase - SQLite persistent storage for loops
 *
 * Sprint F-bis: Permanent loop storage
 * - Auto-saves when recording stops
 * - Query by track, date, etc.
 * - Export to MIDI file
 */
class LoopDatabase {
public:
    LoopDatabase();
    ~LoopDatabase();

    // === Database Operations ===

    // Initialize database (creates file + tables if needed)
    bool initialize();

    // Save a loop to database (returns new ID)
    int64_t saveLoop(const LoopRecord& record);

    // Get all loops (most recent first)
    std::vector<LoopRecord> getAllLoops();

    // Get loops for specific track
    std::vector<LoopRecord> getLoopsForTrack(int trackIndex);

    // Get loops for specific track + cell
    std::vector<LoopRecord> getLoopsForCell(int trackIndex, int cellIndex);

    // Delete a loop by ID
    bool deleteLoop(int64_t id);

    // === MIDI Conversion ===

    // Convert MidiBuffer to serialized data for storage
    static juce::MemoryBlock serializeMidiBuffer(const juce::MidiBuffer& buffer,
                                                  double tempo,
                                                  double sampleRate);

    // Convert serialized data back to MidiBuffer
    static juce::MidiBuffer deserializeMidiBuffer(const juce::MemoryBlock& data,
                                                   double tempo,
                                                   double sampleRate);

    // === Export ===

    // Export a loop record to MIDI file
    static bool exportToMidiFile(const LoopRecord& record, const juce::File& file);

    // Export MidiBuffer directly to MIDI file
    static bool exportMidiBufferToFile(const juce::MidiBuffer& buffer,
                                        double tempo,
                                        double sampleRate,
                                        int lengthBars,
                                        const juce::File& file);

private:
    std::unique_ptr<juce::FileLogger> logger;
    juce::File databaseFile;

    // SQLite connection (using JUCE's sqlite wrapper would be ideal,
    // but for simplicity we'll use JSON file storage)
    juce::File getStorageFile();
    juce::var loadStorage();
    bool saveStorage(const juce::var& data);
};

} // namespace FastDAW
