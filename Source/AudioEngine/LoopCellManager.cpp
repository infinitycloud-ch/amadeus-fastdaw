#include "LoopCellManager.h"

namespace FastDAW {

//==============================================================================
// Constructor

LoopCellManager::LoopCellManager() {
    cell.state = LoopCellState::Stopped;
    cell.length = LoopCellLength::Bars4;
    cell.quantization = LoopQuantization::Q16;  // Default: 1/16
    cell.position.totalBars = 4;
    cell.position.currentBar = 0;
    cell.position.phase = 0.0;
    cell.position.isCountdown = false;  // Sprint 16
    cell.position.countdownBars = 0;    // Sprint 16
}

//==============================================================================
// Configuration

void LoopCellManager::setLength(LoopCellLength length) {
    cell.length = length;
    cell.position.totalBars = cell.getTotalBars();
}

void LoopCellManager::setQuantization(LoopQuantization quantization) {
    cell.quantization = quantization;
}

//==============================================================================
// Control

void LoopCellManager::trigger() {
    if (cell.state == LoopCellState::Stopped) {
        // Arme trigger (démarre au prochain boundary)
        cell.pendingTrigger = true;
        cell.pendingPlay = false;  // This is for NEW recording, not playback
        cell.state = LoopCellState::Waiting;

        // Sprint 16: Performance profiling - record trigger timestamp
        // Note: Actual sample position will be captured in first process() call
        cell.triggerRequestSample = 0;  // Will be set in next process()
    }
}

void LoopCellManager::play() {
    // Play existing content - starts immediately at beginning
    if (cell.state == LoopCellState::Stopped && !cell.recordedMidi.isEmpty()) {
        cell.pendingPlay = true;
        cell.pendingTrigger = false;
        cell.state = LoopCellState::Waiting;
        DBG("LoopCellManager::play() - Starting playback of existing content");
    }
}

void LoopCellManager::stop() {
    if (cell.state == LoopCellState::Recording ||
        cell.state == LoopCellState::Playing) {
        // Arme stop (arrête au prochain boundary)
        cell.pendingStop = true;
    }
}

void LoopCellManager::forceStop() {
    cell.state = LoopCellState::Stopped;
    cell.pendingTrigger = false;
    cell.pendingStop = false;
    cell.position.currentBar = 0;
    cell.position.phase = 0.0;
    cell.position.isCountdown = false;  // Sprint 16
    cell.position.countdownBars = 0;    // Sprint 16
    cell.currentSample = 0;
}

void LoopCellManager::clear() {
    // Stop playback first
    forceStop();

    // Clear all recorded MIDI content
    cell.recordedMidi.clear();
    cell.startSample = 0;
    cell.triggerRequestSample = 0;
    cell.recordingStartSample = 0;

    DBG("LoopCellManager::clear() - Cleared all recorded content");
}

//==============================================================================
// State (Sprint 16)

LoopCellPosition LoopCellManager::getPosition() const {
    // Position already computed in process() (audio thread)
    // UI thread just reads the cached value (thread-safe read)
    return cell.position;
}

//==============================================================================
// Processing (Audio Thread)

void LoopCellManager::process(const juce::MidiBuffer& inputMidi,
                               juce::MidiBuffer& outputMidi,
                               int64_t globalSample,
                               double tempo,
                               double sampleRate,
                               int numSamples) {
    // Sprint 16: Performance profiling - capture trigger request timestamp on first process() after trigger()
    if (cell.pendingTrigger && cell.triggerRequestSample == 0) {
        cell.triggerRequestSample = globalSample;
    }

    // 1. Handle pending play (existing content - no countdown, immediate start)
    if (cell.pendingPlay) {
        handlePendingPlay();
    }

    // 2. Gère pending trigger (new recording)
    if (cell.pendingTrigger) {
        handlePendingTrigger(globalSample, tempo, sampleRate);
    }

    // 2. Gère pending stop
    if (cell.pendingStop) {
        handlePendingStop(globalSample);
    }

    // 3. Processing selon état
    if (cell.state == LoopCellState::Recording) {
        // Enregistre MIDI entrant
        for (const auto metadata : inputMidi) {
            recordMidiEvent(metadata.getMessage(), metadata.samplePosition);
        }

        // Avance position
        advancePosition(numSamples, tempo, sampleRate);

        // Check fin d'enregistrement
        double totalBeats = cell.getTotalBeats();
        int64_t totalSamples = beatsToSamples(totalBeats, tempo, sampleRate);

        if (cell.currentSample >= totalSamples) {
            // Fin record → quantize → play
            quantizeRecordedMidi(tempo, sampleRate);
            cell.state = LoopCellState::Playing;
            cell.currentSample = 0;
            cell.position.currentBar = 0;
            cell.position.phase = 0.0;
        }
    }
    else if (cell.state == LoopCellState::Playing) {
        // Playback MIDI enregistré
        playbackMidi(outputMidi, cell.currentSample, numSamples, tempo, sampleRate);

        // Avance position
        advancePosition(numSamples, tempo, sampleRate);

        // Wraparound si fin de loop
        wrapIfNeeded();
    }
}

//==============================================================================
// Scheduling

int64_t LoopCellManager::calculateNextBoundary(int64_t currentSample,
                                                 double tempo,
                                                 double sampleRate) const {
    // Convertit current sample → beat
    double currentBeat = samplesToBeats(currentSample, tempo, sampleRate);

    // Trouve prochain multiple de quantization
    double quantBeats = cell.getQuantizationBeats();
    double nextBeat = std::ceil(currentBeat / quantBeats) * quantBeats;

    // Convertit beat → sample
    return beatsToSamples(nextBeat, tempo, sampleRate);
}

void LoopCellManager::handlePendingTrigger(int64_t globalSample,
                                            double tempo,
                                            double sampleRate) {
    // Calcule prochain boundary
    if (cell.nextBoundarySample == 0) {
        cell.nextBoundarySample = calculateNextBoundary(globalSample, tempo, sampleRate);
    }

    // Sprint 16: Calculate countdown (bars until recording starts)
    int barsUntilStart = calculateBarsUntilQuantization(globalSample, tempo, sampleRate);

    if (barsUntilStart <= 4 && barsUntilStart > 0) {
        cell.position.isCountdown = true;
        cell.position.countdownBars = barsUntilStart;
    } else {
        cell.position.isCountdown = false;
        cell.position.countdownBars = 0;
    }

    // Démarre si boundary atteint
    if (globalSample >= cell.nextBoundarySample) {
        // Sprint 16: Performance profiling - record recording start and log latency
        cell.recordingStartSample = globalSample;

        if (cell.triggerRequestSample > 0) {
            int64_t latencySamples = cell.recordingStartSample - cell.triggerRequestSample;
            double latencyMs = (static_cast<double>(latencySamples) / sampleRate) * 1000.0;

            DBG("LoopCell Performance: Trigger→Recording latency = "
                + juce::String(latencySamples) + " samples ("
                + juce::String(latencyMs, 2) + " ms) @ "
                + juce::String(static_cast<int>(sampleRate)) + " Hz");
        }

        // SAFETY CHECK: If there's already recorded MIDI content, don't clear it!
        // This prevents accidental content loss from UI race conditions
        int midiCount = cell.recordedMidi.getNumEvents();
        if (midiCount > 0) {
            DBG("LoopCellManager::handlePendingTrigger() - REFUSING to clear " + juce::String(midiCount) + " MIDI events - content exists! Use play() instead.");
            // Cancel the pending trigger and switch to playback mode
            cell.pendingTrigger = false;
            cell.nextBoundarySample = 0;
            cell.position.isCountdown = false;
            cell.position.countdownBars = 0;
            // Auto-play the existing content instead
            cell.pendingPlay = true;
            return;
        }

        cell.state = LoopCellState::Recording;
        cell.pendingTrigger = false;
        cell.nextBoundarySample = 0;
        cell.startSample = globalSample;
        cell.currentSample = 0;
        cell.position.currentBar = 0;
        cell.position.phase = 0.0;
        cell.position.isCountdown = false;  // Sprint 16: Recording started, no more countdown
        cell.position.countdownBars = 0;    // Sprint 16
        // Now safe to clear since we verified no content exists
        cell.recordedMidi.clear();
    }
}

void LoopCellManager::handlePendingStop(int64_t globalSample) {
    // Stop immédiat (Sprint 15 MVP : pas de boundary pour stop)
    // Sprint futur : quantized stop

    // DEBUG: Log MIDI content before stop
    int midiCount = cell.recordedMidi.getNumEvents();
    DBG("LoopCellManager::handlePendingStop() - MIDI events BEFORE stop: " + juce::String(midiCount));

    cell.state = LoopCellState::Stopped;
    cell.pendingStop = false;
    cell.position.currentBar = 0;
    cell.position.phase = 0.0;
    cell.currentSample = 0;
    // NOTE: MIDI content is PRESERVED - only clear() should erase content

    // DEBUG: Verify MIDI content after stop
    DBG("LoopCellManager::handlePendingStop() - MIDI events AFTER stop: " + juce::String(cell.recordedMidi.getNumEvents()));
}

void LoopCellManager::handlePendingPlay() {
    // Start playback of existing content immediately (no countdown)
    // IMPORTANT: Does NOT clear recorded MIDI - preserves content
    cell.state = LoopCellState::Playing;
    cell.pendingPlay = false;
    cell.currentSample = 0;
    cell.position.currentBar = 0;
    cell.position.phase = 0.0;
    cell.position.isCountdown = false;
    cell.position.countdownBars = 0;
    DBG("LoopCellManager::handlePendingPlay() - Started playback (MIDI preserved)");
}

//==============================================================================
// Recording

void LoopCellManager::recordMidiEvent(const juce::MidiMessage& msg, int sampleOffset) {
    // Ajoute événement MIDI avec timestamp relatif
    int timestamp = static_cast<int>(cell.currentSample + sampleOffset);
    cell.recordedMidi.addEvent(msg, timestamp);
}

void LoopCellManager::quantizeRecordedMidi(double tempo, double sampleRate) {
    // Quantize-on-record automatique (Sprint 15)
    juce::MidiBuffer quantized;

    double quantBeats = cell.getQuantizationBeats();
    int64_t quantSamples = beatsToSamples(quantBeats, tempo, sampleRate);

    for (const auto metadata : cell.recordedMidi) {
        juce::MidiMessage msg = metadata.getMessage();
        int originalTime = metadata.samplePosition;

        // Quantize timestamp au grid le plus proche
        int quantizedTime = static_cast<int>(
            std::round(static_cast<double>(originalTime) / quantSamples) * quantSamples
        );

        // Clamp dans bounds de la loop
        double totalBeats = cell.getTotalBeats();
        int64_t totalSamples = beatsToSamples(totalBeats, tempo, sampleRate);
        quantizedTime = juce::jlimit(0, static_cast<int>(totalSamples - 1), quantizedTime);

        quantized.addEvent(msg, quantizedTime);
    }

    cell.recordedMidi = quantized;
}

//==============================================================================
// Playback

void LoopCellManager::playbackMidi(juce::MidiBuffer& outputMidi,
                                    int64_t startSample,
                                    int numSamples,
                                    double tempo,
                                    double sampleRate) {
    int64_t endSample = startSample + numSamples;

    for (const auto metadata : cell.recordedMidi) {
        int eventSample = metadata.samplePosition;

        // Check si événement dans fenêtre [startSample, endSample)
        if (eventSample >= startSample && eventSample < endSample) {
            int offsetInBuffer = eventSample - static_cast<int>(startSample);
            outputMidi.addEvent(metadata.getMessage(), offsetInBuffer);
        }
    }
}

//==============================================================================
// Position

void LoopCellManager::advancePosition(int numSamples, double tempo, double sampleRate) {
    cell.currentSample += numSamples;

    // Calcule position beat
    double currentBeat = samplesToBeats(cell.currentSample, tempo, sampleRate);
    double totalBeats = cell.getTotalBeats();

    // Calcule bar/phase
    double beatsPerBar = 4.0;  // 4/4 time signature
    cell.position.currentBar = static_cast<int>(currentBeat / beatsPerBar);
    cell.position.phase = std::fmod(currentBeat, beatsPerBar) / beatsPerBar;

    // Clamp bar (wraparound géré par wrapIfNeeded)
    if (cell.position.currentBar >= cell.position.totalBars) {
        cell.position.currentBar = cell.position.totalBars - 1;
        cell.position.phase = 0.99;  // Presque fin
    }
}

void LoopCellManager::wrapIfNeeded() {
    double totalBeats = cell.getTotalBeats();
    int64_t totalSamples = beatsToSamples(totalBeats, cell.recordedMidi.isEmpty() ? 120.0 : 120.0, 48000.0);

    // Note: tempo/sampleRate doivent être passés en paramètre pour précision
    // MVP : assume 120 BPM, 48kHz (TODO : passer en paramètre process())

    if (cell.currentSample >= totalSamples) {
        cell.currentSample = 0;
        cell.position.currentBar = 0;
        cell.position.phase = 0.0;
    }
}

//==============================================================================
// Helpers

int64_t LoopCellManager::beatsToSamples(double beats, double tempo, double sampleRate) const {
    double secondsPerBeat = 60.0 / tempo;
    double seconds = beats * secondsPerBeat;
    return static_cast<int64_t>(seconds * sampleRate);
}

double LoopCellManager::samplesToBeats(int64_t samples, double tempo, double sampleRate) const {
    double seconds = static_cast<double>(samples) / sampleRate;
    double beatsPerSecond = tempo / 60.0;
    return seconds * beatsPerSecond;
}

//==============================================================================
// Sprint 16: Countdown Mode Helper

int LoopCellManager::calculateBarsUntilQuantization(int64_t globalSample,
                                                     double tempo,
                                                     double sampleRate) const {
    // Calculate beats until next quantization boundary
    double currentBeat = samplesToBeats(globalSample, tempo, sampleRate);
    double quantBeats = cell.getQuantizationBeats();
    double nextBoundaryBeat = std::ceil(currentBeat / quantBeats) * quantBeats;
    double beatsUntilBoundary = nextBoundaryBeat - currentBeat;

    // Convert beats to bars (4 beats per bar in 4/4 time signature)
    double barsUntilBoundary = beatsUntilBoundary / 4.0;

    // Round up to get integer bars (e.g., 0.5 bars → 1 bar)
    int bars = static_cast<int>(std::ceil(barsUntilBoundary));

    // Clamp to reasonable range [0, 128] (max quantization is 128 bars)
    return juce::jlimit(0, 128, bars);
}

} // namespace FastDAW
