#pragma once

#include <JuceHeader.h>

namespace FastDAW {

class MidiTimeline;

/**
 * HostPlayHead - Provides tempo/position info to VST plugins
 *
 * SPRINT 47: Tempo Sync for VST plugins
 *
 * This class implements juce::AudioPlayHead to provide host timing
 * information (BPM, beat position, time signature, etc.) to all
 * loaded VST instruments and effects.
 *
 * Without this, plugins like Kontakt, Opus, etc. don't know the
 * host's tempo and their internal sequencers/arpeggiators won't sync.
 */
class HostPlayHead : public juce::AudioPlayHead {
public:
    HostPlayHead(MidiTimeline* timeline);
    ~HostPlayHead() override = default;

    // === juce::AudioPlayHead interface ===
    juce::Optional<PositionInfo> getPosition() const override;

    // === Configuration ===
    void setTimeSignature(int numerator, int denominator);
    void setSampleRate(double sr);

private:
    MidiTimeline* midiTimeline;  // Non-owning reference

    // Time signature (default 4/4)
    int timeSigNumerator = 4;
    int timeSigDenominator = 4;

    // Sample rate for time calculations
    double sampleRate = 48000.0;
};

} // namespace FastDAW
