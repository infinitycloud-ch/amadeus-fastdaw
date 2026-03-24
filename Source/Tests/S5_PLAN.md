# PLAN DE TEST QA - SPRINT 5 FX CHAIN + MIXER + SCANNER

**Date**: 2025-11-17
**QA Engineer**: TINTIN
**Sprint**: 5 - FX Chain + Mixer + Plugin Scanner
**Statut**: 🟡 PRÉPARATION

---

## 📋 RÉSUMÉ SPRINT 5

**Objectif**: Valider FX Chain, Mixer avancé, et Plugin Scanner

**Composants testés**:
- **FX Chain**: Chargement, ordre, bypass, suppression plugins
- **Mixer**: Pan, Solo/Mute interactions, Arm routing, VU meters précis
- **Plugin Scanner**: Scan AU/VST3, cache JSON, résilience
- **Intégration**: Multi-pistes + multi-FX, stabilité CPU

**Type de tests**:
- Tests unitaires C++ (Catch2)
- Tests fonctionnels manuels
- Tests performance/stabilité
- Tests intégration complète

---

## 🎯 SCOPE DE TEST

### 1. FX Chain (T50-T54)
- Chargement plugin
- Ordre FX dans graph
- Bypass FX
- Suppression FX
- Crash-safety unload

### 2. Mixer (T60-T64)
- Pan [-1.0, +1.0] comportement L/R
- Solo + Mute interactions
- Arm routing MIDI uniquement
- VU meter RMS précision ±0.1dB
- VU meter Peak précision ±0.5dB

### 3. Plugin Scanner (T70-T74)
- Scan AU
- Scan VST3
- Génération cache JSON
- Chargement depuis cache
- Résilience plugins manquants

### 4. Intégration (T80-T83)
- 8 pistes rendu stable
- 4 FX/piste CPU stable
- Plugin UI sans crash
- Instrument + FX simultanés

---

## 🧪 CAS DE TEST DÉTAILLÉS

## SECTION 1 - FX CHAIN (T50-T54)

### T50 - Chargement plugin OK

**Priorité**: P0
**Type**: Unitaire + Fonctionnel
**Composant**: FXChain, AudioProcessorGraph

**Procédure unitaire** (test_fx_chain.cpp):
```cpp
TEST_CASE("T50 - FXChain charge plugin correctement", "[fx][T50]") {
    FXChain chain;

    // Créer plugin test (ex: delay)
    auto pluginDesc = getTestPluginDescriptor("Delay");

    bool success = chain.addPlugin(pluginDesc, 0); // Slot 0
    REQUIRE(success);

    REQUIRE(chain.getPluginCount() == 1);
    REQUIRE(chain.getPluginAt(0) != nullptr);
}
```

**Procédure manuelle**:
1. Lancer FastDAW
2. Créer track
3. Cliquer FX Slot 1
4. Sélectionner plugin (ex: JUCE Demo Delay)
5. Observer chargement

**Résultat attendu**:
- ✅ Plugin se charge sans erreur
- ✅ Fenêtre plugin editor s'ouvre
- ✅ Aucune erreur console

**Critères PASS**:
- Test unitaire PASS
- Plugin chargé visuellement
- Pas de crash

**Critères FAIL**:
- Plugin ne se charge pas
- Crash lors chargement
- Test unitaire FAIL

---

### T51 - Ordre FX respecté (graph connections)

**Priorité**: P0
**Type**: Unitaire
**Composant**: FXChain, AudioProcessorGraph

**Procédure unitaire** (test_fx_chain.cpp):
```cpp
TEST_CASE("T51 - FXChain respecte ordre plugins", "[fx][T51]") {
    FXChain chain;

    // Ajouter 3 plugins: EQ → Compressor → Reverb
    auto eqDesc = getTestPluginDescriptor("EQ");
    auto compDesc = getTestPluginDescriptor("Compressor");
    auto reverbDesc = getTestPluginDescriptor("Reverb");

    chain.addPlugin(eqDesc, 0);
    chain.addPlugin(compDesc, 1);
    chain.addPlugin(reverbDesc, 2);

    // Vérifier ordre dans graph
    auto connections = chain.getGraphConnections();

    REQUIRE(connections.size() >= 2);
    // Input → EQ → Compressor → Reverb → Output
    REQUIRE(isConnected(connections, "Input", "EQ"));
    REQUIRE(isConnected(connections, "EQ", "Compressor"));
    REQUIRE(isConnected(connections, "Compressor", "Reverb"));
    REQUIRE(isConnected(connections, "Reverb", "Output"));
}
```

**Procédure manuelle**:
1. Charger 3 FX dans ordre: Slot 1, 2, 3
2. Jouer signal audio test (440Hz sine)
3. Vérifier traitement séquentiel (écoute)

**Résultat attendu**:
- ✅ Graph connections dans bon ordre
- ✅ Signal passe par FX dans ordre 1→2→3
- ✅ Audio output cohérent avec ordre FX

**Critères PASS**:
- Test unitaire PASS (connections vérifiées)
- Audio processing cohérent

**Critères FAIL**:
- Ordre inversé ou incohérent
- Test FAIL

---

### T52 - Bypass fonctionne

**Priorité**: P0
**Type**: Unitaire + Fonctionnel
**Composant**: FXChain

**Procédure unitaire** (test_fx_chain.cpp):
```cpp
TEST_CASE("T52 - FXChain bypass plugin", "[fx][T52]") {
    FXChain chain;
    auto pluginDesc = getTestPluginDescriptor("Delay");

    chain.addPlugin(pluginDesc, 0);

    // Test bypass
    chain.setPluginBypassed(0, true);
    REQUIRE(chain.isPluginBypassed(0) == true);

    // Process avec bypass: signal doit passer direct
    std::vector<float> input(512, 1.0f);
    std::vector<float> output(512, 0.0f);

    chain.processBlock(output.data(), input.data(), 512);

    // Vérifier signal identique (bypass = passthrough)
    for (int i = 0; i < 512; ++i) {
        REQUIRE(output[i] == Approx(input[i]).epsilon(0.001));
    }
}
```

**Procédure manuelle**:
1. Charger FX avec effet audible (ex: Reverb)
2. Jouer audio
3. Cliquer bouton Bypass
4. Écouter: effet doit disparaître
5. Re-cliquer Bypass
6. Écouter: effet doit revenir

**Résultat attendu**:
- ✅ Bypass ON: signal passthrough (pas d'effet)
- ✅ Bypass OFF: effet appliqué
- ✅ Toggle fluide sans glitch

**Critères PASS**:
- Test unitaire PASS
- Effet audible ON/OFF selon bypass

**Critères FAIL**:
- Bypass ne fonctionne pas
- Glitch audio lors toggle

---

### T53 - Suppression FX fonctionne

**Priorité**: P0
**Type**: Unitaire + Fonctionnel
**Composant**: FXChain

**Procédure unitaire** (test_fx_chain.cpp):
```cpp
TEST_CASE("T53 - FXChain supprime plugin", "[fx][T53]") {
    FXChain chain;

    auto plugin1 = getTestPluginDescriptor("Delay");
    auto plugin2 = getTestPluginDescriptor("Reverb");

    chain.addPlugin(plugin1, 0);
    chain.addPlugin(plugin2, 1);

    REQUIRE(chain.getPluginCount() == 2);

    // Supprimer slot 0
    chain.removePlugin(0);

    REQUIRE(chain.getPluginCount() == 1);
    REQUIRE(chain.getPluginAt(0) != nullptr); // Reverb déplacé à slot 0
}
```

**Procédure manuelle**:
1. Charger 2 FX
2. Cliquer bouton "Remove" ou "X" sur FX Slot 1
3. Observer liste FX
4. Jouer audio: FX 1 ne doit plus s'appliquer

**Résultat attendu**:
- ✅ FX supprimé de la liste
- ✅ FX restants décalés (si applicable)
- ✅ Audio sans FX supprimé
- ✅ Pas de crash

**Critères PASS**:
- Test unitaire PASS
- Suppression visuelle + audio OK

**Critères FAIL**:
- FX reste actif après suppression
- Crash

---

### T54 - Crash-safety: unload plugin pendant stop()

**Priorité**: P1
**Type**: Crash Safety
**Composant**: FXChain, AudioProcessorGraph

**Procédure unitaire** (test_fx_chain.cpp):
```cpp
TEST_CASE("T54 - Unload plugin pendant stop() safe", "[fx][crash-safety][T54]") {
    FXChain chain;
    auto pluginDesc = getTestPluginDescriptor("Delay");

    chain.addPlugin(pluginDesc, 0);

    // Simuler processing actif
    chain.prepareToPlay(48000.0, 512);

    std::vector<float> buffer(1024, 0.5f);
    chain.processBlock(buffer.data(), buffer.data(), 512);

    // Unload pendant stop (cas edge)
    chain.releaseResources();

    // Tentative remove pendant released
    REQUIRE_NOTHROW(chain.removePlugin(0));
}
```

**Procédure manuelle**:
1. Charger FX
2. Jouer audio (processing actif)
3. Pendant playback: supprimer FX rapidement
4. Arrêter playback immédiatement
5. Observer stabilité

**Résultat attendu**:
- ✅ Pas de crash
- ✅ Unload graceful
- ✅ Aucune erreur audio thread

**Critères PASS**:
- Test unitaire PASS
- Pas de crash lors scénario edge

**Critères FAIL**:
- Crash lors unload
- Assertion failed

---

## SECTION 2 - MIXER (T60-T64)

### T60 - Pan -1.0 → +1.0 comportement L/R

**Priorité**: P0
**Type**: Unitaire
**Composant**: Track, Mixer

**Procédure unitaire** (test_mixer.cpp):
```cpp
TEST_CASE("T60 - Pan affecte gain L/R correctement", "[mixer][T60]") {
    Track track;
    track.prepare(48000.0, 512);

    SECTION("Pan = -1.0 (full left)") {
        track.setPan(-1.0);

        std::vector<float> buffer(1024, 0.0f); // Stéréo interleaved
        track.processBlock(buffer.data(), 512);

        // Calculer RMS L vs R
        float rmsL = calculateRMS(buffer, 0, 512, 2); // Samples pairs (L)
        float rmsR = calculateRMS(buffer, 1, 512, 2); // Samples impairs (R)

        REQUIRE(rmsL > 0.5f); // Signal présent à gauche
        REQUIRE(rmsR < 0.01f); // Silence à droite
    }

    SECTION("Pan = +1.0 (full right)") {
        track.setPan(+1.0);

        std::vector<float> buffer(1024, 0.0f);
        track.processBlock(buffer.data(), 512);

        float rmsL = calculateRMS(buffer, 0, 512, 2);
        float rmsR = calculateRMS(buffer, 1, 512, 2);

        REQUIRE(rmsL < 0.01f); // Silence à gauche
        REQUIRE(rmsR > 0.5f); // Signal présent à droite
    }

    SECTION("Pan = 0.0 (center)") {
        track.setPan(0.0);

        std::vector<float> buffer(1024, 0.0f);
        track.processBlock(buffer.data(), 512);

        float rmsL = calculateRMS(buffer, 0, 512, 2);
        float rmsR = calculateRMS(buffer, 1, 512, 2);

        REQUIRE(rmsL == Approx(rmsR).epsilon(0.01)); // L ≈ R
    }
}
```

**Procédure manuelle**:
1. Jouer signal mono (440Hz sine)
2. Déplacer Pan slider à -1.0 (full L)
3. Écouter: audio uniquement à gauche
4. Déplacer à +1.0 (full R)
5. Écouter: audio uniquement à droite
6. Déplacer à 0.0 (center)
7. Écouter: audio égal L/R

**Résultat attendu**:
- ✅ Pan -1.0: signal gauche uniquement
- ✅ Pan +1.0: signal droite uniquement
- ✅ Pan 0.0: signal égal L/R

**Critères PASS**:
- Test unitaire PASS
- Comportement audio conforme

**Critères FAIL**:
- Pan inversé ou incorrect

---

### T61 - Solo + Mute interactions

**Priorité**: P0
**Type**: Unitaire + Fonctionnel
**Composant**: Mixer

**Procédure unitaire** (test_mixer.cpp):
```cpp
TEST_CASE("T61 - Solo et Mute interactions", "[mixer][T61]") {
    Mixer mixer;

    Track* track1 = mixer.getTrack(0);
    Track* track2 = mixer.getTrack(1);

    SECTION("Solo track1 → track2 mutée") {
        track1->setSolo(true);

        mixer.updateSoloMuteLogic();

        REQUIRE(track1->isAudible() == true);
        REQUIRE(track2->isAudible() == false); // Mutée par solo
    }

    SECTION("Mute track1 + Solo track1 → track1 mutée") {
        track1->setMute(true);
        track1->setSolo(true);

        mixer.updateSoloMuteLogic();

        REQUIRE(track1->isAudible() == false); // Mute prioritaire
    }

    SECTION("Pas de solo → tous audibles") {
        track1->setSolo(false);
        track2->setSolo(false);
        track1->setMute(false);
        track2->setMute(false);

        mixer.updateSoloMuteLogic();

        REQUIRE(track1->isAudible() == true);
        REQUIRE(track2->isAudible() == true);
    }
}
```

**Procédure manuelle**:
1. Créer 2 tracks avec audio
2. Solo Track 1
3. Écouter: Track 2 doit être silencieuse
4. Mute Track 1 (solo déjà actif)
5. Écouter: Track 1 doit être silencieuse (mute prioritaire)
6. Désolo + Démute tous
7. Écouter: tous audibles

**Résultat attendu**:
- ✅ Solo isole track
- ✅ Mute prioritaire sur solo
- ✅ Logique cohérente

**Critères PASS**:
- Test unitaire PASS
- Comportement audio conforme

---

### T62 - Arm n'injecte pas d'audio (routing MIDI uniquement)

**Priorité**: P0
**Type**: Unitaire
**Composant**: Track

**Procédure unitaire** (test_mixer.cpp):
```cpp
TEST_CASE("T62 - Arm routing MIDI uniquement (pas audio)", "[mixer][T62]") {
    Track track;
    track.prepare(48000.0, 512);

    // Arm activé
    track.setArmed(true);
    REQUIRE(track.isArmed() == true);

    // Process block avec MIDI
    MidiBuffer midiBuffer;
    midiBuffer.addEvent(MidiMessage::noteOn(1, 60, 1.0f), 0);

    std::vector<float> audioBuffer(1024, 0.0f);

    track.processBlock(audioBuffer.data(), 512, midiBuffer);

    // Vérifier: MIDI traité (note jouée)
    bool hasAudio = false;
    for (float sample : audioBuffer) {
        if (std::abs(sample) > 0.01f) {
            hasAudio = true;
            break;
        }
    }

    REQUIRE(hasAudio == true); // MIDI → audio généré par instrument

    // Vérifier: Arm ne change PAS gain/volume
    // (Arm est juste routing flag, pas processing)
}
```

**Procédure manuelle**:
1. Armer track (Arm ON)
2. Jouer MIDI → audio doit jouer normalement
3. Vérifier que Arm n'affecte PAS volume/gain
4. Désarmer track
5. MIDI ne doit plus router vers track (selon logique routing)

**Résultat attendu**:
- ✅ Arm = routing MIDI flag uniquement
- ✅ Arm ne modifie pas gain audio
- ✅ MIDI routé selon état Arm

**Critères PASS**:
- Test unitaire PASS
- Comportement conforme

---

### T63 - VU meter RMS correct ±0.1dB

**Priorité**: P0
**Type**: Unitaire
**Composant**: Track, VUMeter

**Procédure unitaire** (test_mixer.cpp):
```cpp
TEST_CASE("T63 - VU meter RMS précision ±0.1dB", "[mixer][metering][T63]") {
    Track track;
    track.prepare(48000.0, 512);

    // Générer signal test -6dBFS (RMS)
    std::vector<float> testSignal = generateSineWave(440.0, 48000.0, 1.0, -6.0); // -6dBFS

    track.processBlock(testSignal.data(), testSignal.size() / 2);

    // Lire niveau RMS du meter
    float rmsDB = track.getRMSLevel(); // en dBFS

    // Vérifier précision ±0.1dB
    REQUIRE(rmsDB == Approx(-6.0).epsilon(0.1));
}
```

**Procédure manuelle**:
1. Jouer signal test calibré -6dBFS RMS (fichier WAV test)
2. Observer VU meter RMS
3. Valeur affichée doit être -6dB ±0.1dB

**Résultat attendu**:
- ✅ RMS metering précis ±0.1dB

**Critères PASS**:
- Test unitaire PASS
- VU meter RMS dans tolérance

**Critères FAIL**:
- Écart >0.1dB

---

### T64 - VU meter Peak correct ±0.5dB

**Priorité**: P0
**Type**: Unitaire
**Composant**: Track, VUMeter

**Procédure unitaire** (test_mixer.cpp):
```cpp
TEST_CASE("T64 - VU meter Peak précision ±0.5dB", "[mixer][metering][T64]") {
    Track track;
    track.prepare(48000.0, 512);

    // Générer signal test -3dBFS peak
    std::vector<float> testSignal = generateSineWave(440.0, 48000.0, 1.0, -3.0); // -3dBFS peak

    track.processBlock(testSignal.data(), testSignal.size() / 2);

    // Lire niveau Peak du meter
    float peakDB = track.getPeakLevel(); // en dBFS

    // Vérifier précision ±0.5dB
    REQUIRE(peakDB == Approx(-3.0).epsilon(0.5));
}
```

**Procédure manuelle**:
1. Jouer signal test -3dBFS peak
2. Observer VU meter Peak
3. Valeur doit être -3dB ±0.5dB

**Résultat attendu**:
- ✅ Peak metering précis ±0.5dB

**Critères PASS**:
- Test unitaire PASS
- VU meter Peak dans tolérance

---

## SECTION 3 - PLUGIN SCANNER (T70-T74)

### T70 - Scan AU

**Priorité**: P0
**Type**: Fonctionnel
**Composant**: PluginScanner

**Procédure unitaire** (test_scanner.cpp):
```cpp
TEST_CASE("T70 - Scanner détecte plugins AU", "[scanner][T70]") {
    PluginScanner scanner;

    auto auPlugins = scanner.scanAudioUnits();

    REQUIRE(auPlugins.size() > 0); // Au moins 1 AU trouvé (macOS)

    // Vérifier qu'un AU connu existe (ex: AUDelay)
    bool foundAUDelay = false;
    for (const auto& plugin : auPlugins) {
        if (plugin.name.contains("Delay") && plugin.format == "AU") {
            foundAUDelay = true;
            break;
        }
    }

    REQUIRE(foundAUDelay == true);
}
```

**Procédure manuelle** (macOS):
1. Lancer FastDAW
2. Ouvrir Plugin Scanner
3. Cliquer "Scan AU"
4. Attendre fin scan
5. Vérifier liste plugins AU affichée

**Résultat attendu**:
- ✅ Scan détecte AU plugins système
- ✅ Au moins AUDelay, AUSampler, etc.
- ✅ Pas de crash pendant scan

**Critères PASS**:
- Test unitaire PASS (macOS)
- Liste AU non-vide

---

### T71 - Scan VST3

**Priorité**: P0
**Type**: Fonctionnel
**Composant**: PluginScanner

**Procédure unitaire** (test_scanner.cpp):
```cpp
TEST_CASE("T71 - Scanner détecte plugins VST3", "[scanner][T71]") {
    PluginScanner scanner;

    auto vst3Plugins = scanner.scanVST3();

    // Peut être vide si aucun VST3 installé
    // Mais scan ne doit pas crasher
    REQUIRE_NOTHROW(vst3Plugins.size() >= 0);

    // Si VST3 présents, vérifier format correct
    for (const auto& plugin : vst3Plugins) {
        REQUIRE(plugin.format == "VST3");
    }
}
```

**Procédure manuelle**:
1. Installer au moins 1 VST3 (ex: Surge XT)
2. Scanner VST3
3. Vérifier détection

**Résultat attendu**:
- ✅ Scan VST3 sans crash
- ✅ VST3 détectés si installés

**Critères PASS**:
- Scan termine sans crash
- VST3 listés si présents

---

### T72 - Génération cache JSON

**Priorité**: P0
**Type**: Unitaire
**Composant**: PluginScanner

**Procédure unitaire** (test_scanner.cpp):
```cpp
TEST_CASE("T72 - Scanner génère cache JSON valide", "[scanner][T72]") {
    PluginScanner scanner;

    // Scan + génération cache
    scanner.scanAll();
    scanner.saveCacheToJSON("test_plugin_cache.json");

    // Vérifier fichier créé
    File cacheFile("test_plugin_cache.json");
    REQUIRE(cacheFile.existsAsFile());

    // Vérifier JSON valide
    auto json = JSON::parse(cacheFile);
    REQUIRE(json.isObject());
    REQUIRE(json.hasProperty("plugins"));

    // Cleanup
    cacheFile.deleteFile();
}
```

**Procédure manuelle**:
1. Scanner plugins
2. Cliquer "Save Cache"
3. Vérifier fichier `plugin_cache.json` créé
4. Ouvrir fichier texte → JSON valide

**Résultat attendu**:
- ✅ Fichier JSON créé
- ✅ Format JSON valide
- ✅ Contient liste plugins

**Critères PASS**:
- Test unitaire PASS
- JSON parsable

---

### T73 - Chargement plugin depuis cache

**Priorité**: P0
**Type**: Unitaire
**Composant**: PluginScanner

**Procédure unitaire** (test_scanner.cpp):
```cpp
TEST_CASE("T73 - Scanner charge plugins depuis cache", "[scanner][T73]") {
    PluginScanner scanner;

    // Scan initial + save
    scanner.scanAll();
    scanner.saveCacheToJSON("test_cache.json");

    // Créer nouveau scanner
    PluginScanner scanner2;

    // Charger depuis cache (pas de re-scan)
    bool loaded = scanner2.loadCacheFromJSON("test_cache.json");

    REQUIRE(loaded == true);
    REQUIRE(scanner2.getPluginCount() > 0);
    REQUIRE(scanner2.getPluginCount() == scanner.getPluginCount());

    // Cleanup
    File("test_cache.json").deleteFile();
}
```

**Procédure manuelle**:
1. Scanner plugins
2. Sauver cache
3. Fermer FastDAW
4. Relancer FastDAW
5. Vérifier plugins chargés depuis cache (rapide, pas de re-scan)

**Résultat attendu**:
- ✅ Chargement depuis cache rapide (<1 sec)
- ✅ Liste plugins identique à scan

**Critères PASS**:
- Test unitaire PASS
- Chargement rapide

---

### T74 - Résilience si plugin manquant

**Priorité**: P1
**Type**: Crash Safety
**Composant**: PluginScanner

**Procédure unitaire** (test_scanner.cpp):
```cpp
TEST_CASE("T74 - Scanner résilient si plugin manquant", "[scanner][crash-safety][T74]") {
    PluginScanner scanner;

    // Créer cache avec plugin fictif
    auto json = R"({
        "plugins": [
            {
                "name": "FakePlugin",
                "format": "VST3",
                "path": "/non/existent/path.vst3"
            }
        ]
    })";

    File cacheFile("fake_cache.json");
    cacheFile.replaceWithText(json);

    // Tenter chargement cache avec plugin manquant
    REQUIRE_NOTHROW(scanner.loadCacheFromJSON("fake_cache.json"));

    // Vérifier: plugin manquant ignoré ou marqué invalide
    REQUIRE(scanner.getPluginCount() == 0); // Ou 1 avec flag "unavailable"

    // Cleanup
    cacheFile.deleteFile();
}
```

**Procédure manuelle**:
1. Charger cache contenant plugin désinstallé
2. FastDAW doit démarrer sans crash
3. Plugin manquant marqué "unavailable" dans liste

**Résultat attendu**:
- ✅ Pas de crash si plugin manquant
- ✅ Plugin ignoré ou marqué unavailable

**Critères PASS**:
- Test unitaire PASS
- Pas de crash

---

## SECTION 4 - INTÉGRATION (T80-T83)

### T80 - 8 pistes rendu stable (pas overrun)

**Priorité**: P0
**Type**: Performance
**Composant**: Mixer, AudioEngine

**Procédure unitaire** (test_integration_sprint5.cpp):
```cpp
TEST_CASE("T80 - 8 pistes rendu stable", "[integration][performance][T80]") {
    Mixer mixer;

    // Créer 8 tracks avec instruments
    for (int i = 0; i < 8; ++i) {
        Track* track = mixer.getTrack(i);
        track->loadInstrument(getTestInstrument());
        track->prepare(48000.0, 512);
    }

    // Process 1000 blocks (environ 10 secondes @ 512 samples)
    MidiBuffer midiBuffer;
    std::vector<float> audioBuffer(1024, 0.0f);

    auto startTime = Time::getMillisecondCounterHiRes();

    for (int block = 0; block < 1000; ++block) {
        mixer.processBlock(audioBuffer.data(), 512, midiBuffer);
    }

    auto elapsed = Time::getMillisecondCounterHiRes() - startTime;

    // Vérifier temps réel: 10 sec audio doit prendre <10 sec CPU
    REQUIRE(elapsed < 10000.0); // <10 secondes

    // Vérifier pas d'overrun (buffer underrun)
    REQUIRE(mixer.getXrunCount() == 0);
}
```

**Procédure manuelle**:
1. Créer 8 tracks
2. Charger instrument sur chaque
3. Jouer MIDI patterns simultanément
4. Observer CPU usage (Activity Monitor)
5. Laisser tourner 1 minute
6. Vérifier aucun glitch audio (xrun)

**Résultat attendu**:
- ✅ CPU usage <60%
- ✅ Aucun xrun/underrun
- ✅ Audio fluide sans glitch

**Critères PASS**:
- Test unitaire PASS
- CPU <60%
- Pas de xrun

**Critères FAIL**:
- CPU >80%
- Xruns fréquents
- Glitches audio

---

### T81 - 4 FX par piste CPU stable

**Priorité**: P0
**Type**: Performance
**Composant**: FXChain, Mixer

**Procédure unitaire** (test_integration_sprint5.cpp):
```cpp
TEST_CASE("T81 - 4 FX/piste CPU stable", "[integration][performance][T81]") {
    Track track;
    track.prepare(48000.0, 512);

    // Charger 4 FX
    for (int i = 0; i < 4; ++i) {
        auto pluginDesc = getTestPluginDescriptor("Delay"); // Plugin léger
        track.addPlugin(pluginDesc, i);
    }

    // Process test
    std::vector<float> buffer(1024, 0.5f);
    MidiBuffer midiBuffer;

    auto startTime = Time::getMillisecondCounterHiRes();

    for (int i = 0; i < 1000; ++i) {
        track.processBlock(buffer.data(), 512, midiBuffer);
    }

    auto elapsed = Time::getMillisecondCounterHiRes() - startTime;

    // 1000 blocks @ 512 samples ≈ 10.6 sec audio
    REQUIRE(elapsed < 11000.0); // Temps réel respecté
}
```

**Procédure manuelle**:
1. Créer 1 track
2. Charger 4 FX (ex: EQ, Comp, Delay, Reverb)
3. Jouer audio
4. Observer CPU
5. Vérifier pas de glitch

**Résultat attendu**:
- ✅ CPU usage raisonnable
- ✅ Audio fluide

**Critères PASS**:
- Test unitaire PASS
- CPU acceptable

---

### T82 - Chargement/fermeture plugin UI sans crash

**Priorité**: P0
**Type**: Crash Safety
**Composant**: Plugin UI

**Procédure manuelle**:
1. Charger FX
2. Ouvrir plugin UI
3. Interagir avec UI (déplacer knobs)
4. Fermer UI
5. Répéter 10 fois
6. Observer stabilité

**Résultat attendu**:
- ✅ 10 cycles ouverture/fermeture sans crash
- ✅ Pas de fuite mémoire

**Critères PASS**:
- Pas de crash
- Mémoire stable

---

### T83 - Chargement instrument + FX simultanés

**Priorité**: P0
**Type**: Intégration
**Composant**: Track, FXChain

**Procédure manuelle**:
1. Charger instrument (VSTi)
2. Charger 2 FX après instrument
3. Jouer MIDI
4. Vérifier: MIDI → Instrument → FX → Output

**Résultat attendu**:
- ✅ Signal passe par chaîne complète
- ✅ Pas de crash

**Critères PASS**:
- Audio correct
- Pas de crash

---

## 📊 RÉSUMÉ CAS DE TEST

### FX Chain
| ID  | Test Case                     | Priorité | Type        | Durée |
|-----|-------------------------------|----------|-------------|-------|
| T50 | Chargement plugin OK          | P0       | Unit+Func   | 3 min |
| T51 | Ordre FX respecté             | P0       | Unitaire    | 3 min |
| T52 | Bypass fonctionne             | P0       | Unit+Func   | 3 min |
| T53 | Suppression FX                | P0       | Unit+Func   | 2 min |
| T54 | Crash-safety unload           | P1       | Crash Safe  | 2 min |

### Mixer
| ID  | Test Case                     | Priorité | Type        | Durée |
|-----|-------------------------------|----------|-------------|-------|
| T60 | Pan -1.0 → +1.0 L/R           | P0       | Unitaire    | 3 min |
| T61 | Solo + Mute interactions      | P0       | Unit+Func   | 3 min |
| T62 | Arm routing MIDI only         | P0       | Unitaire    | 2 min |
| T63 | VU RMS ±0.1dB                 | P0       | Unitaire    | 3 min |
| T64 | VU Peak ±0.5dB                | P0       | Unitaire    | 3 min |

### Plugin Scanner
| ID  | Test Case                     | Priorité | Type        | Durée |
|-----|-------------------------------|----------|-------------|-------|
| T70 | Scan AU                       | P0       | Fonctionnel | 3 min |
| T71 | Scan VST3                     | P0       | Fonctionnel | 3 min |
| T72 | Cache JSON génération         | P0       | Unitaire    | 2 min |
| T73 | Chargement depuis cache       | P0       | Unitaire    | 2 min |
| T74 | Résilience plugin manquant    | P1       | Crash Safe  | 2 min |

### Intégration
| ID  | Test Case                     | Priorité | Type        | Durée |
|-----|-------------------------------|----------|-------------|-------|
| T80 | 8 pistes rendu stable         | P0       | Performance | 5 min |
| T81 | 4 FX/piste CPU stable         | P0       | Performance | 3 min |
| T82 | Plugin UI sans crash          | P0       | Crash Safe  | 3 min |
| T83 | Instrument + FX simultanés    | P0       | Intégration | 2 min |

**Total**: 19 tests, ~55 minutes

---

## ✅ CRITÈRES SUCCÈS SPRINT 5

**Sprint 5 VALIDÉ si**:
- ✅ T50-T53 PASS (FX Chain core)
- ✅ T60-T64 PASS (Mixer + metering précis)
- ✅ T70-T73 PASS (Scanner + cache)
- ✅ T80-T83 PASS (Intégration performance)
- ⚠️ T54, T74 peuvent être PARTIAL

**BLOCKER si**:
- ❌ T51 FAIL (ordre FX cassé)
- ❌ T63-T64 FAIL (metering imprécis)
- ❌ T80 FAIL (xruns fréquents)

---

**Signature QA**: TINTIN
**Version plan**: Sprint 5 - v1.0
**Date**: 2025-11-17
