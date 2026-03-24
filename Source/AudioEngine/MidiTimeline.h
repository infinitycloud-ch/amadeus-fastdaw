#pragma once

#include <JuceHeader.h>
#include "TimelineSettings.h"

namespace FastDAW {

/**
 * MidiTimeline - Gestion position playback Sprint 11
 *
 * Timeline sample-accurate synchronisée avec audio thread.
 * Position basée sur sample count (bloc-accurate).
 * Tempo fixe 120 BPM (MVP).
 */
class MidiTimeline {
public:
    MidiTimeline();
    ~MidiTimeline();

    // === Playback Control ===

    // Démarre le playback (reset position)
    void start();

    // Arrête le playback (reset position à 0)
    void stop();

    // Pause le playback (gèle position)
    void pause();

    // Reprend le playback depuis position pause
    void resume();

    // Retourne vrai si playback actif
    bool isPlaying() const { return playing; }

    // Retourne vrai si playback en pause
    bool isPaused() const { return paused; }

    // === Beat Position ===

    // Retourne position beat actuelle
    double getCurrentBeat() const;

    // Retourne position sample actuelle (Sprint 15)
    int64_t getCurrentSamplePosition() const { return totalSamplesProcessed; }

    // Jump vers une position beat spécifique
    void setPlaybackPosition(double beat);

    // === Tempo ===

    void setTempo(double bpm);
    double getTempo() const { return tempo; }

    // === Audio Thread (appelé depuis AudioEngine callback) ===

    // Avance la timeline de numSamples
    // AUDIO THREAD ONLY
    void advanceByNumSamples(int numSamples);

    // Initialise sample rate (appelé depuis prepare)
    void setSampleRate(double sr);

    // === Loop Control (Sprint 12) ===

    // Définit zone de loop (beats)
    void setLoopRange(double startBeat, double endBeat);

    // Désactive loop
    void clearLoop();

    // Retourne vrai si loop actif
    bool isLoopActive() const;

    // Retourne région de loop actuelle
    LoopRegion getLoopRegion() const;

private:
    double tempo;                  // BPM (120 par défaut)
    double sampleRate;             // Hz (48000 par défaut)
    int64_t totalSamplesProcessed; // Sample count total depuis start()
    double pausedBeat;             // Beat position gelée lors de pause
    bool playing;                  // Playback actif
    bool paused;                   // Playback en pause
    LoopRegion loopRegion;         // Sprint 12: Zone de loop

    // Helper: convertit samples → beats
    double samplesToBeats(int64_t samples) const;

    // Helper: applique loop wraparound si actif (Sprint 12)
    double applyLoopWraparound(double beat) const;
};

} // namespace FastDAW
