#include "MidiTimeline.h"

namespace FastDAW {

MidiTimeline::MidiTimeline()
    : tempo(95.0) // SPRINT 41: Default 95 BPM
    , sampleRate(48000.0)
    , totalSamplesProcessed(0)
    , pausedBeat(0.0)
    , playing(false)
    , paused(false)
{
}

MidiTimeline::~MidiTimeline() {
}

void MidiTimeline::start() {
    totalSamplesProcessed = 0;
    pausedBeat = 0.0;
    playing = true;
    paused = false;
}

void MidiTimeline::stop() {
    totalSamplesProcessed = 0;
    pausedBeat = 0.0;
    playing = false;
    paused = false;
}

void MidiTimeline::pause() {
    if (playing && !paused) {
        pausedBeat = getCurrentBeat();
        paused = true;
        playing = false;
    }
}

void MidiTimeline::resume() {
    if (paused) {
        // Convertit pausedBeat → samples pour continuer depuis cette position
        double secondsPerBeat = 60.0 / tempo;
        double totalSeconds = pausedBeat * secondsPerBeat;
        totalSamplesProcessed = static_cast<int64_t>(totalSeconds * sampleRate);

        paused = false;
        playing = true;
    }
}

double MidiTimeline::getCurrentBeat() const {
    if (paused) {
        return pausedBeat;
    }

    if (!playing) {
        return 0.0;
    }

    double rawBeat = samplesToBeats(totalSamplesProcessed);
    return applyLoopWraparound(rawBeat);  // Sprint 12: loop wraparound
}

void MidiTimeline::setPlaybackPosition(double beat) {
    // Convertit beat → samples
    double secondsPerBeat = 60.0 / tempo;
    double totalSeconds = beat * secondsPerBeat;
    totalSamplesProcessed = static_cast<int64_t>(totalSeconds * sampleRate);

    if (paused) {
        pausedBeat = beat;
    }
}

void MidiTimeline::setTempo(double bpm) {
    tempo = bpm;
}

void MidiTimeline::advanceByNumSamples(int numSamples) {
    if (playing && !paused) {
        totalSamplesProcessed += numSamples;

        // Sprint 12: Loop wraparound (audio thread safe)
        // FIX: Preserve overshoot to maintain temporal continuity
        if (loopRegion.active) {
            double currentBeat = samplesToBeats(totalSamplesProcessed);
            double loopLength = loopRegion.endBeat - loopRegion.startBeat;

            if (currentBeat >= loopRegion.endBeat && loopLength > 0.0) {
                // Calculate overshoot beyond loop end
                double overshoot = currentBeat - loopRegion.endBeat;

                // Wrap to loop start + overshoot (preserves timing)
                double newBeat = loopRegion.startBeat + overshoot;

                // Handle case where overshoot > loopLength (multiple loops in one buffer)
                if (overshoot >= loopLength) {
                    double offset = fmod(overshoot, loopLength);
                    newBeat = loopRegion.startBeat + offset;
                }

                // Convert back to samples
                double secondsPerBeat = 60.0 / tempo;
                double newSeconds = newBeat * secondsPerBeat;
                totalSamplesProcessed = static_cast<int64_t>(newSeconds * sampleRate);
            }
        }
    }
}

void MidiTimeline::setSampleRate(double sr) {
    sampleRate = sr;
}

//==============================================================================
// Private helpers

double MidiTimeline::samplesToBeats(int64_t samples) const {
    // samples → seconds → beats
    double seconds = static_cast<double>(samples) / sampleRate;
    double beatsPerSecond = tempo / 60.0;
    return seconds * beatsPerSecond;
}

double MidiTimeline::applyLoopWraparound(double beat) const {
    if (!loopRegion.active) {
        return beat;
    }

    // Si beat dépasse endBeat, wraparound à startBeat
    if (beat >= loopRegion.endBeat) {
        double loopLength = loopRegion.endBeat - loopRegion.startBeat;
        if (loopLength > 0.0) {
            // Modulo pour gérer multiples wraparounds
            double offset = fmod(beat - loopRegion.startBeat, loopLength);
            return loopRegion.startBeat + offset;
        }
    }

    return beat;
}

//==============================================================================
// Loop Control (Sprint 12)

void MidiTimeline::setLoopRange(double startBeat, double endBeat) {
    loopRegion.startBeat = startBeat;
    loopRegion.endBeat = endBeat;
    loopRegion.active = true;

    // Validation : endBeat doit être > startBeat
    if (endBeat <= startBeat) {
        loopRegion.active = false;
    }
}

void MidiTimeline::clearLoop() {
    loopRegion.active = false;
}

bool MidiTimeline::isLoopActive() const {
    return loopRegion.active;
}

LoopRegion MidiTimeline::getLoopRegion() const {
    return loopRegion;  // Copy POD struct (thread-safe)
}

} // namespace FastDAW
