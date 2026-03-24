#include "HostPlayHead.h"
#include "MidiTimeline.h"

namespace FastDAW {

HostPlayHead::HostPlayHead(MidiTimeline* timeline)
    : midiTimeline(timeline)
{
    DBG("HostPlayHead: Created - VST plugins will now receive tempo sync");
}

juce::Optional<juce::AudioPlayHead::PositionInfo> HostPlayHead::getPosition() const
{
    PositionInfo info;

    if (!midiTimeline) {
        // Return default values if no timeline
        info.setBpm(120.0);
        info.setTimeInSamples(0);
        info.setTimeInSeconds(0.0);
        info.setPpqPosition(0.0);
        info.setIsPlaying(false);
        info.setIsRecording(false);
        info.setIsLooping(false);
        return info;
    }

    // Get current tempo from MidiTimeline
    double tempo = midiTimeline->getTempo();
    info.setBpm(tempo);

    // Get current beat position
    double currentBeat = midiTimeline->getCurrentBeat();

    // PPQ (Pulses Per Quarter note) - in JUCE, this is quarter notes from start
    // Our "beat" is a quarter note, so PPQ = currentBeat
    info.setPpqPosition(currentBeat);

    // Time in samples
    int64_t samples = midiTimeline->getCurrentSamplePosition();
    info.setTimeInSamples(samples);

    // Time in seconds
    double timeInSeconds = static_cast<double>(samples) / sampleRate;
    info.setTimeInSeconds(timeInSeconds);

    // Time signature
    juce::AudioPlayHead::TimeSignature timeSig;
    timeSig.numerator = timeSigNumerator;
    timeSig.denominator = timeSigDenominator;
    info.setTimeSignature(timeSig);

    // Bar/Beat position for plugins that need it
    // Bar = floor(beat / beatsPerBar), but we use PPQ directly
    // Most plugins use PPQ position + time signature to calculate bar position

    // Playback state
    info.setIsPlaying(midiTimeline->isPlaying());
    info.setIsRecording(false);  // We don't have global recording state yet

    // Loop info
    bool looping = midiTimeline->isLoopActive();
    info.setIsLooping(looping);

    if (looping) {
        LoopRegion loop = midiTimeline->getLoopRegion();
        juce::AudioPlayHead::LoopPoints loopPoints;
        loopPoints.ppqStart = loop.startBeat;
        loopPoints.ppqEnd = loop.endBeat;
        info.setLoopPoints(loopPoints);
    }

    // Frame rate (for video sync - not used but some plugins check it)
    info.setFrameRate(juce::AudioPlayHead::FrameRate().withBaseRate(30));

    // Host time - useful for some plugins
    info.setHostTimeNs(static_cast<uint64_t>(juce::Time::getHighResolutionTicks() * 1000));

    return info;
}

void HostPlayHead::setTimeSignature(int numerator, int denominator)
{
    timeSigNumerator = numerator;
    timeSigDenominator = denominator;
    DBG("HostPlayHead: Time signature set to " << numerator << "/" << denominator);
}

void HostPlayHead::setSampleRate(double sr)
{
    sampleRate = sr;
}

} // namespace FastDAW
