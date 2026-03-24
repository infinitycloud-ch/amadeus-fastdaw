#pragma once

#include <JuceHeader.h>
#include <memory>
#include <vector>
#include <map>  // Sprint 26: MIDI device mapping
#include "TimelineSettings.h"
#include "AudioEngineListener.h"  // B20
#include "PluginScanner.h"        // S1: Plugin Manager
#include "MeteringProcessor.h"    // SPRINT 22
#include "SceneManager.h"         // Sprint H: Scene Tags & Launch
#include "HostPlayHead.h"         // SPRINT 47: Tempo sync for VST plugins

namespace FastDAW {

// B20: MIDI Input routing per track
enum class MidiInputSource {
    MidiAny = 0,      // Listen to all MIDI devices
    MidiDevice1 = 1,  // Listen to MIDI device 1 only
    MidiDevice2 = 2,  // Listen to MIDI device 2 only
    MidiDevice3 = 3,  // Listen to MIDI device 3 only
    MidiDevice4 = 4,  // Additional device slots
    MidiDevice5 = 5,
    MidiDevice6 = 6,
    MidiDevice7 = 7,
    MidiDevice8 = 8
};

// Forward declarations
class Mixer;
class MidiRouter;
class TrackEngine;
class MidiTimeline;
struct ActiveNote;  // Defined in TrackEngine.h

// Sprint 15: Loop Cells
enum class LoopCellState;      // Defined in LoopCellTypes.h
enum class LoopCellLength;     // Defined in LoopCellTypes.h
enum class LoopQuantization;   // Defined in LoopCellTypes.h
struct LoopCellPosition;       // Defined in LoopCellTypes.h

/**
 * AudioEngine - Moteur audio principal Sprint 6
 *
 * Implémente AudioIODeviceCallback JUCE + MidiInputCallback
 * Gère le callback audio temps réel
 * Clear buffer → graph processBlock → metering
 */
class AudioEngine : public juce::AudioIODeviceCallback,
                    public juce::MidiInputCallback {
public:
    AudioEngine();
    ~AudioEngine() override;

    // === Setup ===
    void prepare(double sampleRate, int maxBufferSize);
    void start();
    void stop();

    // === AudioIODeviceCallback ===
    void audioDeviceIOCallbackWithContext(const float* const* inputChannelData,
                                          int numInputChannels,
                                          float* const* outputChannelData,
                                          int numOutputChannels,
                                          int numSamples,
                                          const juce::AudioIODeviceCallbackContext& context) override;

    void audioDeviceAboutToStart(juce::AudioIODevice* device) override;
    void audioDeviceStopped() override;

    // === MidiInputCallback ===
    void handleIncomingMidiMessage(juce::MidiInput* source, const juce::MidiMessage& message) override;

    // === Piano Roll Live MIDI (MODE 1: Tape Recorder) ===
    struct LiveMidiNote {
        int midiNote;
        double beatStart;
        double beatEnd;     // -1.0 if still active (note on, no note off yet)
        int velocity;
        int trackIdx;
        bool isActive = false; // SPRINT 42: True if currently held
    };
    std::vector<LiveMidiNote> getLiveNotes();  // Get notes for Piano Roll display

    // === Piano Roll Audio Pitch Detection (Overlay tracks without MIDI) ===
    void setPitchDetectionEnabled(bool enabled);  // SPRINT 42: User toggle
    bool isPitchDetectionEnabled() const;         // SPRINT 42: User toggle

    struct DetectedNote {
        int midiNote;        // Detected pitch as MIDI note (0-127)
        double beatStart;
        double beatEnd;      // -1.0 if still being played
        float confidence;    // 0.0-1.0 (detection confidence)
        int trackIdx;
    };
    std::vector<DetectedNote> getDetectedNotes();  // Get pitch-detected notes for overlay display

    // === Accès composants ===
    Mixer& getMixer();
    MidiRouter& getMidiRouter();

    // === Track Control API (Sprint 7/8 - UI Thread Safe) ===
    void setTrackVolume(int trackId, float volume);        // 0.0-1.0 (clamped)
    void setTrackGain(int trackId, float gain);            // B20: Alias for setTrackVolume (UI clarity)
    void setTrackPan(int trackId, float pan);              // -1.0 to +1.0 (Sprint 18)
    void setTrackMute(int trackId, bool mute);
    void setTrackMuted(int trackId, bool muted);           // Alias pour setTrackMute
    void setTrackSolo(int trackId, bool solo);
    void setTrackSoloSafe(int trackId, bool solo);         // B20: Safe wrapper with extra guards
    void setTrackRecord(int trackId, bool record);
    void setTrackMidiInput(int trackId, int inputIndex);   // 0=All, 1+=Device ID (legacy int)
    void setTrackMidiInput(int trackId, MidiInputSource source);  // B20: Type-safe version

    // === Track State Getters (Sprint 19) ===
    int getTrackMidiInputIndex(int trackId) const;         // Get MIDI input as int (legacy)
    MidiInputSource getTrackMidiInput(int trackId) const;  // B20: Type-safe getter
    bool getTrackMute(int trackId) const;
    bool getTrackSolo(int trackId) const;
    bool getTrackArmed(int trackId) const;
    float getTrackGain(int trackId) const;                 // B20: Alias for getTrackVolume (UI clarity)
    float getTrackMeter(int trackId) const;                // B20: Alias for getLevelPeak (UI clarity)
    float getMasterMeter() const;                          // B20: Get master level peak

    // === B20: Advanced Track State ===
    bool isTrackHot(int trackId) const;  // Track is "ON AIR" = armed && audible (not muted, considering solo)
    int getArmedTrackId() const;         // S1: Get first armed track ID, or -1 if none armed

    // === FX Slot API (Sprint 19 + B20) ===
    bool isFXSlotOccupied(int trackId, int fxSlot) const;
    void removeFX(int trackId, int fxSlot);
    void setFXBypass(int trackId, int fxSlot, bool bypass);
    bool getFXBypass(int trackId, int fxSlot) const;

    // Load FX plugin (takes ownership of plugin instance)
    // Returns true if successful
    bool setFXPlugin(int trackId, int fxSlot, std::unique_ptr<juce::AudioPluginInstance> plugin);

    // B20: Get plugin instance from FX slot (non-owning pointer)
    juce::AudioPluginInstance* getFXPlugin(int trackId, int fxSlot);

    // === S1: VST Panel API (Skeleton) ===
    juce::String getCurrentVSTName(int trackId) const;  // Get loaded instrument name (empty if none)
    bool loadVST(int trackId, const juce::String& pluginId);  // Load VST instrument (skeleton)
    void closeVST(int trackId);                         // Close VST panel (UI-only, no backend action)

    // === Track Metering API (Sprint 18 - dB Labels) ===
    float getTrackVolumeDB(int trackId) const;             // Convert linear → dB (-inf to +6 dB)
    float getMasterVolumeDB() const;                       // Master volume in dB

    // === Clip Detection API (Sprint 18) ===
    bool getTrackClip(int trackId) const;                  // Get clip detection flag (> 0.99f)

    // === UI Connection (Sprint 7 placeholder) ===
    void connectUIToTrack(int trackId, TrackEngine* trackEngine);

    // === Transport Controls (Sprint 11) ===
    void startPlay();
    void stopPlay();
    void pausePlay();                          // NOUVEAU Sprint 11
    void resumePlay();                         // NOUVEAU Sprint 11
    bool isPlaying() const;                    // Alias isPlayingTimeline
    bool isPaused() const;                     // NOUVEAU Sprint 11
    bool isPlayingTimeline() const;            // Legacy Sprint 10

    // === Timeline (Sprint 11) ===
    double getCurrentPlaybackBeat() const;     // Sample-accurate
    double getCurrentBeat() const;             // Alias getCurrentPlaybackBeat
    double getCurrentBeatFromTime() const;     // SPRINT 36: Live Beat (System Time)
    void setPlaybackPosition(double beat);     // NOUVEAU Sprint 11
    double getTimelineLengthInBeats() const;   // NOUVEAU Sprint 11
    void setTempo(double bpm);
    double getTempo() const;

    // === Active Notes (Sprint 10) ===
    std::vector<ActiveNote> getActiveNotes(int trackIndex) const;

    // === Loop Control (Sprint 12) ===
    void setLoopRange(double startBeat, double endBeat);
    void clearLoop();
    bool isLoopActive() const;
    LoopRegion getLoopRegion() const;

    // === Grid Settings (Sprint 12) ===
    void setGridDivision(GridDivision division);
    GridDivision getGridDivision() const;
    void setTripletMode(bool enabled);
    bool isTripletMode() const;

    // === Grid Contrast (FIX: Piano Roll visibility) ===
    float getNoteGridContrast() const;  // Returns 0.0-1.0 for grid line opacity

    // === Ruler Data (Sprint 12) ===
    std::vector<double> getMeasurePositionsInBeats(double viewStartBeat,
                                                    double viewEndBeat) const;
    std::vector<double> getBeatGridLinesInBeats(double viewStartBeat,
                                                 double viewEndBeat) const;

    // Sprint 14: Alias for UI clarity
    std::vector<double> getGridLinesInBeatRange(double viewStartBeat,
                                                 double viewEndBeat) const;

    // === Loop Cells (Sprint 15) ===
    void triggerLoopCell(int trackIndex, int cellIndex);
    void playLoopCell(int trackIndex, int cellIndex);  // Start playback (preserves MIDI)
    void stopLoopCell(int trackIndex, int cellIndex);
    void setLoopCellLength(int trackIndex, int cellIndex, LoopCellLength length);
    void setLoopCellQuantization(int trackIndex, int cellIndex, LoopQuantization quant);
    LoopCellState getLoopCellState(int trackIndex, int cellIndex) const;
    LoopCellPosition getLoopCellPosition(int trackIndex, int cellIndex) const;

    // Sprint 16: LoopCells API Extensions
    void clearLoopCell(int trackIndex, int cellIndex);                                      // Clear recorded MIDI
    double getLoopCellDuration(int trackIndex, int cellIndex) const;                        // Get duration in seconds
    bool exportLoopCellMidi(int trackIndex, int cellIndex, const juce::File& outputFile);   // Export to MIDI file

    // Sprint F-bis: Access recorded MIDI for export
    bool hasLoopCellContent(int trackIndex, int cellIndex) const;
    const juce::MidiBuffer* getLoopCellMidiBuffer(int trackIndex, int cellIndex) const;
    int getLoopCellLengthBars(int trackIndex, int cellIndex) const;
    double getSampleRate() const { return sampleRate; }

    // === Sprint H: Scene Tags & Launch ===
    void setLoopCellSceneTag(int trackIndex, int cellIndex, int sceneTag);  // Set scene tag (0-8)
    int getLoopCellSceneTag(int trackIndex, int cellIndex) const;           // Get scene tag
    void launchScene(int sceneId);     // Launch all loops with matching scene tag
    void stopScene(int sceneId);       // Stop all loops in scene (0 = stop all)
    int getActiveScene() const;        // Get currently active scene (0 = none)
    SceneManager& getSceneManager() { return sceneManager; }

    // === Project State (Sprint 17: StateManager activation) ===
    bool saveProject(const juce::File& file);                                               // Save project to .fdaw file
    bool loadProject(const juce::File& file);                                               // Load project from .fdaw file
    juce::ValueTree captureProjectState() const;                                            // Capture current state as ValueTree
    void restoreProjectState(const juce::ValueTree& state);                                 // Restore state from ValueTree

    // === Device management ===
    bool initializeAudioDevice();
    juce::AudioDeviceManager& getDeviceManager();

    // Sprint 26: MIDI device enumeration
    juce::StringArray getMidiDeviceNames() const;  // Get real MIDI device names (for UI)

    // === Plugin Management (S1) ===
    PluginScanner& getPluginScanner() { return pluginScanner; }
    
    // SPRINT 21: Direct Load Test
    void loadSurgeTest();
    void loadKontaktTest(); // SPRINT 21: Kontakt 8 Test
    
    // SPRINT 44: Progressive Demo Loading (Prevents Freeze)
    void loadDemoTrack1(); // Pianoteq + FX
    void loadDemoTrack2(); // Opus
    void loadDemoTrack3(); // Kontakt

    // === B20: Listener Management ===
    void addListener(AudioEngineListener* listener);
    void removeListener(AudioEngineListener* listener);

    // SPRINT 22: GoldenGraph Mode (Minimal Path)
    void setupGoldenGraph();
    void loadGoldenKontakt();
    bool isGoldenGraphActive() const { return isGoldenMode; }
    void openPianoteqEditor();  // Open Pianoteq editor window (call after UI is ready)
    juce::AudioProcessorGraph::Node::Ptr getGoldenMeteringNode() const { return goldenMeteringNode; }
    juce::AudioProcessorGraph::Node::Ptr getTrack1MeteringNode() const { return goldenTrack1MeteringNode; }  // Sprint 25
    juce::AudioProcessorGraph::Node::Ptr getTrack2MeteringNode() const { return goldenTrack2MeteringNode; }  // Sprint 37
    juce::AudioProcessorGraph::Node::Ptr getTrack3MeteringNode() const { return goldenTrack3MeteringNode; }  // Sprint 37

    // Sprint 26: FX Chain Test
    void loadTestCompressor();  // Load LA-2A compressor in FX2 slot for testing
    void loadTestReverb();      // Load ValhallaRoom reverb in FX3 slot for testing
    void loadTestLimiter();     // Load 1176LN limiter in FX4 slot for testing

    // Sprint 27: Multi-Track Instruments
    void loadOpusOnTrack2();    // Load Opus + FX chain on Track 2
    void loadKontaktOnTrack3(); // Load Kontakt 8 + FX chain on Track 3

    // SPRINT 23: Master Volume Control
    void setMasterVolume(float linearGain);  // Set master volume (0.0-1.0+, works in both Mixer and GoldenGraph modes)

private:
    // B20: Listener list (UI thread only)
    std::vector<AudioEngineListener*> listeners;
    std::unique_ptr<Mixer> mixer;
    std::unique_ptr<MidiRouter> midiRouter;
    std::unique_ptr<MidiTimeline> midiTimeline;  // Sprint 10
    std::unique_ptr<HostPlayHead> hostPlayHead;  // SPRINT 47: Tempo sync for VST plugins
    SceneManager sceneManager;                   // Sprint H: Scene Tags & Launch
    juce::AudioDeviceManager deviceManager;

    // SPRINT 22: GoldenGraph Members (Golden Reference Architecture)
    std::unique_ptr<juce::AudioProcessorGraph> goldenGraph;
    std::unique_ptr<juce::AudioProcessorPlayer> goldenPlayer; // CRITICAL: Replaces manual callback
    juce::MidiMessageCollector goldenMidiCollector;  // CRITICAL FIX: Our own MIDI collector (like MinimalDAW)
    juce::AudioProcessorGraph::Node::Ptr goldenOutputNode;
    juce::AudioProcessorGraph::Node::Ptr goldenMidiInputNode;
    juce::AudioProcessorGraph::Node::Ptr goldenInstrumentNode;
    juce::AudioProcessorGraph::Node::Ptr goldenTrack1MeteringNode;  // Sprint 25: Track 1 VU meter
    juce::AudioProcessorGraph::Node::Ptr goldenTrack1GainNode;  // Sprint 24: Track 1 volume control
    
    // Sprint 27: Track 2 (Opus) nodes for GoldenGraph
    juce::AudioProcessorGraph::Node::Ptr goldenTrack2Node;      // Opus Instrument
    juce::AudioProcessorGraph::Node::Ptr goldenTrack2GainNode;  // Volume control
    juce::AudioProcessorGraph::Node::Ptr goldenTrack2MeteringNode; // VU Meter
    juce::AudioProcessorGraph::Node::Ptr goldenTrack2FX1Node;   // FX Slot 1
    juce::AudioProcessorGraph::Node::Ptr goldenTrack2FX2Node;   // FX Slot 2
    juce::AudioProcessorGraph::Node::Ptr goldenTrack2FX3Node;   // FX Slot 3

    // Sprint 27: Track 3 (Kontakt) nodes for GoldenGraph
    juce::AudioProcessorGraph::Node::Ptr goldenTrack3Node;      // Kontakt Instrument
    juce::AudioProcessorGraph::Node::Ptr goldenTrack3GainNode;  // Volume control
    juce::AudioProcessorGraph::Node::Ptr goldenTrack3MeteringNode; // VU Meter
    juce::AudioProcessorGraph::Node::Ptr goldenTrack3FX1Node;   // FX Slot 1
    juce::AudioProcessorGraph::Node::Ptr goldenTrack3FX2Node;   // FX Slot 2
    juce::AudioProcessorGraph::Node::Ptr goldenTrack3FX3Node;   // FX Slot 3
    juce::AudioProcessorGraph::Node::Ptr goldenMeteringNode;  // Master VU meter
    juce::AudioProcessorGraph::Node::Ptr goldenGainNode;  // Sprint 23: Master volume control

    // Sprint 26: FX Chain nodes (Track 1)
    juce::AudioProcessorGraph::Node::Ptr goldenFX1Node;  // FX Slot 1 (LA-2A compressor)
    juce::AudioProcessorGraph::Node::Ptr goldenFX2Node;  // FX Slot 2 (Valhalla reverb)
    juce::AudioProcessorGraph::Node::Ptr goldenFX3Node;  // FX Slot 3 (future)

    bool isGoldenMode = false;
    
    // Re-use existing MeteringProcessor logic if possible or create new
    // We'll use a dedicated one for GoldenGraph
    std::unique_ptr<MeteringProcessor> goldenMeteringProcessor;

    double sampleRate;
    int bufferSize;
    bool audioDeviceActive;  // Audio device processing active (renamed from isPlaying Sprint 11)

    // Sprint 12: Grid settings (UI thread only)
    GridSettings gridSettings;

    // S1: Global Plugin Manager
    PluginScanner pluginScanner;

    // Sprint 26: MIDI device mapping (identifier → index)
    std::map<juce::String, int> midiDeviceMap;  // Maps device identifier to 0-based index
    void buildMidiDeviceMap();  // Called during initialization

    // Piano Roll Live MIDI Tracking (MODE 1: Tape Recorder)
    struct ActiveNote {
        int midiNote;
        double beatStart;
        int velocity;
        int trackIdx; // SPRINT 44 FIX: Store channel/track mapping
    };
    std::map<int, ActiveNote> liveActiveNotes;  // Key = midiNote (currently held notes)
    std::vector<LiveMidiNote> liveNoteHistory;  // Recently played notes (last 32 beats)
    juce::CriticalSection liveNotesMutex;       // Thread-safety for MIDI callback

    // Piano Roll Audio Pitch Detection (Overlay tracks)
    struct ActiveDetectedNote {
        int midiNote;
        double beatStart;
        float confidence;
        int trackIdx;
    };
    std::map<int, ActiveDetectedNote> activeDetectedNotes;  // Key = trackIdx
    std::vector<DetectedNote> detectedNoteHistory;          // Recently detected notes (last 32 beats)
    juce::CriticalSection detectedNotesMutex;               // Thread-safety

    // SPRINT 44: Hardware MIDI Collector (Thread-safe input)
    juce::MidiMessageCollector hardwareMidiCollector;

    // Sprint G: Per-Device MIDI Collectors (for device-based routing)
    static constexpr int MAX_MIDI_DEVICES = 8;
    std::array<juce::MidiMessageCollector, MAX_MIDI_DEVICES> perDeviceMidiCollectors;

    // Pitch detectors (one per track, initialized on demand)
    bool pitchDetectionEnabled = false;                      // SPRINT 42: Default OFF (User request to fix double-notes)
    std::unique_ptr<class PitchDetector> pitchDetectors[6];  // Max 6 tracks
    juce::AudioBuffer<float> trackAudioBuffers[6];           // Copy audio for analysis

    // Buffers temporaires
    juce::AudioBuffer<float> audioBuffer;
    juce::MidiBuffer midiBuffer;
    
    // SPRINT 44: Per-Track Input Buffers (Pre-routed)
    std::vector<juce::MidiBuffer> trackInputBuffers;
};

} // namespace FastDAW
