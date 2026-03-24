#pragma once

/**
 * ============================================================================
 * FastDAW Backend API Documentation (Sprint 18)
 * ============================================================================
 *
 * This file documents all public APIs exposed by AudioEngine for UI integration.
 * All APIs are thread-safe and can be called from the UI thread.
 *
 * Entry Point: AudioEngine class (Source/AudioEngine/AudioEngine.h)
 *
 * ============================================================================
 * SPRINT 18 NEW APIS
 * ============================================================================
 *
 * === Pan Controls ===
 *
 * void setPan(int trackId, float pan)
 *   - Set track pan position
 *   - trackId: Track index (0-5)
 *   - pan: Pan value (-1.0 = full left, 0.0 = center, +1.0 = full right)
 *   - Clamped to [-1.0, +1.0]
 *   - Uses constant power panning law (-3 dB center)
 *   - Thread-safe (atomic)
 *
 * float getPan(int trackId)
 *   - Get current track pan position
 *   - trackId: Track index (0-5)
 *   - Returns: Pan value (-1.0 to +1.0)
 *   - Thread-safe (atomic)
 *
 * === dB Labels ===
 *
 * float getTrackVolumeDB(int trackId) const
 *   - Convert track volume to dB scale
 *   - trackId: Track index (0-5)
 *   - Returns: Volume in dB (-inf to +6 dB)
 *   - Returns -96 dB for silence or invalid trackId
 *   - Conversion: dB = 20 * log10(linear)
 *   - Thread-safe (reads atomic volume)
 *
 * float getMasterVolumeDB() const
 *   - Convert master volume to dB scale
 *   - Returns: Volume in dB (-inf to +12 dB)
 *   - Returns -96 dB for silence
 *   - Conversion: dB = 20 * log10(linear)
 *   - Thread-safe (reads atomic volume)
 *
 * === Clip Detection ===
 *
 * bool getTrackClip(int trackId) const
 *   - Get clip detection flag for track
 *   - trackId: Track index (0-5)
 *   - Returns: true if clipping detected (peak > 0.99f)
 *   - Clip flag resets after peak < 0.98f for 100ms (hysteresis)
 *   - Thread-safe (atomic)
 *   - UI should poll at 60 FPS (16ms) for smooth clip indicators
 *
 * ============================================================================
 * EXISTING APIS (SPRINTS 6-17)
 * ============================================================================
 *
 * === Setup & Lifecycle ===
 *
 * void prepare(double sampleRate, int maxBufferSize)
 *   - Initialize audio engine with sample rate and buffer size
 *   - Must be called before start()
 *
 * void start()
 *   - Start audio processing
 *
 * void stop()
 *   - Stop audio processing
 *
 * bool initializeAudioDevice()
 *   - Initialize JUCE AudioDeviceManager
 *   - Returns: true if successful
 *
 * AudioDeviceManager& getDeviceManager()
 *   - Get reference to JUCE AudioDeviceManager
 *   - For UI audio settings panel
 *
 * === Transport Controls (Sprint 11) ===
 *
 * void startPlay()
 *   - Start timeline playback
 *
 * void stopPlay()
 *   - Stop timeline playback and reset to beginning
 *
 * void pausePlay()
 *   - Pause timeline playback at current position
 *
 * void resumePlay()
 *   - Resume timeline playback from paused position
 *
 * bool isPlaying() const
 *   - Returns: true if timeline is playing
 *
 * bool isPaused() const
 *   - Returns: true if timeline is paused
 *
 * === Timeline Navigation (Sprint 11) ===
 *
 * double getCurrentPlaybackBeat() const
 *   - Get current playback position in beats
 *   - Sample-accurate
 *   - Returns: Beat position (0.0 to timeline length)
 *
 * void setPlaybackPosition(double beat)
 *   - Jump to specific beat position (click-to-jump)
 *   - beat: Target position in beats
 *
 * double getTimelineLengthInBeats() const
 *   - Get total timeline length in beats
 *   - Returns: Length in beats
 *
 * void setTempo(double bpm)
 *   - Set timeline tempo
 *   - bpm: Tempo in beats per minute (20-999 BPM typical)
 *
 * double getTempo() const
 *   - Get current tempo
 *   - Returns: Tempo in BPM
 *
 * === Track Controls (Sprint 7/8) ===
 *
 * void setTrackVolume(int trackId, float volume)
 *   - Set track volume (fader)
 *   - trackId: Track index (0-5)
 *   - volume: Volume level (0.0 = silence, 1.0 = unity gain)
 *   - Clamped to [0.0, 1.0]
 *   - Thread-safe (atomic)
 *
 * void setTrackMute(int trackId, bool mute)
 *   - Mute/unmute track
 *   - trackId: Track index (0-5)
 *   - mute: true to mute, false to unmute
 *   - Thread-safe (atomic)
 *
 * void setTrackSolo(int trackId, bool solo)
 *   - Solo/unsolo track
 *   - trackId: Track index (0-5)
 *   - solo: true to solo, false to unsolo
 *   - Soloing a track mutes all other tracks
 *   - Thread-safe (atomic)
 *
 * void setTrackRecord(int trackId, bool record)
 *   - Arm/disarm track for recording
 *   - trackId: Track index (0-5)
 *   - record: true to arm, false to disarm
 *   - Thread-safe (atomic)
 *
 * void setTrackMidiInput(int trackId, int inputIndex)
 *   - Set MIDI input routing for track
 *   - trackId: Track index (0-5)
 *   - inputIndex: 0 = All MIDI inputs, 1+ = Specific device ID
 *   - Thread-safe
 *
 * === Track Metering (Sprint 17) ===
 *
 * float getLevelRMS(int trackId) const
 *   - Get track RMS level (perceived loudness)
 *   - trackId: Track index (0-5)
 *   - Returns: RMS level (0.0-1.0 linear)
 *   - Post-fader measurement
 *   - Thread-safe (atomic)
 *
 * float getLevelPeak(int trackId) const
 *   - Get track peak level (absolute maximum)
 *   - trackId: Track index (0-5)
 *   - Returns: Peak level (0.0-1.0 linear)
 *   - Post-fader measurement
 *   - Thread-safe (atomic)
 *
 * === Loop Controls (Sprint 12) ===
 *
 * void setLoopRange(double startBeat, double endBeat)
 *   - Enable timeline loop between two beat positions
 *   - startBeat: Loop start position in beats
 *   - endBeat: Loop end position in beats
 *
 * void clearLoop()
 *   - Disable timeline loop
 *
 * bool isLoopActive() const
 *   - Returns: true if timeline loop is active
 *
 * LoopRegion getLoopRegion() const
 *   - Get current loop region
 *   - Returns: LoopRegion struct {startBeat, endBeat, active}
 *
 * === Grid Settings (Sprint 12) ===
 *
 * void setGridDivision(GridDivision division)
 *   - Set grid quantization division
 *   - division: Enum (Quarter, Eighth, Sixteenth, etc.)
 *
 * GridDivision getGridDivision() const
 *   - Get current grid division
 *   - Returns: GridDivision enum
 *
 * void setTripletMode(bool enabled)
 *   - Enable/disable triplet grid mode
 *   - enabled: true for triplets, false for straight
 *
 * bool isTripletMode() const
 *   - Returns: true if triplet mode active
 *
 * === Ruler Data (Sprint 12) ===
 *
 * std::vector<double> getMeasurePositionsInBeats(double viewStartBeat, double viewEndBeat) const
 *   - Get measure (bar) positions for timeline ruler
 *   - viewStartBeat: Start of visible timeline range
 *   - viewEndBeat: End of visible timeline range
 *   - Returns: Vector of beat positions for measure lines
 *
 * std::vector<double> getBeatGridLinesInBeats(double viewStartBeat, double viewEndBeat) const
 *   - Get beat grid positions for piano roll
 *   - viewStartBeat: Start of visible range
 *   - viewEndBeat: End of visible range
 *   - Returns: Vector of beat positions for grid lines
 *   - Respects current GridDivision and triplet mode
 *
 * === Active Notes (Sprint 10) ===
 *
 * std::vector<ActiveNote> getActiveNotes(int trackIndex) const
 *   - Get currently playing notes for track (for piano roll visualization)
 *   - trackIndex: Track index (0-5)
 *   - Returns: Vector of {note, velocity, channel}
 *   - Thread-safe (SpinLock)
 *
 * === Loop Cells (Sprint 15) ===
 *
 * void triggerLoopCell(int trackIndex, int cellIndex)
 *   - Start/trigger loop cell recording or playback
 *   - trackIndex: Track index (0-5)
 *   - cellIndex: Cell index (0-3, 4 cells per track)
 *
 * void stopLoopCell(int trackIndex, int cellIndex)
 *   - Stop loop cell playback
 *   - trackIndex: Track index (0-5)
 *   - cellIndex: Cell index (0-3)
 *
 * void setLoopCellLength(int trackIndex, int cellIndex, LoopCellLength length)
 *   - Set loop cell length
 *   - trackIndex: Track index (0-5)
 *   - cellIndex: Cell index (0-3)
 *   - length: Enum (OneBeat, TwoBeats, FourBeats, EightBeats, Auto)
 *
 * void setLoopCellQuantization(int trackIndex, int cellIndex, LoopQuantization quant)
 *   - Set loop cell quantization mode
 *   - trackIndex: Track index (0-5)
 *   - cellIndex: Cell index (0-3)
 *   - quant: Enum (None, Beat, Bar)
 *
 * LoopCellState getLoopCellState(int trackIndex, int cellIndex) const
 *   - Get loop cell current state
 *   - trackIndex: Track index (0-5)
 *   - cellIndex: Cell index (0-3)
 *   - Returns: Enum (Stopped, Recording, Playing, Overdubbing)
 *
 * LoopCellPosition getLoopCellPosition(int trackIndex, int cellIndex) const
 *   - Get loop cell playback position
 *   - trackIndex: Track index (0-5)
 *   - cellIndex: Cell index (0-3)
 *   - Returns: LoopCellPosition struct {currentBeat, totalBeats}
 *
 * void clearLoopCell(int trackIndex, int cellIndex)
 *   - Clear recorded MIDI from loop cell
 *   - trackIndex: Track index (0-5)
 *   - cellIndex: Cell index (0-3)
 *
 * double getLoopCellDuration(int trackIndex, int cellIndex) const
 *   - Get loop cell duration in seconds
 *   - trackIndex: Track index (0-5)
 *   - cellIndex: Cell index (0-3)
 *   - Returns: Duration in seconds
 *
 * bool exportLoopCellMidi(int trackIndex, int cellIndex, const juce::File& outputFile)
 *   - Export loop cell to MIDI file
 *   - trackIndex: Track index (0-5)
 *   - cellIndex: Cell index (0-3)
 *   - outputFile: Target MIDI file path
 *   - Returns: true if export successful
 *
 * === Project State (Sprint 17) ===
 *
 * bool saveProject(const juce::File& file)
 *   - Save project to .fdaw file
 *   - file: Target file path
 *   - Returns: true if save successful
 *   - Saves all tracks, instruments, FX, settings
 *
 * bool loadProject(const juce::File& file)
 *   - Load project from .fdaw file
 *   - file: Source file path
 *   - Returns: true if load successful
 *   - Restores all tracks, instruments, FX, settings
 *
 * juce::ValueTree captureProjectState() const
 *   - Capture current project state as ValueTree
 *   - Returns: ValueTree representing entire project
 *   - For undo/redo or manual state management
 *
 * void restoreProjectState(const juce::ValueTree& state)
 *   - Restore project from ValueTree
 *   - state: ValueTree captured by captureProjectState()
 *   - For undo/redo or manual state restoration
 *
 * ============================================================================
 * THREAD SAFETY NOTES
 * ============================================================================
 *
 * All APIs are designed to be called from the UI thread (main thread).
 *
 * Thread-safe mechanisms:
 * - Atomic variables (volume, pan, mute, solo, armed, metering, clip)
 * - SpinLocks (active notes)
 * - Immutable reads (tempo, grid settings)
 *
 * Audio thread never blocks the UI thread.
 * UI thread never blocks the audio thread.
 *
 * ============================================================================
 * POLLING RECOMMENDATIONS
 * ============================================================================
 *
 * For smooth UI updates, poll these values at 60 FPS (16ms intervals):
 * - getCurrentPlaybackBeat() - Transport position
 * - getLevelRMS() / getLevelPeak() - VU meters (Sprint 18: 16ms optimized)
 * - getTrackClip() - Clip indicators (Sprint 18)
 * - getActiveNotes() - Piano roll live visualization
 * - getLoopCellPosition() - Loop cell progress
 *
 * For infrequent updates (user-triggered):
 * - getTrackVolumeDB() / getMasterVolumeDB() - Fader label updates
 * - getLoopCellState() - Cell button state changes
 *
 * ============================================================================
 * BACKWARD COMPATIBILITY
 * ============================================================================
 *
 * Sprint 18 maintains full backward compatibility with Sprints 6-17.
 * No breaking changes to existing APIs.
 *
 * New APIs:
 * - setPan() / getPan() (Sprint 18)
 * - getTrackVolumeDB() / getMasterVolumeDB() (Sprint 18)
 * - getTrackClip() (Sprint 18)
 *
 * Deprecated APIs: None
 *
 * ============================================================================
 * VALIDATION & TESTING
 * ============================================================================
 *
 * All APIs include input validation:
 * - Track IDs: Validated against range 0-5 (6 tracks)
 * - Volume/Pan: Clamped to valid ranges
 * - Invalid inputs return safe default values
 * - No crashes on invalid parameters
 *
 * Test coverage:
 * - Unit tests: Source/Tests/test_*.cpp
 * - Integration tests: Manual testing with FastDAW.app
 * - Performance: CPU < 5% for 60 FPS polling (Sprint 18)
 *
 * ============================================================================
 * SPRINT 18 SUMMARY
 * ============================================================================
 *
 * Sprint 18 adds mixer finishing touches:
 * ✅ Pan Controls - Constant power panning (-3 dB center)
 * ✅ dB Labels - Linear to dB conversion for UI display
 * ✅ Clip Detection - Real-time clipping detection with hysteresis
 * ✅ VU Optimization - Lock-free atomics, ready for 16ms polling
 *
 * Architecture:
 * - TrackProcessor (new) - Applies volume + pan in audio chain
 * - MeteringProcessor (enhanced) - Adds clip detection (> 0.99f)
 * - ThreadSafeParams (Sprint 17) - Lock-free volume/pan storage
 *
 * Files Modified:
 * - AudioEngine.h/cpp - New APIs (setPan, getVolumeDB, getClip)
 * - TrackEngine.h/cpp - Integrates TrackProcessor and clip flag
 * - TrackProcessor.h/cpp (new) - Volume + pan application
 * - MeteringProcessor.h/cpp - Clip detection logic
 * - CMakeLists.txt - Adds TrackProcessor to build
 *
 * ============================================================================
 */

// No code - documentation only
