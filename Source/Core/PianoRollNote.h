#pragma once

namespace FastDAW
{

/**
 * PianoRollNote - Canonical note structure for Piano Roll.
 * Shared between Backend (storage) and UI (rendering).
 */
struct PianoRollNote
{
    int    noteId;        // Unique ID for the note
    int    noteNumber;    // MIDI note number (0-127)
    double startBeat;     // Start time in beats
    double durationBeats; // Duration in beats
    int    velocity;      // MIDI velocity (0-127)
    int    trackIndex;    // Track index owning this note
    bool   isActive = false; // SPRINT 42: True if note is currently being held/played

    bool operator==(const PianoRollNote& other) const
    {
        return noteId == other.noteId &&
               noteNumber == other.noteNumber &&
               std::abs(startBeat - other.startBeat) < 0.001 &&
               std::abs(durationBeats - other.durationBeats) < 0.001 &&
               velocity == other.velocity &&
               trackIndex == other.trackIndex &&
               isActive == other.isActive;
    }
};

} // namespace FastDAW
