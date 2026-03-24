/**
 * test_fx_chain.cpp
 * Sprint 5 - Tests FXChain
 * TINTIN QA
 *
 * Tests T50-T54: Chargement, ordre, bypass, suppression, crash-safety
 */

#include "catch.hpp"
#include "AudioEngine/FXChain.h"
#include "AudioEngine/Track.h"
#include <vector>
#include <cmath>

using namespace FastDAW;

// ========================================
// Helper functions
// ========================================

/**
 * Génère descripteur plugin test (mock)
 * NOTE: À remplacer par vraie implémentation selon architecture JUCE
 */
PluginDescription getTestPluginDescriptor(const String& name) {
    PluginDescription desc;
    desc.name = name;
    desc.pluginFormatName = "Internal"; // ou "VST3", "AU"
    desc.category = "Fx";
    desc.manufacturerName = "Test";
    desc.version = "1.0";
    desc.fileOrIdentifier = name; // Mock ID
    desc.numInputChannels = 2;
    desc.numOutputChannels = 2;
    desc.isInstrument = false;
    return desc;
}

/**
 * Vérifie si deux nodes sont connectés dans graph
 */
bool isConnected(const std::vector<GraphConnection>& connections,
                 const String& sourceNode,
                 const String& destNode) {
    for (const auto& conn : connections) {
        if (conn.source.contains(sourceNode) && conn.dest.contains(destNode)) {
            return true;
        }
    }
    return false;
}

/**
 * Calcule RMS d'un buffer
 */
float calculateRMS(const std::vector<float>& buffer) {
    double sum = 0.0;
    for (float sample : buffer) {
        sum += sample * sample;
    }
    return static_cast<float>(std::sqrt(sum / buffer.size()));
}

// ========================================
// T50 - Chargement plugin OK
// ========================================
TEST_CASE("T50 - FXChain charge plugin correctement", "[fx][T50][P0]") {
    FXChain chain;
    chain.prepare(48000.0, 512);

    SECTION("Ajout plugin slot 0") {
        auto pluginDesc = getTestPluginDescriptor("TestDelay");

        bool success = chain.addPlugin(pluginDesc, 0);
        REQUIRE(success == true);

        REQUIRE(chain.getPluginCount() == 1);
        REQUIRE(chain.getPluginAt(0) != nullptr);
    }

    SECTION("Nom plugin correct") {
        auto pluginDesc = getTestPluginDescriptor("TestReverb");
        chain.addPlugin(pluginDesc, 0);

        auto* plugin = chain.getPluginAt(0);
        REQUIRE(plugin != nullptr);
        REQUIRE(plugin->getName() == "TestReverb");
    }

    SECTION("Slot invalide retourne false") {
        auto pluginDesc = getTestPluginDescriptor("Test");

        // Slot négatif
        bool success1 = chain.addPlugin(pluginDesc, -1);
        REQUIRE(success1 == false);

        // Slot trop grand
        bool success2 = chain.addPlugin(pluginDesc, 100);
        REQUIRE(success2 == false);
    }
}

// ========================================
// T51 - Ordre FX respecté (graph connections)
// ========================================
TEST_CASE("T51 - FXChain respecte ordre plugins", "[fx][T51][P0]") {
    FXChain chain;
    chain.prepare(48000.0, 512);

    SECTION("3 plugins ordre séquentiel") {
        auto eqDesc = getTestPluginDescriptor("EQ");
        auto compDesc = getTestPluginDescriptor("Compressor");
        auto reverbDesc = getTestPluginDescriptor("Reverb");

        chain.addPlugin(eqDesc, 0);
        chain.addPlugin(compDesc, 1);
        chain.addPlugin(reverbDesc, 2);

        REQUIRE(chain.getPluginCount() == 3);

        // Vérifier ordre dans graph
        auto connections = chain.getGraphConnections();

        // Doit avoir au moins 2 connexions inter-plugins
        REQUIRE(connections.size() >= 2);

        // Ordre attendu: Input → EQ → Compressor → Reverb → Output
        REQUIRE(isConnected(connections, "Input", "EQ"));
        REQUIRE(isConnected(connections, "EQ", "Compressor"));
        REQUIRE(isConnected(connections, "Compressor", "Reverb"));
        REQUIRE(isConnected(connections, "Reverb", "Output"));
    }

    SECTION("Ordre preservation après suppression") {
        auto plugin1 = getTestPluginDescriptor("Plugin1");
        auto plugin2 = getTestPluginDescriptor("Plugin2");
        auto plugin3 = getTestPluginDescriptor("Plugin3");

        chain.addPlugin(plugin1, 0);
        chain.addPlugin(plugin2, 1);
        chain.addPlugin(plugin3, 2);

        // Supprimer plugin milieu
        chain.removePlugin(1);

        // Ordre restant: Plugin1 → Plugin3
        auto connections = chain.getGraphConnections();
        REQUIRE(isConnected(connections, "Plugin1", "Plugin3"));
    }
}

// ========================================
// T52 - Bypass fonctionne
// ========================================
TEST_CASE("T52 - FXChain bypass plugin", "[fx][T52][P0]") {
    FXChain chain;
    chain.prepare(48000.0, 512);

    auto pluginDesc = getTestPluginDescriptor("TestGain");
    chain.addPlugin(pluginDesc, 0);

    SECTION("Bypass activé → signal passthrough") {
        chain.setPluginBypassed(0, true);
        REQUIRE(chain.isPluginBypassed(0) == true);

        // Générer signal test
        std::vector<float> input(512);
        for (int i = 0; i < 512; ++i) {
            input[i] = std::sin(2.0 * M_PI * 440.0 * i / 48000.0);
        }

        std::vector<float> output(512, 0.0f);

        chain.processBlock(output.data(), input.data(), 512);

        // Vérifier signal identique (bypass = passthrough)
        for (int i = 0; i < 512; ++i) {
            REQUIRE(output[i] == Approx(input[i]).epsilon(0.001));
        }
    }

    SECTION("Bypass désactivé → plugin traite signal") {
        chain.setPluginBypassed(0, false);
        REQUIRE(chain.isPluginBypassed(0) == false);

        std::vector<float> input(512, 1.0f);
        std::vector<float> output(512, 0.0f);

        chain.processBlock(output.data(), input.data(), 512);

        // Signal traité (peut être différent selon plugin)
        // Test basique: output doit exister
        float rms = calculateRMS(output);
        REQUIRE(rms > 0.0f);
    }

    SECTION("Toggle bypass multiple fois") {
        for (int i = 0; i < 10; ++i) {
            chain.setPluginBypassed(0, (i % 2 == 0));
            REQUIRE(chain.isPluginBypassed(0) == (i % 2 == 0));
        }

        // Pas de crash
        REQUIRE(true);
    }
}

// ========================================
// T53 - Suppression FX fonctionne
// ========================================
TEST_CASE("T53 - FXChain supprime plugin", "[fx][T53][P0]") {
    FXChain chain;
    chain.prepare(48000.0, 512);

    SECTION("Suppression plugin unique") {
        auto pluginDesc = getTestPluginDescriptor("TestPlugin");
        chain.addPlugin(pluginDesc, 0);

        REQUIRE(chain.getPluginCount() == 1);

        chain.removePlugin(0);

        REQUIRE(chain.getPluginCount() == 0);
    }

    SECTION("Suppression avec décalage slots") {
        auto plugin1 = getTestPluginDescriptor("Plugin1");
        auto plugin2 = getTestPluginDescriptor("Plugin2");
        auto plugin3 = getTestPluginDescriptor("Plugin3");

        chain.addPlugin(plugin1, 0);
        chain.addPlugin(plugin2, 1);
        chain.addPlugin(plugin3, 2);

        REQUIRE(chain.getPluginCount() == 3);

        // Supprimer slot 0
        chain.removePlugin(0);

        REQUIRE(chain.getPluginCount() == 2);

        // Plugin2 devrait maintenant être au slot 0
        auto* pluginAtSlot0 = chain.getPluginAt(0);
        REQUIRE(pluginAtSlot0 != nullptr);
        REQUIRE(pluginAtSlot0->getName() == "Plugin2");
    }

    SECTION("Suppression slot invalide ne crash pas") {
        auto pluginDesc = getTestPluginDescriptor("Test");
        chain.addPlugin(pluginDesc, 0);

        REQUIRE_NOTHROW(chain.removePlugin(5)); // Slot invalide
        REQUIRE(chain.getPluginCount() == 1); // Pas affecté
    }
}

// ========================================
// T54 - Crash-safety: unload plugin pendant stop()
// ========================================
TEST_CASE("T54 - Unload plugin pendant stop() safe", "[fx][crash-safety][T54][P1]") {
    FXChain chain;

    auto pluginDesc = getTestPluginDescriptor("TestPlugin");
    chain.addPlugin(pluginDesc, 0);

    SECTION("Unload après releaseResources()") {
        chain.prepareToPlay(48000.0, 512);

        // Simuler processing
        std::vector<float> buffer(512, 0.5f);
        chain.processBlock(buffer.data(), buffer.data(), 512);

        // Release resources (stop)
        chain.releaseResources();

        // Tentative remove après stop
        REQUIRE_NOTHROW(chain.removePlugin(0));
    }

    SECTION("Unload pendant processing (edge case)") {
        chain.prepareToPlay(48000.0, 512);

        // Process 1 block
        std::vector<float> buffer(512, 0.5f);
        chain.processBlock(buffer.data(), buffer.data(), 512);

        // Unload immédiatement (simule UI action rapide)
        REQUIRE_NOTHROW(chain.removePlugin(0));

        // Vérifier état cohérent
        REQUIRE(chain.getPluginCount() == 0);
    }

    SECTION("Multiple unload rapides") {
        // Charger 3 plugins
        for (int i = 0; i < 3; ++i) {
            chain.addPlugin(getTestPluginDescriptor("Plugin" + String(i)), i);
        }

        chain.prepareToPlay(48000.0, 512);

        // Supprimer tous rapidement
        REQUIRE_NOTHROW({
            chain.removePlugin(0);
            chain.removePlugin(0);
            chain.removePlugin(0);
        });

        REQUIRE(chain.getPluginCount() == 0);
    }
}
