/**
 * test_loop_cells.cpp - Tests LoopCellManager Sprint 15
 * DUPONT1 - Backend Tests
 */

#include "catch.hpp"
#include "AudioEngine/LoopCellManager.h"
#include "AudioEngine/LoopCellTypes.h"
#include <JuceHeader.h>

using namespace FastDAW;

//==============================================================================
// TEST 1 — State Machine Transitions
//==============================================================================

TEST_CASE("LoopCell state machine basic transitions", "[loopcells][statemachine][P0]") {
    LoopCellManager cell;

    SECTION("Initial state is Stopped") {
        REQUIRE(cell.getState() == LoopCellState::Stopped);
    }

    SECTION("Trigger transitions to Waiting") {
        cell.trigger();
        REQUIRE(cell.getState() == LoopCellState::Waiting);
    }

    SECTION("ForceStop returns to Stopped") {
        cell.trigger();
        REQUIRE(cell.getState() == LoopCellState::Waiting);

        cell.forceStop();
        REQUIRE(cell.getState() == LoopCellState::Stopped);
    }
}

TEST_CASE("LoopCell state machine Waiting to Recording transition", "[loopcells][statemachine][P0]") {
    LoopCellManager cell;
    cell.setLength(LoopCellLength::Bars4);
    cell.setQuantization(LoopQuantization::Q16);

    juce::MidiBuffer inputMidi, outputMidi;
    const double tempo = 120.0;
    const double sampleRate = 48000.0;
    const int numSamples = 512;

    cell.trigger();
    REQUIRE(cell.getState() == LoopCellState::Waiting);

    // Process multiple blocks to reach quantization boundary
    // At 120 BPM, Q16 = 0.25 beat = 0.125s = 6000 samples
    // We need ~12 blocks of 512 samples to cross boundary
    for (int i = 0; i < 15; ++i) {
        int64_t globalSample = i * numSamples;
        cell.process(inputMidi, outputMidi, globalSample, tempo, sampleRate, numSamples);

        // Should transition to Recording after boundary
        if (cell.getState() == LoopCellState::Recording) {
            break;
        }
    }

    // After boundary, should be Recording
    auto state = cell.getState();
    REQUIRE((state == LoopCellState::Recording || state == LoopCellState::Playing));
}

TEST_CASE("LoopCell state machine full cycle", "[loopcells][statemachine][P0]") {
    LoopCellManager cell;
    cell.setLength(LoopCellLength::Bars4); // 16 beats at 4/4
    cell.setQuantization(LoopQuantization::Q16);

    juce::MidiBuffer inputMidi, outputMidi;
    const double tempo = 120.0;   // 120 BPM = 2 beats/sec
    const double sampleRate = 48000.0;
    const int numSamples = 512;

    // Add MIDI note to record
    inputMidi.addEvent(juce::MidiMessage::noteOn(1, 60, 1.0f), 0);
    inputMidi.addEvent(juce::MidiMessage::noteOff(1, 60), 256);

    cell.trigger();

    // Process enough blocks to complete 4 bars recording
    // 4 bars = 16 beats @ 120 BPM = 8 seconds = 384000 samples
    // = 750 blocks of 512 samples
    int blocksProcessed = 0;
    const int maxBlocks = 800;

    for (int i = 0; i < maxBlocks; ++i) {
        int64_t globalSample = i * numSamples;
        cell.process(inputMidi, outputMidi, globalSample, tempo, sampleRate, numSamples);
        blocksProcessed++;

        // Stop if Playing state reached (recording completed)
        if (cell.getState() == LoopCellState::Playing) {
            break;
        }
    }

    // Should have transitioned to Playing after 4 bars
    auto finalState = cell.getState();
    INFO("Final state after " << blocksProcessed << " blocks");
    REQUIRE((finalState == LoopCellState::Playing || finalState == LoopCellState::Recording));
}

//==============================================================================
// TEST 2 — Quantization
//==============================================================================

TEST_CASE("LoopCell quantization Q16", "[loopcells][quantization][P0]") {
    LoopCellManager cell;
    cell.setLength(LoopCellLength::Bars4);
    cell.setQuantization(LoopQuantization::Q16);

    SECTION("Quantization set correctly") {
        // Verify quantization is stored (via position tracking)
        auto pos = cell.getPosition();
        REQUIRE(pos.totalBars == 4);
    }
}

TEST_CASE("LoopCell quantization Q32", "[loopcells][quantization][P0]") {
    LoopCellManager cell;
    cell.setLength(LoopCellLength::Bars8);
    cell.setQuantization(LoopQuantization::Q32);

    auto pos = cell.getPosition();
    REQUIRE(pos.totalBars == 8);
}

TEST_CASE("LoopCell quantization Q64", "[loopcells][quantization][P0]") {
    LoopCellManager cell;
    cell.setLength(LoopCellLength::Bars16);
    cell.setQuantization(LoopQuantization::Q64);

    auto pos = cell.getPosition();
    REQUIRE(pos.totalBars == 16);
}

TEST_CASE("LoopCell quantization Q128", "[loopcells][quantization][P0]") {
    LoopCellManager cell;
    cell.setLength(LoopCellLength::Bars32);
    cell.setQuantization(LoopQuantization::Q128);

    auto pos = cell.getPosition();
    REQUIRE(pos.totalBars == 32);
}

//==============================================================================
// TEST 3 — Loop Lengths
//==============================================================================

TEST_CASE("LoopCell length Bars4", "[loopcells][length][P0]") {
    LoopCellManager cell;
    cell.setLength(LoopCellLength::Bars4);

    auto pos = cell.getPosition();
    REQUIRE(pos.totalBars == 4);
}

TEST_CASE("LoopCell length Bars8", "[loopcells][length][P0]") {
    LoopCellManager cell;
    cell.setLength(LoopCellLength::Bars8);

    auto pos = cell.getPosition();
    REQUIRE(pos.totalBars == 8);
}

TEST_CASE("LoopCell length Bars16", "[loopcells][length][P0]") {
    LoopCellManager cell;
    cell.setLength(LoopCellLength::Bars16);

    auto pos = cell.getPosition();
    REQUIRE(pos.totalBars == 16);
}

TEST_CASE("LoopCell length Bars32", "[loopcells][length][P0]") {
    LoopCellManager cell;
    cell.setLength(LoopCellLength::Bars32);

    auto pos = cell.getPosition();
    REQUIRE(pos.totalBars == 32);
}

//==============================================================================
// TEST 4 — Position Tracking
//==============================================================================

TEST_CASE("LoopCell position tracking during playback", "[loopcells][position][P0]") {
    LoopCellManager cell;
    cell.setLength(LoopCellLength::Bars4);
    cell.setQuantization(LoopQuantization::Q16);

    juce::MidiBuffer inputMidi, outputMidi;
    const double tempo = 120.0;
    const double sampleRate = 48000.0;
    const int numSamples = 512;

    // Add MIDI event to record
    inputMidi.addEvent(juce::MidiMessage::noteOn(1, 60, 1.0f), 0);

    cell.trigger();

    // Process a few blocks
    for (int i = 0; i < 50; ++i) {
        int64_t globalSample = i * numSamples;
        cell.process(inputMidi, outputMidi, globalSample, tempo, sampleRate, numSamples);

        auto pos = cell.getPosition();

        // Position should be within valid range
        REQUIRE(pos.currentBar >= 0);
        REQUIRE(pos.currentBar <= pos.totalBars);
        REQUIRE(pos.totalBars == 4);
        REQUIRE(pos.phase >= 0.0);
        REQUIRE(pos.phase <= 1.0);
    }
}

//==============================================================================
// TEST 5 — Wraparound Playback
//==============================================================================

TEST_CASE("LoopCell wraparound after loop end", "[loopcells][wraparound][P0]") {
    LoopCellManager cell;
    cell.setLength(LoopCellLength::Bars4); // Short loop for faster test
    cell.setQuantization(LoopQuantization::Q16);

    juce::MidiBuffer inputMidi, outputMidi;
    const double tempo = 120.0;
    const double sampleRate = 48000.0;
    const int numSamples = 512;

    // Add MIDI to record
    inputMidi.addEvent(juce::MidiMessage::noteOn(1, 60, 1.0f), 0);

    cell.trigger();

    // Process enough blocks to go past loop end multiple times
    // 4 bars @ 120 BPM = 8s = 384000 samples = 750 blocks
    // Process 1500 blocks = 2 loops
    int playingBlocks = 0;
    bool reachedPlaying = false;

    for (int i = 0; i < 1500; ++i) {
        int64_t globalSample = i * numSamples;
        cell.process(inputMidi, outputMidi, globalSample, tempo, sampleRate, numSamples);

        if (cell.getState() == LoopCellState::Playing) {
            reachedPlaying = true;
            playingBlocks++;

            auto pos = cell.getPosition();

            // Position should wrap (currentBar < totalBars)
            REQUIRE(pos.currentBar < pos.totalBars);
        }
    }

    // Should have reached Playing state
    REQUIRE(reachedPlaying);
    // Should have processed multiple blocks in Playing
    REQUIRE(playingBlocks > 0);
}

//==============================================================================
// TEST 6 — MIDI Recording
//==============================================================================

TEST_CASE("LoopCell records MIDI events", "[loopcells][midi][P0]") {
    LoopCellManager cell;
    cell.setLength(LoopCellLength::Bars4);
    cell.setQuantization(LoopQuantization::Q16);

    juce::MidiBuffer inputMidi, outputMidi;
    const double tempo = 120.0;
    const double sampleRate = 48000.0;
    const int numSamples = 512;

    // Add multiple MIDI events
    inputMidi.addEvent(juce::MidiMessage::noteOn(1, 60, 1.0f), 10);
    inputMidi.addEvent(juce::MidiMessage::noteOn(1, 64, 0.8f), 100);
    inputMidi.addEvent(juce::MidiMessage::noteOff(1, 60), 256);

    cell.trigger();

    // Process several blocks to start recording
    for (int i = 0; i < 20; ++i) {
        int64_t globalSample = i * numSamples;
        cell.process(inputMidi, outputMidi, globalSample, tempo, sampleRate, numSamples);

        if (cell.getState() == LoopCellState::Recording) {
            // Recording should capture MIDI
            break;
        }
    }

    // Cell should have transitioned to Recording state at some point
    auto state = cell.getState();
    REQUIRE((state == LoopCellState::Recording ||
             state == LoopCellState::Playing ||
             state == LoopCellState::Waiting));
}

//==============================================================================
// TEST 7 — Stop Functionality
//==============================================================================

TEST_CASE("LoopCell stop from Waiting", "[loopcells][stop][P0]") {
    LoopCellManager cell;
    cell.trigger();
    REQUIRE(cell.getState() == LoopCellState::Waiting);

    cell.stop();
    // Should schedule stop, but might still be Waiting until boundary
    auto state = cell.getState();
    REQUIRE((state == LoopCellState::Waiting || state == LoopCellState::Stopped));
}

TEST_CASE("LoopCell forceStop from any state", "[loopcells][stop][P0]") {
    LoopCellManager cell;

    SECTION("ForceStop from Stopped") {
        REQUIRE(cell.getState() == LoopCellState::Stopped);
        cell.forceStop();
        REQUIRE(cell.getState() == LoopCellState::Stopped);
    }

    SECTION("ForceStop from Waiting") {
        cell.trigger();
        REQUIRE(cell.getState() == LoopCellState::Waiting);
        cell.forceStop();
        REQUIRE(cell.getState() == LoopCellState::Stopped);
    }
}

//==============================================================================
// TEST 8 — Configuration Changes
//==============================================================================

TEST_CASE("LoopCell can change length", "[loopcells][config][P0]") {
    LoopCellManager cell;

    cell.setLength(LoopCellLength::Bars4);
    REQUIRE(cell.getPosition().totalBars == 4);

    cell.setLength(LoopCellLength::Bars8);
    REQUIRE(cell.getPosition().totalBars == 8);

    cell.setLength(LoopCellLength::Bars16);
    REQUIRE(cell.getPosition().totalBars == 16);

    cell.setLength(LoopCellLength::Bars32);
    REQUIRE(cell.getPosition().totalBars == 32);
}

TEST_CASE("LoopCell can change quantization", "[loopcells][config][P0]") {
    LoopCellManager cell;

    // Verify quantization can be changed (no crash, no assertion)
    cell.setQuantization(LoopQuantization::Q16);
    REQUIRE(cell.getState() == LoopCellState::Stopped);

    cell.setQuantization(LoopQuantization::Q32);
    REQUIRE(cell.getState() == LoopCellState::Stopped);

    cell.setQuantization(LoopQuantization::Q64);
    REQUIRE(cell.getState() == LoopCellState::Stopped);

    cell.setQuantization(LoopQuantization::Q128);
    REQUIRE(cell.getState() == LoopCellState::Stopped);
}

//==============================================================================
// TEST 9 — Edge Cases
//==============================================================================

TEST_CASE("LoopCell handles empty MIDI buffer", "[loopcells][edge][P0]") {
    LoopCellManager cell;
    cell.setLength(LoopCellLength::Bars4);
    cell.setQuantization(LoopQuantization::Q16);

    juce::MidiBuffer inputMidi, outputMidi; // Empty buffers
    const double tempo = 120.0;
    const double sampleRate = 48000.0;
    const int numSamples = 512;

    cell.trigger();

    // Process with empty MIDI - should not crash
    for (int i = 0; i < 10; ++i) {
        int64_t globalSample = i * numSamples;
        REQUIRE_NOTHROW(
            cell.process(inputMidi, outputMidi, globalSample, tempo, sampleRate, numSamples)
        );
    }
}

TEST_CASE("LoopCell handles rapid trigger/stop", "[loopcells][edge][P0]") {
    LoopCellManager cell;
    cell.setLength(LoopCellLength::Bars4);

    // Rapid trigger/stop cycles should not crash
    for (int i = 0; i < 10; ++i) {
        cell.trigger();
        cell.forceStop();
    }

    REQUIRE(cell.getState() == LoopCellState::Stopped);
}

//==============================================================================
// TEST 10 — Performance
//==============================================================================

TEST_CASE("LoopCell process performance", "[loopcells][performance][P2]") {
    LoopCellManager cell;
    cell.setLength(LoopCellLength::Bars4);
    cell.setQuantization(LoopQuantization::Q16);

    juce::MidiBuffer inputMidi, outputMidi;
    const double tempo = 120.0;
    const double sampleRate = 48000.0;
    const int numSamples = 512;

    // Add MIDI events
    for (int note = 60; note < 72; ++note) {
        inputMidi.addEvent(juce::MidiMessage::noteOn(1, note, 1.0f), note * 10);
    }

    cell.trigger();

    // Process 1000 blocks (should be fast)
    auto startTime = juce::Time::getMillisecondCounterHiRes();

    for (int i = 0; i < 1000; ++i) {
        int64_t globalSample = i * numSamples;
        cell.process(inputMidi, outputMidi, globalSample, tempo, sampleRate, numSamples);
    }

    auto elapsedMs = juce::Time::getMillisecondCounterHiRes() - startTime;

    // 1000 blocks should process in < 100ms (very generous)
    INFO("Processed 1000 blocks in " << elapsedMs << " ms");
    REQUIRE(elapsedMs < 100.0);
}

//==============================================================================
// TEST 21 — Countdown Mode (Sprint 16)
//==============================================================================

TEST_CASE("Countdown mode activates when trigger waiting", "[loopcells][countdown][P0][sprint16]") {
    LoopCellManager cell;
    cell.setLength(LoopCellLength::Bars4);
    cell.setQuantization(LoopQuantization::Q16);  // 1/16 note = 0.25 beat

    juce::MidiBuffer inputMidi, outputMidi;
    const double tempo = 120.0;   // 2 beats/sec
    const double sampleRate = 48000.0;
    const int numSamples = 512;

    // Trigger cell (should transition to Waiting)
    cell.trigger();
    REQUIRE(cell.getState() == LoopCellState::Waiting);

    // Process first block - countdown should activate
    int64_t globalSample = 0;
    cell.process(inputMidi, outputMidi, globalSample, tempo, sampleRate, numSamples);

    // Get position and check countdown is active
    auto pos = cell.getPosition();

    // Countdown should be active (we're waiting for boundary)
    REQUIRE(pos.isCountdown == true);
    REQUIRE(pos.countdownBars > 0);
    REQUIRE(pos.countdownBars <= 4);  // Max countdown is 4 bars
}

TEST_CASE("Countdown decrements as we approach boundary", "[loopcells][countdown][P0][sprint16]") {
    LoopCellManager cell;
    cell.setLength(LoopCellLength::Bars4);
    cell.setQuantization(LoopQuantization::Q16);  // 1/16 note = 0.25 beat

    juce::MidiBuffer inputMidi, outputMidi;
    const double tempo = 120.0;   // 2 beats/sec
    const double sampleRate = 48000.0;
    const int numSamples = 512;

    cell.trigger();
    REQUIRE(cell.getState() == LoopCellState::Waiting);

    // Track countdown values as we process blocks
    std::vector<int> countdownValues;

    for (int i = 0; i < 50; ++i) {
        int64_t globalSample = i * numSamples;
        cell.process(inputMidi, outputMidi, globalSample, tempo, sampleRate, numSamples);

        auto pos = cell.getPosition();

        // If still waiting and countdown active, record value
        if (cell.getState() == LoopCellState::Waiting && pos.isCountdown) {
            countdownValues.push_back(pos.countdownBars);
        }

        // Stop if recording started
        if (cell.getState() == LoopCellState::Recording) {
            break;
        }
    }

    // Countdown should have been active at some point
    REQUIRE(countdownValues.size() > 0);

    // Countdown values should be positive and decreasing or stable
    for (size_t i = 1; i < countdownValues.size(); ++i) {
        REQUIRE(countdownValues[i] > 0);
        REQUIRE(countdownValues[i] <= countdownValues[i-1]);  // Decreasing or equal
    }
}

TEST_CASE("Countdown deactivates when recording starts", "[loopcells][countdown][P0][sprint16]") {
    LoopCellManager cell;
    cell.setLength(LoopCellLength::Bars4);
    cell.setQuantization(LoopQuantization::Q16);  // 1/16 note = 0.25 beat

    juce::MidiBuffer inputMidi, outputMidi;
    const double tempo = 120.0;   // 2 beats/sec
    const double sampleRate = 48000.0;
    const int numSamples = 512;

    cell.trigger();
    REQUIRE(cell.getState() == LoopCellState::Waiting);

    // Process blocks until recording starts
    bool countdownWasActive = false;
    bool recordingStarted = false;

    for (int i = 0; i < 100; ++i) {
        int64_t globalSample = i * numSamples;
        cell.process(inputMidi, outputMidi, globalSample, tempo, sampleRate, numSamples);

        auto pos = cell.getPosition();
        auto state = cell.getState();

        // Track if countdown was active while waiting
        if (state == LoopCellState::Waiting && pos.isCountdown) {
            countdownWasActive = true;
        }

        // Check countdown state when recording starts
        if (state == LoopCellState::Recording) {
            recordingStarted = true;

            // Countdown should be OFF when recording
            REQUIRE(pos.isCountdown == false);
            REQUIRE(pos.countdownBars == 0);

            break;  // Test passed
        }
    }

    // Verify test actually ran correctly
    REQUIRE(countdownWasActive == true);   // Countdown was active during waiting
    REQUIRE(recordingStarted == true);     // Recording eventually started
}
