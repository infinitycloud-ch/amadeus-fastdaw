#pragma once

#include <JuceHeader.h>
#include "LoopCellTypes.h"

namespace FastDAW {

/**
 * LoopCellManager - Gestionnaire d'une loop cell (Sprint 15)
 *
 * Responsabilités :
 * - Record MIDI avec timestamps
 * - Quantize-on-record automatique
 * - Playback en loop avec wraparound
 * - Scheduling quantisé (trigger/stop)
 * - State machine (Stopped → Armed → Recording → Playing)
 */
class LoopCellManager {
public:
    LoopCellManager();
    ~LoopCellManager() = default;

    // === Configuration ===

    void setLength(LoopCellLength length);
    void setQuantization(LoopQuantization quantization);

    // === Control ===

    // Demande trigger (attend boundary quantisé) - For NEW recording
    void trigger();

    // Start playback of existing content (preserves MIDI, no countdown)
    void play();

    // Demande stop (attend boundary quantisé)
    void stop();

    // Force stop immédiat (pas de boundary)
    void forceStop();

    // Clear all recorded content and reset to Stopped state
    void clear();

    // === State ===

    LoopCellState getState() const { return cell.state; }
    LoopCellPosition getPosition() const;  // Sprint 16: Countdown logic moved to .cpp
    bool isActive() const {
        return cell.state == LoopCellState::Recording ||
               cell.state == LoopCellState::Playing;
    }

    // Sprint F-bis: Access recorded MIDI for export/database
    const juce::MidiBuffer& getRecordedMidi() const { return cell.recordedMidi; }
    bool hasRecordedMidi() const { return !cell.recordedMidi.isEmpty(); }
    int getLengthBars() const { return cell.getTotalBars(); }

    // Sprint H: Scene Tags
    void setSceneTag(int tag) { cell.sceneTag = juce::jlimit(0, 8, tag); }
    int getSceneTag() const { return cell.sceneTag; }
    int getQuantizationValue() const {
        switch (cell.quantization) {
            case LoopQuantization::Q16: return 16;
            case LoopQuantization::Q32: return 32;
            case LoopQuantization::Q64: return 64;
            case LoopQuantization::Q128: return 128;
            default: return 16;
        }
    }

    // === Processing (Audio Thread) ===

    /**
     * process - Traite la cell pour un buffer audio
     *
     * @param inputMidi     MIDI entrant (pour record)
     * @param outputMidi    MIDI sortant (injecté si playing)
     * @param globalSample  Position sample globale (timeline)
     * @param tempo         Tempo actuel (BPM)
     * @param sampleRate    Sample rate (Hz)
     * @param numSamples    Taille buffer
     */
    void process(const juce::MidiBuffer& inputMidi,
                 juce::MidiBuffer& outputMidi,
                 int64_t globalSample,
                 double tempo,
                 double sampleRate,
                 int numSamples);

private:
    LoopCell cell;

    // === Scheduling ===

    // Calcule prochain boundary quantisé (en samples)
    int64_t calculateNextBoundary(int64_t currentSample,
                                   double tempo,
                                   double sampleRate) const;

    // Gère trigger en attente (démarre si boundary atteint)
    void handlePendingTrigger(int64_t globalSample,
                              double tempo,
                              double sampleRate);

    // Gère stop en attente (arrête si boundary atteint)
    void handlePendingStop(int64_t globalSample);

    // Handle pending play (start playback of existing content without clearing)
    void handlePendingPlay();

    // === Recording ===

    // Enregistre événement MIDI avec timestamp
    void recordMidiEvent(const juce::MidiMessage& msg, int sampleOffset);

    // Applique quantization sur MIDI enregistré (quantize-on-record)
    void quantizeRecordedMidi(double tempo, double sampleRate);

    // === Playback ===

    // Injecte MIDI enregistré dans output buffer
    void playbackMidi(juce::MidiBuffer& outputMidi,
                      int64_t startSample,
                      int numSamples,
                      double tempo,
                      double sampleRate);

    // === Position ===

    // Avance position dans la loop
    void advancePosition(int numSamples, double tempo, double sampleRate);

    // Wraparound si fin de loop atteinte
    void wrapIfNeeded();

    // Helpers
    int64_t beatsToSamples(double beats, double tempo, double sampleRate) const;
    double samplesToBeats(int64_t samples, double tempo, double sampleRate) const;

    // Sprint 16: Countdown mode helper
    int calculateBarsUntilQuantization(int64_t globalSample, double tempo, double sampleRate) const;
};

} // namespace FastDAW
