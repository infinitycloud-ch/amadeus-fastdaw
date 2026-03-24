/**
 * test_state_manager.cpp - Tests StateManager Sprint 16
 * DUPONT1 - Backend Tests
 *
 * Coverage :
 * - captureState() - Validate ValueTree structure
 * - saveToFile() - Write XML format
 * - loadFromFile() - Read XML format
 * - restoreState() - Restore project state
 * - Round-trip tests (save → load → verify)
 * - Error handling (invalid files, corrupted data)
 */

#include "catch.hpp"
#include "Core/StateManager.h"
#include "AudioEngine/AudioEngine.h"
#include "AudioEngine/Mixer.h"
#include <JuceHeader.h>

using namespace FastDAW;

//==============================================================================
// TEST 1 — Capture State Structure
//==============================================================================

TEST_CASE("StateManager captures valid ValueTree structure", "[statemanager][capture][P0]") {
    // Setup mock AudioEngine + Mixer
    AudioEngine engine;
    engine.initializeAudioDevice();

    // Capture state
    juce::ValueTree state = StateManager::captureState(engine, *engine.getMixer());

    SECTION("Root node is valid") {
        REQUIRE(state.isValid());
        REQUIRE(state.getType() == juce::Identifier("FastDAWProject"));
    }

    SECTION("Root has version property") {
        REQUIRE(state.hasProperty("version"));
        juce::String version = state.getProperty("version");
        REQUIRE(version == "1.0");
    }

    SECTION("Root has Transport child") {
        auto transport = state.getChildWithName("Transport");
        REQUIRE(transport.isValid());
        REQUIRE(transport.hasProperty("Tempo"));
        REQUIRE(transport.hasProperty("Playing"));
    }

    SECTION("Root has Grid child") {
        auto grid = state.getChildWithName("Grid");
        REQUIRE(grid.isValid());
    }

    SECTION("Root has Tracks child") {
        auto tracks = state.getChildWithName("Tracks");
        REQUIRE(tracks.isValid());
        REQUIRE(tracks.hasProperty("count"));
    }

    SECTION("Root has MasterBus child") {
        auto master = state.getChildWithName("MasterBus");
        REQUIRE(master.isValid());
    }
}

//==============================================================================
// TEST 2 — Capture Transport Data
//==============================================================================

TEST_CASE("StateManager captures Transport correctly", "[statemanager][capture][transport][P0]") {
    AudioEngine engine;
    engine.initializeAudioDevice();

    // Set specific transport state
    engine.setTempo(140.0);
    engine.startPlay();

    // Capture
    juce::ValueTree state = StateManager::captureState(engine, *engine.getMixer());
    auto transport = state.getChildWithName("Transport");

    REQUIRE(transport.isValid());

    SECTION("Tempo captured correctly") {
        double tempo = transport.getProperty("Tempo");
        REQUIRE(tempo == 140.0);
    }

    SECTION("Playing state captured") {
        bool playing = transport.getProperty("Playing");
        REQUIRE(playing == true);
    }

    SECTION("Time signature captured (4/4 default)") {
        int numerator = transport.getProperty("TimeSignature_Numerator");
        int denominator = transport.getProperty("TimeSignature_Denominator");
        REQUIRE(numerator == 4);
        REQUIRE(denominator == 4);
    }
}

//==============================================================================
// TEST 3 — Capture Grid Data
//==============================================================================

TEST_CASE("StateManager captures Grid correctly", "[statemanager][capture][grid][P0]") {
    AudioEngine engine;
    engine.initializeAudioDevice();

    // Set specific grid state
    engine.setGridDivision(GridDivision::Eighth);  // 1/8
    engine.setTripletMode(true);

    // Capture
    juce::ValueTree state = StateManager::captureState(engine, *engine.getMixer());
    auto grid = state.getChildWithName("Grid");

    REQUIRE(grid.isValid());

    SECTION("Grid division captured") {
        int division = grid.getProperty("Division");
        REQUIRE(division == static_cast<int>(GridDivision::Eighth));
    }

    SECTION("Triplet mode captured") {
        bool triplet = grid.getProperty("TripletMode");
        REQUIRE(triplet == true);
    }
}

//==============================================================================
// TEST 4 — Capture Tracks Data
//==============================================================================

TEST_CASE("StateManager captures Tracks correctly", "[statemanager][capture][tracks][P0]") {
    AudioEngine engine;
    engine.initializeAudioDevice();

    Mixer* mixer = engine.getMixer();
    REQUIRE(mixer != nullptr);

    // Setup first track with specific values
    TrackEngine* track0 = mixer->getTrack(0);
    if (track0) {
        track0->setVolume(0.7f);
        track0->setPan(-0.5f);
        track0->setMute(true);
        track0->setSolo(false);
        track0->setArmed(true);
    }

    // Capture
    juce::ValueTree state = StateManager::captureState(engine, *mixer);
    auto tracks = state.getChildWithName("Tracks");

    REQUIRE(tracks.isValid());

    SECTION("Track count captured") {
        int count = tracks.getProperty("count");
        REQUIRE(count > 0);
    }

    SECTION("Track 0 properties captured") {
        auto track0Tree = tracks.getChild(0);
        REQUIRE(track0Tree.isValid());
        REQUIRE(track0Tree.getType() == juce::Identifier("Track"));

        float volume = track0Tree.getProperty("Volume");
        float pan = track0Tree.getProperty("Pan");
        bool mute = track0Tree.getProperty("Mute");
        bool armed = track0Tree.getProperty("Armed");

        REQUIRE(volume == 0.7f);
        REQUIRE(pan == -0.5f);
        REQUIRE(mute == true);
        REQUIRE(armed == true);
    }

    SECTION("Track has LoopCells child") {
        auto track0Tree = tracks.getChild(0);
        auto loopCells = track0Tree.getChildWithName("LoopCells");
        REQUIRE(loopCells.isValid());
        REQUIRE(loopCells.getNumChildren() == 4);  // 4 cells per track
    }
}

//==============================================================================
// TEST 5 — Capture LoopCells Data
//==============================================================================

TEST_CASE("StateManager captures LoopCells correctly", "[statemanager][capture][loopcells][P0]") {
    AudioEngine engine;
    engine.initializeAudioDevice();

    Mixer* mixer = engine.getMixer();
    REQUIRE(mixer != nullptr);

    // Trigger loop cell (should transition to Waiting state)
    engine.triggerLoopCell(0, 0);

    // Wait a bit for state to update
    juce::Thread::sleep(10);

    // Capture
    juce::ValueTree state = StateManager::captureState(engine, *mixer);
    auto tracks = state.getChildWithName("Tracks");
    auto track0Tree = tracks.getChild(0);
    auto loopCells = track0Tree.getChildWithName("LoopCells");

    REQUIRE(loopCells.isValid());

    SECTION("Cell 0 state captured") {
        auto cell0 = loopCells.getChild(0);
        REQUIRE(cell0.isValid());

        juce::String stateStr = cell0.getProperty("State");
        // Should be Waiting or Recording (depends on timing)
        REQUIRE((stateStr == "Waiting" || stateStr == "Recording" || stateStr == "Stopped"));
    }

    SECTION("Cell position captured") {
        auto cell0 = loopCells.getChild(0);

        REQUIRE(cell0.hasProperty("Position_CurrentBar"));
        REQUIRE(cell0.hasProperty("Position_TotalBars"));
        REQUIRE(cell0.hasProperty("Position_Phase"));

        // Sprint 16: Countdown mode
        REQUIRE(cell0.hasProperty("Position_IsCountdown"));
        REQUIRE(cell0.hasProperty("Position_CountdownBars"));
    }
}

//==============================================================================
// TEST 6 — Save To File
//==============================================================================

TEST_CASE("StateManager saves to file correctly", "[statemanager][save][P0]") {
    AudioEngine engine;
    engine.initializeAudioDevice();

    // Capture state
    juce::ValueTree state = StateManager::captureState(engine, *engine.getMixer());

    // Save to temp file
    juce::File tempFile = juce::File::getSpecialLocation(juce::File::tempDirectory)
                            .getChildFile("fastdaw_test_project.fdaw");

    bool saveResult = StateManager::saveToFile(tempFile, state);

    SECTION("Save succeeds") {
        REQUIRE(saveResult == true);
    }

    SECTION("File exists after save") {
        REQUIRE(tempFile.existsAsFile());
    }

    SECTION("File is not empty") {
        REQUIRE(tempFile.getSize() > 0);
    }

    SECTION("File contains XML header") {
        juce::String content = tempFile.loadFileAsString();
        REQUIRE(content.contains("<?xml"));
        REQUIRE(content.contains("FastDAWProject"));
    }

    // Cleanup
    tempFile.deleteFile();
}

//==============================================================================
// TEST 7 — Load From File
//==============================================================================

TEST_CASE("StateManager loads from file correctly", "[statemanager][load][P0]") {
    AudioEngine engine;
    engine.initializeAudioDevice();

    // Create and save a project
    juce::ValueTree originalState = StateManager::captureState(engine, *engine.getMixer());

    juce::File tempFile = juce::File::getSpecialLocation(juce::File::tempDirectory)
                            .getChildFile("fastdaw_test_load.fdaw");

    StateManager::saveToFile(tempFile, originalState);

    // Load it back
    juce::ValueTree loadedState = StateManager::loadFromFile(tempFile);

    SECTION("Load succeeds") {
        REQUIRE(loadedState.isValid());
    }

    SECTION("Loaded state has correct type") {
        REQUIRE(loadedState.getType() == juce::Identifier("FastDAWProject"));
    }

    SECTION("Loaded state has version") {
        REQUIRE(loadedState.hasProperty("version"));
    }

    // Cleanup
    tempFile.deleteFile();
}

//==============================================================================
// TEST 8 — Round-Trip Save/Load
//==============================================================================

TEST_CASE("StateManager round-trip preserves data", "[statemanager][roundtrip][P0]") {
    AudioEngine engine;
    engine.initializeAudioDevice();

    // Set specific state
    engine.setTempo(128.0);
    engine.setGridDivision(GridDivision::Sixteenth);

    // Capture original
    juce::ValueTree originalState = StateManager::captureState(engine, *engine.getMixer());

    // Save + Load
    juce::File tempFile = juce::File::getSpecialLocation(juce::File::tempDirectory)
                            .getChildFile("fastdaw_roundtrip.fdaw");

    StateManager::saveToFile(tempFile, originalState);
    juce::ValueTree loadedState = StateManager::loadFromFile(tempFile);

    SECTION("Tempo preserved") {
        auto origTransport = originalState.getChildWithName("Transport");
        auto loadTransport = loadedState.getChildWithName("Transport");

        double origTempo = origTransport.getProperty("Tempo");
        double loadTempo = loadTransport.getProperty("Tempo");

        REQUIRE(origTempo == loadTempo);
    }

    SECTION("Grid division preserved") {
        auto origGrid = originalState.getChildWithName("Grid");
        auto loadGrid = loadedState.getChildWithName("Grid");

        int origDiv = origGrid.getProperty("Division");
        int loadDiv = loadGrid.getProperty("Division");

        REQUIRE(origDiv == loadDiv);
    }

    // Cleanup
    tempFile.deleteFile();
}

//==============================================================================
// TEST 9 — Restore State
//==============================================================================

TEST_CASE("StateManager restores state correctly", "[statemanager][restore][P0]") {
    AudioEngine engine;
    engine.initializeAudioDevice();

    // Set initial state
    engine.setTempo(120.0);

    // Capture
    juce::ValueTree state = StateManager::captureState(engine, *engine.getMixer());

    // Change state
    engine.setTempo(160.0);
    REQUIRE(engine.getTempo() == 160.0);

    // Restore original state
    StateManager::restoreState(state, engine, *engine.getMixer());

    SECTION("Tempo restored") {
        REQUIRE(engine.getTempo() == 120.0);
    }
}

//==============================================================================
// TEST 10 — Error Handling - Invalid File
//==============================================================================

TEST_CASE("StateManager handles invalid file gracefully", "[statemanager][error][P0]") {
    juce::File nonExistent = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                .getChildFile("nonexistent_file.fdaw");

    juce::ValueTree state = StateManager::loadFromFile(nonExistent);

    SECTION("Load returns invalid ValueTree") {
        REQUIRE(!state.isValid());
    }
}

//==============================================================================
// TEST 11 — Error Handling - Corrupted XML
//==============================================================================

TEST_CASE("StateManager handles corrupted XML gracefully", "[statemanager][error][P0]") {
    // Create a corrupted XML file
    juce::File tempFile = juce::File::getSpecialLocation(juce::File::tempDirectory)
                            .getChildFile("fastdaw_corrupted.fdaw");

    tempFile.replaceWithText("<?xml version=\"1.0\"?><InvalidRoot>corrupted data</InvalidRoot>");

    juce::ValueTree state = StateManager::loadFromFile(tempFile);

    SECTION("Load returns invalid ValueTree for non-FastDAWProject root") {
        REQUIRE(!state.isValid());
    }

    // Cleanup
    tempFile.deleteFile();
}

//==============================================================================
// TEST 12 — Error Handling - Invalid State to Save
//==============================================================================

TEST_CASE("StateManager rejects invalid state on save", "[statemanager][error][P0]") {
    juce::ValueTree invalidState;  // Invalid empty tree

    juce::File tempFile = juce::File::getSpecialLocation(juce::File::tempDirectory)
                            .getChildFile("fastdaw_invalid.fdaw");

    bool result = StateManager::saveToFile(tempFile, invalidState);

    SECTION("Save fails for invalid state") {
        REQUIRE(result == false);
    }

    SECTION("File not created for invalid state") {
        REQUIRE(!tempFile.existsAsFile());
    }

    // Cleanup (if file was created somehow)
    if (tempFile.existsAsFile()) {
        tempFile.deleteFile();
    }
}

//==============================================================================
// TEST 13 — Multiple Tracks Save/Load
//==============================================================================

TEST_CASE("StateManager handles multiple tracks", "[statemanager][tracks][P0]") {
    AudioEngine engine;
    engine.initializeAudioDevice();

    Mixer* mixer = engine.getMixer();
    REQUIRE(mixer != nullptr);

    // Configure multiple tracks
    int numTracks = mixer->getNumTracks();
    for (int i = 0; i < numTracks; ++i) {
        TrackEngine* track = mixer->getTrack(i);
        if (track) {
            track->setVolume(0.5f + (i * 0.05f));  // Different volume per track
            track->setPan((i % 2 == 0) ? -0.5f : 0.5f);  // Alternate pan
        }
    }

    // Save + Load
    juce::ValueTree state = StateManager::captureState(engine, *mixer);

    juce::File tempFile = juce::File::getSpecialLocation(juce::File::tempDirectory)
                            .getChildFile("fastdaw_multitracks.fdaw");

    StateManager::saveToFile(tempFile, state);
    juce::ValueTree loadedState = StateManager::loadFromFile(tempFile);

    auto tracks = loadedState.getChildWithName("Tracks");
    int loadedCount = tracks.getProperty("count");

    SECTION("All tracks saved") {
        REQUIRE(loadedCount == numTracks);
    }

    SECTION("Track properties preserved") {
        for (int i = 0; i < numTracks && i < tracks.getNumChildren(); ++i) {
            auto trackTree = tracks.getChild(i);
            float volume = trackTree.getProperty("Volume");

            // Volume should match what we set
            float expectedVolume = 0.5f + (i * 0.05f);
            REQUIRE(volume == Approx(expectedVolume).epsilon(0.01));
        }
    }

    // Cleanup
    tempFile.deleteFile();
}

//==============================================================================
// TEST 14 — LoopCells State Persistence
//==============================================================================

TEST_CASE("StateManager persists LoopCells state", "[statemanager][loopcells][P0]") {
    AudioEngine engine;
    engine.initializeAudioDevice();

    // Set different lengths for cells
    engine.setLoopCellLength(0, 0, LoopCellLength::Bars8);
    engine.setLoopCellLength(0, 1, LoopCellLength::Bars16);

    // Set different quantization
    engine.setLoopCellQuantization(0, 0, LoopQuantization::Q32);

    // Capture
    juce::ValueTree state = StateManager::captureState(engine, *engine.getMixer());

    auto tracks = state.getChildWithName("Tracks");
    auto track0 = tracks.getChild(0);
    auto loopCells = track0.getChildWithName("LoopCells");

    SECTION("LoopCells count correct") {
        REQUIRE(loopCells.getNumChildren() == 4);
    }

    SECTION("Each cell has required properties") {
        for (int i = 0; i < loopCells.getNumChildren(); ++i) {
            auto cell = loopCells.getChild(i);

            REQUIRE(cell.hasProperty("index"));
            REQUIRE(cell.hasProperty("State"));
            REQUIRE(cell.hasProperty("Position_CurrentBar"));
            REQUIRE(cell.hasProperty("Position_TotalBars"));

            // Sprint 16: Countdown
            REQUIRE(cell.hasProperty("Position_IsCountdown"));
            REQUIRE(cell.hasProperty("Position_CountdownBars"));
        }
    }
}

//==============================================================================
// TEST 15 — Performance: Save/Load Time
//==============================================================================

TEST_CASE("StateManager save/load completes in reasonable time", "[statemanager][performance][P2]") {
    AudioEngine engine;
    engine.initializeAudioDevice();

    juce::ValueTree state = StateManager::captureState(engine, *engine.getMixer());

    juce::File tempFile = juce::File::getSpecialLocation(juce::File::tempDirectory)
                            .getChildFile("fastdaw_perf.fdaw");

    // Measure save time
    auto saveStart = juce::Time::getMillisecondCounterHiRes();
    StateManager::saveToFile(tempFile, state);
    auto saveTime = juce::Time::getMillisecondCounterHiRes() - saveStart;

    // Measure load time
    auto loadStart = juce::Time::getMillisecondCounterHiRes();
    juce::ValueTree loadedState = StateManager::loadFromFile(tempFile);
    auto loadTime = juce::Time::getMillisecondCounterHiRes() - loadStart;

    INFO("Save time: " << saveTime << " ms");
    INFO("Load time: " << loadTime << " ms");

    SECTION("Save completes in < 100ms") {
        REQUIRE(saveTime < 100.0);
    }

    SECTION("Load completes in < 100ms") {
        REQUIRE(loadTime < 100.0);
    }

    // Cleanup
    tempFile.deleteFile();
}

//==============================================================================
// TEST 16 — Restore Tracks State
//==============================================================================

TEST_CASE("StateManager restores tracks correctly", "[statemanager][restore][tracks][P0]") {
    AudioEngine engine;
    engine.initializeAudioDevice();

    Mixer* mixer = engine.getMixer();
    REQUIRE(mixer != nullptr);

    // Set initial track state
    TrackEngine* track0 = mixer->getTrack(0);
    if (track0) {
        track0->setVolume(0.6f);
        track0->setPan(0.3f);
        track0->setMute(false);
        track0->setSolo(true);
    }

    // Capture
    juce::ValueTree state = StateManager::captureState(engine, *mixer);

    // Modify state
    if (track0) {
        track0->setVolume(1.0f);
        track0->setPan(0.0f);
        track0->setSolo(false);
    }

    // Restore
    StateManager::restoreState(state, engine, *mixer);

    // Verify restoration
    if (track0) {
        SECTION("Volume restored") {
            REQUIRE(track0->getVolume() == 0.6f);
        }

        SECTION("Pan restored") {
            REQUIRE(track0->getPan() == Approx(0.3f).epsilon(0.01));
        }

        SECTION("Solo restored") {
            REQUIRE(track0->isSolo() == true);
        }
    }
}
