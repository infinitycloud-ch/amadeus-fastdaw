/**
 * test_integration_sprint7.cpp
 * Sprint 7 - Tests Integration 6 Pistes
 * TINTIN QA
 *
 * Tests auto: Selection exclusive, MIDI source, UI-Backend sync, 6 pistes silencieuses
 */

#include "catch.hpp"
#include "AudioEngine/Track.h"
#include "AudioEngine/Mixer.h"
#include "AudioEngine/MIDIRouter.h"
#include <vector>
#include <cmath>

using namespace FastDAW;

// ========================================
// Helper functions
// ========================================

/**
 * Verifie si buffer contient silence
 */
bool isSilence(const std::vector<float>& buffer, float threshold = 0.001f) {
    for (float sample : buffer) {
        if (std::abs(sample) > threshold) {
            return false;
        }
    }
    return true;
}

/**
 * Genere signal test
 */
std::vector<float> generateTestSignal(int numSamples, float amplitude = 0.5f) {
    std::vector<float> buffer(numSamples * 2); // Stereo
    for (int i = 0; i < numSamples; ++i) {
        float sample = amplitude * std::sin(2.0 * M_PI * 440.0 * i / 48000.0);
        buffer[i * 2] = sample;
        buffer[i * 2 + 1] = sample;
    }
    return buffer;
}

/**
 * Cree MIDI buffer
 */
MidiBuffer createMIDINote(int channel, int note, float velocity) {
    MidiBuffer buffer;
    buffer.addEvent(MidiMessage::noteOn(channel, note, velocity), 0);
    return buffer;
}

// ========================================
// T120-AUTO - SELECTION EXCLUSIVE
// ========================================
TEST_CASE("T120-AUTO - Selection exclusive stricte", "[integration][s7][T120][P0]") {
    Mixer mixer;

    // Creer 6 pistes
    for (int i = 0; i < 6; ++i) {
        Track* track = mixer.getTrack(i);
        REQUIRE(track != nullptr);
        track->prepare(48000.0, 512);
    }

    SECTION("1 seule piste selectionnee a la fois") {
        // Selectionner Track 2
        mixer.setSelectedTrack(2);

        REQUIRE(mixer.getSelectedTrackIndex() == 2);

        // Verifier aucune autre track selectionnee
        for (int i = 0; i < 6; ++i) {
            Track* track = mixer.getTrack(i);
            if (i == 2) {
                REQUIRE(track->isSelected() == true);
            } else {
                REQUIRE(track->isSelected() == false);
            }
        }
    }

    SECTION("Changer selection deselectionnne precedente") {
        // Selectionner Track 1
        mixer.setSelectedTrack(1);
        REQUIRE(mixer.getTrack(1)->isSelected() == true);

        // Selectionner Track 4
        mixer.setSelectedTrack(4);

        REQUIRE(mixer.getTrack(1)->isSelected() == false); // Deselectionne
        REQUIRE(mixer.getTrack(4)->isSelected() == true);  // Selectionnee

        // Verifier aucune autre selectionnee
        for (int i = 0; i < 6; ++i) {
            if (i == 4) continue;
            REQUIRE(mixer.getTrack(i)->isSelected() == false);
        }
    }

    SECTION("Selection rapide successive") {
        // Selectionner rapidement 0, 1, 2, 3, 4, 5
        for (int i = 0; i < 6; ++i) {
            mixer.setSelectedTrack(i);

            // Verifier 1 seule selectionnee
            int countSelected = 0;
            for (int j = 0; j < 6; ++j) {
                if (mixer.getTrack(j)->isSelected()) {
                    countSelected++;
                }
            }

            REQUIRE(countSelected == 1);
            REQUIRE(mixer.getTrack(i)->isSelected() == true);
        }
    }

    SECTION("Selection invalide ne change pas etat") {
        mixer.setSelectedTrack(2);
        REQUIRE(mixer.getSelectedTrackIndex() == 2);

        // Tenter selectionner index invalide
        mixer.setSelectedTrack(-1);
        REQUIRE(mixer.getSelectedTrackIndex() == -1); // Aucune selection

        mixer.setSelectedTrack(100); // Hors range
        REQUIRE(mixer.getSelectedTrackIndex() == -1);
    }

    SECTION("Re-selectionner meme track garde selection") {
        mixer.setSelectedTrack(3);
        REQUIRE(mixer.getTrack(3)->isSelected() == true);

        // Re-selectionner Track 3
        mixer.setSelectedTrack(3);
        REQUIRE(mixer.getTrack(3)->isSelected() == true);

        // Aucune autre selectionnee
        for (int i = 0; i < 6; ++i) {
            if (i == 3) continue;
            REQUIRE(mixer.getTrack(i)->isSelected() == false);
        }
    }
}

// ========================================
// T126-AUTO - CHANGEMENT SOURCE MIDI
// ========================================
TEST_CASE("T126-AUTO - Changement source MIDI", "[integration][s7][T126][P0]") {
    Track track;
    track.prepare(48000.0, 512);

    SECTION("MIDI channel filter All Channels") {
        track.setMIDIChannelFilter(0); // 0 = All Channels

        // Tester differents channels
        for (int ch = 1; ch <= 16; ++ch) {
            MidiBuffer midi = createMIDINote(ch, 60, 1.0f);

            bool accepted = track.acceptsMIDIChannel(ch);
            REQUIRE(accepted == true); // All channels accepte tout
        }
    }

    SECTION("MIDI channel filter Ch5") {
        track.setMIDIChannelFilter(5); // Ch5 uniquement

        REQUIRE(track.acceptsMIDIChannel(5) == true);
        REQUIRE(track.acceptsMIDIChannel(1) == false);
        REQUIRE(track.acceptsMIDIChannel(10) == false);
        REQUIRE(track.acceptsMIDIChannel(16) == false);
    }

    SECTION("Changer MIDI channel filter dynamiquement") {
        track.setMIDIChannelFilter(1); // Ch1
        REQUIRE(track.getMIDIChannelFilter() == 1);
        REQUIRE(track.acceptsMIDIChannel(1) == true);

        // Changer vers Ch10
        track.setMIDIChannelFilter(10);
        REQUIRE(track.getMIDIChannelFilter() == 10);
        REQUIRE(track.acceptsMIDIChannel(1) == false);
        REQUIRE(track.acceptsMIDIChannel(10) == true);

        // Changer vers All
        track.setMIDIChannelFilter(0);
        REQUIRE(track.acceptsMIDIChannel(1) == true);
        REQUIRE(track.acceptsMIDIChannel(10) == true);
    }

    SECTION("Multiple tracks MIDI filters independants") {
        Mixer mixer;

        Track* track1 = mixer.getTrack(0);
        Track* track2 = mixer.getTrack(1);
        Track* track3 = mixer.getTrack(2);

        track1->prepare(48000.0, 512);
        track2->prepare(48000.0, 512);
        track3->prepare(48000.0, 512);

        track1->setMIDIChannelFilter(1);  // Ch1
        track2->setMIDIChannelFilter(5);  // Ch5
        track3->setMIDIChannelFilter(0);  // All

        REQUIRE(track1->acceptsMIDIChannel(1) == true);
        REQUIRE(track1->acceptsMIDIChannel(5) == false);

        REQUIRE(track2->acceptsMIDIChannel(1) == false);
        REQUIRE(track2->acceptsMIDIChannel(5) == true);

        REQUIRE(track3->acceptsMIDIChannel(1) == true);
        REQUIRE(track3->acceptsMIDIChannel(5) == true);
    }
}

// ========================================
// T127/T128-AUTO - UI→BACKEND CALLBACKS
// ========================================
TEST_CASE("T127-AUTO - UI vers Backend callbacks", "[integration][s7][callbacks][P0]") {
    Track track;
    track.prepare(48000.0, 512);

    SECTION("UI setVolume callback → backend state") {
        // Simuler UI callback
        track.setVolume(0.7f);

        // Verifier backend state
        REQUIRE(track.getVolume() == 0.7f);

        // Changer volume
        track.setVolume(0.3f);
        REQUIRE(track.getVolume() == 0.3f);
    }

    SECTION("UI setMute callback → backend state") {
        track.setMute(true);
        REQUIRE(track.isMuted() == true);

        track.setMute(false);
        REQUIRE(track.isMuted() == false);
    }

    SECTION("UI setSolo callback → backend state") {
        track.setSolo(true);
        REQUIRE(track.isSolo() == true);

        track.setSolo(false);
        REQUIRE(track.isSolo() == false);
    }

    SECTION("UI setArmed callback → backend state") {
        track.setArmed(true);
        REQUIRE(track.isArmed() == true);

        track.setArmed(false);
        REQUIRE(track.isArmed() == false);
    }

    SECTION("UI setPan callback → backend state") {
        track.setPan(-0.5);
        REQUIRE(track.getPan() == Approx(-0.5).epsilon(0.01));

        track.setPan(+0.8);
        REQUIRE(track.getPan() == Approx(+0.8).epsilon(0.01));
    }

    SECTION("Multiple callbacks sequence") {
        // Sequence d'operations UI
        track.setVolume(0.6f);
        track.setMute(true);
        track.setPan(-0.3);
        track.setArmed(true);

        // Verifier tous etats backend
        REQUIRE(track.getVolume() == 0.6f);
        REQUIRE(track.isMuted() == true);
        REQUIRE(track.getPan() == Approx(-0.3).epsilon(0.01));
        REQUIRE(track.isArmed() == true);
    }
}

// ========================================
// T121/T122-AUTO - BACKEND→UI SYNC
// ========================================
TEST_CASE("T121-AUTO - Backend vers UI synchronisation", "[integration][s7][sync][P0]") {
    Track track;
    track.prepare(48000.0, 512);

    SECTION("Backend mute state → UI doit reflechir") {
        // Backend change etat
        track.setMute(true);

        // UI doit pouvoir lire etat
        REQUIRE(track.isMuted() == true);

        // Audio processing respecte etat
        auto signal = generateTestSignal(512, 0.5f);
        track.processBlock(signal.data(), 512);

        // Buffer devrait etre silence (mute effectif)
        REQUIRE(isSilence(signal));
    }

    SECTION("Backend solo state → Mixer logic") {
        Mixer mixer;

        Track* track1 = mixer.getTrack(0);
        Track* track2 = mixer.getTrack(1);
        Track* track3 = mixer.getTrack(2);

        track1->prepare(48000.0, 512);
        track2->prepare(48000.0, 512);
        track3->prepare(48000.0, 512);

        // Backend: solo Track 2
        track2->setSolo(true);
        mixer.updateSoloMuteLogic();

        // UI doit pouvoir lire etats
        REQUIRE(track1->isAudible() == false);
        REQUIRE(track2->isAudible() == true);
        REQUIRE(track3->isAudible() == false);

        REQUIRE(track2->isSolo() == true);
    }

    SECTION("Backend volume change → audio processing") {
        // Backend change volume
        track.setVolume(0.5f);

        auto signal = generateTestSignal(512, 1.0f); // Full amplitude

        track.processBlock(signal.data(), 512);

        // Verifier signal reduit ~50%
        float maxSample = 0.0f;
        for (size_t i = 0; i < signal.size(); ++i) {
            maxSample = std::max(maxSample, std::abs(signal[i]));
        }

        // Volume 0.5 devrait reduire signal
        REQUIRE(maxSample < 0.7f); // Reduit par rapport a 1.0
    }

    SECTION("Backend armed state → MIDI routing") {
        track.setArmed(true);

        // UI doit pouvoir lire etat armed
        REQUIRE(track.isArmed() == true);

        // State persiste
        REQUIRE(track.isArmed() == true);
    }
}

// ========================================
// T131-AUTO - 6 PISTES SILENCIEUSES
// ========================================
TEST_CASE("T131-AUTO - 6 pistes silencieuses par defaut", "[integration][s7][silence][P0]") {
    Mixer mixer;

    SECTION("6 pistes creees silencieuses") {
        // Creer 6 pistes
        for (int i = 0; i < 6; ++i) {
            Track* track = mixer.getTrack(i);
            REQUIRE(track != nullptr);
            track->prepare(48000.0, 512);
        }

        // Process mixer (aucun signal injecte)
        std::vector<float> masterBuffer(1024, 0.0f);
        mixer.processBlock(masterBuffer.data(), 512);

        // Master buffer devrait etre silence
        REQUIRE(isSilence(masterBuffer));
    }

    SECTION("Chaque piste silencieuse individuellement") {
        for (int i = 0; i < 6; ++i) {
            Track* track = mixer.getTrack(i);
            track->prepare(48000.0, 512);

            std::vector<float> buffer(1024, 0.0f);
            track->processBlock(buffer.data(), 512);

            // Piste sans signal = silence
            REQUIRE(isSilence(buffer));
        }
    }

    SECTION("Pistes silencieuses meme avec volume max") {
        for (int i = 0; i < 6; ++i) {
            Track* track = mixer.getTrack(i);
            track->prepare(48000.0, 512);
            track->setVolume(1.0f); // Volume max
        }

        std::vector<float> masterBuffer(1024, 0.0f);
        mixer.processBlock(masterBuffer.data(), 512);

        // Toujours silence (pas de signal source)
        REQUIRE(isSilence(masterBuffer));
    }

    SECTION("Mixer master output silence initial") {
        // Mixer avec 6 pistes prepared
        for (int i = 0; i < 6; ++i) {
            mixer.getTrack(i)->prepare(48000.0, 512);
        }

        // Process 10 blocks
        for (int block = 0; block < 10; ++block) {
            std::vector<float> buffer(1024, 0.0f);
            mixer.processBlock(buffer.data(), 512);

            REQUIRE(isSilence(buffer));
        }
    }

    SECTION("VU meters pistes affichent silence") {
        for (int i = 0; i < 6; ++i) {
            Track* track = mixer.getTrack(i);
            track->prepare(48000.0, 512);

            std::vector<float> buffer(1024, 0.0f);
            track->processBlock(buffer.data(), 512);

            float rmsDB = track->getRMSLevel();
            float peakDB = track->getPeakLevel();

            // Silence = -inf dB
            REQUIRE(rmsDB < -60.0f);
            REQUIRE(peakDB < -60.0f);
        }
    }
}

// ========================================
// Tests combinaisons integration
// ========================================
TEST_CASE("Integration complete 6 pistes", "[integration][s7][complete]") {
    Mixer mixer;

    // Setup 6 pistes
    for (int i = 0; i < 6; ++i) {
        Track* track = mixer.getTrack(i);
        track->prepare(48000.0, 512);
        track->setVolume(0.8f);
    }

    SECTION("Selection + MIDI routing + Mute") {
        // Selectionner Track 2
        mixer.setSelectedTrack(2);
        REQUIRE(mixer.getTrack(2)->isSelected() == true);

        // MIDI routing SELECTED
        MIDIRouter router;
        router.setRoutingMode(MIDIRoutingMode::SELECTED);

        MidiBuffer midi = createMIDINote(1, 60, 1.0f);
        auto routed = router.routeMIDI(midi, &mixer);

        // Seule Track 2 recoit MIDI
        REQUIRE(routed[2].getNumEvents() > 0);

        // Mute Track 2
        mixer.getTrack(2)->setMute(true);
        mixer.updateSoloMuteLogic();

        REQUIRE(mixer.getTrack(2)->isAudible() == false);
    }

    SECTION("Solo + Selection exclusive") {
        // Solo Track 3
        mixer.getTrack(3)->setSolo(true);
        mixer.updateSoloMuteLogic();

        // Verifier solo logic
        for (int i = 0; i < 6; ++i) {
            if (i == 3) {
                REQUIRE(mixer.getTrack(i)->isAudible() == true);
            } else {
                REQUIRE(mixer.getTrack(i)->isAudible() == false);
            }
        }

        // Selectionner Track 5 (pas solo)
        mixer.setSelectedTrack(5);
        REQUIRE(mixer.getTrack(5)->isSelected() == true);
        REQUIRE(mixer.getTrack(3)->isSelected() == false);

        // Solo state persiste
        REQUIRE(mixer.getTrack(3)->isSolo() == true);
    }

    SECTION("Armed + MIDI filter + Selection") {
        // Armer Track 1 et Track 4
        mixer.getTrack(1)->setArmed(true);
        mixer.getTrack(4)->setArmed(true);

        // MIDI filters differents
        mixer.getTrack(1)->setMIDIChannelFilter(1); // Ch1
        mixer.getTrack(4)->setMIDIChannelFilter(5); // Ch5

        // Selectionner Track 3 (ni armee ni MIDI filtre special)
        mixer.setSelectedTrack(3);

        // Verifier etats independants
        REQUIRE(mixer.getTrack(1)->isArmed() == true);
        REQUIRE(mixer.getTrack(4)->isArmed() == true);
        REQUIRE(mixer.getTrack(3)->isSelected() == true);
    }
}
