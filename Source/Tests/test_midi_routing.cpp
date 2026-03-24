/**
 * test_midi_routing.cpp
 * Sprint 6 - Tests MIDI Routing
 * TINTIN QA
 *
 * Tests T109-T111: Routing SELECTED, ARMED, CHANNEL MAP
 */

#include "catch.hpp"
#include "AudioEngine/Track.h"
#include "AudioEngine/Mixer.h"
#include "AudioEngine/MIDIRouter.h"
#include <vector>

using namespace FastDAW;

// ========================================
// Helper functions
// ========================================

/**
 * Cree MIDI buffer avec note
 */
MidiBuffer createMIDINote(int channel, int noteNumber, float velocity, int sampleOffset = 0) {
    MidiBuffer buffer;
    MidiMessage noteOn = MidiMessage::noteOn(channel, noteNumber, velocity);
    buffer.addEvent(noteOn, sampleOffset);
    return buffer;
}

/**
 * Verifie si track a recu MIDI
 */
bool trackReceivedMIDI(Track* track, const MidiBuffer& midiBuffer) {
    // NOTE: Implementation depend architecture MIDI routing
    // Verifier si track->getLastMIDIMessage() ou equivalent
    // Pour simplification, on teste via processing

    std::vector<float> audioBuffer(1024, 0.0f);
    track->processBlock(audioBuffer.data(), 512, midiBuffer);

    // Si track a instrument et recoit MIDI, audio != silence
    // NOTE: Depend implementation
    return true;
}

/**
 * Compte events MIDI dans buffer
 */
int countMIDIEvents(const MidiBuffer& buffer) {
    int count = 0;
    MidiBuffer::Iterator it(buffer);
    MidiMessage message;
    int samplePosition;

    while (it.getNextEvent(message, samplePosition)) {
        count++;
    }

    return count;
}

// ========================================
// T109 - MIDI Routing SELECTED
// ========================================
TEST_CASE("T109 - MIDI route vers track selectionnee", "[midi][routing][T109][P0]") {
    Mixer mixer;
    MIDIRouter router;

    Track* track1 = mixer.getTrack(0);
    Track* track2 = mixer.getTrack(1);
    Track* track3 = mixer.getTrack(2);

    track1->prepare(48000.0, 512);
    track2->prepare(48000.0, 512);
    track3->prepare(48000.0, 512);

    SECTION("Mode SELECTED route vers track selectionnee") {
        router.setRoutingMode(MIDIRoutingMode::SELECTED);

        // Selectionner track 2
        mixer.setSelectedTrack(1); // Index 1 = Track 2

        MidiBuffer midiInput = createMIDINote(1, 60, 1.0f);

        // Router MIDI
        auto routedBuffers = router.routeMIDI(midiInput, &mixer);

        // Seule track 2 devrait recevoir MIDI
        REQUIRE(routedBuffers[0].getNumEvents() == 0); // Track 1
        REQUIRE(routedBuffers[1].getNumEvents() > 0);  // Track 2
        REQUIRE(routedBuffers[2].getNumEvents() == 0); // Track 3
    }

    SECTION("Changer selection change routing") {
        router.setRoutingMode(MIDIRoutingMode::SELECTED);

        // Selectionner track 1
        mixer.setSelectedTrack(0);
        MidiBuffer midi1 = createMIDINote(1, 60, 1.0f);
        auto routed1 = router.routeMIDI(midi1, &mixer);

        REQUIRE(routed1[0].getNumEvents() > 0); // Track 1 recoit

        // Selectionner track 3
        mixer.setSelectedTrack(2);
        MidiBuffer midi2 = createMIDINote(1, 64, 1.0f);
        auto routed2 = router.routeMIDI(midi2, &mixer);

        REQUIRE(routed2[0].getNumEvents() == 0); // Track 1 ne recoit plus
        REQUIRE(routed2[2].getNumEvents() > 0);  // Track 3 recoit
    }

    SECTION("Aucune selection → aucun routing") {
        router.setRoutingMode(MIDIRoutingMode::SELECTED);
        mixer.setSelectedTrack(-1); // Aucune selection

        MidiBuffer midi = createMIDINote(1, 60, 1.0f);
        auto routed = router.routeMIDI(midi, &mixer);

        // Aucune track ne recoit MIDI
        for (int i = 0; i < 3; ++i) {
            REQUIRE(routed[i].getNumEvents() == 0);
        }
    }
}

// ========================================
// T110 - MIDI Routing ARMED
// ========================================
TEST_CASE("T110 - MIDI route vers tracks armees", "[midi][routing][T110][P0]") {
    Mixer mixer;
    MIDIRouter router;

    Track* track1 = mixer.getTrack(0);
    Track* track2 = mixer.getTrack(1);
    Track* track3 = mixer.getTrack(2);

    track1->prepare(48000.0, 512);
    track2->prepare(48000.0, 512);
    track3->prepare(48000.0, 512);

    SECTION("Mode ARMED route vers tracks armees uniquement") {
        router.setRoutingMode(MIDIRoutingMode::ARMED);

        // Armer track 1 et track 3
        track1->setArmed(true);
        track2->setArmed(false);
        track3->setArmed(true);

        MidiBuffer midiInput = createMIDINote(1, 60, 1.0f);

        auto routedBuffers = router.routeMIDI(midiInput, &mixer);

        // Track 1 et 3 recoivent MIDI
        REQUIRE(routedBuffers[0].getNumEvents() > 0); // Track 1
        REQUIRE(routedBuffers[1].getNumEvents() == 0); // Track 2 (pas armee)
        REQUIRE(routedBuffers[2].getNumEvents() > 0); // Track 3
    }

    SECTION("Desarmer track retire routing") {
        router.setRoutingMode(MIDIRoutingMode::ARMED);

        track1->setArmed(true);
        track3->setArmed(true);

        MidiBuffer midi1 = createMIDINote(1, 60, 1.0f);
        auto routed1 = router.routeMIDI(midi1, &mixer);

        REQUIRE(routed1[0].getNumEvents() > 0);
        REQUIRE(routed1[2].getNumEvents() > 0);

        // Desarmer track 1
        track1->setArmed(false);

        MidiBuffer midi2 = createMIDINote(1, 64, 1.0f);
        auto routed2 = router.routeMIDI(midi2, &mixer);

        REQUIRE(routed2[0].getNumEvents() == 0); // Track 1 plus armee
        REQUIRE(routed2[2].getNumEvents() > 0);  // Track 3 toujours armee
    }

    SECTION("Aucune track armee → aucun routing") {
        router.setRoutingMode(MIDIRoutingMode::ARMED);

        track1->setArmed(false);
        track2->setArmed(false);
        track3->setArmed(false);

        MidiBuffer midi = createMIDINote(1, 60, 1.0f);
        auto routed = router.routeMIDI(midi, &mixer);

        // Aucune track ne recoit
        for (int i = 0; i < 3; ++i) {
            REQUIRE(routed[i].getNumEvents() == 0);
        }
    }

    SECTION("Toutes tracks armees → toutes recoivent") {
        router.setRoutingMode(MIDIRoutingMode::ARMED);

        track1->setArmed(true);
        track2->setArmed(true);
        track3->setArmed(true);

        MidiBuffer midi = createMIDINote(1, 60, 1.0f);
        auto routed = router.routeMIDI(midi, &mixer);

        // Toutes recoivent
        REQUIRE(routed[0].getNumEvents() > 0);
        REQUIRE(routed[1].getNumEvents() > 0);
        REQUIRE(routed[2].getNumEvents() > 0);
    }
}

// ========================================
// T111 - MIDI Channel Map
// ========================================
TEST_CASE("T111 - MIDI routing par channel", "[midi][routing][T111][P0]") {
    Mixer mixer;
    MIDIRouter router;

    Track* track1 = mixer.getTrack(0);
    Track* track2 = mixer.getTrack(1);
    Track* track3 = mixer.getTrack(2);

    track1->prepare(48000.0, 512);
    track2->prepare(48000.0, 512);
    track3->prepare(48000.0, 512);

    SECTION("Filtrage par channel MIDI") {
        router.setRoutingMode(MIDIRoutingMode::CHANNEL_MAP);

        // Track 1: Ch1 uniquement
        track1->setMIDIChannelFilter(1);

        // Track 2: Ch2 uniquement
        track2->setMIDIChannelFilter(2);

        // Track 3: All Channels
        track3->setMIDIChannelFilter(0); // 0 = All

        // Envoyer MIDI Ch1
        MidiBuffer midiCh1 = createMIDINote(1, 60, 1.0f);
        auto routed1 = router.routeMIDI(midiCh1, &mixer);

        REQUIRE(routed1[0].getNumEvents() > 0); // Track 1 recoit Ch1
        REQUIRE(routed1[1].getNumEvents() == 0); // Track 2 ne recoit pas Ch1
        REQUIRE(routed1[2].getNumEvents() > 0); // Track 3 recoit (All)

        // Envoyer MIDI Ch2
        MidiBuffer midiCh2 = createMIDINote(2, 64, 1.0f);
        auto routed2 = router.routeMIDI(midiCh2, &mixer);

        REQUIRE(routed2[0].getNumEvents() == 0); // Track 1 ne recoit pas Ch2
        REQUIRE(routed2[1].getNumEvents() > 0); // Track 2 recoit Ch2
        REQUIRE(routed2[2].getNumEvents() > 0); // Track 3 recoit (All)
    }

    SECTION("All Channels recoit tous") {
        router.setRoutingMode(MIDIRoutingMode::CHANNEL_MAP);

        track1->setMIDIChannelFilter(0); // All Channels

        // Envoyer differents channels
        for (int ch = 1; ch <= 16; ++ch) {
            MidiBuffer midi = createMIDINote(ch, 60, 1.0f);
            auto routed = router.routeMIDI(midi, &mixer);

            REQUIRE(routed[0].getNumEvents() > 0); // Track 1 recoit tous
        }
    }

    SECTION("Channel invalide ignore") {
        router.setRoutingMode(MIDIRoutingMode::CHANNEL_MAP);

        track1->setMIDIChannelFilter(1); // Ch1 uniquement

        // Envoyer Ch17 (invalide)
        MidiBuffer midiInvalid = createMIDINote(17, 60, 1.0f);
        auto routed = router.routeMIDI(midiInvalid, &mixer);

        // Aucune track ne recoit (channel invalide)
        REQUIRE(routed[0].getNumEvents() == 0);
    }

    SECTION("Mix channels differents") {
        router.setRoutingMode(MIDIRoutingMode::CHANNEL_MAP);

        track1->setMIDIChannelFilter(1);  // Ch1
        track2->setMIDIChannelFilter(2);  // Ch2
        track3->setMIDIChannelFilter(10); // Ch10 (drums)

        // Buffer avec multiple channels
        MidiBuffer midiMix;
        midiMix.addEvent(MidiMessage::noteOn(1, 60, 1.0f), 0);   // Ch1
        midiMix.addEvent(MidiMessage::noteOn(2, 64, 1.0f), 10);  // Ch2
        midiMix.addEvent(MidiMessage::noteOn(10, 36, 1.0f), 20); // Ch10

        auto routed = router.routeMIDI(midiMix, &mixer);

        // Chaque track recoit son channel
        REQUIRE(routed[0].getNumEvents() == 1); // Track 1: 1 event (Ch1)
        REQUIRE(routed[1].getNumEvents() == 1); // Track 2: 1 event (Ch2)
        REQUIRE(routed[2].getNumEvents() == 1); // Track 3: 1 event (Ch10)
    }

    SECTION("Changer channel filter dynamiquement") {
        router.setRoutingMode(MIDIRoutingMode::CHANNEL_MAP);

        track1->setMIDIChannelFilter(1); // Ch1

        MidiBuffer midi1 = createMIDINote(1, 60, 1.0f);
        auto routed1 = router.routeMIDI(midi1, &mixer);
        REQUIRE(routed1[0].getNumEvents() > 0); // Recoit Ch1

        // Changer vers Ch5
        track1->setMIDIChannelFilter(5);

        MidiBuffer midi2 = createMIDINote(1, 64, 1.0f);
        auto routed2 = router.routeMIDI(midi2, &mixer);
        REQUIRE(routed2[0].getNumEvents() == 0); // Ne recoit plus Ch1

        MidiBuffer midi3 = createMIDINote(5, 67, 1.0f);
        auto routed3 = router.routeMIDI(midi3, &mixer);
        REQUIRE(routed3[0].getNumEvents() > 0); // Recoit Ch5
    }
}

// ========================================
// Tests combinaisons routing
// ========================================
TEST_CASE("MIDI routing modes mutuellement exclusifs", "[midi][routing]") {
    Mixer mixer;
    MIDIRouter router;

    Track* track1 = mixer.getTrack(0);
    Track* track2 = mixer.getTrack(1);

    track1->prepare(48000.0, 512);
    track2->prepare(48000.0, 512);

    SECTION("Passer de SELECTED a ARMED") {
        router.setRoutingMode(MIDIRoutingMode::SELECTED);
        mixer.setSelectedTrack(0);

        MidiBuffer midi1 = createMIDINote(1, 60, 1.0f);
        auto routed1 = router.routeMIDI(midi1, &mixer);

        REQUIRE(routed1[0].getNumEvents() > 0); // Track 1 via SELECTED

        // Changer mode ARMED
        router.setRoutingMode(MIDIRoutingMode::ARMED);
        track2->setArmed(true);

        MidiBuffer midi2 = createMIDINote(1, 64, 1.0f);
        auto routed2 = router.routeMIDI(midi2, &mixer);

        // Selection ignoree, seule armed compte
        REQUIRE(routed2[0].getNumEvents() == 0); // Track 1 pas armee
        REQUIRE(routed2[1].getNumEvents() > 0); // Track 2 armee
    }

    SECTION("Mode CHANNEL_MAP ignore selection et armed") {
        router.setRoutingMode(MIDIRoutingMode::CHANNEL_MAP);

        mixer.setSelectedTrack(0);
        track1->setArmed(true);
        track1->setMIDIChannelFilter(5); // Ch5 uniquement

        // MIDI Ch1 ne va PAS a track 1 (meme selectionnee et armee)
        MidiBuffer midi1 = createMIDINote(1, 60, 1.0f);
        auto routed1 = router.routeMIDI(midi1, &mixer);
        REQUIRE(routed1[0].getNumEvents() == 0);

        // Seul Ch5 va a track 1
        MidiBuffer midi5 = createMIDINote(5, 64, 1.0f);
        auto routed5 = router.routeMIDI(midi5, &mixer);
        REQUIRE(routed5[0].getNumEvents() > 0);
    }
}
