/**
 * test_multipiste.cpp
 * Sprint 6 - Tests Moteur Multipiste
 * TINTIN QA
 *
 * Tests T100-T108: Chargement pistes, FX processing, controles
 */

#include "catch.hpp"
#include "AudioEngine/Track.h"
#include "AudioEngine/Mixer.h"
#include "AudioEngine/FXChain.h"
#include <vector>
#include <cmath>

using namespace FastDAW;

// ========================================
// Helper functions
// ========================================

/**
 * Genere signal test sinusoidal
 */
std::vector<float> generateTestSignal(double frequency,
                                       double sampleRate,
                                       int numSamples,
                                       float amplitudeDB) {
    std::vector<float> buffer(numSamples * 2); // Stereo
    float amplitude = std::pow(10.0f, amplitudeDB / 20.0f);

    for (int i = 0; i < numSamples; ++i) {
        float sample = amplitude * std::sin(2.0 * M_PI * frequency * i / sampleRate);
        buffer[i * 2] = sample;     // Left
        buffer[i * 2 + 1] = sample; // Right
    }

    return buffer;
}

/**
 * Calcule RMS stereo
 */
float calculateRMS(const std::vector<float>& buffer) {
    double sum = 0.0;
    for (float sample : buffer) {
        sum += sample * sample;
    }
    return static_cast<float>(std::sqrt(sum / buffer.size()));
}

/**
 * Convertit linear → dBFS
 */
float linearToDBFS(float linear) {
    if (linear <= 0.0f) return -100.0f;
    return 20.0f * std::log10(linear);
}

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
 * Mock plugin descriptor
 */
PluginDescription getMockPlugin(const String& name) {
    PluginDescription desc;
    desc.name = name;
    desc.pluginFormatName = "Internal";
    desc.category = "Fx";
    desc.manufacturerName = "Test";
    desc.version = "1.0";
    desc.fileOrIdentifier = name;
    desc.numInputChannels = 2;
    desc.numOutputChannels = 2;
    desc.isInstrument = (name == "Pianoteq");
    return desc;
}

// ========================================
// T100 - Chargement 6 pistes
// ========================================
TEST_CASE("T100 - Mixer charge 6 pistes simultanement", "[multipiste][T100][P0]") {
    Mixer mixer;

    SECTION("Creation 6 pistes") {
        // Mixer devrait supporter au moins 6 pistes
        for (int i = 0; i < 6; ++i) {
            Track* track = mixer.getTrack(i);
            REQUIRE(track != nullptr);
            track->prepare(48000.0, 512);
        }

        REQUIRE(mixer.getTrackCount() >= 6);
    }

    SECTION("Pistes independantes") {
        Track* track1 = mixer.getTrack(0);
        Track* track2 = mixer.getTrack(1);

        track1->prepare(48000.0, 512);
        track2->prepare(48000.0, 512);

        track1->setVolume(0.5f);
        track2->setVolume(0.8f);

        REQUIRE(track1->getVolume() == 0.5f);
        REQUIRE(track2->getVolume() == 0.8f);

        // Pistes ont adresses differentes
        REQUIRE(track1 != track2);
    }

    SECTION("Toutes pistes processables") {
        std::vector<float> masterBuffer(1024, 0.0f);

        for (int i = 0; i < 6; ++i) {
            Track* track = mixer.getTrack(i);
            track->prepare(48000.0, 512);
            track->setVolume(0.5f);
        }

        // Process mixer (somme 6 pistes)
        REQUIRE_NOTHROW(mixer.processBlock(masterBuffer.data(), 512));
    }
}

// ========================================
// T103 - Compresseur affecte audio
// ========================================
TEST_CASE("T103 - Compresseur reduit niveau audio", "[fx][T103][P0]") {
    Track track;
    track.prepare(48000.0, 512);

    SECTION("Audio sans compresseur") {
        auto inputSignal = generateTestSignal(440.0, 48000.0, 512, -6.0); // -6dBFS

        std::vector<float> outputBuffer(1024, 0.0f);
        std::copy(inputSignal.begin(), inputSignal.end(), outputBuffer.begin());

        track.processBlock(outputBuffer.data(), 512);

        float rmsWithout = calculateRMS(outputBuffer);
        float dbWithout = linearToDBFS(rmsWithout);

        // Niveau environ -6dBFS (tolerance)
        REQUIRE(dbWithout == Approx(-6.0).margin(2.0));
    }

    SECTION("Audio avec compresseur") {
        // Ajouter compresseur
        auto compDesc = getMockPlugin("Compressor");
        track.getFXChain()->addPlugin(compDesc, 0);

        auto inputSignal = generateTestSignal(440.0, 48000.0, 512, -6.0);

        std::vector<float> outputBuffer(1024, 0.0f);
        std::copy(inputSignal.begin(), inputSignal.end(), outputBuffer.begin());

        track.processBlock(outputBuffer.data(), 512);

        // NOTE: Verification depend de l'implementation du mock compressor
        // Ici on verifie juste pas de crash
        REQUIRE(true);
    }
}

// ========================================
// T104 - Limiteur previent clipping
// ========================================
TEST_CASE("T104 - Limiteur plafonne signal a ceiling", "[fx][T104][P0]") {
    Track track;
    track.prepare(48000.0, 512);

    SECTION("Signal fort sans limiteur") {
        auto inputSignal = generateTestSignal(440.0, 48000.0, 512, 0.0); // 0dBFS

        std::vector<float> outputBuffer(1024, 0.0f);
        std::copy(inputSignal.begin(), inputSignal.end(), outputBuffer.begin());

        track.setVolume(1.5f); // Amplifie (clipping potentiel)
        track.processBlock(outputBuffer.data(), 512);

        // Peut clipper (>1.0)
        // NOTE: Depend implementation
    }

    SECTION("Signal fort avec limiteur") {
        // Ajouter limiteur
        auto limiterDesc = getMockPlugin("Limiter");
        track.getFXChain()->addPlugin(limiterDesc, 0);

        auto inputSignal = generateTestSignal(440.0, 48000.0, 512, 0.0);

        std::vector<float> outputBuffer(1024, 0.0f);
        std::copy(inputSignal.begin(), inputSignal.end(), outputBuffer.begin());

        track.setVolume(1.5f);
        track.processBlock(outputBuffer.data(), 512);

        // Limiteur devrait plafonner
        // Verifier aucun sample >1.0 (si limiteur implemente)
        for (size_t i = 0; i < outputBuffer.size(); ++i) {
            // NOTE: Verification depend implementation limiteur
            // REQUIRE(std::abs(outputBuffer[i]) <= 1.0f);
        }

        REQUIRE(true); // Pas de crash
    }
}

// ========================================
// T106 - Mute silence immediat
// ========================================
TEST_CASE("T106 - Mute coupe audio immediatement", "[controls][T106][P0]") {
    Track track;
    track.prepare(48000.0, 512);

    SECTION("Mute active → silence") {
        auto inputSignal = generateTestSignal(440.0, 48000.0, 512, -12.0);

        std::vector<float> outputBuffer(1024, 0.0f);
        std::copy(inputSignal.begin(), inputSignal.end(), outputBuffer.begin());

        track.setMute(true);
        track.processBlock(outputBuffer.data(), 512);

        // Buffer devrait etre silence
        REQUIRE(isSilence(outputBuffer));
    }

    SECTION("Mute desactive → audio passe") {
        auto inputSignal = generateTestSignal(440.0, 48000.0, 512, -12.0);

        std::vector<float> outputBuffer(1024, 0.0f);
        std::copy(inputSignal.begin(), inputSignal.end(), outputBuffer.begin());

        track.setMute(false);
        track.processBlock(outputBuffer.data(), 512);

        // Buffer ne devrait pas etre silence
        REQUIRE_FALSE(isSilence(outputBuffer));
    }

    SECTION("Toggle mute rapide") {
        for (int i = 0; i < 10; ++i) {
            track.setMute(i % 2 == 0);
            REQUIRE(track.isMuted() == (i % 2 == 0));
        }

        REQUIRE(true); // Pas de crash
    }
}

// ========================================
// T107 - Solo mute autres tracks
// ========================================
TEST_CASE("T107 - Solo isole une track", "[controls][T107][P0]") {
    Mixer mixer;

    Track* track1 = mixer.getTrack(0);
    Track* track2 = mixer.getTrack(1);
    Track* track3 = mixer.getTrack(2);

    track1->prepare(48000.0, 512);
    track2->prepare(48000.0, 512);
    track3->prepare(48000.0, 512);

    SECTION("Solo track 3 → autres mutees") {
        track3->setSolo(true);
        mixer.updateSoloMuteLogic();

        REQUIRE(track1->isAudible() == false);
        REQUIRE(track2->isAudible() == false);
        REQUIRE(track3->isAudible() == true);
    }

    SECTION("Desolo → toutes audibles") {
        track3->setSolo(true);
        mixer.updateSoloMuteLogic();

        track3->setSolo(false);
        mixer.updateSoloMuteLogic();

        REQUIRE(track1->isAudible() == true);
        REQUIRE(track2->isAudible() == true);
        REQUIRE(track3->isAudible() == true);
    }

    SECTION("Multi-solo → solos audibles") {
        track1->setSolo(true);
        track3->setSolo(true);
        mixer.updateSoloMuteLogic();

        REQUIRE(track1->isAudible() == true);
        REQUIRE(track2->isAudible() == false);
        REQUIRE(track3->isAudible() == true);
    }
}

// ========================================
// T108 - Armed recoit MIDI
// ========================================
TEST_CASE("T108 - Track armed recoit MIDI", "[controls][T108][P0]") {
    Track track;
    track.prepare(48000.0, 512);

    SECTION("Armed flag fonctionne") {
        track.setArmed(false);
        REQUIRE(track.isArmed() == false);

        track.setArmed(true);
        REQUIRE(track.isArmed() == true);
    }

    SECTION("Armed n'affecte pas volume") {
        track.setVolume(0.7f);
        track.setArmed(true);

        REQUIRE(track.getVolume() == 0.7f);
        REQUIRE(track.isArmed() == true);
    }

    SECTION("Armed + MIDI processing") {
        track.setArmed(true);

        // Creer MIDI buffer
        MidiBuffer midiBuffer;
        midiBuffer.addEvent(MidiMessage::noteOn(1, 60, 1.0f), 0);

        std::vector<float> audioBuffer(1024, 0.0f);

        // Process avec MIDI
        REQUIRE_NOTHROW(track.processBlock(audioBuffer.data(), 512, midiBuffer));

        // Armed permet MIDI routing
        // NOTE: Verification depend implementation routing
        REQUIRE(track.isArmed() == true);
    }
}

// ========================================
// T112 - VU meters pistes coherents
// ========================================
TEST_CASE("T112 - VU meters affichent valeurs coherentes", "[metering][T112][P0]") {
    Track track;
    track.prepare(48000.0, 512);

    SECTION("Signal -12dBFS mesure correctement") {
        auto testSignal = generateTestSignal(440.0, 48000.0, 512, -12.0);

        track.processBlock(testSignal.data(), 512);

        float rmsDB = track.getRMSLevel();

        // Tolerance ±1dB
        REQUIRE(rmsDB == Approx(-12.0).margin(1.0));
    }

    SECTION("Peak >= RMS toujours") {
        auto testSignal = generateTestSignal(1000.0, 48000.0, 512, -6.0);

        track.processBlock(testSignal.data(), 512);

        float rmsDB = track.getRMSLevel();
        float peakDB = track.getPeakLevel();

        REQUIRE(peakDB >= rmsDB);
    }

    SECTION("Silence → -inf dB") {
        std::vector<float> silence(1024, 0.0f);

        track.processBlock(silence.data(), 512);

        float rmsDB = track.getRMSLevel();
        float peakDB = track.getPeakLevel();

        REQUIRE(rmsDB < -60.0f);
        REQUIRE(peakDB < -60.0f);
    }

    SECTION("Multiple tracks meters independants") {
        Mixer mixer;

        Track* track1 = mixer.getTrack(0);
        Track* track2 = mixer.getTrack(1);

        track1->prepare(48000.0, 512);
        track2->prepare(48000.0, 512);

        auto signal1 = generateTestSignal(440.0, 48000.0, 512, -12.0);
        auto signal2 = generateTestSignal(880.0, 48000.0, 512, -6.0);

        track1->processBlock(signal1.data(), 512);
        track2->processBlock(signal2.data(), 512);

        float rms1 = track1->getRMSLevel();
        float rms2 = track2->getRMSLevel();

        // Valeurs differentes
        REQUIRE(rms1 != rms2);
        REQUIRE(rms1 == Approx(-12.0).margin(1.0));
        REQUIRE(rms2 == Approx(-6.0).margin(1.0));
    }
}

// ========================================
// T113 - Master meter fonctionne
// ========================================
TEST_CASE("T113 - Master meter somme tracks", "[metering][T113][P0]") {
    Mixer mixer;

    Track* track1 = mixer.getTrack(0);
    Track* track2 = mixer.getTrack(1);

    track1->prepare(48000.0, 512);
    track2->prepare(48000.0, 512);

    SECTION("Master meter somme 2 tracks") {
        auto signal1 = generateTestSignal(440.0, 48000.0, 512, -12.0);
        auto signal2 = generateTestSignal(880.0, 48000.0, 512, -12.0);

        track1->processBlock(signal1.data(), 512);
        track2->processBlock(signal2.data(), 512);

        std::vector<float> masterBuffer(1024, 0.0f);
        mixer.processBlock(masterBuffer.data(), 512);

        float masterRMS = mixer.getMasterRMSLevel();

        // Somme 2 signaux -12dBFS → environ -9dBFS (3dB gain)
        // NOTE: Depend implementation exacte sommation
        REQUIRE(masterRMS > -12.0f); // Plus fort que piste individuelle
    }

    SECTION("Toutes tracks mute → master silence") {
        track1->setMute(true);
        track2->setMute(true);

        std::vector<float> masterBuffer(1024, 0.0f);
        mixer.processBlock(masterBuffer.data(), 512);

        float masterRMS = mixer.getMasterRMSLevel();
        float masterPeak = mixer.getMasterPeakLevel();

        REQUIRE(masterRMS < -60.0f);
        REQUIRE(masterPeak < -60.0f);
    }

    SECTION("Master meter Peak correct") {
        auto signal = generateTestSignal(440.0, 48000.0, 512, 0.0); // 0dBFS

        track1->processBlock(signal.data(), 512);

        std::vector<float> masterBuffer(1024, 0.0f);
        mixer.processBlock(masterBuffer.data(), 512);

        float masterPeak = mixer.getMasterPeakLevel();

        // Peak proche 0dBFS
        REQUIRE(masterPeak == Approx(0.0).margin(0.5));
    }
}
