#pragma once

#include <JuceHeader.h>

namespace FastDAW {

/**
 * LoopCellState - États d'une loop cell (Sprint 15)
 */
enum class LoopCellState {
    Stopped,   // Cell inactive
    Armed,     // Armée pour record (attend trigger)
    Recording, // Enregistrement en cours
    Playing,   // Playback en loop
    Waiting    // Attend boundary de quantisation
};

/**
 * LoopQuantization - Valeurs de quantisation (Sprint 15)
 *
 * Quantisation minimale : 1/16 notes
 * Triplets et grilles custom → Sprint futur
 */
enum class LoopQuantization {
    Q16,   // 1/16 notes (0.25 beat) - DEFAULT
    Q32,   // 1/32 notes (0.125 beat)
    Q64,   // 1/64 notes (0.0625 beat)
    Q128   // 1/128 notes (0.03125 beat)
};

/**
 * LoopCellLength - Longueurs de loop disponibles (Sprint 15)
 *
 * Time signature : 4/4 (MVP)
 */
enum class LoopCellLength {
    Bars4,   // 4 mesures = 16 beats
    Bars8,   // 8 mesures = 32 beats
    Bars16,  // 16 mesures = 64 beats
    Bars32   // 32 mesures = 128 beats
};

/**
 * LoopCellPosition - Position actuelle dans la loop (Sprint 15)
 */
struct LoopCellPosition {
    int currentBar = 0;   // Mesure actuelle (0-indexed)
    int totalBars = 4;    // Nombre total de mesures
    double phase = 0.0;   // Position dans mesure actuelle [0.0-1.0]

    // Sprint 16: Countdown mode (pre-roll "4 3 2 1")
    bool isCountdown = false;  // True during pre-roll before recording starts
    int countdownBars = 0;     // Countdown: 4 → 3 → 2 → 1 → 0 (then recording starts)

    // Helpers
    double getCurrentBeat() const {
        return currentBar * 4.0 + (phase * 4.0);  // 4/4 time signature
    }

    double getTotalBeats() const {
        return totalBars * 4.0;  // 4/4 time signature
    }
};

/**
 * LoopCell - Structure complète d'une loop cell (Sprint 15)
 *
 * Contient :
 * - État et configuration
 * - MIDI enregistré
 * - Position playback
 * - Timestamps pour scheduling
 * - Scene tag (Sprint H)
 */
struct LoopCell {
    // Configuration
    LoopCellState state = LoopCellState::Stopped;
    LoopCellLength length = LoopCellLength::Bars4;
    LoopQuantization quantization = LoopQuantization::Q16;

    // Sprint H: Scene Tag (0 = no scene, 1-8 = scene number)
    int sceneTag = 0;

    // Position
    LoopCellPosition position;

    // MIDI data
    juce::MidiBuffer recordedMidi;  // MIDI enregistré
    int64_t startSample = 0;        // Sample de début d'enregistrement
    int64_t currentSample = 0;      // Sample actuel dans la loop

    // Scheduling
    bool pendingTrigger = false;    // Trigger en attente de boundary (for new recording)
    bool pendingPlay = false;       // Play existing content (preserves MIDI)
    bool pendingStop = false;       // Stop en attente de boundary
    int64_t nextBoundarySample = 0; // Prochain boundary quantisé

    // Sprint 16: Performance profiling
    int64_t triggerRequestSample = 0;  // Sample when trigger() was called
    int64_t recordingStartSample = 0;  // Sample when recording actually started

    // Helpers
    int getTotalBars() const {
        switch (length) {
            case LoopCellLength::Bars4:  return 4;
            case LoopCellLength::Bars8:  return 8;
            case LoopCellLength::Bars16: return 16;
            case LoopCellLength::Bars32: return 32;
            default: return 4;
        }
    }

    double getTotalBeats() const {
        return getTotalBars() * 4.0;  // 4/4 time signature
    }

    double getQuantizationBeats() const {
        switch (quantization) {
            case LoopQuantization::Q16:  return 0.25;    // 1/16
            case LoopQuantization::Q32:  return 0.125;   // 1/32
            case LoopQuantization::Q64:  return 0.0625;  // 1/64
            case LoopQuantization::Q128: return 0.03125; // 1/128
            default: return 0.25;
        }
    }
};

} // namespace FastDAW
