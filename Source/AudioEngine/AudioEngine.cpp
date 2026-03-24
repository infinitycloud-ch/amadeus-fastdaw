#include "AudioEngine.h"
#include "Mixer.h"
#include "MidiRouter.h"
#include "TrackEngine.h"
#include "MidiTimeline.h"
#include "LoopCellTypes.h"  // Sprint 15
#include "../Core/StateManager.h"  // Sprint 17
#include "GainProcessor.h"  // Sprint 23: Master Volume Control
#include "PitchDetector.h"  // Pitch detection for overlay tracks

namespace FastDAW {

AudioEngine::AudioEngine()
    : sampleRate(48000.0)
    , bufferSize(512)
    , audioDeviceActive(false)
{
    mixer = std::make_unique<Mixer>();
    midiRouter = std::make_unique<MidiRouter>();
    midiTimeline = std::make_unique<MidiTimeline>();  // Sprint 10
    hostPlayHead = std::make_unique<HostPlayHead>(midiTimeline.get());  // SPRINT 47: Tempo sync for VST plugins
    mixer->setPlayHead(hostPlayHead.get());  // SPRINT 47: Set playhead on Mixer graph for tempo sync

    // SPRINT 42: Pre-allocate pitch detectors (safe for audio thread)
    for (int i = 0; i < 6; ++i) {
        pitchDetectors[i] = std::make_unique<PitchDetector>();
    }
}

AudioEngine::~AudioEngine() {
    stop();
    deviceManager.removeMidiInputDeviceCallback("", this);
    deviceManager.removeAudioCallback(this);
}

void AudioEngine::prepare(double newSampleRate, int newBufferSize) {
    sampleRate = newSampleRate;
    bufferSize = newBufferSize;

    // Prépare mixer
    mixer->prepare(sampleRate, bufferSize);

    // Sprint 11: Configure timeline sample rate
    midiTimeline->setSampleRate(sampleRate);

    // SPRINT 47: Update HostPlayHead sample rate
    hostPlayHead->setSampleRate(sampleRate);

    // Alloue buffers temporaires
    audioBuffer.setSize(2, bufferSize, false, true, false);
    midiBuffer.clear();

    // SPRINT 21: Plugin loading moved to Main.cpp
    // loadKontaktTest() is now called BEFORE initializeAudioDevice()
    // to match MinimalDAW's initialization order
    
    // SPRINT 22: Update GoldenGraph if active
    if (goldenGraph) {
        goldenGraph->setPlayConfigDetails(2, 2, sampleRate, bufferSize);
        goldenGraph->prepareToPlay(sampleRate, bufferSize);
    }
}

void AudioEngine::start() {
    audioDeviceActive = true;
}

void AudioEngine::stop() {
    audioDeviceActive = false;

    // AllNotesOff sur toutes les pistes
    juce::MidiBuffer allNotesOff;
    for (int ch = 1; ch <= 16; ++ch) {
        allNotesOff.addEvent(juce::MidiMessage::allNotesOff(ch), 0);
    }

    // Process une dernière fois pour envoyer les messages
    if (mixer) {
        audioBuffer.clear();
        mixer->process(audioBuffer, allNotesOff);
    }
}

void AudioEngine::audioDeviceIOCallbackWithContext(const float* const* inputChannelData,
                                                    int numInputChannels,
                                                    float* const* outputChannelData,
                                                    int numOutputChannels,
                                                    int numSamples,
                                                    const juce::AudioIODeviceCallbackContext& context) {
    juce::ignoreUnused(inputChannelData, numInputChannels, context);

    static int callbackCounter = 0;
    if (++callbackCounter % 100 == 0) {
        DBG("Audio Callback Alive. Active: " + juce::String(audioDeviceActive ? "true" : "false"));
    }

    // Sprint 11: Avance timeline (sample-accurate)
    midiTimeline->advanceByNumSamples(numSamples);

    // Clear output buffer
    for (int ch = 0; ch < numOutputChannels; ++ch) {
        if (outputChannelData[ch]) {
            juce::FloatVectorOperations::clear(outputChannelData[ch], numSamples);
        }
    }

    if (!audioDeviceActive || !mixer) {
        return;
    }

    // Prépare buffer audio temporaire
    audioBuffer.setSize(numOutputChannels, numSamples, false, false, true);
    audioBuffer.clear();

    // SPRINT 44: Prepare Per-Track MIDI Buffers (Separation)
    if (trackInputBuffers.size() != 6) {
        trackInputBuffers.resize(6);
    }
    for (auto& buf : trackInputBuffers) {
        buf.clear();
    }
    
    // Clear MIDI buffer
    midiBuffer.clear();

    // GOLDEN MODE: Get MIDI from our goldenMidiCollector (like MinimalDAW)
    if (isGoldenMode) {
        goldenMidiCollector.removeNextBlockOfMessages(midiBuffer, numSamples);
        // ... (Golden Mode logic remains for fallback, but is disabled)
    } 
    else {
        // STANDARD MODE: Pull from Hardware Inputs (collected in handleIncomingMidiMessage)
        // SPRINT 44: Use Thread-Safe Collector
        hardwareMidiCollector.removeNextBlockOfMessages(midiBuffer, numSamples);
    }
    
    // Sprint G: Route MIDI to Tracks based on midiInputIndex (Device-based routing)
    // midiInputIndex: 0 = Any (all devices), 1+ = specific device (deviceIndex = midiInputIndex - 1)
    std::array<juce::MidiBuffer, MAX_MIDI_DEVICES> perDeviceBuffers;
    for (int d = 0; d < MAX_MIDI_DEVICES; ++d) {
        perDeviceMidiCollectors[d].removeNextBlockOfMessages(perDeviceBuffers[d], numSamples);
    }

    // Route MIDI from devices to tracks based on each track's midiInputIndex
    for (int trackIdx = 0; trackIdx < 6; ++trackIdx) {
        auto* track = mixer->getTrack(trackIdx);
        if (!track) continue;

        int midiInputIdx = track->getMidiInput();  // 0 = Any, 1+ = specific device

        if (midiInputIdx == 0) {
            // Any: receive from all devices
            for (int d = 0; d < MAX_MIDI_DEVICES; ++d) {
                for (const auto metadata : perDeviceBuffers[d]) {
                    trackInputBuffers[trackIdx].addEvent(metadata.getMessage(), metadata.samplePosition);
                }
            }
        } else {
            // Specific device: only receive from that device
            int deviceIdx = midiInputIdx - 1;  // Convert to 0-indexed
            if (deviceIdx >= 0 && deviceIdx < MAX_MIDI_DEVICES) {
                for (const auto metadata : perDeviceBuffers[deviceIdx]) {
                    trackInputBuffers[trackIdx].addEvent(metadata.getMessage(), metadata.samplePosition);
                }
            }
        }
    }

    // Sprint 15: Process loop cells (inject MIDI before routing)
    // Chaque track injecte le MIDI de ses cells dans le buffer global
    double tempo = midiTimeline->getTempo();
    int64_t globalSample = midiTimeline->getCurrentSamplePosition();

    for (int trackIdx = 0; trackIdx < 6; ++trackIdx) {
        auto* track = mixer->getTrack(trackIdx);
        if (track) {
            // SPRINT 44 FIX: Use Track-Specific Input Buffer
            // Input: trackInputBuffers[trackIdx] (Specific Channel)
            // Output: trackInputBuffers[trackIdx] (Cells add to their own stream)
            track->processLoopCells(trackInputBuffers[trackIdx], trackInputBuffers[trackIdx],
                                     globalSample, tempo, sampleRate, numSamples);
        }
    }
    
    // Sprint G FIX: Reconstruct midiBuffer with channel remapping
    // Each track's MidiFilterProcessor filters by MIDI channel (channel = trackIdx + 1)
    // So we must remap messages to the correct channel based on destination track
    midiBuffer.clear();
    for (int trackIdx = 0; trackIdx < 6; ++trackIdx) {
        for (const auto metadata : trackInputBuffers[trackIdx]) {
            auto msg = metadata.getMessage();
            // Remap to track's channel (trackIdx + 1, 1-based)
            if (msg.getChannel() > 0) {
                msg.setChannel(trackIdx + 1);
            }
            midiBuffer.addEvent(msg, metadata.samplePosition);
        }
    }

    // Route MIDI par piste selon mode
    midiRouter->routeMidi(midiBuffer, *mixer);

    // Process mixer (graph processBlock interne)
    if (isGoldenMode && goldenGraph) {
        // SPRINT 22: GoldenGraph Mode
        // Process GoldenGraph instead of Mixer
        // MIDI from LoopCells (midiBuffer) is passed to GoldenGraph
        // Audio Input is passed (though usually silence/ignored by synth)
        
        // Note: AudioProcessorGraph::processBlock expects MIDI buffer to be routed to MidiInputNode
        // We must ensure MidiInputNode is connected to Instrument in the graph.
        
        // Wait, AudioProcessorGraph processes all nodes.
        // If we pass 'midiBuffer', does it go to 'MidiInputNode'?
        // Yes, AudioGraphIOProcessor::audioInputNode/midiInputNode pulls from the buffer passed to processBlock.
        
        goldenGraph->processBlock(audioBuffer, midiBuffer);
    } else {
        // Standard Mixer Mode
        mixer->process(audioBuffer, midiBuffer);
    }

    // Copie vers output device
    for (int ch = 0; ch < juce::jmin(numOutputChannels, audioBuffer.getNumChannels()); ++ch) {
        if (outputChannelData[ch]) {
            juce::FloatVectorOperations::copy(outputChannelData[ch],
                                              audioBuffer.getReadPointer(ch),
                                              numSamples);
        }
    }

    // SPRINT 42/46: PITCH DETECTION (Internal Audio -> Piano Roll Overlay)
    // SPRINT 46: Works with Standard Mixer (no GoldenMode required)
    // Optimized: Runs every 4th callback (~40ms) to prevent audio blocking
    static int pitchProcessCounter = 0;
    if (pitchDetectionEnabled && (++pitchProcessCounter % 4 == 0))
    {
        double currentBeat = getCurrentBeatFromTime();

        auto processTrackPitch = [&](int trackIdx, MeteringProcessor* meter) {
            if (!meter) return;

            meter->setCaptureEnabled(true);
            const auto& buffer = meter->getLastBuffer();

            if (buffer.getNumSamples() > 0 && pitchDetectors[trackIdx]) {
                int note = pitchDetectors[trackIdx]->detectPitch(buffer.getReadPointer(0), buffer.getNumSamples(), sampleRate);
                float conf = pitchDetectors[trackIdx]->getConfidence();

                // Use TryLock to avoid blocking audio thread if UI is reading
                if (detectedNotesMutex.tryEnter()) {
                    if (note > 0 && conf > 0.5f) {
                        activeDetectedNotes[trackIdx] = { note, currentBeat, conf, trackIdx };
                    } else {
                        auto it = activeDetectedNotes.find(trackIdx);
                        if (it != activeDetectedNotes.end()) {
                            DetectedNote historyNote;
                            historyNote.midiNote = it->second.midiNote;
                            historyNote.beatStart = it->second.beatStart;
                            historyNote.beatEnd = currentBeat;
                            historyNote.confidence = it->second.confidence;
                            historyNote.trackIdx = trackIdx;
                            detectedNoteHistory.push_back(historyNote);
                            activeDetectedNotes.erase(it);
                        }
                    }

                    // Cleanup history periodically (lightweight)
                    if (!detectedNoteHistory.empty() && (currentBeat - detectedNoteHistory.front().beatEnd > 32.0)) {
                        detectedNoteHistory.erase(detectedNoteHistory.begin());
                    }
                    detectedNotesMutex.exit();
                }
            }
        };

        // SPRINT 46: Use Standard Mixer's TrackEngine MeteringProcessors
        // Skip Track 1 (index 0) - typically MIDI instrument track (Pianoteq)
        for (int i = 0; i < mixer->getNumTracks(); ++i) {
            if (i == 0) continue; // Exclude Track 1 from pitch detection
            auto* track = mixer->getTrack(i);
            if (track) {
                processTrackPitch(i, track->getMeteringProcessor());
            }
        }
    }

    // Post-fader metering déjà fait dans Mixer/TrackEngine
    // Master metering déjà fait dans MasterBus
}

void AudioEngine::audioDeviceAboutToStart(juce::AudioIODevice* device) {
    if (device) {
        DBG("AudioEngine: Audio Device Started: " + device->getName());
        DBG("  Sample Rate: " + juce::String(device->getCurrentSampleRate()));
        DBG("  Buffer Size: " + juce::String(device->getCurrentBufferSizeSamples()));
        
        prepare(device->getCurrentSampleRate(),
                device->getCurrentBufferSizeSamples());
    }
}

void AudioEngine::audioDeviceStopped() {
    DBG("AudioEngine: Audio Device Stopped");
    stop();
}

// Sprint 26: Build MIDI device map (identifier → index)
void AudioEngine::buildMidiDeviceMap() {
    midiDeviceMap.clear();
    auto devices = juce::MidiInput::getAvailableDevices();

    for (int i = 0; i < devices.size(); ++i) {
        midiDeviceMap[devices[i].identifier] = i;
        DBG("MIDI Device " + juce::String(i) + ": " + devices[i].name + " (" + devices[i].identifier + ")");
    }
}

void AudioEngine::handleIncomingMidiMessage(juce::MidiInput* source, const juce::MidiMessage& message) {
    // Filter out active sensing and clock messages
    if (message.isActiveSense() || message.isMidiClock()) {
        return;
    }

    // DEBUG: Log ALL MIDI messages to see if Casio is sending
    if (message.isNoteOn() || message.isNoteOff()) {
        juce::String sourceName = source ? source->getName() : "Unknown";
        std::cerr << ">>> MIDI RECEIVED: " << sourceName << " - " << message.getDescription() << std::endl;
        DBG("MIDI RECEIVED: " + sourceName + " - " + message.getDescription());
    }

    // Sprint 26: MIDI device filtering for GoldenGraph mode
    if (isGoldenMode && goldenPlayer) {
        // Get source device index
        int sourceDeviceIndex = -1;
        if (source) {
            auto identifier = source->getIdentifier();
            auto it = midiDeviceMap.find(identifier);
            if (it != midiDeviceMap.end()) {
                sourceDeviceIndex = it->second;
            } else {
                // SPRINT 57 FIX: Device not in map - rebuild map (device may have been reconnected)
                auto devices = juce::MidiInput::getAvailableDevices();
                for (int i = 0; i < devices.size(); ++i) {
                    midiDeviceMap[devices[i].identifier] = i;
                    if (devices[i].identifier == identifier) {
                        sourceDeviceIndex = i;
                    }
                }
            }
        }

        // SPRINT G FIX: Check ALL tracks (not just Track 1) for device routing
        // GoldenGraph uses MIDI channel to route to tracks (channel 1 = Track 1, etc.)
        // We need to check each track's midiInputIndex and route accordingly
        for (int trackIdx = 0; trackIdx < 6; ++trackIdx) {
            int trackInputIndex = getTrackMidiInputIndex(trackIdx);

            bool shouldRouteToTrack = false;
            if (trackInputIndex == 0) {
                // MidiAny (index 0) - Accept all devices
                shouldRouteToTrack = true;
            } else {
                // Specific device selected (index 1 = device 0, index 2 = device 1, etc.)
                int selectedDeviceIndex = trackInputIndex - 1;
                if (sourceDeviceIndex == selectedDeviceIndex) {
                    shouldRouteToTrack = true;
                }
            }

            if (shouldRouteToTrack) {
                // Route to this track by setting MIDI channel = trackIdx + 1
                auto routedMsg = message;
                if (routedMsg.getChannel() > 0) {
                    routedMsg.setChannel(trackIdx + 1);
                }
                goldenMidiCollector.addMessageToQueue(routedMsg);

                // DEBUG: Log routing decision
                if (message.isNoteOn() || message.isNoteOff()) {
                    std::cerr << ">>> ROUTING to Track " << (trackIdx + 1)
                              << ": trackInput=" << trackInputIndex
                              << ", sourceIdx=" << sourceDeviceIndex << std::endl;
                }

                // PIANO ROLL LIVE MODE: Track notes for real-time display (first match only)
                if (trackIdx == 0) {
                    if (message.isNoteOn()) {
                        double currentBeat = getCurrentBeatFromTime();
                        juce::ScopedLock lock(liveNotesMutex);
                        liveActiveNotes[message.getNoteNumber()] = {
                            message.getNoteNumber(),
                            currentBeat,
                            message.getVelocity()
                        };
                    }
                    else if (message.isNoteOff()) {
                        double currentBeat = getCurrentBeatFromTime();
                        juce::ScopedLock lock(liveNotesMutex);

                        auto it = liveActiveNotes.find(message.getNoteNumber());
                        if (it != liveActiveNotes.end()) {
                            LiveMidiNote completedNote;
                            completedNote.midiNote = it->second.midiNote;
                            completedNote.beatStart = it->second.beatStart;
                            completedNote.beatEnd = currentBeat;
                            completedNote.velocity = it->second.velocity;
                            completedNote.trackIdx = 0;

                            liveNoteHistory.push_back(completedNote);
                            liveActiveNotes.erase(it);

                            while (!liveNoteHistory.empty() &&
                                   (currentBeat - liveNoteHistory.front().beatEnd) > 32.0) {
                                liveNoteHistory.erase(liveNoteHistory.begin());
                            }
                        }
                    }
                }
            }
        }
    } else {
        // In normal mode, add to midiBuffer (will be routed by MidiRouter)
        // SPRINT 44: Use Thread-Safe Collector
        hardwareMidiCollector.addMessageToQueue(message);

        // Sprint G: Also add to per-device collector for device-based routing
        int sourceDeviceIndex = -1;
        if (source) {
            auto identifier = source->getIdentifier();
            auto it = midiDeviceMap.find(identifier);
            if (it != midiDeviceMap.end()) {
                sourceDeviceIndex = it->second;
            } else {
                // SPRINT 57 FIX: Device not in map - rebuild on the fly
                auto devices = juce::MidiInput::getAvailableDevices();
                for (int i = 0; i < devices.size(); ++i) {
                    midiDeviceMap[devices[i].identifier] = i;
                    if (devices[i].identifier == identifier) {
                        sourceDeviceIndex = i;
                    }
                }
            }
        }
        if (sourceDeviceIndex >= 0 && sourceDeviceIndex < MAX_MIDI_DEVICES) {
            perDeviceMidiCollectors[sourceDeviceIndex].addMessageToQueue(message);
        }

        // SPRINT 44 FIX: Live Note Tracking (Multi-Track)
        if (message.isNoteOn()) {
             double currentBeat = getCurrentBeatFromTime();
             int trackIdx = message.getChannel() - 1;
             if (trackIdx < 0 || trackIdx > 5) trackIdx = 0;

             juce::ScopedLock lock(liveNotesMutex);
             liveActiveNotes[message.getNoteNumber()] = {
                 message.getNoteNumber(),
                 currentBeat,
                 message.getVelocity(),
                 trackIdx
             };
        } else if (message.isNoteOff()) {
             double currentBeat = getCurrentBeatFromTime();
             juce::ScopedLock lock(liveNotesMutex);
             auto it = liveActiveNotes.find(message.getNoteNumber());
             if (it != liveActiveNotes.end()) {
                 LiveMidiNote n;
                 n.midiNote = it->second.midiNote;
                 n.beatStart = it->second.beatStart;
                 n.beatEnd = currentBeat;
                 n.velocity = it->second.velocity;
                 n.trackIdx = it->second.trackIdx; // Use stored track
                 liveNoteHistory.push_back(n);
                 liveActiveNotes.erase(it);
             }
        }
    }
}

Mixer& AudioEngine::getMixer() {
    return *mixer;
}

MidiRouter& AudioEngine::getMidiRouter() {
    return *midiRouter;
}

bool AudioEngine::initializeAudioDevice() {
    // SPRINT 44 FIX: Allow 0 inputs (User Request: "Input None").
    // TrackEngine graph logic is now robust and handles 0-channel inputs correctly.
    juce::String error = deviceManager.initialiseWithDefaultDevices(0, 2);
    if (error.isNotEmpty()) {
        return false;
    }

    // SPRINT 57: Accept user's device choice, just validate sample rate
    auto setup = deviceManager.getAudioDeviceSetup();
    bool needsUpdate = false;

    // Accept 48000 or 96000, force 48000 for other rates
    if (setup.sampleRate != 48000.0 && setup.sampleRate != 96000.0) {
        setup.sampleRate = 48000.0;
        needsUpdate = true;
    }

    if (needsUpdate) {
        deviceManager.setAudioDeviceSetup(setup, true);
    }

    DBG("AudioEngine: Output = " + setup.outputDeviceName + " @ " + juce::String(setup.sampleRate) + " Hz");

    // CRITICAL FIX: ALWAYS use AudioEngine as audio callback (like MinimalDAW)
    // We handle both GoldenGraph and Mixer modes in audioDeviceIOCallbackWithContext
    deviceManager.addAudioCallback(this);
    DBG("AudioEngine: Using AudioEngine as unified audio callback");

    // Initialize goldenMidiCollector if in GoldenGraph mode
    if (isGoldenMode) {
        if (auto* device = deviceManager.getCurrentAudioDevice()) {
            double sampleRate = device->getCurrentSampleRate();
            goldenMidiCollector.reset(sampleRate);
            std::cerr << "\n>>> GOLDEN MIDI COLLECTOR INITIALIZED at " << sampleRate << " Hz <<<\n" << std::endl;
            DBG("=== GOLDEN MIDI COLLECTOR INITIALIZED at " + juce::String(sampleRate) + " Hz ===");
        } else {
            std::cerr << "\n>>> ERROR: NO AUDIO DEVICE! <<<\n" << std::endl;
        }
    }
    
    // SPRINT 44: Initialize Hardware Collector
    if (auto* device = deviceManager.getCurrentAudioDevice()) {
        hardwareMidiCollector.reset(device->getCurrentSampleRate());

        // Sprint G: Initialize per-device MIDI collectors
        for (int d = 0; d < MAX_MIDI_DEVICES; ++d) {
            perDeviceMidiCollectors[d].reset(device->getCurrentSampleRate());
        }
    }

    // Register MIDI input callback to receive MIDI from all devices
    deviceManager.addMidiInputDeviceCallback("", this);

    // Enable all available MIDI inputs
    for (auto& device : juce::MidiInput::getAvailableDevices()) {
        deviceManager.setMidiInputDeviceEnabled(device.identifier, true);
        DBG("AudioEngine: Enabled MIDI Input: " + device.name);
    }

    // Sprint 26: Build MIDI device map for routing
    buildMidiDeviceMap();

    return true;
}

juce::AudioDeviceManager& AudioEngine::getDeviceManager() {
    return deviceManager;
}

// Sprint 26: Get real MIDI device names for UI
juce::StringArray AudioEngine::getMidiDeviceNames() const {
    juce::StringArray names;
    auto devices = juce::MidiInput::getAvailableDevices();

    for (const auto& device : devices) {
        names.add(device.name);
    }

    return names;
}

//==============================================================================
// Track Control API (Sprint 7/8 - UI Thread Safe)

void AudioEngine::setTrackMute(int trackId, bool mute) {
    // Validation range (6 tracks: 0-5)
    if (trackId < 0 || trackId >= 6) {
        return;
    }

    auto* track = mixer->getTrack(trackId);
    if (track) {
        track->setMute(mute);

        // B20: Notify listeners
        for (auto* listener : listeners) {
            if (listener) {
                listener->onMuteChanged(trackId, mute);
            }
        }
    }
}

void AudioEngine::setTrackMuted(int trackId, bool muted) {
    // Alias pour setTrackMute (cohérence UI Sprint 8)
    setTrackMute(trackId, muted);
}

void AudioEngine::setTrackSolo(int trackId, bool solo) {
    // Validation range (6 tracks: 0-5)
    if (trackId < 0 || trackId >= 6) {
        return;
    }

    auto* track = mixer->getTrack(trackId);
    if (track) {
        track->setSolo(solo);
        // Recalcule solo logic automatiquement
        mixer->updateSoloMutes();

        // B20: Notify listeners
        for (auto* listener : listeners) {
            if (listener) {
                listener->onSoloChanged(trackId, solo);
            }
        }
    }
}

void AudioEngine::setTrackSoloSafe(int trackId, bool solo) {
    // B20: Safe wrapper with extra validation and error handling
    // Validation: mixer must exist
    if (!mixer) {
        DBG("ERROR: setTrackSoloSafe called with null mixer");
        return;
    }

    // Validation: trackId range (6 tracks: 0-5)
    if (trackId < 0 || trackId >= 6) {
        DBG("ERROR: setTrackSoloSafe invalid trackId: " << trackId);
        return;
    }

    // Validation: track must exist
    auto* track = mixer->getTrack(trackId);
    if (!track) {
        DBG("ERROR: setTrackSoloSafe null track at index: " << trackId);
        return;
    }

    // Safe execution
    try {
        track->setSolo(solo);
        mixer->updateSoloMutes();
    } catch (const std::exception& e) {
        DBG("ERROR: setTrackSoloSafe exception: " << e.what());
    } catch (...) {
        DBG("ERROR: setTrackSoloSafe unknown exception");
    }
}

void AudioEngine::setTrackRecord(int trackId, bool record) {
    // Validation range (6 tracks: 0-5)
    if (trackId < 0 || trackId >= 6) {
        return;
    }

    auto* track = mixer->getTrack(trackId);
    if (track) {
        track->setArmed(record);

        // B20: Notify listeners
        for (auto* listener : listeners) {
            if (listener) {
                listener->onArmChanged(trackId, record);
            }
        }
    }
}

void AudioEngine::setTrackVolume(int trackId, float volume) {
    // Validation range (6 tracks: 0-5)
    if (trackId < 0 || trackId >= 6) {
        DBG("setTrackVolume: Invalid trackId=" + juce::String(trackId));
        return;
    }

    // Clamp volume [0.0-1.0]
    float gainLinear = std::max(0.0f, std::min(1.0f, volume));

    DBG("setTrackVolume: trackId=" + juce::String(trackId) + ", volume=" + juce::String(gainLinear, 3) +
        ", isGoldenMode=" + juce::String(isGoldenMode ? "YES" : "NO"));

    // Sprint 24: GoldenGraph mode - Track 0 (Track 1 in UI) controls goldenTrack1GainNode
    if (isGoldenMode && trackId == 0 && goldenTrack1GainNode && goldenTrack1GainNode->getProcessor()) {
        auto* gainProcessor = dynamic_cast<GainProcessor*>(goldenTrack1GainNode->getProcessor());
        if (gainProcessor) {
            gainProcessor->setGain(gainLinear);
            DBG("GoldenGraph: Track 1 volume set to " + juce::String(gainLinear, 2) + " SUCCESS");
            return;
        } else {
            DBG("GoldenGraph: Track 1 gain processor dynamic_cast FAILED");
        }
    }

    // Mixer mode (legacy)
    auto* track = mixer->getTrack(trackId);
    if (track) {
        track->setVolume(gainLinear);
        DBG("Mixer: Track " + juce::String(trackId) + " volume set to " + juce::String(gainLinear, 2));
    }
}

void AudioEngine::setTrackGain(int trackId, float gain) {
    // B20: Alias for setTrackVolume (UI clarity)
    setTrackVolume(trackId, gain);
}

void AudioEngine::setTrackPan(int trackId, float pan) {
    // Validation range (6 tracks: 0-5)
    if (trackId < 0 || trackId >= 6) {
        return;
    }

    // Clamp pan [-1.0 to +1.0]
    float panClamped = std::max(-1.0f, std::min(1.0f, pan));

    auto* track = mixer->getTrack(trackId);
    if (track) {
        track->setPan(panClamped);
    }
}

void AudioEngine::setTrackMidiInput(int trackId, int inputIndex) {
    // Validation range (6 tracks: 0-5)
    if (trackId < 0 || trackId >= 6) {
        return;
    }

    // SPRINT 57 FIX: Rebuild MIDI device map to ensure indices are current
    buildMidiDeviceMap();

    auto* track = mixer->getTrack(trackId);
    if (track) {
        track->setMidiInput(inputIndex);
        DBG("AudioEngine::setTrackMidiInput - Track " << trackId << " set to input " << inputIndex);

        // B20: Notify listeners
        for (auto* listener : listeners) {
            if (listener) {
                listener->onMidiInputChanged(trackId, inputIndex);
            }
        }
    }
}

void AudioEngine::setTrackMidiInput(int trackId, MidiInputSource source) {
    // B20: Type-safe overload - convert enum to int
    int inputIndex = static_cast<int>(source);
    setTrackMidiInput(trackId, inputIndex);  // Use existing implementation
}

//==============================================================================
// Track State Getters (Sprint 19)

int AudioEngine::getTrackMidiInputIndex(int trackId) const {
    // Validation range (6 tracks: 0-5)
    if (trackId < 0 || trackId >= 6) {
        return 0;  // Return MidiAny if invalid
    }

    auto* track = mixer->getTrack(trackId);
    if (!track) {
        return 0;
    }

    return track->getMidiInput();
}

MidiInputSource AudioEngine::getTrackMidiInput(int trackId) const {
    // B20: Type-safe getter
    int inputIndex = getTrackMidiInputIndex(trackId);
    return static_cast<MidiInputSource>(inputIndex);
}

//==============================================================================
// Track State Getters (Sprint 19) - continued

bool AudioEngine::getTrackMute(int trackId) const {
    // Validation range (6 tracks: 0-5)
    if (trackId < 0 || trackId >= 6) {
        return false;
    }

    auto* track = mixer->getTrack(trackId);
    if (!track) {
        return false;
    }

    return track->isMuted();
}

bool AudioEngine::getTrackSolo(int trackId) const {
    // Validation range (6 tracks: 0-5)
    if (trackId < 0 || trackId >= 6) {
        return false;
    }

    auto* track = mixer->getTrack(trackId);
    if (!track) {
        return false;
    }

    return track->isSolo();
}

bool AudioEngine::getTrackArmed(int trackId) const {
    // Validation range (6 tracks: 0-5)
    if (trackId < 0 || trackId >= 6) {
        return false;
    }

    auto* track = mixer->getTrack(trackId);
    if (!track) {
        return false;
    }

    return track->isArmed();
}

float AudioEngine::getTrackGain(int trackId) const {
    // B20: Alias for getTrackVolume
    // Validation range (6 tracks: 0-5)
    if (trackId < 0 || trackId >= 6) {
        return 0.0f;
    }

    auto* track = mixer->getTrack(trackId);
    if (!track) {
        return 0.0f;
    }

    return track->getVolume();
}

float AudioEngine::getTrackMeter(int trackId) const {
    // B20: Alias for getLevelPeak (UI clarity)
    // Validation range (6 tracks: 0-5)
    if (trackId < 0 || trackId >= 6) {
        return 0.0f;
    }

    auto* track = mixer->getTrack(trackId);
    if (!track) {
        return 0.0f;
    }

    return track->getLevelPeak();
}

float AudioEngine::getMasterMeter() const {
    // B20: Get master level peak
    return mixer->getMasterBus().getLevelPeak();
}

//==============================================================================
// B20: Advanced Track State

bool AudioEngine::isTrackHot(int trackId) const {
    // Track is "ON AIR" (receiving/recording) if:
    // 1. Track is armed (record enabled)
    // 2. Track is audible (not muted, considering solo state)

    // Validation range (6 tracks: 0-5)
    if (trackId < 0 || trackId >= 6) {
        return false;
    }

    auto* track = mixer->getTrack(trackId);
    if (!track) {
        return false;
    }

    // Check armed state
    if (!track->isArmed()) {
        return false;  // Not armed = not hot
    }

    // Check if track is audible
    bool isMuted = track->isMuted();  // Effective mute (considering solo)
    bool isSolo = track->isSolo();

    // Track is hot if armed AND audible
    // Audible = not muted OR (solo mode active AND track is solo)
    if (isMuted && !isSolo) {
        return false;  // Muted and not solo = not audible = not hot
    }

    return true;  // Armed and audible = HOT (ON AIR)
}

int AudioEngine::getArmedTrackId() const {
    // S1: Get first armed track ID, or -1 if none armed
    // Used by UI to focus on recording track
    for (int trackId = 0; trackId < 6; ++trackId) {
        auto* track = mixer->getTrack(trackId);
        if (track && track->isArmed()) {
            return trackId;
        }
    }
    return -1;  // No armed track found
}

//==============================================================================
// FX Slot API (Sprint 19)

bool AudioEngine::isFXSlotOccupied(int trackId, int fxSlot) const {
    // Validation range (6 tracks: 0-5, 4 FX slots: 0-3)
    if (trackId < 0 || trackId >= 6) {
        return false;
    }
    if (fxSlot < 0 || fxSlot >= 4) {
        return false;
    }

    // Sprint 26: In GoldenGraph mode, Track 1 slots contain plugins from GoldenGraph
    if (isGoldenMode) {
        if (trackId == 0) {
            if (fxSlot == 0) {
                return (goldenInstrumentNode && goldenInstrumentNode->getProcessor() != nullptr);
            } else if (fxSlot == 1) {
                return (goldenFX1Node && goldenFX1Node->getProcessor() != nullptr);
            } else if (fxSlot == 2) {
                return (goldenFX2Node && goldenFX2Node->getProcessor() != nullptr);
            } else if (fxSlot == 3) {
                return (goldenFX3Node && goldenFX3Node->getProcessor() != nullptr);
            }
        }
        else if (trackId == 1) { // SPRINT 36: Track 2 (Opus)
            if (fxSlot == 0) {
                return (goldenTrack2Node && goldenTrack2Node->getProcessor() != nullptr);
            } else if (fxSlot == 1) {
                return (goldenTrack2FX1Node && goldenTrack2FX1Node->getProcessor() != nullptr);
            } else if (fxSlot == 2) {
                return (goldenTrack2FX2Node && goldenTrack2FX2Node->getProcessor() != nullptr);
            } else if (fxSlot == 3) {
                return (goldenTrack2FX3Node && goldenTrack2FX3Node->getProcessor() != nullptr);
            }
        }
        else if (trackId == 2) { // SPRINT 36: Track 3 (Kontakt)
            if (fxSlot == 0) return (goldenTrack3Node && goldenTrack3Node->getProcessor() != nullptr);
            else if (fxSlot == 1) return (goldenTrack3FX1Node && goldenTrack3FX1Node->getProcessor() != nullptr);
            else if (fxSlot == 2) return (goldenTrack3FX2Node && goldenTrack3FX2Node->getProcessor() != nullptr);
            else if (fxSlot == 3) return (goldenTrack3FX3Node && goldenTrack3FX3Node->getProcessor() != nullptr);
        }
    }

    auto* track = mixer->getTrack(trackId);
    if (!track) {
        return false;
    }

    return track->isFXSlotOccupied(fxSlot);
}

void AudioEngine::removeFX(int trackId, int fxSlot) {
    // Validation range (6 tracks: 0-5, 4 FX slots: 0-3)
    if (trackId < 0 || trackId >= 6) {
        return;
    }
    if (fxSlot < 0 || fxSlot >= 4) {
        return;
    }

    auto* track = mixer->getTrack(trackId);
    if (track) {
        track->removeFX(fxSlot);
        // Rebuild graph to apply FX removal
        mixer->rebuildGraph();

        // B20: Notify listeners
        for (auto* listener : listeners) {
            if (listener) {
                listener->onFXSlotChanged(trackId, fxSlot);
            }
        }
    }
}

void AudioEngine::setFXBypass(int trackId, int fxSlot, bool bypass) {
    // Validation range (6 tracks: 0-5, 4 FX slots: 0-3)
    if (trackId < 0 || trackId >= 6) {
        return;
    }
    if (fxSlot < 0 || fxSlot >= 4) {
        return;
    }

    auto* track = mixer->getTrack(trackId);
    if (track) {
        track->setFXBypass(fxSlot, bypass);
        // Bypass is dynamic, no graph rebuild needed

        // B20: Notify listeners
        for (auto* listener : listeners) {
            if (listener) {
                listener->onFXSlotChanged(trackId, fxSlot);
            }
        }
    }
}

bool AudioEngine::getFXBypass(int trackId, int fxSlot) const {
    // Validation range (6 tracks: 0-5, 4 FX slots: 0-3)
    if (trackId < 0 || trackId >= 6) {
        return false;
    }
    if (fxSlot < 0 || fxSlot >= 4) {
        return false;
    }

    auto* track = mixer->getTrack(trackId);
    if (!track) {
        return false;
    }

    return track->isFXBypassed(fxSlot);
}

bool AudioEngine::setFXPlugin(int trackId, int fxSlot, std::unique_ptr<juce::AudioPluginInstance> plugin) {
    // Validation range (6 tracks: 0-5, 4 FX slots: 0-3)
    if (trackId < 0 || trackId >= 6) {
        return false;
    }
    if (fxSlot < 0 || fxSlot >= 4) {
        return false;
    }
    if (!plugin) {
        return false;  // Null plugin not allowed
    }
    
    // SPRINT 22: Intercept for GoldenGraph Mode (Track 1 Slot 0/1?)
    // We treat Slot 0 as "Instrument" conceptually here for the test, even though it's an FX slot in API.
    if (isGoldenMode && trackId == 0 && fxSlot == 0) {
        DBG("AudioEngine: Loading plugin into GoldenGraph (Track 1 Slot 1)...");
        
        // Configure Bus Layout (Stereo)
        auto layout = plugin->getBusesLayout();
        if (plugin->getBusCount(false) > 0) {
             layout.outputBuses.getReference(0) = juce::AudioChannelSet::stereo();
             for (int i=1; i<layout.outputBuses.size(); ++i) 
                 layout.outputBuses.getReference(i) = juce::AudioChannelSet::disabled();
        }
        plugin->setBusesLayout(layout);
        
        // Add to Golden Graph
        // Note: graph takes ownership. We can't put it in Mixer too easily without cloning.
        // BUT we need UI to show it.
        // We will put it in GoldenGraph ONLY for audio.
        // For UI, we can't easily fake it unless we have a dummy.
        // Wait, `TrackEngine` stores `Node::Ptr`.
        // If we put it in GoldenGraph, `TrackEngine` (Mixer) doesn't have it.
        // UI uses `getFXPlugin` which queries `TrackEngine`.
        // **Solution**: We need `TrackEngine` to know about it.
        // BUT `TrackEngine` adds to `Mixer` graph.
        // We can't share the plugin instance.
        
        // **Compromise**: For this step, we focus on SOUND.
        // We add it to GoldenGraph.
        // The UI might not update correctly (slot won't turn yellow), BUT sound should work.
        // User said: "Track 1, Slot 1 = Kontakt 8... Slot turns yellow...".
        // If I hijack `setFXPlugin`, I break UI sync if I don't update Mixer.
        
        // IF I pass it to `goldenGraph`, `plugin` unique_ptr is gone.
        // I can't pass it to `mixer`.
        
        // Let's do this:
        // 1. Setup GoldenGraph with this plugin.
        // 2. Create a "Dummy" or keep the pointer? No.
        // 3. Just rely on the fact that `loadGoldenKontakt` (startup test) did the setup?
        // No, user wants to load from browser.
        
        goldenInstrumentNode = goldenGraph->addNode(std::move(plugin));
        
        // Clear old connections if any (simple reset)
        // goldenGraph->clear(); // Too aggressive?
        // Just connect new node
        
        goldenGraph->addConnection({ 
            { goldenMidiInputNode->nodeID, juce::AudioProcessorGraph::midiChannelIndex },
            { goldenInstrumentNode->nodeID, juce::AudioProcessorGraph::midiChannelIndex }
        });
        
        for (int ch = 0; ch < 2; ++ch) {
            goldenGraph->addConnection({ {goldenInstrumentNode->nodeID, ch}, {goldenOutputNode->nodeID, ch} });
        }
        
        DBG("AudioEngine: Plugin loaded into GoldenGraph. Check sound.");
        return true;
    }

    auto* track = mixer->getTrack(trackId);
    if (!track) {
        return false;
    }

    // Set FX plugin (TrackEngine takes ownership)
    bool success = track->setFX(fxSlot, std::move(plugin));
    if (success) {
        // Rebuild graph to integrate new FX into audio chain
        mixer->rebuildGraph();

        // B20: Notify listeners
        for (auto* listener : listeners) {
            if (listener) {
                listener->onFXSlotChanged(trackId, fxSlot);
            }
        }
    }

    return success;
}

juce::AudioPluginInstance* AudioEngine::getFXPlugin(int trackId, int fxSlot) {
    // B20: Get FX plugin instance (non-owning pointer)
    // Validation range (6 tracks: 0-5, 4 FX slots: 0-3)
    if (trackId < 0 || trackId >= 6) {
        return nullptr;
    }
    if (fxSlot < 0 || fxSlot >= 4) {
        return nullptr;
    }

    // Sprint 26: In GoldenGraph mode, Track 1 slots return plugins from GoldenGraph
    if (isGoldenMode) {
        if (trackId == 0) {
            if (fxSlot == 0) {
                if (goldenInstrumentNode && goldenInstrumentNode->getProcessor()) {
                    return dynamic_cast<juce::AudioPluginInstance*>(goldenInstrumentNode->getProcessor());
                }
            } else if (fxSlot == 1) {
                if (goldenFX1Node && goldenFX1Node->getProcessor()) {
                    return dynamic_cast<juce::AudioPluginInstance*>(goldenFX1Node->getProcessor());
                }
            } else if (fxSlot == 2) {
                if (goldenFX2Node && goldenFX2Node->getProcessor()) {
                    return dynamic_cast<juce::AudioPluginInstance*>(goldenFX2Node->getProcessor());
                }
            } else if (fxSlot == 3) {
                if (goldenFX3Node && goldenFX3Node->getProcessor()) {
                    return dynamic_cast<juce::AudioPluginInstance*>(goldenFX3Node->getProcessor());
                }
            }
        }
        else if (trackId == 1) { // SPRINT 36: Track 2 (Opus)
            if (fxSlot == 0) {
                if (goldenTrack2Node && goldenTrack2Node->getProcessor()) {
                    return dynamic_cast<juce::AudioPluginInstance*>(goldenTrack2Node->getProcessor());
                }
            }
        }
        else if (trackId == 2) { // SPRINT 36: Track 3 (Kontakt)
            if (fxSlot == 0 && goldenTrack3Node && goldenTrack3Node->getProcessor()) 
                return dynamic_cast<juce::AudioPluginInstance*>(goldenTrack3Node->getProcessor());
            if (fxSlot == 1 && goldenTrack3FX1Node && goldenTrack3FX1Node->getProcessor()) 
                return dynamic_cast<juce::AudioPluginInstance*>(goldenTrack3FX1Node->getProcessor());
            if (fxSlot == 2 && goldenTrack3FX2Node && goldenTrack3FX2Node->getProcessor()) 
                return dynamic_cast<juce::AudioPluginInstance*>(goldenTrack3FX2Node->getProcessor());
            if (fxSlot == 3 && goldenTrack3FX3Node && goldenTrack3FX3Node->getProcessor()) 
                return dynamic_cast<juce::AudioPluginInstance*>(goldenTrack3FX3Node->getProcessor());
        }
        
        if (trackId <= 2) return nullptr; // Handled by GoldenGraph but empty slot
    }

    auto* track = mixer->getTrack(trackId);
    if (!track) {
        return nullptr;
    }

    return track->getFX(fxSlot);  // Non-owning pointer
}

//==============================================================================
// S1: VST Panel API (Skeleton)

juce::String AudioEngine::getCurrentVSTName(int trackId) const {
    // Get loaded instrument name (empty if none)
    // Validation range (6 tracks: 0-5)
    if (trackId < 0 || trackId >= 6) {
        return juce::String();
    }

    // SPRINT 44: Standard Mixer Architecture ONLY
    // We strictly query the TrackEngine via Mixer.
    auto* track = mixer->getTrack(trackId);
    if (!track) {
        return juce::String();
    }

    auto* instrument = track->getInstrument();
    if (!instrument) {
        return juce::String();  // No instrument loaded
    }

    return instrument->getName();
}

bool AudioEngine::loadVST(int trackId, const juce::String& pluginId) {
    // S1: Skeleton for VST loading
    // TODO: Implement async plugin scanning and loading
    // For now, return false (not implemented)
    juce::ignoreUnused(trackId, pluginId);

    DBG("AudioEngine::loadVST() - Not implemented yet (S1 skeleton)");
    DBG("  trackId: " << trackId);
    DBG("  pluginId: " << pluginId);

    return false;  // Not implemented in S1
}

void AudioEngine::closeVST(int trackId) {
    // S1: Close VST panel (UI-only action, no backend action needed)
    // This is a no-op on backend side
    // UI will handle panel visibility
    juce::ignoreUnused(trackId);

    DBG("AudioEngine::closeVST() - UI-only action, no backend change");
    DBG("  trackId: " << trackId);
}

//==============================================================================
// Track Metering API (Sprint 18 - dB Labels)

float AudioEngine::getTrackVolumeDB(int trackId) const {
    // Validation range (6 tracks: 0-5)
    if (trackId < 0 || trackId >= 6) {
        return -96.0f;  // Return silence if invalid
    }

    auto* track = mixer->getTrack(trackId);
    if (!track) {
        return -96.0f;
    }

    float linearVolume = track->getVolume();  // 0.0-1.0

    // Convert linear to dB
    // dB = 20 * log10(linear)
    // Special case: linear = 0.0 → -inf dB (return -96 dB as floor)
    if (linearVolume <= 0.0f) {
        return -96.0f;
    }

    return juce::Decibels::gainToDecibels(linearVolume);  // JUCE helper
}

float AudioEngine::getMasterVolumeDB() const {
    float linearVolume = mixer->getMasterBus().getVolume();  // 0.0-2.0

    // Convert linear to dB
    if (linearVolume <= 0.0f) {
        return -96.0f;
    }

    return juce::Decibels::gainToDecibels(linearVolume);
}

//==============================================================================
// Clip Detection API (Sprint 18)

bool AudioEngine::getTrackClip(int trackId) const {
    // Validation range (6 tracks: 0-5)
    if (trackId < 0 || trackId >= 6) {
        return false;  // Return no clip if invalid
    }

    auto* track = mixer->getTrack(trackId);
    if (!track) {
        return false;
    }

    return track->getClip();  // Read atomic clip flag
}

void AudioEngine::connectUIToTrack(int trackId, TrackEngine* trackEngine) {
    // Validation : vérifie que le pointeur correspond bien à getTrack(trackId)
    auto* actualTrack = mixer->getTrack(trackId);

    if (actualTrack != trackEngine) {
        juce::Logger::writeToLog("WARNING: connectUIToTrack mismatch for trackId " + juce::String(trackId));
        return;
    }

    // Placeholder pour future liaison callbacks backend→UI
    // Sprint futur : enregistrer callbacks UI pour metering, state changes, etc.
}

//==============================================================================
// Transport Controls (Sprint 11)

void AudioEngine::startPlay() {
    midiTimeline->start();
}

void AudioEngine::stopPlay() {
    midiTimeline->stop();
}

void AudioEngine::pausePlay() {
    midiTimeline->pause();
}

void AudioEngine::resumePlay() {
    midiTimeline->resume();
}

bool AudioEngine::isPlaying() const {
    return midiTimeline->isPlaying();
}

bool AudioEngine::isPaused() const {
    return midiTimeline->isPaused();
}

bool AudioEngine::isPlayingTimeline() const {
    // Legacy Sprint 10 - alias for isPlaying()
    return isPlaying();
}

//==============================================================================
// Timeline (Sprint 11)

double AudioEngine::getCurrentPlaybackBeat() const {
    return midiTimeline->getCurrentBeat();
}

double AudioEngine::getCurrentBeat() const {
    // Alias for getCurrentPlaybackBeat()
    return getCurrentPlaybackBeat();
}

void AudioEngine::setPlaybackPosition(double beat) {
    midiTimeline->setPlaybackPosition(beat);
}

double AudioEngine::getTimelineLengthInBeats() const {
    // MVP: timeline illimitée (pas de longueur fixe)
    // Retourne une valeur très élevée pour indiquer "infini"
    return 999999.0;
}

void AudioEngine::setTempo(double bpm) {
    midiTimeline->setTempo(bpm);
}

double AudioEngine::getTempo() const {
    return midiTimeline->getTempo();
}

std::vector<ActiveNote> AudioEngine::getActiveNotes(int trackIndex) const {
    if (trackIndex < 0 || trackIndex >= 6) {
        return {};
    }

    auto* track = mixer->getTrack(trackIndex);
    if (!track) {
        return {};
    }

    return track->getActiveNotes();
}

//==============================================================================
// Loop Control (Sprint 12)

void AudioEngine::setLoopRange(double startBeat, double endBeat) {
    midiTimeline->setLoopRange(startBeat, endBeat);
}

void AudioEngine::clearLoop() {
    midiTimeline->clearLoop();
}

bool AudioEngine::isLoopActive() const {
    return midiTimeline->isLoopActive();
}

LoopRegion AudioEngine::getLoopRegion() const {
    return midiTimeline->getLoopRegion();
}

//==============================================================================
// Grid Settings (Sprint 12)

void AudioEngine::setGridDivision(GridDivision division) {
    gridSettings.division = division;
}

GridDivision AudioEngine::getGridDivision() const {
    return gridSettings.division;
}

void AudioEngine::setTripletMode(bool enabled) {
    gridSettings.tripletMode = enabled;
}

bool AudioEngine::isTripletMode() const {
    return gridSettings.tripletMode;
}

float AudioEngine::getNoteGridContrast() const {
    // FIX: Piano Roll grid visibility
    // Returns contrast value for grid lines (0.0 = invisible, 1.0 = full opacity)
    // Default: 0.4 (40% opacity) for good visibility without overwhelming
    return 0.4f;
}

//==============================================================================
// Ruler Data (Sprint 12)

std::vector<double> AudioEngine::getMeasurePositionsInBeats(
    double viewStartBeat, double viewEndBeat) const {

    std::vector<double> measures;

    // MVP : 4/4 time signature, 4 beats = 1 mesure
    const double beatsPerMeasure = 4.0;

    // Trouve première mesure visible
    int startMeasure = static_cast<int>(std::floor(viewStartBeat / beatsPerMeasure));
    int endMeasure = static_cast<int>(std::ceil(viewEndBeat / beatsPerMeasure));

    for (int i = startMeasure; i <= endMeasure; ++i) {
        double measureBeat = i * beatsPerMeasure;
        if (measureBeat >= viewStartBeat && measureBeat <= viewEndBeat) {
            measures.push_back(measureBeat);
        }
    }

    return measures;
}

std::vector<double> AudioEngine::getBeatGridLinesInBeats(
    double viewStartBeat, double viewEndBeat) const {

    std::vector<double> gridLines;

    // Calcule subdivision selon gridSettings
    double subdivision = 1.0;  // Default : 1 beat

    switch (gridSettings.division) {
        case GridDivision::Off:   return gridLines;  // Pas de grille
        case GridDivision::Q8:    subdivision = 0.5; break;   // 1/8 notes
        case GridDivision::Q16:   subdivision = 0.25; break;  // 1/16 notes
        case GridDivision::Q32:   subdivision = 0.125; break; // 1/32 notes
    }

    // Triplet : subdivision * 2/3
    if (gridSettings.tripletMode) {
        subdivision *= (2.0 / 3.0);
    }

    // Génère lignes grille
    int startLine = static_cast<int>(std::floor(viewStartBeat / subdivision));
    int endLine = static_cast<int>(std::ceil(viewEndBeat / subdivision));

    for (int i = startLine; i <= endLine; ++i) {
        double lineBeat = i * subdivision;
        if (lineBeat >= viewStartBeat && lineBeat <= viewEndBeat) {
            gridLines.push_back(lineBeat);
        }
    }

    return gridLines;
}

std::vector<double> AudioEngine::getGridLinesInBeatRange(
    double viewStartBeat, double viewEndBeat) const {
    // Sprint 14: Alias for getBeatGridLinesInBeats (UI naming clarity)
    return getBeatGridLinesInBeats(viewStartBeat, viewEndBeat);
}

//==============================================================================
// Loop Cells (Sprint 15)

void AudioEngine::triggerLoopCell(int trackIndex, int cellIndex) {
    if (trackIndex < 0 || trackIndex >= 6) {
        return;
    }

    auto* track = mixer->getTrack(trackIndex);
    if (track) {
        track->triggerLoopCell(cellIndex);
    }
}

void AudioEngine::playLoopCell(int trackIndex, int cellIndex) {
    if (trackIndex < 0 || trackIndex >= 6) {
        return;
    }

    auto* track = mixer->getTrack(trackIndex);
    if (track) {
        track->playLoopCell(cellIndex);
    }
}

void AudioEngine::stopLoopCell(int trackIndex, int cellIndex) {
    if (trackIndex < 0 || trackIndex >= 6) {
        return;
    }

    auto* track = mixer->getTrack(trackIndex);
    if (track) {
        track->stopLoopCell(cellIndex);
    }
}

void AudioEngine::setLoopCellLength(int trackIndex, int cellIndex, LoopCellLength length) {
    if (trackIndex < 0 || trackIndex >= 6) {
        return;
    }

    auto* track = mixer->getTrack(trackIndex);
    if (track) {
        track->setLoopCellLength(cellIndex, length);
    }
}

void AudioEngine::setLoopCellQuantization(int trackIndex, int cellIndex, LoopQuantization quant) {
    if (trackIndex < 0 || trackIndex >= 6) {
        return;
    }

    auto* track = mixer->getTrack(trackIndex);
    if (track) {
        track->setLoopCellQuantization(cellIndex, quant);
    }
}

LoopCellState AudioEngine::getLoopCellState(int trackIndex, int cellIndex) const {
    if (trackIndex < 0 || trackIndex >= 6) {
        return LoopCellState::Stopped;
    }

    auto* track = mixer->getTrack(trackIndex);
    if (!track) {
        return LoopCellState::Stopped;
    }

    return track->getLoopCellState(cellIndex);
}

LoopCellPosition AudioEngine::getLoopCellPosition(int trackIndex, int cellIndex) const {
    if (trackIndex < 0 || trackIndex >= 6) {
        return LoopCellPosition();
    }

    auto* track = mixer->getTrack(trackIndex);
    if (!track) {
        return LoopCellPosition();
    }

    return track->getLoopCellPosition(cellIndex);
}

//==============================================================================
// Sprint 16: LoopCells API Extensions

void AudioEngine::clearLoopCell(int trackIndex, int cellIndex) {
    if (trackIndex < 0 || trackIndex >= 6) {
        DBG("ERROR: AudioEngine::clearLoopCell - Invalid trackIndex " + juce::String(trackIndex));
        return;
    }

    if (cellIndex < 0 || cellIndex >= TrackEngine::NUM_LOOP_CELLS) {
        DBG("ERROR: AudioEngine::clearLoopCell - Invalid cellIndex " + juce::String(cellIndex));
        return;
    }

    auto* track = mixer->getTrack(trackIndex);
    if (track) {
        track->clearLoopCell(cellIndex);
    }

    DBG("AudioEngine::clearLoopCell - Track " + juce::String(trackIndex) + ", Cell " + juce::String(cellIndex));
}

double AudioEngine::getLoopCellDuration(int trackIndex, int cellIndex) const {
    if (trackIndex < 0 || trackIndex >= 6) {
        return 0.0;
    }

    if (cellIndex < 0 || cellIndex >= TrackEngine::NUM_LOOP_CELLS) {
        return 0.0;
    }

    auto* track = mixer->getTrack(trackIndex);
    if (!track) {
        return 0.0;
    }

    // Get loop cell position (contains totalBars)
    LoopCellPosition pos = track->getLoopCellPosition(cellIndex);

    // Calculate duration in seconds
    // Duration = (totalBars * 4 beats/bar) * (60 seconds/minute) / tempo
    double totalBeats = pos.totalBars * 4.0;  // 4/4 time signature
    double tempo = getTempo();
    double durationSeconds = (totalBeats * 60.0) / tempo;

    return durationSeconds;
}

bool AudioEngine::exportLoopCellMidi(int trackIndex, int cellIndex, const juce::File& outputFile) {
    if (trackIndex < 0 || trackIndex >= 6) {
        DBG("ERROR: AudioEngine::exportLoopCellMidi - Invalid trackIndex " + juce::String(trackIndex));
        return false;
    }

    if (cellIndex < 0 || cellIndex >= TrackEngine::NUM_LOOP_CELLS) {
        DBG("ERROR: AudioEngine::exportLoopCellMidi - Invalid cellIndex " + juce::String(cellIndex));
        return false;
    }

    // Note: Implementation requires access to recorded MIDI buffer in TrackEngine (Sprint 17)
    // For now, create empty MIDI file
    DBG("AudioEngine::exportLoopCellMidi - Track " + juce::String(trackIndex)
        + ", Cell " + juce::String(cellIndex)
        + " → " + outputFile.getFullPathName());

    // Sprint 17: Export recorded MIDI buffer
    // 1. Get MidiBuffer from LoopCellManager via TrackEngine
    // 2. Convert to juce::MidiFile
    // 3. Write to file

    // Placeholder: Create empty MIDI file
    juce::MidiFile midiFile;
    midiFile.setTicksPerQuarterNote(480);  // Standard MIDI resolution

    // Add empty track
    juce::MidiMessageSequence track;
    midiFile.addTrack(track);

    juce::FileOutputStream stream(outputFile);
    if (!stream.openedOk()) {
        DBG("ERROR: AudioEngine::exportLoopCellMidi - Cannot open file for writing");
        return false;
    }

    midiFile.writeTo(stream);
    DBG("AudioEngine::exportLoopCellMidi - Empty MIDI file created (Sprint 17: will contain recorded data)");

    return true;
}

//==============================================================================
// Sprint F-bis: Access recorded MIDI for export
//==============================================================================

bool AudioEngine::hasLoopCellContent(int trackIndex, int cellIndex) const {
    if (trackIndex < 0 || trackIndex >= 6) {
        return false;
    }

    auto* track = mixer->getTrack(trackIndex);
    if (!track) {
        return false;
    }

    return track->hasLoopCellContent(cellIndex);
}

const juce::MidiBuffer* AudioEngine::getLoopCellMidiBuffer(int trackIndex, int cellIndex) const {
    if (trackIndex < 0 || trackIndex >= 6) {
        return nullptr;
    }

    auto* track = mixer->getTrack(trackIndex);
    if (!track) {
        return nullptr;
    }

    return track->getLoopCellMidiBuffer(cellIndex);
}

int AudioEngine::getLoopCellLengthBars(int trackIndex, int cellIndex) const {
    if (trackIndex < 0 || trackIndex >= 6) {
        return 4;  // Default
    }

    auto* track = mixer->getTrack(trackIndex);
    if (!track) {
        return 4;  // Default
    }

    return track->getLoopCellLengthBars(cellIndex);
}

//==============================================================================
// Sprint H: Scene Tags & Launch
//==============================================================================

void AudioEngine::setLoopCellSceneTag(int trackIndex, int cellIndex, int sceneTag) {
    if (trackIndex < 0 || trackIndex >= 6) {
        return;
    }

    auto* track = mixer->getTrack(trackIndex);
    if (track) {
        track->setLoopCellSceneTag(cellIndex, sceneTag);
    }
}

int AudioEngine::getLoopCellSceneTag(int trackIndex, int cellIndex) const {
    if (trackIndex < 0 || trackIndex >= 6) {
        return 0;
    }

    auto* track = mixer->getTrack(trackIndex);
    if (!track) {
        return 0;
    }

    return track->getLoopCellSceneTag(cellIndex);
}

void AudioEngine::launchScene(int sceneId) {
    DBG("AudioEngine::launchScene() - Launching scene " + juce::String(sceneId));

    // Queue the scene launch in SceneManager
    sceneManager.launchScene(sceneId);

    // Iterate through all tracks and cells, triggering loops with matching scene tag
    for (int trackIdx = 0; trackIdx < 6; ++trackIdx) {
        auto* track = mixer->getTrack(trackIdx);
        if (!track) continue;

        for (int cellIdx = 0; cellIdx < TrackEngine::NUM_LOOP_CELLS; ++cellIdx) {
            int tag = track->getLoopCellSceneTag(cellIdx);
            if (tag == sceneId && sceneId > 0) {
                // Check if cell has content to play
                if (track->hasLoopCellContent(cellIdx)) {
                    DBG("  -> Launching loop Track " + juce::String(trackIdx) + " Cell " + juce::String(cellIdx));
                    track->playLoopCell(cellIdx);
                }
            }
        }
    }

    sceneManager.setActiveScene(sceneId);
}

void AudioEngine::stopScene(int sceneId) {
    DBG("AudioEngine::stopScene() - Stopping scene " + juce::String(sceneId));

    sceneManager.stopScene(sceneId);

    if (sceneId == 0) {
        // Stop all loops
        for (int trackIdx = 0; trackIdx < 6; ++trackIdx) {
            auto* track = mixer->getTrack(trackIdx);
            if (!track) continue;

            for (int cellIdx = 0; cellIdx < TrackEngine::NUM_LOOP_CELLS; ++cellIdx) {
                track->stopLoopCell(cellIdx);
            }
        }
    } else {
        // Stop only loops with matching scene tag
        for (int trackIdx = 0; trackIdx < 6; ++trackIdx) {
            auto* track = mixer->getTrack(trackIdx);
            if (!track) continue;

            for (int cellIdx = 0; cellIdx < TrackEngine::NUM_LOOP_CELLS; ++cellIdx) {
                int tag = track->getLoopCellSceneTag(cellIdx);
                if (tag == sceneId) {
                    track->stopLoopCell(cellIdx);
                }
            }
        }
    }
}

int AudioEngine::getActiveScene() const {
    return sceneManager.getActiveScene();
}

//==============================================================================
// Project State (Sprint 17: StateManager activation)
//==============================================================================

bool AudioEngine::saveProject(const juce::File& file)
{
    // Stop playback before saving (thread-safety)
    bool wasPlaying = isPlaying();
    if (wasPlaying) {
        stopPlay();
    }

    // Capture current state
    juce::ValueTree state = StateManager::captureState(*this, *mixer);

    // Save to file
    bool success = StateManager::saveToFile(file, state);

    // Resume playback if was playing
    if (wasPlaying) {
        startPlay();
    }

    if (success) {
        DBG("AudioEngine::saveProject - Project saved to: " + file.getFullPathName());
    } else {
        DBG("ERROR: AudioEngine::saveProject - Failed to save project");
    }

    return success;
}

bool AudioEngine::loadProject(const juce::File& file)
{
    // Stop playback before loading (thread-safety)
    bool wasPlaying = isPlaying();
    if (wasPlaying) {
        stopPlay();
    }

    // Load from file
    juce::ValueTree state = StateManager::loadFromFile(file);

    if (!state.isValid()) {
        DBG("ERROR: AudioEngine::loadProject - Failed to load project from: " + file.getFullPathName());
        return false;
    }

    // Restore state
    StateManager::restoreState(state, *this, *mixer);

    DBG("AudioEngine::loadProject - Project loaded from: " + file.getFullPathName());

    // Don't auto-resume playback after load (user decision)

    return true;
}

juce::ValueTree AudioEngine::captureProjectState() const
{
    // Const_cast safe here - captureState only reads, doesn't modify
    // (StateManager API requires non-const references for flexibility)
    return StateManager::captureState(const_cast<AudioEngine&>(*this),
                                      const_cast<Mixer&>(*mixer));
}

void AudioEngine::restoreProjectState(const juce::ValueTree& state)
{
    // Stop playback before restoring (thread-safety)
    bool wasPlaying = isPlaying();
    if (wasPlaying) {
        stopPlay();
    }

    StateManager::restoreState(state, *this, *mixer);

    // Don't auto-resume playback after restore
}

//==============================================================================
// B20: Listener Management

void AudioEngine::addListener(AudioEngineListener* listener) {
    if (!listener) {
        return;
    }

    // Check if already registered
    for (auto* l : listeners) {
        if (l == listener) {
            return;  // Already registered
        }
    }

    listeners.push_back(listener);
}

void AudioEngine::removeListener(AudioEngineListener* listener) {
    if (!listener) {
        return;
    }

    // Remove listener from vector
    listeners.erase(
        std::remove(listeners.begin(), listeners.end(), listener),
        listeners.end()
    );
}

//==============================================================================
// SPRINT 21: Direct Load Test

void AudioEngine::loadSurgeTest() {
    DBG("\n[FX TEST] Starting Surge XT Direct Load Test...");
    
    juce::File surgeFile("/Library/Audio/Plug-Ins/VST3/Surge XT.vst3");
    if (!surgeFile.exists()) {
        DBG("[FX TEST] FAILED: Surge XT.vst3 not found at default path.");
        return;
    }

    juce::VST3PluginFormat vst3Format;
    juce::OwnedArray<juce::PluginDescription> foundPlugins;
    
    vst3Format.findAllTypesForFile(foundPlugins, surgeFile.getFullPathName());
    
    if (foundPlugins.isEmpty()) {
        DBG("[FX TEST] FAILED: No plugin types found in file.");
        return;
    }
    
    auto* desc = foundPlugins[0];
    DBG("[FX TEST] Found plugin: " + desc->name);
    
    double rate = sampleRate > 0 ? sampleRate : 48000.0;
    int block = bufferSize > 0 ? bufferSize : 512;
    
    // Using asynchronous creation
    vst3Format.createPluginInstanceAsync(*desc, rate, block, 
        [this](std::unique_ptr<juce::AudioPluginInstance> instance, const juce::String& error) {
            if (error.isNotEmpty()) {
                DBG("[FX TEST] FAILED to create instance: " + error);
                return;
            }
            
            if (!instance) {
                DBG("[FX TEST] FAILED: Instance is null (unknown error).");
                return;
            }
            
            DBG("[FX TEST] Surge instance created OK.");
            
            // Insert into Track 1 (index 0), Slot 0
            bool success = setFXPlugin(0, 0, std::move(instance));
            
            if (success) {
                DBG("[FX TEST] SUCCESS: Surge XT inserted into Track 1, Slot 0.");
            } else {
                DBG("[FX TEST] FAILED: setFXPlugin returned false.");
            }
        }
    );
    DBG("[FX TEST] Test complete.\n");
}

void AudioEngine::loadKontaktTest() {
    // Redirect to Golden Mode for this task
    loadGoldenKontakt();
}

// SPRINT 44: Progressive Demo Loading (Step 1: Track 1)
void AudioEngine::loadDemoTrack1() {
    DBG("StandardMixer: Loading Track 1 (Pianoteq + FX)...");
    
    juce::AudioPluginFormatManager formatManager;
    formatManager.addDefaultFormats();
    
    // Helper Lambda (Local)
    auto loadPlugin = [&](int trackIdx, int slotIdx, juce::String path, juce::String name, bool isInstrument) {
        juce::File pluginFile(path);
        if (!pluginFile.exists()) {
             if (path.endsWith(".component")) {
                 juce::String vst3Path = path.replace(".component", ".vst3").replace("Components", "VST3");
                 juce::File vst3(vst3Path);
                 if (vst3.exists()) pluginFile = vst3;
             }
        }
        if (!pluginFile.exists()) {
            DBG("StandardMixer: ERROR - " + name + " not found at " + path);
            return;
        }
        juce::OwnedArray<juce::PluginDescription> descriptions;
        for (int i = 0; i < formatManager.getNumFormats(); ++i) {
            formatManager.getFormat(i)->findAllTypesForFile(descriptions, pluginFile.getFullPathName());
            if (descriptions.size() > 0) break;
        }
        if (descriptions.isEmpty()) return;
        
        juce::String error;
        auto instance = formatManager.createPluginInstance(*descriptions.getFirst(), sampleRate, bufferSize, error);
        
        if (instance) {
            auto* track = mixer->getTrack(trackIdx);
            if (track) {
                if (isInstrument) track->setInstrument(std::move(instance));
                else track->setFX(slotIdx, std::move(instance));
                mixer->rebuildGraph();
                DBG("StandardMixer: Loaded " + name + " into Track " + juce::String(trackIdx + 1));
                
                // SPRINT 44 FIX: Notify UI to update instrument/FX name
                for (auto* l : listeners) {
                    // UI interprets FX slot update. For instrument (isInstrument), we might need a dedicated callback?
                    // TrackMixerView updates on any callback usually via updateFromBackend().
                    // onFXSlotChanged(trackId, 0) covers Instrument in some views.
                    l->onFXSlotChanged(trackIdx, isInstrument ? 0 : slotIdx);
                }
            }
        }
    };

    // Track 1 (Index 0)
    loadPlugin(0, 0, "/Library/Audio/Plug-Ins/Components/Pianoteq 8.component", "Pianoteq 8", true);
    loadPlugin(0, 1, "/Library/Audio/Plug-Ins/VST3/uaudio_teletronix_la-2.vst3", "LA-2", false);
    loadPlugin(0, 2, "/Library/Audio/Plug-Ins/VST3/ValhallaRoom.vst3", "ValhallaRoom", false);
    loadPlugin(0, 3, "/Library/Audio/Plug-Ins/VST3/uaudio_teletronix_la-2a_silver.vst3", "LA-2A Silver", false);
}

// SPRINT 44: Progressive Demo Loading (Step 2: Track 2)
void AudioEngine::loadDemoTrack2() {
    DBG("StandardMixer: Loading Track 2 (Opus)...");
    
    juce::AudioPluginFormatManager formatManager;
    formatManager.addDefaultFormats();
    
    auto loadPlugin = [&](int trackIdx, juce::String path, juce::String name) {
        juce::File pluginFile(path);
        if (!pluginFile.exists()) return;
        
        juce::OwnedArray<juce::PluginDescription> descriptions;
        for (int i = 0; i < formatManager.getNumFormats(); ++i) {
            formatManager.getFormat(i)->findAllTypesForFile(descriptions, pluginFile.getFullPathName());
            if (descriptions.size() > 0) break;
        }
        if (descriptions.isEmpty()) return;
        
        juce::String error;
        auto instance = formatManager.createPluginInstance(*descriptions.getFirst(), sampleRate, bufferSize, error);
        
        if (instance) {
            auto* track = mixer->getTrack(trackIdx);
            if (track) {
                track->setInstrument(std::move(instance));
                mixer->rebuildGraph();
                DBG("StandardMixer: Loaded " + name + " into Track " + juce::String(trackIdx + 1));
                
                // Notify UI
                for (auto* l : listeners) l->onFXSlotChanged(trackIdx, 0);
            }
        }
    };

    loadPlugin(1, "/Library/Audio/Plug-Ins/VST3/Opus.vst3", "Opus");
}

// SPRINT 44: Progressive Demo Loading (Step 3: Track 3)
void AudioEngine::loadDemoTrack3() {
    DBG("StandardMixer: Loading Track 3 (Kontakt)...");
    
    juce::AudioPluginFormatManager formatManager;
    formatManager.addDefaultFormats();
    
    auto loadPlugin = [&](int trackIdx, juce::String path, juce::String name) {
        juce::File pluginFile(path);
        if (!pluginFile.exists()) return;
        
        juce::OwnedArray<juce::PluginDescription> descriptions;
        for (int i = 0; i < formatManager.getNumFormats(); ++i) {
            formatManager.getFormat(i)->findAllTypesForFile(descriptions, pluginFile.getFullPathName());
            if (descriptions.size() > 0) break;
        }
        if (descriptions.isEmpty()) return;
        
        juce::String error;
        auto instance = formatManager.createPluginInstance(*descriptions.getFirst(), sampleRate, bufferSize, error);
        
        if (instance) {
            auto* track = mixer->getTrack(trackIdx);
            if (track) {
                track->setInstrument(std::move(instance));
                mixer->rebuildGraph();
                DBG("StandardMixer: Loaded " + name + " into Track " + juce::String(trackIdx + 1));
                
                // Notify UI
                for (auto* l : listeners) l->onFXSlotChanged(trackIdx, 0);
            }
        }
    };

    // Track 3 (Index 2): Kontakt 8 (VST3 preferred)
    loadPlugin(2, "/Library/Audio/Plug-Ins/VST3/Kontakt 8.vst3", "Kontakt 8");
}

// In anonymous namespace
namespace {
    // Simple Tone Generator Node for Graph Diagnostics
    class TestToneProcessor : public juce::AudioProcessor {
    public:
        TestToneProcessor() 
            : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)) 
        {}
        
        void prepareToPlay(double sampleRate, int) override {
            this->sampleRate = sampleRate;
            phase = 0.0;
            phaseIncrement = (440.0 * 2.0 * juce::MathConstants<double>::pi) / sampleRate;
        }
        void releaseResources() override {}
        void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override {
            static int counter = 0;
            if (counter++ % 100 == 0) DBG("TestTone: Generating...");

            int numSamples = buffer.getNumSamples();
            for (int ch = 0; ch < buffer.getNumChannels(); ++ch) {
                auto* channelData = buffer.getWritePointer(ch);
                double currentPhase = phase;
                for (int i = 0; i < numSamples; ++i) {
                    channelData[i] += 0.1f * (float)std::sin(currentPhase); // Additive mix
                    currentPhase += phaseIncrement;
                }
            }
            phase += phaseIncrement * numSamples;
            while (phase >= 2.0 * juce::MathConstants<double>::pi) 
                phase -= 2.0 * juce::MathConstants<double>::pi;
        }
        
        juce::AudioProcessorEditor* createEditor() override { return nullptr; }
        bool hasEditor() const override { return false; }
        const juce::String getName() const override { return "Test Tone"; }
        bool acceptsMidi() const override { return false; }
        bool producesMidi() const override { return false; }
        double getTailLengthSeconds() const override { return 0.0; }
        int getNumPrograms() override { return 0; }
        int getCurrentProgram() override { return 0; }
        void setCurrentProgram(int) override {}
        const juce::String getProgramName(int) override { return {}; }
        void changeProgramName(int, const juce::String&) override {}
        void getStateInformation(juce::MemoryBlock&) override {}
        void setStateInformation(const void*, int) override {}
        
    private:
        double sampleRate = 48000.0;
        double phase = 0.0;
        double phaseIncrement = 0.0;
    };
}

// ... existing code ...

// DEBUG: Simple MIDI logging processor
class MidiDebugProcessor : public juce::AudioProcessor {
public:
    MidiDebugProcessor() : AudioProcessor(BusesProperties()) {}

    const juce::String getName() const override { return "MIDIDebug"; }
    void prepareToPlay(double, int) override {}
    void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override {
        // Log MIDI events
        for (const auto metadata : midi) {
            auto msg = metadata.getMessage();
            if (msg.isNoteOn() || msg.isNoteOff()) {
                std::cerr << ">>> GRAPH MIDI: " << msg.getDescription() << std::endl;
            }
        }
        // Clear audio (passthrough MIDI only)
        buffer.clear();
    }

    double getTailLengthSeconds() const override { return 0.0; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override { return nullptr; }
    bool hasEditor() const override { return false; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return "Default"; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override {}
    void setStateInformation(const void*, int) override {}
};

void AudioEngine::setupGoldenGraph() {
    if (goldenGraph) return;

    DBG("GoldenGraph: Initializing (Golden Reference Architecture)...");

    // 1. Create Graph
    goldenGraph = std::make_unique<juce::AudioProcessorGraph>();

    // 2. Add Nodes (Output & MIDI Input)
    auto outputProcessor = std::make_unique<juce::AudioProcessorGraph::AudioGraphIOProcessor>(
        juce::AudioProcessorGraph::AudioGraphIOProcessor::audioOutputNode);
    goldenOutputNode = goldenGraph->addNode(std::move(outputProcessor));

    auto midiInputProcessor = std::make_unique<juce::AudioProcessorGraph::AudioGraphIOProcessor>(
        juce::AudioProcessorGraph::AudioGraphIOProcessor::midiInputNode);
    goldenMidiInputNode = goldenGraph->addNode(std::move(midiInputProcessor));

    std::cerr << "\n>>> MIDI INPUT NODE CREATED in graph <<<\n" << std::endl;

    // Add metering processor for VU meters
    auto meteringProcessor = std::make_unique<MeteringProcessor>();

    // Configure metering processor bus layout (stereo in/out)
    juce::AudioProcessor::BusesLayout meteringLayout;
    meteringLayout.inputBuses.add(juce::AudioChannelSet::stereo());
    meteringLayout.outputBuses.add(juce::AudioChannelSet::stereo());
    meteringProcessor->setBusesLayout(meteringLayout);

    goldenMeteringNode = goldenGraph->addNode(std::move(meteringProcessor));
    DBG("GoldenGraph: Metering node added");

    // Sprint 23: Add Gain Processor (Master Volume Control)
    auto gainProcessor = std::make_unique<GainProcessor>();

    // Configure gain processor bus layout (stereo in/out)
    juce::AudioProcessor::BusesLayout gainLayout;
    gainLayout.inputBuses.add(juce::AudioChannelSet::stereo());
    gainLayout.outputBuses.add(juce::AudioChannelSet::stereo());
    gainProcessor->setBusesLayout(gainLayout);

    goldenGainNode = goldenGraph->addNode(std::move(gainProcessor));
    DBG("GoldenGraph: Gain node added (Master Volume)");
    
    // Initialize Master Volume to -17 dB (approx 0.14 linear)
    if (auto* masterGain = dynamic_cast<GainProcessor*>(goldenGainNode->getProcessor())) {
        masterGain->setGain(0.14f); 
        DBG("GoldenGraph: Master volume initialized to -17 dB (0.14)");
    }

    // FORCE Bus Layout on Graph (Critical for Player mapping)
    {
        juce::AudioProcessor::BusesLayout layout;
        layout.inputBuses.add(juce::AudioChannelSet::stereo());  // Allow input (loopback)
        layout.outputBuses.add(juce::AudioChannelSet::stereo()); // Stereo Out
        goldenGraph->setBusesLayout(layout);
    }
    
    // 3. Create Player & Attach Graph
    goldenPlayer = std::make_unique<juce::AudioProcessorPlayer>();
    goldenPlayer->setProcessor(goldenGraph.get());

    // 4. Set GoldenMode flag
    // The callback will be registered in initializeAudioDevice()
    // SPRINT 44: DISABLED Golden Mode to activate Real Mixer Architecture
    // SPRINT 46: Keep disabled but enable pitch detection separately
    isGoldenMode = false;
    DBG("GoldenGraph: Configured but DISABLED. Using Standard Mixer.");
}

void AudioEngine::loadGoldenKontakt() {
    // NOTE: setupGoldenGraph() is already called in main.cpp BEFORE this function
    // DO NOT call it again here or it will recreate goldenPlayer and lose MidiMessageCollector!

    DBG("GoldenGraph: Loading Pianoteq 8 (SYNCHRONOUS like MinimalDAW)...");

    // Use AudioUnit like MinimalDAW (not VST3)
    juce::File pianoteqFile("/Library/Audio/Plug-Ins/Components/Pianoteq 8.component");

    if (!pianoteqFile.exists()) {
        // Fallback to VST3
        pianoteqFile = juce::File("/Library/Audio/Plug-Ins/VST3/Pianoteq 8.vst3");
    }

    if (!pianoteqFile.exists()) {
        DBG("GoldenGraph: Pianoteq 8 not found.");
        return;
    }

    DBG("GoldenGraph: Found Pianoteq at: " + pianoteqFile.getFullPathName());

    // Load Pianoteq directly from file (no cache needed)
    juce::AudioPluginFormatManager formatManager;
    formatManager.addDefaultFormats();

    // Detect format based on file extension
    juce::AudioPluginFormat* format = nullptr;
    for (int i = 0; i < formatManager.getNumFormats(); ++i)
    {
        auto* f = formatManager.getFormat(i);
        if (pianoteqFile.hasFileExtension(".component") && f->getName().contains("AudioUnit"))
        {
            format = f;
            break;
        }
        else if (pianoteqFile.hasFileExtension(".vst3") && f->getName().contains("VST3"))
        {
            format = f;
            break;
        }
    }

    if (!format)
    {
        DBG("GoldenGraph: Unsupported format");
        return;
    }

    // Use format->findAllTypesForFile like MinimalDAW
    juce::OwnedArray<juce::PluginDescription> descriptions;
    format->findAllTypesForFile(descriptions, pianoteqFile.getFullPathName());

    if (descriptions.isEmpty()) {
        DBG("GoldenGraph: No plugin found in file");
        return;
    }

    auto* desc = descriptions.getFirst();
    DBG("GoldenGraph: Found plugin description: " + desc->name);

    // SYNCHRONOUS loading like MinimalDAW (no async!)
    juce::String errorMessage;
    auto processor = formatManager.createPluginInstance(*desc, sampleRate, bufferSize, errorMessage);

    if (!processor) {
        DBG("GoldenGraph: Load Failed: " + errorMessage);
        return;
    }

    DBG("GoldenGraph: Pianoteq loaded successfully!");

    // Add to Graph
    goldenInstrumentNode = goldenGraph->addNode(std::move(processor));

    // Sprint 25: Add Track 1 Metering Processor (VU meter for Track 1)
    auto track1MeteringProcessor = std::make_unique<MeteringProcessor>();
    juce::AudioProcessor::BusesLayout track1MeteringLayout;
    track1MeteringLayout.inputBuses.add(juce::AudioChannelSet::stereo());
    track1MeteringLayout.outputBuses.add(juce::AudioChannelSet::stereo());
    track1MeteringProcessor->setBusesLayout(track1MeteringLayout);
    goldenTrack1MeteringNode = goldenGraph->addNode(std::move(track1MeteringProcessor));
    DBG("GoldenGraph: Track 1 Metering node added (Track VU)");

    // Sprint 24: Add Track 1 Gain Processor (volume control for Pianoteq)
    auto track1GainProcessor = std::make_unique<GainProcessor>();
    juce::AudioProcessor::BusesLayout track1GainLayout;
    track1GainLayout.inputBuses.add(juce::AudioChannelSet::stereo());
    track1GainLayout.outputBuses.add(juce::AudioChannelSet::stereo());
    track1GainProcessor->setBusesLayout(track1GainLayout);
    goldenTrack1GainNode = goldenGraph->addNode(std::move(track1GainProcessor));
    DBG("GoldenGraph: Track 1 Gain node added (Track Volume)");

    // Initialize Track 1 volume to match UI default (0.5 = -6dB)
    if (auto* gainProc = dynamic_cast<GainProcessor*>(goldenTrack1GainNode->getProcessor())) {
        gainProc->setGain(0.5f);
        DBG("GoldenGraph: Track 1 initial volume set to 0.5 (-6dB)");
    }

    // Connect MIDI Input -> Pianoteq
    goldenGraph->addConnection({
        { goldenMidiInputNode->nodeID, juce::AudioProcessorGraph::midiChannelIndex },
        { goldenInstrumentNode->nodeID, juce::AudioProcessorGraph::midiChannelIndex }
    });

    // FIX: Gain BEFORE Metering so VU meters reflect actual output levels
    for (int ch = 0; ch < 2; ++ch) {
        // Pianoteq -> Track1Gain
        goldenGraph->addConnection({ {goldenInstrumentNode->nodeID, ch}, {goldenTrack1GainNode->nodeID, ch} });
        // Track1Gain -> Track1Metering
        goldenGraph->addConnection({ {goldenTrack1GainNode->nodeID, ch}, {goldenTrack1MeteringNode->nodeID, ch} });
        // Track1Metering -> MasterGain
        goldenGraph->addConnection({ {goldenTrack1MeteringNode->nodeID, ch}, {goldenGainNode->nodeID, ch} });
        // MasterGain -> MasterMetering
        goldenGraph->addConnection({ {goldenGainNode->nodeID, ch}, {goldenMeteringNode->nodeID, ch} });
        // MasterMetering -> Output
        goldenGraph->addConnection({ {goldenMeteringNode->nodeID, ch}, {goldenOutputNode->nodeID, ch} });
    }
    DBG("GoldenGraph: Audio routing: Pianoteq -> Track1Gain -> Track1Metering -> MasterGain -> MasterMetering -> Output");

    // Prepare the graph
    goldenGraph->setPlayConfigDetails(2, 2, sampleRate, bufferSize);
    goldenGraph->prepareToPlay(sampleRate, bufferSize);

    // Reset metering after preparation to ensure clean state
    if (goldenMeteringNode && goldenMeteringNode->getProcessor()) {
        auto* metering = dynamic_cast<MeteringProcessor*>(goldenMeteringNode->getProcessor());
        if (metering) {
            metering->reset();
            DBG("GoldenGraph: Metering processor reset");
        }
    }

    DBG("GoldenGraph: Audio routing complete: Pianoteq -> Metering -> Output");

    DBG("GoldenGraph: Wired Pianoteq -> Output. Ready.");
    DBG("GoldenGraph: Pianoteq fully configured and ready!");

    // Sprint 26: UI access to Pianoteq
    // FX API (isFXSlotOccupied, getFXPlugin) now redirects Track 1 Slot 0 to goldenInstrumentNode
    // No need to load a second instance - UI will see the GoldenGraph plugin directly
    DBG("GoldenGraph: Pianoteq accessible via FX API (Track 1, Slot 0)");
}

void AudioEngine::openPianoteqEditor() {
    if (!goldenInstrumentNode || !goldenInstrumentNode->getProcessor()) {
        DBG("Cannot open Pianoteq editor: plugin not loaded");
        return;
    }

    auto* processor = goldenInstrumentNode->getProcessor();
    if (!processor->hasEditor()) {
        DBG("Pianoteq has no editor");
        return;
    }

    // Create editor on message thread
    juce::MessageManager::callAsync([processor]() {
        auto* editor = processor->createEditor();
        if (editor) {
            auto* window = new juce::DocumentWindow(
                processor->getName(),
                juce::Colours::black,
                juce::DocumentWindow::allButtons
            );

            window->setContentOwned(editor, true);
            window->setResizable(true, false);
            window->setUsingNativeTitleBar(true);
            window->centreWithSize(editor->getWidth(), editor->getHeight());
            window->setVisible(true);

            DBG("Pianoteq editor opened");
        }
    });
}

// Sprint 26: FX Chain Test - Load LA-2 standard Compressor in FX2
void AudioEngine::loadTestCompressor() {
    DBG("=== Loading LA-2 standard compressor in FX2 ===");

    // Load LA-2 standard (not Silver)
    juce::File compressorFile("/Library/Audio/Plug-Ins/VST3/uaudio_teletronix_la-2.vst3");

    if (!compressorFile.exists()) {
        // Try standard LA-2A
        compressorFile = juce::File("/Library/Audio/Plug-Ins/VST3/uaudio_teletronix_la-2.vst3");
    }

    if (!compressorFile.exists()) {
        DBG("ERROR: LA-2A compressor not found!");
        return;
    }

    // Create format manager
    juce::AudioPluginFormatManager fxFormatManager;
    fxFormatManager.addDefaultFormats();

    // Find VST3 format
    juce::AudioPluginFormat* format = nullptr;
    for (int i = 0; i < fxFormatManager.getNumFormats(); ++i) {
        auto* f = fxFormatManager.getFormat(i);
        if (f->getName().contains("VST3")) {
            format = f;
            break;
        }
    }

    if (!format) {
        DBG("ERROR: VST3 format not found!");
        return;
    }

    // Scan plugin
    juce::OwnedArray<juce::PluginDescription> descriptions;
    format->findAllTypesForFile(descriptions, compressorFile.getFullPathName());

    if (descriptions.isEmpty()) {
        DBG("ERROR: No plugin description found for LA-2A");
        return;
    }

    DBG("Found LA-2A: " + descriptions[0]->name);

    // Create plugin instance
    juce::String error;
    auto compressorPlugin = fxFormatManager.createPluginInstance(
        *descriptions[0],
        sampleRate,
        bufferSize,
        error
    );

    if (!compressorPlugin) {
        DBG("ERROR: Failed to create LA-2A instance: " + error);
        return;
    }

    DBG("LA-2A plugin instance created successfully");

    // Configure stereo bus layout
    juce::AudioProcessor::BusesLayout compressorLayout;
    compressorLayout.inputBuses.add(juce::AudioChannelSet::stereo());
    compressorLayout.outputBuses.add(juce::AudioChannelSet::stereo());
    compressorPlugin->setBusesLayout(compressorLayout);
    compressorPlugin->prepareToPlay(sampleRate, bufferSize);

    // Add to GoldenGraph between Pianoteq and Track1Metering
    goldenFX1Node = goldenGraph->addNode(std::move(compressorPlugin));
    if (!goldenFX1Node) {
        DBG("ERROR: Failed to add LA-2A to GoldenGraph");
        return;
    }

    DBG("LA-2A node added to GoldenGraph (stored in goldenFX1Node)");

    // Rebuild routing: Pianoteq -> LA-2A -> Track1Metering -> Track1Gain -> MasterMetering -> MasterGain -> Output
    // First, disconnect old connections
    goldenGraph->disconnectNode(goldenTrack1MeteringNode->nodeID);
    goldenGraph->disconnectNode(goldenInstrumentNode->nodeID);

    // FIX: Gain BEFORE Metering
    for (int ch = 0; ch < 2; ++ch) {
        // Pianoteq -> LA-2A
        goldenGraph->addConnection({ {goldenInstrumentNode->nodeID, ch}, {goldenFX1Node->nodeID, ch} });
        // LA-2A -> Track1Gain
        goldenGraph->addConnection({ {goldenFX1Node->nodeID, ch}, {goldenTrack1GainNode->nodeID, ch} });
        // Track1Gain -> Track1Metering
        goldenGraph->addConnection({ {goldenTrack1GainNode->nodeID, ch}, {goldenTrack1MeteringNode->nodeID, ch} });
        // Track1Metering -> MasterGain
        goldenGraph->addConnection({ {goldenTrack1MeteringNode->nodeID, ch}, {goldenGainNode->nodeID, ch} });
        // MasterGain -> MasterMetering
        goldenGraph->addConnection({ {goldenGainNode->nodeID, ch}, {goldenMeteringNode->nodeID, ch} });
        // MasterMetering -> Output
        goldenGraph->addConnection({ {goldenMeteringNode->nodeID, ch}, {goldenOutputNode->nodeID, ch} });
    }

    // CRITICAL FIX: Re-add MIDI connection (lost when disconnecting Pianoteq node)
    goldenGraph->addConnection({
        { goldenMidiInputNode->nodeID, juce::AudioProcessorGraph::midiChannelIndex },
        { goldenInstrumentNode->nodeID, juce::AudioProcessorGraph::midiChannelIndex }
    });
    std::cerr << ">>> FX1 ROUTING: MIDI connection restored to Pianoteq" << std::endl;

    // Also store in Mixer for UI visibility (Track 1, FX Slot 1)
    // We need to create a SECOND instance for Mixer (can't share)
    auto compressorPlugin2 = fxFormatManager.createPluginInstance(*descriptions[0], sampleRate, bufferSize, error);
    if (compressorPlugin2) {
        auto* track = mixer->getTrack(0);
        if (track) {
            track->setFX(1, std::move(compressorPlugin2));  // FX slot 1 = FX2
            DBG("LA-2A duplicate loaded in Mixer for UI visibility");
        }
    }

    DBG("GoldenGraph: LA-2A integrated in audio chain");
    DBG("New routing: Pianoteq -> LA-2A -> Track1Metering -> Track1Gain -> MasterMetering -> MasterGain -> Output");
}

// Sprint 26: FX Chain Test - Load ValhallaRoom Reverb in FX3
void AudioEngine::loadTestReverb() {
    DBG("=== Loading ValhallaRoom reverb in FX3 ===");

    // Load ValhallaRoom
    juce::File reverbFile("/Library/Audio/Plug-Ins/VST3/ValhallaRoom.vst3");

    if (!reverbFile.exists()) {
        DBG("ERROR: ValhallaRoom not found!");
        return;
    }

    // Create format manager
    juce::AudioPluginFormatManager fxFormatManager;
    fxFormatManager.addDefaultFormats();

    // Find VST3 format
    juce::AudioPluginFormat* format = nullptr;
    for (int i = 0; i < fxFormatManager.getNumFormats(); ++i) {
        auto* f = fxFormatManager.getFormat(i);
        if (f->getName().contains("VST3")) {
            format = f;
            break;
        }
    }

    if (!format) {
        DBG("ERROR: VST3 format not found!");
        return;
    }

    // Scan plugin
    juce::OwnedArray<juce::PluginDescription> descriptions;
    format->findAllTypesForFile(descriptions, reverbFile.getFullPathName());

    if (descriptions.isEmpty()) {
        DBG("ERROR: No plugin description found for ValhallaRoom");
        return;
    }

    DBG("Found ValhallaRoom: " + descriptions[0]->name);

    // Create plugin instance
    juce::String error;
    auto reverbPlugin = fxFormatManager.createPluginInstance(
        *descriptions[0],
        sampleRate,
        bufferSize,
        error
    );

    if (!reverbPlugin) {
        DBG("ERROR: Failed to create ValhallaRoom instance: " + error);
        return;
    }

    DBG("ValhallaRoom plugin instance created successfully");

    // Configure stereo bus layout
    juce::AudioProcessor::BusesLayout reverbLayout;
    reverbLayout.inputBuses.add(juce::AudioChannelSet::stereo());
    reverbLayout.outputBuses.add(juce::AudioChannelSet::stereo());
    reverbPlugin->setBusesLayout(reverbLayout);
    reverbPlugin->prepareToPlay(sampleRate, bufferSize);

    // Add to GoldenGraph between LA-2 and Track1Metering
    goldenFX2Node = goldenGraph->addNode(std::move(reverbPlugin));
    if (!goldenFX2Node) {
        DBG("ERROR: Failed to add ValhallaRoom to GoldenGraph");
        return;
    }

    DBG("ValhallaRoom node added to GoldenGraph (stored in goldenFX2Node)");

    // Rebuild routing: Pianoteq -> LA-2 -> ValhallaRoom -> Track1Metering
    goldenGraph->disconnectNode(goldenTrack1MeteringNode->nodeID);
    goldenGraph->disconnectNode(goldenFX1Node->nodeID);
    goldenGraph->disconnectNode(goldenInstrumentNode->nodeID);

    // FIX: Gain BEFORE Metering
    for (int ch = 0; ch < 2; ++ch) {
        goldenGraph->addConnection({ {goldenInstrumentNode->nodeID, ch}, {goldenFX1Node->nodeID, ch} });
        goldenGraph->addConnection({ {goldenFX1Node->nodeID, ch}, {goldenFX2Node->nodeID, ch} });
        goldenGraph->addConnection({ {goldenFX2Node->nodeID, ch}, {goldenTrack1GainNode->nodeID, ch} });
        goldenGraph->addConnection({ {goldenTrack1GainNode->nodeID, ch}, {goldenTrack1MeteringNode->nodeID, ch} });
        goldenGraph->addConnection({ {goldenTrack1MeteringNode->nodeID, ch}, {goldenGainNode->nodeID, ch} });
        goldenGraph->addConnection({ {goldenGainNode->nodeID, ch}, {goldenMeteringNode->nodeID, ch} });
        goldenGraph->addConnection({ {goldenMeteringNode->nodeID, ch}, {goldenOutputNode->nodeID, ch} });
    }

    // CRITICAL FIX: Re-add MIDI connection (lost when disconnecting Pianoteq node)
    goldenGraph->addConnection({
        { goldenMidiInputNode->nodeID, juce::AudioProcessorGraph::midiChannelIndex },
        { goldenInstrumentNode->nodeID, juce::AudioProcessorGraph::midiChannelIndex }
    });
    std::cerr << ">>> FX2 ROUTING: MIDI connection restored to Pianoteq" << std::endl;

    // Store in Mixer for UI visibility (Track 1, FX Slot 2)
    auto reverbPlugin2 = fxFormatManager.createPluginInstance(*descriptions[0], sampleRate, bufferSize, error);
    if (reverbPlugin2) {
        auto* track = mixer->getTrack(0);
        if (track) {
            track->setFX(2, std::move(reverbPlugin2));  // FX slot 2 = FX3
            DBG("ValhallaRoom duplicate loaded in Mixer for UI visibility");
        }
    }

    DBG("GoldenGraph: ValhallaRoom integrated in audio chain");
    DBG("New routing: Pianoteq -> LA-2 standard -> ValhallaRoom -> Track1Metering");
}

// Sprint 26: FX Chain Test - Load LA-2A Silver Limiter in FX4
void AudioEngine::loadTestLimiter() {
    DBG("=== Loading LA-2A Silver limiter in FX4 ===");

    // Load LA-2A Silver (used as limiter at end of chain)
    juce::File limiterFile("/Library/Audio/Plug-Ins/VST3/uaudio_teletronix_la-2a_silver.vst3");

    if (!limiterFile.exists()) {
        // Try standard LA-2A as fallback
        limiterFile = juce::File("/Library/Audio/Plug-Ins/VST3/uaudio_teletronix_la-2.vst3");
    }

    if (!limiterFile.exists()) {
        DBG("ERROR: LA-2A Silver not found!");
        return;
    }

    // Create format manager
    juce::AudioPluginFormatManager fxFormatManager;
    fxFormatManager.addDefaultFormats();

    // Find VST3 format
    juce::AudioPluginFormat* format = nullptr;
    for (int i = 0; i < fxFormatManager.getNumFormats(); ++i) {
        auto* f = fxFormatManager.getFormat(i);
        if (f->getName().contains("VST3")) {
            format = f;
            break;
        }
    }

    if (!format) {
        DBG("ERROR: VST3 format not found!");
        return;
    }

    // Scan plugin
    juce::OwnedArray<juce::PluginDescription> descriptions;
    format->findAllTypesForFile(descriptions, limiterFile.getFullPathName());

    if (descriptions.isEmpty()) {
        DBG("ERROR: No plugin description found for LA-2A Silver");
        return;
    }

    DBG("Found LA-2A Silver: " + descriptions[0]->name);

    // Create plugin instance
    juce::String error;
    auto limiterPlugin = fxFormatManager.createPluginInstance(
        *descriptions[0],
        sampleRate,
        bufferSize,
        error
    );

    if (!limiterPlugin) {
        DBG("ERROR: Failed to create LA-2A Silver instance: " + error);
        return;
    }

    DBG("LA-2A Silver plugin instance created successfully");

    // Configure stereo bus layout
    juce::AudioProcessor::BusesLayout limiterLayout;
    limiterLayout.inputBuses.add(juce::AudioChannelSet::stereo());
    limiterLayout.outputBuses.add(juce::AudioChannelSet::stereo());
    limiterPlugin->setBusesLayout(limiterLayout);
    limiterPlugin->prepareToPlay(sampleRate, bufferSize);

    // Add to GoldenGraph at END of chain (after ValhallaRoom)
    goldenFX3Node = goldenGraph->addNode(std::move(limiterPlugin));
    if (!goldenFX3Node) {
        DBG("ERROR: Failed to add LA-2A Silver to GoldenGraph");
        return;
    }

    DBG("LA-2A Silver node added to GoldenGraph (stored in goldenFX3Node)");

    // Rebuild routing: Pianoteq -> LA-2 standard -> ValhallaRoom -> LA-2A Silver -> Track1Metering
    goldenGraph->disconnectNode(goldenTrack1MeteringNode->nodeID);
    goldenGraph->disconnectNode(goldenFX2Node->nodeID);
    goldenGraph->disconnectNode(goldenFX1Node->nodeID);
    goldenGraph->disconnectNode(goldenInstrumentNode->nodeID);

    // FIX: Gain BEFORE Metering
    for (int ch = 0; ch < 2; ++ch) {
        goldenGraph->addConnection({ {goldenInstrumentNode->nodeID, ch}, {goldenFX1Node->nodeID, ch} });
        goldenGraph->addConnection({ {goldenFX1Node->nodeID, ch}, {goldenFX2Node->nodeID, ch} });
        goldenGraph->addConnection({ {goldenFX2Node->nodeID, ch}, {goldenFX3Node->nodeID, ch} });
        goldenGraph->addConnection({ {goldenFX3Node->nodeID, ch}, {goldenTrack1GainNode->nodeID, ch} });
        goldenGraph->addConnection({ {goldenTrack1GainNode->nodeID, ch}, {goldenTrack1MeteringNode->nodeID, ch} });
        goldenGraph->addConnection({ {goldenTrack1MeteringNode->nodeID, ch}, {goldenGainNode->nodeID, ch} });
        goldenGraph->addConnection({ {goldenGainNode->nodeID, ch}, {goldenMeteringNode->nodeID, ch} });
        goldenGraph->addConnection({ {goldenMeteringNode->nodeID, ch}, {goldenOutputNode->nodeID, ch} });
    }

    // CRITICAL FIX: Re-add MIDI connection (lost when disconnecting Pianoteq node)
    goldenGraph->addConnection({
        { goldenMidiInputNode->nodeID, juce::AudioProcessorGraph::midiChannelIndex },
        { goldenInstrumentNode->nodeID, juce::AudioProcessorGraph::midiChannelIndex }
    });
    std::cerr << ">>> FX3 ROUTING: MIDI connection restored to Pianoteq" << std::endl;

    // Store in Mixer for UI visibility (Track 1, FX Slot 3)
    auto limiterPlugin2 = fxFormatManager.createPluginInstance(*descriptions[0], sampleRate, bufferSize, error);
    if (limiterPlugin2) {
        auto* track = mixer->getTrack(0);
        if (track) {
            track->setFX(3, std::move(limiterPlugin2));  // FX slot 3 = FX4
            DBG("LA-2A Silver duplicate loaded in Mixer for UI visibility");
        }
    }

    DBG("GoldenGraph: LA-2A Silver integrated in audio chain");
    DBG("Complete routing: Pianoteq -> LA-2 standard -> ValhallaRoom -> LA-2A Silver -> Output");
}

// Sprint 27: Load Opus on Track 2 with FX chain
void AudioEngine::loadOpusOnTrack2() {
    DBG("=== Loading Opus on Track 2 with FX chain ===");
    std::cout << ">>> OPUS LOADING: START" << std::endl;

    auto* track = mixer->getTrack(1);  // Track 2 (index 1)
    if (!track) {
        DBG("ERROR: Track 2 not found");
        std::cout << ">>> OPUS LOADING: ERROR - Track not found" << std::endl;
        return;
    }

    std::cout << ">>> OPUS LOADING: Track found" << std::endl;

    juce::AudioPluginFormatManager formatManager;
    formatManager.addDefaultFormats();

    std::cout << ">>> OPUS LOADING: Format manager initialized" << std::endl;

    // Find VST3 format
    juce::AudioPluginFormat* vst3Format = nullptr;
    for (int i = 0; i < formatManager.getNumFormats(); ++i) {
        auto* f = formatManager.getFormat(i);
        if (f->getName().contains("VST3")) {
            vst3Format = f;
            break;
        }
    }

    if (!vst3Format) {
        DBG("ERROR: VST3 format not found!");
        std::cout << ">>> OPUS LOADING: ERROR - VST3 format not found" << std::endl;
        return;
    }

    std::cout << ">>> OPUS LOADING: VST3 format found" << std::endl;

    // 1. Load Opus instrument in slot 0
    {
        std::cout << ">>> OPUS LOADING: Checking file..." << std::endl;
        juce::File opusFile("/Library/Audio/Plug-Ins/VST3/Opus.vst3");
        if (!opusFile.exists()) {
            DBG("ERROR: Opus not found!");
            std::cout << ">>> OPUS LOADING: ERROR - File not found" << std::endl;
            return;
        }

        std::cout << ">>> OPUS LOADING: File exists, scanning plugin (THIS MAY TAKE 10+ SECONDS)..." << std::endl;
        auto* format = vst3Format;
        juce::OwnedArray<juce::PluginDescription> descriptions;
        format->findAllTypesForFile(descriptions, opusFile.getFullPathName());
        std::cout << ">>> OPUS LOADING: Scan complete, found " << descriptions.size() << " descriptions" << std::endl;

        if (descriptions.isEmpty()) {
            DBG("ERROR: No plugin description found for Opus");
            std::cout << ">>> OPUS LOADING: ERROR - No descriptions found" << std::endl;
            return;
        }

        std::cout << ">>> OPUS LOADING: Creating plugin instance..." << std::endl;
        juce::String error;
        auto opusPlugin = format->createInstanceFromDescription(
            *descriptions[0],
            sampleRate,
            bufferSize,
            error
        );

        if (!opusPlugin) {
            DBG("ERROR: Failed to create Opus instance: " + error);
            std::cout << ">>> OPUS LOADING: ERROR - Failed to create instance: " << error.toStdString() << std::endl;
            return;
        }

        std::cout << ">>> OPUS LOADING: Plugin instance created, setting to track..." << std::endl;
        
        // SPRINT 35: GoldenGraph Integration
        if (isGoldenMode && goldenGraph) {
            // SUSPEND AUDIO
            stop();
            
            juce::String err;

            // 1. Opus (Instrument)
            auto opusInstance = format->createInstanceFromDescription(*descriptions[0], sampleRate, bufferSize, err);
            if (opusInstance) {
                auto layout = opusInstance->getBusesLayout();
                layout.outputBuses.getReference(0) = juce::AudioChannelSet::stereo();
                opusInstance->setBusesLayout(layout);
                goldenTrack2Node = goldenGraph->addNode(std::move(opusInstance));
            }

            // 2. LA-2A (FX1)
            juce::File compFile("/Library/Audio/Plug-Ins/VST3/uaudio_teletronix_la-2.vst3");
            if (compFile.exists()) {
                juce::OwnedArray<juce::PluginDescription> descs;
                format->findAllTypesForFile(descs, compFile.getFullPathName());
                if (!descs.isEmpty()) {
                    auto p = format->createInstanceFromDescription(*descs[0], sampleRate, bufferSize, err);
                    if (p) goldenTrack2FX1Node = goldenGraph->addNode(std::move(p));
                }
            }

            // 3. ValhallaRoom (FX2)
            juce::File revFile("/Library/Audio/Plug-Ins/VST3/ValhallaRoom.vst3");
            if (revFile.exists()) {
                juce::OwnedArray<juce::PluginDescription> descs;
                format->findAllTypesForFile(descs, revFile.getFullPathName());
                if (!descs.isEmpty()) {
                    auto p = format->createInstanceFromDescription(*descs[0], sampleRate, bufferSize, err);
                    if (p) goldenTrack2FX2Node = goldenGraph->addNode(std::move(p));
                }
            }

            // 4. LA-2A Silver (FX3)
            juce::File limFile("/Library/Audio/Plug-Ins/VST3/uaudio_teletronix_la-2a_silver.vst3");
            if (limFile.exists()) {
                juce::OwnedArray<juce::PluginDescription> descs;
                format->findAllTypesForFile(descs, limFile.getFullPathName());
                if (!descs.isEmpty()) {
                    auto p = format->createInstanceFromDescription(*descs[0], sampleRate, bufferSize, err);
                    if (p) goldenTrack2FX3Node = goldenGraph->addNode(std::move(p));
                }
            }

            // 5. Gain & Metering
            auto gainProc = std::make_unique<GainProcessor>();
            gainProc->setGain(0.5f); // -6dB
            // Ensure stereo layout
            juce::AudioProcessor::BusesLayout gainLayout;
            gainLayout.inputBuses.add(juce::AudioChannelSet::stereo());
            gainLayout.outputBuses.add(juce::AudioChannelSet::stereo());
            gainProc->setBusesLayout(gainLayout);
            goldenTrack2GainNode = goldenGraph->addNode(std::move(gainProc));

            auto meterProc = std::make_unique<MeteringProcessor>();
            meterProc->setBusesLayout(gainLayout);
            goldenTrack2MeteringNode = goldenGraph->addNode(std::move(meterProc));

            // CONNECTIONS
            // MIDI -> Opus
            if (goldenTrack2Node)
                goldenGraph->addConnection({ {goldenMidiInputNode->nodeID, juce::AudioProcessorGraph::midiChannelIndex}, 
                                             {goldenTrack2Node->nodeID, juce::AudioProcessorGraph::midiChannelIndex} });

            // Chain Construction: Opus -> FX1 -> FX2 -> FX3 -> Gain -> Metering -> MasterGain
            auto prevNode = goldenTrack2Node;
            
            auto connectNext = [&](juce::AudioProcessorGraph::Node::Ptr next) {
                if (prevNode && next) {
                    for (int ch = 0; ch < 2; ++ch)
                        goldenGraph->addConnection({ {prevNode->nodeID, ch}, {next->nodeID, ch} });
                    prevNode = next;
                }
            };

            connectNext(goldenTrack2FX1Node);
            connectNext(goldenTrack2FX2Node);
            connectNext(goldenTrack2FX3Node);
            connectNext(goldenTrack2GainNode);
            connectNext(goldenTrack2MeteringNode);
            
            // Metering -> Master Sum (goldenGainNode)
            if (prevNode) { 
                 for (int ch = 0; ch < 2; ++ch)
                        goldenGraph->addConnection({ {prevNode->nodeID, ch}, {goldenGainNode->nodeID, ch} });
            }
            
            // RESUME AUDIO
            start();
            
            // RETURN EARLY
            std::cout << ">>> OPUS LOADING: GoldenGraph setup complete with FX chain." << std::endl;
            return;
        }

        track->setFX(0, std::move(opusPlugin));
        DBG("Opus loaded on Track 2, slot 0");
        std::cout << ">>> OPUS LOADING: Opus instrument loaded successfully!" << std::endl;
    }

    // 2. Load LA-2 compressor in slot 1
    {
        juce::File compressorFile("/Library/Audio/Plug-Ins/VST3/uaudio_teletronix_la-2.vst3");
        if (compressorFile.exists()) {
            auto* format = vst3Format;
            juce::OwnedArray<juce::PluginDescription> descriptions;
            format->findAllTypesForFile(descriptions, compressorFile.getFullPathName());

            if (!descriptions.isEmpty()) {
                juce::String error;
                auto compressorPlugin = format->createInstanceFromDescription(
                    *descriptions[0],
                    sampleRate,
                    bufferSize,
                    error
                );

                if (compressorPlugin) {
                    track->setFX(1, std::move(compressorPlugin));
                    DBG("LA-2 compressor loaded on Track 2, slot 1");
                }
            }
        }
    }

    // 3. Load ValhallaRoom in slot 2
    {
        juce::File reverbFile("/Library/Audio/Plug-Ins/VST3/ValhallaRoom.vst3");
        if (reverbFile.exists()) {
            auto* format = vst3Format;
            juce::OwnedArray<juce::PluginDescription> descriptions;
            format->findAllTypesForFile(descriptions, reverbFile.getFullPathName());

            if (!descriptions.isEmpty()) {
                juce::String error;
                auto reverbPlugin = format->createInstanceFromDescription(
                    *descriptions[0],
                    sampleRate,
                    bufferSize,
                    error
                );

                if (reverbPlugin) {
                    track->setFX(2, std::move(reverbPlugin));
                    DBG("ValhallaRoom loaded on Track 2, slot 2");
                }
            }
        }
    }

    // 4. Load LA-2A Silver in slot 3
    {
        juce::File limiterFile("/Library/Audio/Plug-Ins/VST3/uaudio_teletronix_la-2a_silver.vst3");
        if (limiterFile.exists()) {
            auto* format = vst3Format;
            juce::OwnedArray<juce::PluginDescription> descriptions;
            format->findAllTypesForFile(descriptions, limiterFile.getFullPathName());

            if (!descriptions.isEmpty()) {
                juce::String error;
                auto limiterPlugin = format->createInstanceFromDescription(
                    *descriptions[0],
                    sampleRate,
                    bufferSize,
                    error
                );

                if (limiterPlugin) {
                    track->setFX(3, std::move(limiterPlugin));
                    DBG("LA-2A Silver loaded on Track 2, slot 3");
                }
            }
        }
    }

    // CRITICAL: Rebuild graph to integrate pending plugins
    mixer->rebuildGraph();
    std::cout << ">>> OPUS LOADING: Graph rebuilt, plugins integrated" << std::endl;

    DBG("Opus + FX chain fully loaded on Track 2");
}

// Sprint 27: Load Kontakt 8 on Track 3 with FX chain
void AudioEngine::loadKontaktOnTrack3() {
    DBG("=== Loading Kontakt 8 on Track 3 with FX chain ===");
    
    juce::AudioPluginFormatManager formatManager;
    formatManager.addDefaultFormats();

    juce::AudioPluginFormat* vst3Format = nullptr;
    for (int i = 0; i < formatManager.getNumFormats(); ++i) {
        auto* f = formatManager.getFormat(i);
        if (f->getName().contains("VST3")) {
            vst3Format = f;
            break;
        }
    }

    if (!vst3Format) return;

    // Find Kontakt 8
    juce::File kontaktFile("/Library/Audio/Plug-Ins/VST3/Kontakt 8.vst3");
    if (!kontaktFile.exists()) {
        DBG("Kontakt 8 not found");
        return;
    }

    juce::OwnedArray<juce::PluginDescription> descriptions;
    vst3Format->findAllTypesForFile(descriptions, kontaktFile.getFullPathName());

    if (descriptions.isEmpty()) return;

    // SPRINT 36: GoldenGraph Integration (Track 3)
    if (isGoldenMode && goldenGraph) {
        stop();
        
        juce::String err;
        
        // 1. Kontakt Instrument
        auto kontaktInstance = vst3Format->createInstanceFromDescription(*descriptions[0], sampleRate, bufferSize, err);
        if (kontaktInstance) {
            auto layout = kontaktInstance->getBusesLayout();
            layout.outputBuses.getReference(0) = juce::AudioChannelSet::stereo();
            kontaktInstance->setBusesLayout(layout);
            goldenTrack3Node = goldenGraph->addNode(std::move(kontaktInstance));
        }

        // 2. LA-2A (FX1)
        juce::File compFile("/Library/Audio/Plug-Ins/VST3/uaudio_teletronix_la-2.vst3");
        if (compFile.exists()) {
            juce::OwnedArray<juce::PluginDescription> descs;
            vst3Format->findAllTypesForFile(descs, compFile.getFullPathName());
            if (!descs.isEmpty()) {
                auto p = vst3Format->createInstanceFromDescription(*descs[0], sampleRate, bufferSize, err);
                if (p) goldenTrack3FX1Node = goldenGraph->addNode(std::move(p));
            }
        }

        // 3. ValhallaRoom (FX2)
        juce::File revFile("/Library/Audio/Plug-Ins/VST3/ValhallaRoom.vst3");
        if (revFile.exists()) {
            juce::OwnedArray<juce::PluginDescription> descs;
            vst3Format->findAllTypesForFile(descs, revFile.getFullPathName());
            if (!descs.isEmpty()) {
                auto p = vst3Format->createInstanceFromDescription(*descs[0], sampleRate, bufferSize, err);
                if (p) goldenTrack3FX2Node = goldenGraph->addNode(std::move(p));
            }
        }

        // 4. LA-2A Silver (FX3)
        juce::File limFile("/Library/Audio/Plug-Ins/VST3/uaudio_teletronix_la-2a_silver.vst3");
        if (limFile.exists()) {
            juce::OwnedArray<juce::PluginDescription> descs;
            vst3Format->findAllTypesForFile(descs, limFile.getFullPathName());
            if (!descs.isEmpty()) {
                auto p = vst3Format->createInstanceFromDescription(*descs[0], sampleRate, bufferSize, err);
                if (p) goldenTrack3FX3Node = goldenGraph->addNode(std::move(p));
            }
        }

        // 5. Gain & Metering
        auto gainProc = std::make_unique<GainProcessor>();
        gainProc->setGain(0.5f); // -6dB
        juce::AudioProcessor::BusesLayout gainLayout;
        gainLayout.inputBuses.add(juce::AudioChannelSet::stereo());
        gainLayout.outputBuses.add(juce::AudioChannelSet::stereo());
        gainProc->setBusesLayout(gainLayout);
        goldenTrack3GainNode = goldenGraph->addNode(std::move(gainProc));

        auto meterProc = std::make_unique<MeteringProcessor>();
        meterProc->setBusesLayout(gainLayout);
        goldenTrack3MeteringNode = goldenGraph->addNode(std::move(meterProc));

        // CONNECTIONS
        // MIDI -> Kontakt
        if (goldenTrack3Node)
            goldenGraph->addConnection({ {goldenMidiInputNode->nodeID, juce::AudioProcessorGraph::midiChannelIndex}, 
                                         {goldenTrack3Node->nodeID, juce::AudioProcessorGraph::midiChannelIndex} });

        // Chain Construction
        auto prevNode = goldenTrack3Node;
        auto connectNext = [&](juce::AudioProcessorGraph::Node::Ptr next) {
            if (prevNode && next) {
                for (int ch = 0; ch < 2; ++ch)
                    goldenGraph->addConnection({ {prevNode->nodeID, ch}, {next->nodeID, ch} });
                prevNode = next;
            }
        };

        connectNext(goldenTrack3FX1Node);
        connectNext(goldenTrack3FX2Node);
        connectNext(goldenTrack3FX3Node);
        connectNext(goldenTrack3GainNode);
        connectNext(goldenTrack3MeteringNode);
        
        // Output to Master Sum
        if (prevNode) { 
             for (int ch = 0; ch < 2; ++ch)
                    goldenGraph->addConnection({ {prevNode->nodeID, ch}, {goldenGainNode->nodeID, ch} });
        }
        
        start();
        std::cout << ">>> KONTAKT LOADING: GoldenGraph setup complete." << std::endl;
        return;
    }
}

// Sprint 23: Master Volume Control
void AudioEngine::setMasterVolume(float linearGain) {
    // In GoldenGraph mode, control the goldenGainNode
    if (isGoldenMode && goldenGainNode && goldenGainNode->getProcessor()) {
        auto* gainProcessor = dynamic_cast<GainProcessor*>(goldenGainNode->getProcessor());
        if (gainProcessor) {
            gainProcessor->setGain(linearGain);
            DBG("GoldenGraph: Master volume set to " + juce::String(linearGain, 2));
        }
    }
    // In Mixer mode, control the MasterBus (legacy path)
    else {
        mixer->getMasterBus().setVolume(linearGain);
        DBG("Mixer: Master volume set to " + juce::String(linearGain, 2));
    }
}

// ========== PIANO ROLL LIVE MIDI (MODE 1: Tape Recorder) ==========

void AudioEngine::setPitchDetectionEnabled(bool enabled) {
    pitchDetectionEnabled = enabled;
    DBG("AudioEngine: Pitch Detection " + juce::String(enabled ? "ENABLED" : "DISABLED"));
}

bool AudioEngine::isPitchDetectionEnabled() const {
    return pitchDetectionEnabled;
}

double AudioEngine::getCurrentBeatFromTime() const {
    // Use same calculation as PianoRollComponent live mode
    // Elapsed time since app start × tempo → beats
    double currentTime = juce::Time::getMillisecondCounterHiRes() / 1000.0;

    // Get tempo from MidiTimeline
    double tempo = midiTimeline ? midiTimeline->getTempo() : 120.0;
    double beatsPerSecond = tempo / 60.0;

    // Convert elapsed time to beats (simple linear conversion for live mode)
    // In future, this could track from actual timeline start time
    static double startTime = currentTime; // First call sets start time
    double elapsedTime = currentTime - startTime;

    return elapsedTime * beatsPerSecond;
}

std::vector<AudioEngine::LiveMidiNote> AudioEngine::getLiveNotes() {
    juce::ScopedLock lock(liveNotesMutex);

    std::vector<LiveMidiNote> allNotes;
    double currentBeat = getCurrentBeatFromTime();

    // Add history (completed notes)
    // SPRINT 42 FIX: Do NOT filter out history notes.
    for (const auto& historyNote : liveNoteHistory)
    {
        LiveMidiNote n = historyNote;
        n.isActive = false;
        allNotes.push_back(n);
    }

    // Add currently active notes (still held down)
    for (const auto& pair : liveActiveNotes) {
        LiveMidiNote activeNote;
        activeNote.midiNote = pair.second.midiNote;
        activeNote.beatStart = pair.second.beatStart;
        activeNote.beatEnd = currentBeat;  // Extend to current time (live tail)
        activeNote.velocity = pair.second.velocity;
        
        // SPRINT 44 FIX: Use stored track index (Channel Mapping)
        activeNote.trackIdx = pair.second.trackIdx;
        
        activeNote.isActive = true; // Mark as active
        allNotes.push_back(activeNote);
    }

    return allNotes;
}

std::vector<AudioEngine::DetectedNote> AudioEngine::getDetectedNotes() {
    std::vector<DetectedNote> allNotes;
    if (!pitchDetectionEnabled) return allNotes; // SPRINT 42: Return empty if disabled

    juce::ScopedLock lock(detectedNotesMutex);
    double currentBeat = getCurrentBeatFromTime();

    // Add history (completed detected notes)
    allNotes.insert(allNotes.end(), detectedNoteHistory.begin(), detectedNoteHistory.end());

    // Add currently active detected notes (still being played)
    for (const auto& pair : activeDetectedNotes) {
        DetectedNote activeNote;
        activeNote.midiNote = pair.second.midiNote;
        activeNote.beatStart = pair.second.beatStart;
        activeNote.beatEnd = currentBeat;  // Extend to current time (live tail)
        activeNote.confidence = pair.second.confidence;
        activeNote.trackIdx = pair.second.trackIdx;
        allNotes.push_back(activeNote);
    }

    return allNotes;
}

} // namespace FastDAW
