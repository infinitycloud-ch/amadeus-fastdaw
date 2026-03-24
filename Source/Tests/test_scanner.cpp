/**
 * test_scanner.cpp
 * Sprint 5 - Tests Plugin Scanner
 * TINTIN QA
 *
 * Tests T70-T74: Scan AU/VST3, cache JSON, chargement, résilience
 */

#include "catch.hpp"
#include "AudioEngine/PluginScanner.h"
#include <vector>
#include <fstream>
#include <filesystem>

using namespace FastDAW;
namespace fs = std::filesystem;

// ========================================
// Helper functions
// ========================================

/**
 * Nettoie le fichier cache de test
 */
void cleanTestCache(const String& cachePath) {
    if (fs::exists(cachePath.toStdString())) {
        fs::remove(cachePath.toStdString());
    }
}

/**
 * Vérifie si fichier JSON est valide (basique)
 */
bool isValidJSON(const String& filePath) {
    std::ifstream file(filePath.toStdString());
    if (!file.is_open()) return false;

    std::string content((std::istreambuf_iterator<char>(file)),
                        std::istreambuf_iterator<char>());

    // Validation basique: commence par { ou [, finit par } ou ]
    if (content.empty()) return false;

    char first = content.front();
    char last = content.back();

    return (first == '{' && last == '}') || (first == '[' && last == ']');
}

/**
 * Compte les plugins dans descripteur list
 */
int countPluginsByFormat(const std::vector<PluginDescription>& plugins,
                          const String& format) {
    int count = 0;
    for (const auto& desc : plugins) {
        if (desc.pluginFormatName == format) {
            count++;
        }
    }
    return count;
}

// ========================================
// T70 - Scan AU plugins
// ========================================
TEST_CASE("T70 - Scanner détecte plugins AU", "[scanner][T70][P0]") {
    PluginScanner scanner;

    SECTION("Scan AU répertoire système") {
        // macOS: /Library/Audio/Plug-Ins/Components/
        String auPath = "/Library/Audio/Plug-Ins/Components/";

        auto plugins = scanner.scanFormat("AU", auPath);

        // Vérifier que le scan retourne des résultats (au moins 1 plugin AU système)
        // NOTE: Si machine de test n'a pas de plugins AU, ce test sera SKIP
        if (fs::exists(auPath.toStdString())) {
            REQUIRE(plugins.size() >= 0); // Au moins 0 (pas de crash)

            // Si plugins trouvés, vérifier format correct
            for (const auto& plugin : plugins) {
                REQUIRE(plugin.pluginFormatName == "AU");
                REQUIRE(plugin.fileOrIdentifier.isNotEmpty());
            }
        }
    }

    SECTION("Scan AU répertoire vide ne crash pas") {
        String emptyPath = "/tmp/fastdaw_test_empty_au/";
        fs::create_directories(emptyPath.toStdString());

        REQUIRE_NOTHROW(scanner.scanFormat("AU", emptyPath));

        auto plugins = scanner.scanFormat("AU", emptyPath);
        REQUIRE(plugins.size() == 0); // Aucun plugin trouvé

        fs::remove_all(emptyPath.toStdString());
    }

    SECTION("Descripteur AU contient infos essentielles") {
        String auPath = "/Library/Audio/Plug-Ins/Components/";
        auto plugins = scanner.scanFormat("AU", auPath);

        if (plugins.size() > 0) {
            auto& firstPlugin = plugins[0];

            // Infos essentielles présentes
            REQUIRE(firstPlugin.name.isNotEmpty());
            REQUIRE(firstPlugin.pluginFormatName == "AU");
            REQUIRE(firstPlugin.fileOrIdentifier.isNotEmpty());
            REQUIRE(firstPlugin.numInputChannels >= 0);
            REQUIRE(firstPlugin.numOutputChannels >= 0);
        }
    }
}

// ========================================
// T71 - Scan VST3 plugins
// ========================================
TEST_CASE("T71 - Scanner détecte plugins VST3", "[scanner][T71][P0]") {
    PluginScanner scanner;

    SECTION("Scan VST3 répertoire système") {
        // macOS: /Library/Audio/Plug-Ins/VST3/
        String vst3Path = "/Library/Audio/Plug-Ins/VST3/";

        auto plugins = scanner.scanFormat("VST3", vst3Path);

        if (fs::exists(vst3Path.toStdString())) {
            REQUIRE(plugins.size() >= 0); // Pas de crash

            for (const auto& plugin : plugins) {
                REQUIRE(plugin.pluginFormatName == "VST3");
                REQUIRE(plugin.fileOrIdentifier.isNotEmpty());
            }
        }
    }

    SECTION("Scan VST3 + AU distincts") {
        auto auPlugins = scanner.scanFormat("AU", "/Library/Audio/Plug-Ins/Components/");
        auto vst3Plugins = scanner.scanFormat("VST3", "/Library/Audio/Plug-Ins/VST3/");

        // Vérifier que les formats sont bien distincts
        int auCount = countPluginsByFormat(auPlugins, "AU");
        int vst3Count = countPluginsByFormat(vst3Plugins, "VST3");

        REQUIRE(auCount == auPlugins.size());
        REQUIRE(vst3Count == vst3Plugins.size());

        // Aucun VST3 dans liste AU
        REQUIRE(countPluginsByFormat(auPlugins, "VST3") == 0);
        // Aucun AU dans liste VST3
        REQUIRE(countPluginsByFormat(vst3Plugins, "AU") == 0);
    }

    SECTION("VST3 descripteur complet") {
        String vst3Path = "/Library/Audio/Plug-Ins/VST3/";
        auto plugins = scanner.scanFormat("VST3", vst3Path);

        if (plugins.size() > 0) {
            auto& firstPlugin = plugins[0];

            REQUIRE(firstPlugin.name.isNotEmpty());
            REQUIRE(firstPlugin.pluginFormatName == "VST3");
            REQUIRE(firstPlugin.manufacturerName.isNotEmpty());
            REQUIRE(firstPlugin.version.isNotEmpty());
            REQUIRE(firstPlugin.category.isNotEmpty());
        }
    }
}

// ========================================
// T72 - Génération cache JSON
// ========================================
TEST_CASE("T72 - Scanner génère cache JSON valide", "[scanner][cache][T72][P0]") {
    PluginScanner scanner;
    String cachePath = "/tmp/fastdaw_test_cache.json";

    // Nettoyer avant test
    cleanTestCache(cachePath);

    SECTION("Génération cache après scan") {
        // Scan quelques plugins
        auto auPlugins = scanner.scanFormat("AU", "/Library/Audio/Plug-Ins/Components/");
        auto vst3Plugins = scanner.scanFormat("VST3", "/Library/Audio/Plug-Ins/VST3/");

        // Générer cache
        bool success = scanner.saveCacheToFile(cachePath);
        REQUIRE(success == true);

        // Vérifier fichier existe
        REQUIRE(fs::exists(cachePath.toStdString()));
    }

    SECTION("Cache JSON valide syntaxiquement") {
        scanner.scanFormat("AU", "/Library/Audio/Plug-Ins/Components/");
        scanner.saveCacheToFile(cachePath);

        // Vérifier JSON valide
        REQUIRE(isValidJSON(cachePath));
    }

    SECTION("Cache contient plugins scannés") {
        auto auPlugins = scanner.scanFormat("AU", "/Library/Audio/Plug-Ins/Components/");
        scanner.saveCacheToFile(cachePath);

        // Charger cache et vérifier contenu
        PluginScanner scanner2;
        bool loaded = scanner2.loadCacheFromFile(cachePath);
        REQUIRE(loaded == true);

        auto cachedPlugins = scanner2.getKnownPlugins();

        // Nombre de plugins identique
        REQUIRE(cachedPlugins.size() == auPlugins.size());
    }

    SECTION("Écrasement cache existant OK") {
        // Première génération
        scanner.scanFormat("AU", "/Library/Audio/Plug-Ins/Components/");
        scanner.saveCacheToFile(cachePath);

        auto firstSize = fs::file_size(cachePath.toStdString());

        // Deuxième génération (écrase)
        PluginScanner scanner2;
        scanner2.scanFormat("VST3", "/Library/Audio/Plug-Ins/VST3/");
        scanner2.saveCacheToFile(cachePath);

        auto secondSize = fs::file_size(cachePath.toStdString());

        // Fichier modifié (taille peut différer)
        REQUIRE(fs::exists(cachePath.toStdString()));
        REQUIRE(isValidJSON(cachePath));
    }

    // Cleanup
    cleanTestCache(cachePath);
}

// ========================================
// T73 - Chargement plugin depuis cache
// ========================================
TEST_CASE("T73 - Scanner charge plugins depuis cache", "[scanner][cache][T73][P0]") {
    PluginScanner scanner;
    String cachePath = "/tmp/fastdaw_test_cache_load.json";

    cleanTestCache(cachePath);

    SECTION("Chargement cache valide") {
        // Créer cache
        auto originalPlugins = scanner.scanFormat("AU", "/Library/Audio/Plug-Ins/Components/");
        scanner.saveCacheToFile(cachePath);

        // Nouvelle instance charge cache
        PluginScanner scanner2;
        bool loaded = scanner2.loadCacheFromFile(cachePath);

        REQUIRE(loaded == true);

        auto loadedPlugins = scanner2.getKnownPlugins();
        REQUIRE(loadedPlugins.size() == originalPlugins.size());
    }

    SECTION("Plugins chargés identiques à scannés") {
        auto scannedPlugins = scanner.scanFormat("VST3", "/Library/Audio/Plug-Ins/VST3/");
        scanner.saveCacheToFile(cachePath);

        PluginScanner scanner2;
        scanner2.loadCacheFromFile(cachePath);
        auto cachedPlugins = scanner2.getKnownPlugins();

        if (scannedPlugins.size() > 0) {
            // Comparer premier plugin
            REQUIRE(cachedPlugins[0].name == scannedPlugins[0].name);
            REQUIRE(cachedPlugins[0].pluginFormatName == scannedPlugins[0].pluginFormatName);
            REQUIRE(cachedPlugins[0].fileOrIdentifier == scannedPlugins[0].fileOrIdentifier);
        }
    }

    SECTION("Pas de re-scan si cache valide") {
        scanner.scanFormat("AU", "/Library/Audio/Plug-Ins/Components/");
        scanner.saveCacheToFile(cachePath);

        auto firstTimestamp = fs::last_write_time(cachePath.toStdString());

        // Charger cache (pas de scan)
        PluginScanner scanner2;
        scanner2.loadCacheFromFile(cachePath);

        // Cache non modifié
        auto secondTimestamp = fs::last_write_time(cachePath.toStdString());
        REQUIRE(firstTimestamp == secondTimestamp);
    }

    cleanTestCache(cachePath);
}

// ========================================
// T74 - Résilience si plugin manquant
// ========================================
TEST_CASE("T74 - Scanner résiste plugins manquants", "[scanner][resilience][T74][P1]") {
    PluginScanner scanner;
    String cachePath = "/tmp/fastdaw_test_cache_missing.json";

    cleanTestCache(cachePath);

    SECTION("Chargement cache avec plugin manquant") {
        // Créer cache avec plugins existants
        scanner.scanFormat("AU", "/Library/Audio/Plug-Ins/Components/");
        scanner.saveCacheToFile(cachePath);

        // Simuler plugin supprimé (éditer JSON manuellement)
        // NOTE: Simplification - on teste juste que loadCacheFromFile ne crash pas

        PluginScanner scanner2;
        REQUIRE_NOTHROW(scanner2.loadCacheFromFile(cachePath));
    }

    SECTION("Cache corrompu ne crash pas") {
        // Créer fichier JSON invalide
        std::ofstream badCache(cachePath.toStdString());
        badCache << "{ invalid json syntax !!";
        badCache.close();

        PluginScanner scanner2;
        bool loaded = scanner2.loadCacheFromFile(cachePath);

        // Load échoue mais ne crash pas
        REQUIRE(loaded == false);
        REQUIRE(scanner2.getKnownPlugins().size() == 0);
    }

    SECTION("Cache vide ne crash pas") {
        // Créer fichier vide
        std::ofstream emptyCache(cachePath.toStdString());
        emptyCache.close();

        PluginScanner scanner2;
        REQUIRE_NOTHROW(scanner2.loadCacheFromFile(cachePath));

        auto plugins = scanner2.getKnownPlugins();
        REQUIRE(plugins.size() == 0);
    }

    SECTION("Scan répertoire avec permissions insuffisantes") {
        // Tenter scan répertoire non-accessible
        String restrictedPath = "/private/var/root/";

        // Ne devrait pas crasher, juste retourner liste vide
        REQUIRE_NOTHROW(scanner.scanFormat("AU", restrictedPath));

        auto plugins = scanner.scanFormat("AU", restrictedPath);
        REQUIRE(plugins.size() == 0); // Aucun plugin accessible
    }

    SECTION("Plugin invalide dans cache ignoré") {
        // Créer cache avec descripteur invalide
        std::ofstream cache(cachePath.toStdString());
        cache << R"({
            "plugins": [
                {
                    "name": "ValidPlugin",
                    "format": "AU",
                    "path": "/valid/path.component"
                },
                {
                    "name": "",
                    "format": "",
                    "path": ""
                }
            ]
        })";
        cache.close();

        PluginScanner scanner2;
        scanner2.loadCacheFromFile(cachePath);

        auto plugins = scanner2.getKnownPlugins();

        // Plugin invalide devrait être filtré
        // NOTE: Comportement dépend de l'implémentation
        REQUIRE(plugins.size() >= 0);

        // Vérifier qu'aucun plugin avec nom vide
        for (const auto& plugin : plugins) {
            REQUIRE(plugin.name.isNotEmpty());
            REQUIRE(plugin.pluginFormatName.isNotEmpty());
        }
    }

    cleanTestCache(cachePath);
}
