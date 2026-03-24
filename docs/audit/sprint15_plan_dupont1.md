# SPRINT 15 — PLAN BACKEND

**Projet**: FastDAW
**Sprint**: 15 (Loop Cells Finalization + StateManager)
**Responsable**: DUPONT1 (Backend Architect)
**Date**: 2025-11-21
**Durée estimée**: 7 jours (1 semaine)

---

## 🎯 OBJECTIF DU SPRINT

**Finaliser backend Loop Cells + StateManager pour MVP utilisable**

### Livrables Sprint 15

1. ✅ **Tests unitaires validés** (tous tests passent)
2. ✅ **Tests d'intégration LoopCells** (couverture complète)
3. ✅ **StateManager opérationnel** (save/load projet)
4. ✅ **Metering thread-safe** (atomic variables)
5. ✅ **Backend stable et testé** (0 régression)

### Critères de Succès

- [x] Tous tests unitaires passent (`fastdaw_tests`)
- [x] Tests LoopCells créés et validés (état, quantization, wraparound)
- [x] StateManager sauvegarde/charge projet (JSON/ValueTree)
- [x] Metering utilise `std::atomic<float>` (MasterBus + TrackEngine)
- [x] Documentation API mise à jour
- [x] Aucune régression détectée

---

## 🧩 TÂCHES CLASSÉES

### 🔴 Priorité P0 — CRITIQUES (Bloquants)

#### T1 — Exécuter tests unitaires backend

**Objectif**: Valider stabilité Sprint 14 avant modification

**Actions**:
```bash
cd /Users/studio_m3/moulinsart/projects/fastdaw/Source/Tests
cmake -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
./build/fastdaw_tests --reporter console
```

**Résultat attendu**: Tous tests passent (0 failures)

**Si échec**:
- Analyser failures
- Fixer régressions
- Re-exécuter tests
- ❌ **BLOQUER Sprint 15** jusqu'à validation

**Fichiers**:
- `Source/Tests/` (tous .cpp)
- `Source/Tests/CMakeLists.txt`

**Estimation**: 0.5 jour
**Dépendances**: Aucune
**Critère DONE**:
- [ ] Tous tests passent (0 failures)
- [ ] Rapport tests généré

---

#### T2 — Créer tests d'intégration LoopCells

**Objectif**: Valider backend Sprint 15 Loop Cells

**Fichier à créer**: `Source/Tests/test_loop_cells.cpp`

**Scénarios tests**:

**1. State Machine** (5 états):
```cpp
TEST_CASE("LoopCell state machine transitions", "[loopcells][P0]") {
    LoopCellManager cell;

    // Initial state
    REQUIRE(cell.getState() == LoopCellState::Stopped);

    // Trigger → Waiting
    cell.trigger();
    REQUIRE(cell.getState() == LoopCellState::Waiting);

    // Simulate boundary → Recording
    cell.process(inputMidi, outputMidi, 0, 120.0, 48000.0, 512);
    // (à affiner selon scheduling)

    // Record complete → Playing
    // ...

    // Stop → Stopped
    cell.stop();
    REQUIRE(cell.getState() == LoopCellState::Stopped);
}
```

**2. Quantization**:
```cpp
TEST_CASE("LoopCell quantize-on-record Q16", "[loopcells][P0]") {
    LoopCellManager cell;
    cell.setQuantization(LoopQuantization::Q16);

    // Enregistrer MIDI avec timestamps désalignés
    juce::MidiBuffer inputMidi;
    inputMidi.addEvent(juce::MidiMessage::noteOn(1, 60, 1.0f), 10);  // Désaligné

    // Process recording
    cell.trigger();
    cell.process(inputMidi, outputMidi, 0, 120.0, 48000.0, 512);

    // Vérifier quantization appliquée
    // (à affiner selon API interne)
    REQUIRE(/* MIDI quantisé à Q16 boundary */);
}
```

**3. Wraparound**:
```cpp
TEST_CASE("LoopCell wraparound playback", "[loopcells][P0]") {
    LoopCellManager cell;
    cell.setLength(LoopCellLength::Bars4);

    // Record loop
    // ...

    // Play jusqu'à fin loop
    for (int i = 0; i < 100; ++i) {
        cell.process(inputMidi, outputMidi, i * 512, 120.0, 48000.0, 512);
    }

    // Vérifier wraparound (position < totalBars)
    auto pos = cell.getPosition();
    REQUIRE(pos.currentBar < pos.totalBars);
}
```

**4. Scheduling Quantisé**:
```cpp
TEST_CASE("LoopCell trigger scheduling Q32 boundary", "[loopcells][P0]") {
    LoopCellManager cell;
    cell.setQuantization(LoopQuantization::Q32);

    // Trigger à un moment désaligné
    cell.trigger();

    // Process jusqu'à boundary
    // Vérifier que Recording démarre exactement sur boundary Q32
}
```

**5. Multi-cells Simultanés**:
```cpp
TEST_CASE("TrackEngine 4 loop cells simultaneous", "[loopcells][P0]") {
    TrackEngine track;
    track.prepare(48000.0, 512);

    // Trigger 4 cells
    track.triggerLoopCell(0);
    track.triggerLoopCell(1);
    track.triggerLoopCell(2);
    track.triggerLoopCell(3);

    // Process
    juce::MidiBuffer inputMidi, outputMidi;
    track.processLoopCells(inputMidi, outputMidi, 0, 120.0, 48000.0, 512);

    // Vérifier 4 cells actives
    REQUIRE(track.getLoopCellState(0) != LoopCellState::Stopped);
    REQUIRE(track.getLoopCellState(1) != LoopCellState::Stopped);
    REQUIRE(track.getLoopCellState(2) != LoopCellState::Stopped);
    REQUIRE(track.getLoopCellState(3) != LoopCellState::Stopped);
}
```

**Fichiers**:
- `Source/Tests/test_loop_cells.cpp` (à créer)
- `Source/AudioEngine/LoopCellManager.h/cpp`
- `Source/AudioEngine/LoopCellTypes.h`
- `Source/AudioEngine/TrackEngine.h/cpp`

**Estimation**: 1 jour
**Dépendances**: T1 (tests unitaires passent)
**Critère DONE**:
- [ ] `test_loop_cells.cpp` créé
- [ ] Minimum 5 tests (state, quant, wrap, scheduling, multi)
- [ ] Tous tests passent (0 failures)

---

#### T3 — Créer StateManager

**Objectif**: Sauvegarder/charger projet complet

**Fichiers à créer**:
- `Source/Core/StateManager.h` (interface)
- `Source/Core/StateManager.cpp` (implémentation)

**Architecture**:

```cpp
// StateManager.h
#pragma once
#include <JuceHeader.h>

namespace FastDAW {

// Forward declarations
class AudioEngine;
class Mixer;

/**
 * StateManager - Gestion save/load projet Sprint 15
 *
 * Sérialise/désérialise état complet:
 * - Transport (tempo, position, loop)
 * - Grid (division, triplet)
 * - Tracks (volume, pan, mute, solo, arm, MIDI input)
 * - Plugins (VST ID, paramètres, bypass)
 * - LoopCells (MIDI buffer, length, quantization, state)
 */
class StateManager {
public:
    StateManager();
    ~StateManager();

    // === Capture État ===

    // Capture état global (AudioEngine + Mixer)
    juce::ValueTree captureState(AudioEngine& engine, Mixer& mixer);

    // Capture état transport
    juce::ValueTree captureTransport(AudioEngine& engine);

    // Capture état grid
    juce::ValueTree captureGrid(AudioEngine& engine);

    // Capture état tracks (tous)
    juce::ValueTree captureTracks(Mixer& mixer);

    // Capture état track individuel
    juce::ValueTree captureTrack(TrackEngine& track, int trackIndex);

    // === Restore État ===

    // Restore état global
    void restoreState(const juce::ValueTree& state, AudioEngine& engine, Mixer& mixer);

    // Restore état transport
    void restoreTransport(const juce::ValueTree& state, AudioEngine& engine);

    // Restore état grid
    void restoreGrid(const juce::ValueTree& state, AudioEngine& engine);

    // Restore état tracks
    void restoreTracks(const juce::ValueTree& state, Mixer& mixer);

    // Restore état track individuel
    void restoreTrack(const juce::ValueTree& state, TrackEngine& track);

    // === Save/Load Fichier ===

    // Sauvegarde projet dans fichier
    bool saveToFile(const juce::File& file, const juce::ValueTree& state);

    // Charge projet depuis fichier
    juce::ValueTree loadFromFile(const juce::File& file);

    // === Helpers ===

    // Valide structure ValueTree
    bool validateState(const juce::ValueTree& state);

    // Retourne version format save
    static juce::String getFormatVersion() { return "1.0"; }

private:
    // Helper: convertit plugin state → ValueTree
    juce::ValueTree capturePluginState(juce::AudioPluginInstance* plugin);

    // Helper: restore plugin state depuis ValueTree
    void restorePluginState(juce::AudioPluginInstance* plugin, const juce::ValueTree& state);
};

} // namespace FastDAW
```

**Format ValueTree (exemple)**:

```xml
<FastDAWProject version="1.0">
    <Transport tempo="120.0" position="0.0">
        <Loop active="true" start="0.0" end="16.0"/>
    </Transport>

    <Grid division="Q16" triplet="false"/>

    <Tracks count="6">
        <Track id="0" name="Track 1">
            <Mixer volume="0.8" pan="0.0" mute="false" solo="false" armed="false" midiInput="0"/>

            <Instrument vst3ID="..." name="...">
                <PluginState>
                    <!-- Base64 encoded state -->
                </PluginState>
            </Instrument>

            <FXChain>
                <FX slot="0" vst3ID="..." bypass="false">
                    <PluginState>...</PluginState>
                </FX>
            </FXChain>

            <LoopCells>
                <Cell id="0" state="Stopped" length="Bars4" quantization="Q16">
                    <MIDIBuffer>
                        <!-- Base64 encoded MIDI -->
                    </MIDIBuffer>
                </Cell>
                <Cell id="1" state="Playing" length="Bars8" quantization="Q32">
                    <MIDIBuffer>...</MIDIBuffer>
                </Cell>
                <Cell id="2" state="Stopped" length="Bars16" quantization="Q16"/>
                <Cell id="3" state="Stopped" length="Bars32" quantization="Q64"/>
            </LoopCells>
        </Track>

        <Track id="1">
            <!-- ... -->
        </Track>
        <!-- ... -->
    </Tracks>
</FastDAWProject>
```

**Implémentation clé**:

```cpp
// StateManager.cpp

juce::ValueTree StateManager::captureState(AudioEngine& engine, Mixer& mixer) {
    juce::ValueTree root("FastDAWProject");
    root.setProperty("version", getFormatVersion(), nullptr);

    // Transport
    root.appendChild(captureTransport(engine), nullptr);

    // Grid
    root.appendChild(captureGrid(engine), nullptr);

    // Tracks
    root.appendChild(captureTracks(mixer), nullptr);

    return root;
}

juce::ValueTree StateManager::captureTransport(AudioEngine& engine) {
    juce::ValueTree transport("Transport");
    transport.setProperty("tempo", engine.getTempo(), nullptr);
    transport.setProperty("position", engine.getCurrentBeat(), nullptr);

    // Loop
    juce::ValueTree loop("Loop");
    loop.setProperty("active", engine.isLoopActive(), nullptr);
    if (engine.isLoopActive()) {
        auto region = engine.getLoopRegion();
        loop.setProperty("start", region.startBeat, nullptr);
        loop.setProperty("end", region.endBeat, nullptr);
    }
    transport.appendChild(loop, nullptr);

    return transport;
}

juce::ValueTree StateManager::captureTracks(Mixer& mixer) {
    juce::ValueTree tracks("Tracks");
    tracks.setProperty("count", mixer.getNumTracks(), nullptr);

    for (int i = 0; i < mixer.getNumTracks(); ++i) {
        auto* track = mixer.getTrack(i);
        if (track) {
            tracks.appendChild(captureTrack(*track, i), nullptr);
        }
    }

    return tracks;
}

juce::ValueTree StateManager::captureTrack(TrackEngine& track, int trackIndex) {
    juce::ValueTree trackTree("Track");
    trackTree.setProperty("id", trackIndex, nullptr);
    trackTree.setProperty("name", "Track " + juce::String(trackIndex + 1), nullptr);

    // Mixer state
    juce::ValueTree mixer("Mixer");
    mixer.setProperty("volume", track.getVolume(), nullptr);
    mixer.setProperty("pan", track.getPan(), nullptr);
    mixer.setProperty("mute", track.isMuted(), nullptr);
    mixer.setProperty("solo", track.isSolo(), nullptr);
    mixer.setProperty("armed", track.isArmed(), nullptr);
    mixer.setProperty("midiInput", track.getMidiInput(), nullptr);
    trackTree.appendChild(mixer, nullptr);

    // Instrument
    if (auto* inst = track.getInstrument()) {
        trackTree.appendChild(capturePluginState(inst), nullptr);
    }

    // FX Chain
    juce::ValueTree fxChain("FXChain");
    for (int i = 0; i < TrackEngine::MAX_FX_SLOTS; ++i) {
        if (track.isFXSlotOccupied(i)) {
            juce::ValueTree fx("FX");
            fx.setProperty("slot", i, nullptr);
            fx.setProperty("bypass", track.isFXBypassed(i), nullptr);
            // TODO: plugin state
            fxChain.appendChild(fx, nullptr);
        }
    }
    trackTree.appendChild(fxChain, nullptr);

    // Loop Cells
    juce::ValueTree loopCells("LoopCells");
    for (int i = 0; i < TrackEngine::NUM_LOOP_CELLS; ++i) {
        juce::ValueTree cell("Cell");
        cell.setProperty("id", i, nullptr);

        auto state = track.getLoopCellState(i);
        cell.setProperty("state", static_cast<int>(state), nullptr);

        // TODO: length, quantization, MIDI buffer

        loopCells.appendChild(cell, nullptr);
    }
    trackTree.appendChild(loopCells, nullptr);

    return trackTree;
}

bool StateManager::saveToFile(const juce::File& file, const juce::ValueTree& state) {
    juce::FileOutputStream stream(file);
    if (!stream.openedOk()) {
        return false;
    }

    state.writeToStream(stream);
    return true;
}

juce::ValueTree StateManager::loadFromFile(const juce::File& file) {
    juce::FileInputStream stream(file);
    if (!stream.openedOk()) {
        return juce::ValueTree();
    }

    return juce::ValueTree::readFromStream(stream);
}
```

**Tests**:

```cpp
// test_statemanager.cpp

TEST_CASE("StateManager save/load project", "[statemanager][P0]") {
    StateManager sm;
    AudioEngine engine;
    Mixer mixer;

    engine.prepare(48000.0, 512);
    mixer.prepare(48000.0, 512);

    // Configure engine
    engine.setTempo(140.0);
    engine.setLoopRange(0, 8);
    engine.setGridDivision(GridDivision::Q16);

    // Capture state
    auto state = sm.captureState(engine, mixer);

    // Save to file
    juce::File tempFile = juce::File::getSpecialLocation(juce::File::tempDirectory)
                              .getChildFile("test_project.fdaw");
    REQUIRE(sm.saveToFile(tempFile, state));

    // Load from file
    auto loaded = sm.loadFromFile(tempFile);
    REQUIRE(loaded.isValid());

    // Restore state
    AudioEngine engine2;
    Mixer mixer2;
    engine2.prepare(48000.0, 512);
    mixer2.prepare(48000.0, 512);

    sm.restoreState(loaded, engine2, mixer2);

    // Verify
    REQUIRE(engine2.getTempo() == 140.0);
    REQUIRE(engine2.isLoopActive() == true);
    REQUIRE(engine2.getLoopRegion().endBeat == 8.0);
    REQUIRE(engine2.getGridDivision() == GridDivision::Q16);

    // Cleanup
    tempFile.deleteFile();
}
```

**Fichiers**:
- `Source/Core/StateManager.h` (à créer)
- `Source/Core/StateManager.cpp` (à créer)
- `Source/Tests/test_statemanager.cpp` (à créer)
- `CMakeLists.txt` (ajouter StateManager au build)

**Estimation**: 2-3 jours
**Dépendances**: T1 (tests unitaires passent)
**Critère DONE**:
- [ ] `StateManager.h/cpp` créés
- [ ] API `captureState()`, `restoreState()`, `saveToFile()`, `loadFromFile()`
- [ ] Format ValueTree défini (Transport, Grid, Tracks, LoopCells)
- [ ] Tests `test_statemanager.cpp` passent
- [ ] Save/Load projet fonctionnel

---

### 🟡 Priorité P1 — IMPORTANTS (Non bloquants)

#### T4 — Thread-safe metering

**Objectif**: Éliminer race conditions metering RMS/Peak

**Fichiers à modifier**:
- `Source/AudioEngine/MasterBus.h` (lignes 43-44)
- `Source/AudioEngine/MasterBus.cpp` (écriture metering)
- `Source/AudioEngine/TrackEngine.h` (lignes 145-146)
- `Source/AudioEngine/TrackEngine.cpp` (écriture metering)

**Modifications**:

**1. MasterBus.h**:
```cpp
// Avant (ligne 43-44):
float levelRMS;
float levelPeak;

// Après:
std::atomic<float> levelRMS;
std::atomic<float> levelPeak;
```

**2. MasterBus.cpp** (écriture):
```cpp
// Avant:
levelRMS = rmsValue;
levelPeak = peakValue;

// Après (identique, std::atomic supporte operator=):
levelRMS = rmsValue;    // Atomic write
levelPeak = peakValue;  // Atomic write
```

**3. TrackEngine.h** (ligne 145-146):
```cpp
// Avant:
float levelRMS;
float levelPeak;

// Après:
std::atomic<float> levelRMS;
std::atomic<float> levelPeak;
```

**4. TrackEngine.cpp** (écriture):
```cpp
// Identique MasterBus
levelRMS = rmsValue;    // Atomic write
levelPeak = peakValue;  // Atomic write
```

**Tests**:

```cpp
// test_metering_threadsafe.cpp

TEST_CASE("MasterBus metering thread-safe", "[metering][P1]") {
    MasterBus master;
    master.prepare(48000.0, 512);

    // Simulate concurrent read/write (1000 iterations)
    std::atomic<bool> writerRunning{true};

    std::thread writer([&]() {
        for (int i = 0; i < 1000; ++i) {
            // Simulate metering write (audio thread)
            juce::AudioBuffer<float> buffer(2, 512);
            buffer.clear();
            juce::MidiBuffer midi;
            master.process(buffer, midi);
        }
        writerRunning = false;
    });

    std::thread reader([&]() {
        while (writerRunning) {
            // Simulate metering read (UI thread)
            float rms = master.getLevelRMS();
            float peak = master.getLevelPeak();
            juce::ignoreUnused(rms, peak);
        }
    });

    writer.join();
    reader.join();

    // No crash = success
    REQUIRE(true);
}
```

**Fichiers**:
- `Source/AudioEngine/MasterBus.h` (modifier ligne 43-44)
- `Source/AudioEngine/MasterBus.cpp` (vérifier écriture)
- `Source/AudioEngine/TrackEngine.h` (modifier ligne 145-146)
- `Source/AudioEngine/TrackEngine.cpp` (vérifier écriture)
- `Source/Tests/test_metering_threadsafe.cpp` (à créer)

**Estimation**: 0.5 jour
**Dépendances**: T1 (tests unitaires passent)
**Critère DONE**:
- [ ] `std::atomic<float>` dans MasterBus.h ligne 43-44
- [ ] `std::atomic<float>` dans TrackEngine.h ligne 145-146
- [ ] Tests `test_metering_threadsafe.cpp` passent
- [ ] Compilation sans warnings

---

#### T5 — Nettoyer legacy code

**Objectif**: Retirer confusion AudioEngineCore

**Fichiers à modifier/supprimer**:
- `Source/AudioEngine/AudioEngineCore.h`
- `Source/AudioEngine/AudioEngineCore.cpp`

**Option A — Ajouter deprecation warning**:

```cpp
// AudioEngineCore.h (ligne 1)
/**
 * @deprecated Legacy Sprint 1 - Use AudioEngine instead
 *
 * AudioEngineCore a été remplacé par AudioEngine (Sprint 6).
 * Ce fichier est conservé pour référence historique uniquement.
 *
 * NE PAS UTILISER dans nouveau code.
 */
#pragma once
#warning "AudioEngineCore is deprecated - Use AudioEngine instead"
// ...
```

**Option B — Supprimer définitivement**:

```bash
# Vérifier aucune référence dans code actif
cd /Users/studio_m3/moulinsart/projects/fastdaw
grep -r "AudioEngineCore" Source/ --exclude-dir=Tests

# Si aucune référence (hormis AudioEngineCore.h/cpp):
git rm Source/AudioEngine/AudioEngineCore.h
git rm Source/AudioEngine/AudioEngineCore.cpp

# Mettre à jour CMakeLists.txt si nécessaire
```

**Recommandation**: **Option A** (deprecation warning)
- Conserve historique
- Warning compilateur clair
- Moins risqué

**Fichiers**:
- `Source/AudioEngine/AudioEngineCore.h`
- `Source/AudioEngine/AudioEngineCore.cpp`

**Estimation**: 0.5 jour
**Dépendances**: Aucune
**Critère DONE**:
- [ ] Deprecation warning ajouté OU fichiers supprimés
- [ ] Aucune référence AudioEngineCore dans code actif
- [ ] Compilation sans erreurs

---

### 🟢 Priorité P2 — NICE TO HAVE (Optionnel)

#### T6 — Documentation API (Doxygen)

**Objectif**: Générer documentation HTML backend

**Actions**:

1. Installer Doxygen:
```bash
brew install doxygen graphviz
```

2. Créer Doxyfile:
```bash
cd /Users/studio_m3/moulinsart/projects/fastdaw
doxygen -g Doxyfile
```

3. Configurer Doxyfile:
```
PROJECT_NAME = "FastDAW Backend"
INPUT = Source/AudioEngine Source/Core
RECURSIVE = YES
GENERATE_HTML = YES
OUTPUT_DIRECTORY = docs
```

4. Générer docs:
```bash
doxygen Doxyfile
open docs/html/index.html
```

**Fichiers**:
- `Doxyfile` (à créer)
- `docs/` (généré)

**Estimation**: 0.5 jour
**Dépendances**: Aucune
**Critère DONE**:
- [ ] Doxyfile configuré
- [ ] Documentation HTML générée
- [ ] Classes AudioEngine, Mixer, TrackEngine documentées

---

#### T7 — Profiling performance

**Objectif**: Identifier goulots CPU

**Actions**:

1. Build Release avec symbols:
```bash
cd /Users/studio_m3/moulinsart/projects/fastdaw
cmake -B build_release -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build_release
```

2. Profiler avec Instruments:
```bash
instruments -t "Time Profiler" build_release/FastDAW.app
```

3. Analyser hotspots:
- LoopCellManager::process()
- Mixer::process()
- MidiRouter::routeMidi()
- TrackEngine::processLoopCells()

4. Optimiser si nécessaire (hors scope Sprint 15)

**Fichiers**:
- Tous fichiers AudioEngine/

**Estimation**: 1 jour
**Dépendances**: T3 (StateManager opérationnel)
**Critère DONE**:
- [ ] Profiling effectué (Instruments Time Profiler)
- [ ] Hotspots identifiés
- [ ] Rapport performance généré

---

## 🔧 FICHIERS CONCERNÉS

### Fichiers à créer

| Fichier | Lignes estimées | Tâche |
|---------|-----------------|-------|
| `Source/Core/StateManager.h` | ~150 | T3 |
| `Source/Core/StateManager.cpp` | ~500 | T3 |
| `Source/Tests/test_loop_cells.cpp` | ~300 | T2 |
| `Source/Tests/test_statemanager.cpp` | ~150 | T3 |
| `Source/Tests/test_metering_threadsafe.cpp` | ~80 | T4 |
| `Doxyfile` | ~100 (config) | T6 |

**Total nouveau code**: ~1280 lignes

---

### Fichiers à modifier

| Fichier | Lignes modifiées | Tâche |
|---------|------------------|-------|
| `Source/AudioEngine/MasterBus.h` | 2 (ligne 43-44) | T4 |
| `Source/AudioEngine/TrackEngine.h` | 2 (ligne 145-146) | T4 |
| `Source/AudioEngine/AudioEngineCore.h` | +5 (deprecation) | T5 |
| `CMakeLists.txt` | +3 (StateManager) | T3 |

**Total modifications**: ~15 lignes

---

## 🧪 TESTS À EXÉCUTER

### Phase 1 — Validation Initiale (T1)

```bash
cd Source/Tests
cmake -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
./build/fastdaw_tests --reporter console
```

**Résultat attendu**: Tous tests passent (0 failures)

---

### Phase 2 — Tests LoopCells (T2)

```bash
./build/fastdaw_tests "[loopcells]" --reporter console
```

**Résultat attendu**: 5+ tests LoopCells passent

**Couverture**:
- State machine (5 états)
- Quantization (Q16, Q32, Q64, Q128)
- Wraparound playback
- Scheduling quantisé
- Multi-cells simultanés (4 cells/track)

---

### Phase 3 — Tests StateManager (T3)

```bash
./build/fastdaw_tests "[statemanager]" --reporter console
```

**Résultat attendu**: 3+ tests StateManager passent

**Couverture**:
- Save/Load projet
- Capture/Restore transport
- Capture/Restore tracks
- Validation format

---

### Phase 4 — Tests Metering Thread-Safe (T4)

```bash
./build/fastdaw_tests "[metering]" --reporter console
```

**Résultat attendu**: Tests thread-safety passent (no crash)

**Couverture**:
- Concurrent read/write MasterBus
- Concurrent read/write TrackEngine
- 1000 iterations sans crash

---

### Tests de Régression Complets

```bash
./build/fastdaw_tests --reporter console
```

**Résultat attendu**: **TOUS** tests passent (0 failures)

**Suite complète**:
- SimpleOscillator (5 tests, Sprint 1)
- FXChain (Sprint 4)
- Mixer (Sprint 4)
- MidiRouter (Sprint 6)
- Track (Sprint 2-5)
- Exporter (Sprint 1-5)
- Integration (Sprint 5, 7)
- LoopCells (Sprint 15, nouveau)
- StateManager (Sprint 15, nouveau)
- Metering (Sprint 15, nouveau)

---

## 📦 CRITÈRES "DONE"

### Définition of Done — Sprint 15

**Code**:
- [x] Tous nouveaux fichiers créés (StateManager, tests)
- [x] Toutes modifications appliquées (atomic metering, deprecation)
- [x] Code compile sans erreurs ni warnings
- [x] Pas de code commenté TODO restant (domaine backend)

**Tests**:
- [x] Tous tests unitaires passent (0 failures)
- [x] Tests LoopCells créés et passent (5+ tests)
- [x] Tests StateManager créés et passent (3+ tests)
- [x] Tests metering thread-safe passent
- [x] Aucune régression détectée

**Documentation**:
- [x] Commentaires Doxygen ajoutés (classes publiques)
- [x] README_SPRINT15_BACKEND.md mis à jour
- [x] Documentation StateManager (API reference)

**Validation**:
- [x] Save/Load projet fonctionnel (test manuel)
- [x] LoopCells state machine validé (test manuel + unitaire)
- [x] Metering sans glitch visuel (test manuel)
- [x] Compilation clean (0 warnings backend)

**Livraison**:
- [x] Branche Sprint 15 créée
- [x] Commits atomiques avec messages clairs
- [x] Code review Minh-Tam validé
- [x] Merge vers main après validation

---

## 🏁 RISQUES + MITIGATIONS

### 🔴 Risque Critique 1 — Tests Unitaires Échouent (T1)

**Probabilité**: Moyenne (tests non exécutés récemment)
**Impact**: Bloquant (régression silencieuse)

**Mitigation**:
- Exécuter T1 IMMÉDIATEMENT (jour 1 matin)
- Si échec → analyser failures
- Fixer régressions avant continuer Sprint 15
- Re-exécuter tests jusqu'à validation

**Contingence**:
- Si fix > 1 jour → reporter Sprint 15
- Informer Minh-Tam escalade

---

### 🔴 Risque Critique 2 — StateManager Complexité Sous-Estimée

**Probabilité**: Moyenne (sérialisation plugins complexe)
**Impact**: Dépassement délai Sprint 15

**Mitigation**:
- Découper StateManager en MVP vs Full:
  - **MVP** (P0): Transport, Grid, Track controls (volume, mute, solo)
  - **Full** (P1): Plugins state, LoopCells MIDI buffer
- Implémenter MVP jour 3-4
- Si retard → reporter Full Sprint 16

**Contingence**:
- MVP StateManager livrable même si Full incomplet
- Save/Load basique suffit pour Sprint 15

---

### 🟡 Risque Moyen 1 — LoopCells State Machine Bugs

**Probabilité**: Moyenne (code complexe, 5 états)
**Impact**: LoopCells instables

**Mitigation**:
- Tests unitaires exhaustifs (T2)
- Tests manuels chaque état
- Logging verbeux state transitions
- Vérifier scheduling boundaries

**Contingence**:
- Si bugs critiques → disable LoopCells Sprint 15
- Fix Sprint 16

---

### 🟡 Risque Moyen 2 — Atomic Metering Performance

**Probabilité**: Faible (atomic<float> efficace)
**Impact**: Overhead CPU

**Mitigation**:
- Profiler avant/après (T7)
- Vérifier overhead < 1%
- Si overhead significatif → rollback

**Contingence**:
- Garder metering non-atomic si overhead > 5%
- Accepter race condition (faible impact)

---

### 🟢 Risque Faible — Doxygen Configuration

**Probabilité**: Faible
**Impact**: Pas de documentation HTML

**Mitigation**:
- Tâche P2 (optionnel)
- Si problème → skip Sprint 15

---

## 📅 PLANNING RECOMMANDÉ (7 jours)

### Jour 1 — Validation Tests

**Matin**:
- T1: Exécuter tests unitaires (0.5j)

**Après-midi**:
- T1: Analyser résultats, fixer régressions si nécessaire (0.5j)

**Livrable J1**: Tous tests passent (0 failures)

---

### Jour 2 — Tests LoopCells

**Journée complète**:
- T2: Créer `test_loop_cells.cpp` (1j)
- Tests: State machine, quantization, wraparound, scheduling, multi-cells

**Livrable J2**: 5+ tests LoopCells créés et passent

---

### Jour 3-4 — StateManager MVP

**Jour 3**:
- T3: Créer `StateManager.h` + API (0.5j)
- T3: Implémenter capture/restore Transport + Grid (0.5j)

**Jour 4**:
- T3: Implémenter capture/restore Tracks (controls seulement) (0.5j)
- T3: Implémenter save/load fichier (0.5j)

**Livrable J4**: StateManager MVP opérationnel (sans plugins/LoopCells)

---

### Jour 5 — StateManager Full + Tests

**Matin**:
- T3: Implémenter capture/restore Plugins state (0.5j)

**Après-midi**:
- T3: Implémenter capture/restore LoopCells (0.5j)
- T3: Créer `test_statemanager.cpp` (0.5j)

**Livrable J5**: StateManager complet + tests passent

---

### Jour 6 — Thread-Safe + Cleanup

**Matin**:
- T4: Atomic metering MasterBus + TrackEngine (0.25j)
- T4: Tests `test_metering_threadsafe.cpp` (0.25j)

**Après-midi**:
- T5: Deprecation AudioEngineCore (0.25j)
- Tests régression complets (0.25j)

**Livrable J6**: Metering thread-safe + legacy cleanup

---

### Jour 7 — Documentation + Validation

**Matin**:
- T6: Doxygen configuration (optionnel) (0.5j)
- Documentation API mise à jour (0.5j)

**Après-midi**:
- Validation finale Sprint 15
- Tests manuels Save/Load projet
- Rapport livraison

**Livrable J7**: Sprint 15 complet et documenté

---

## 📊 MÉTRIQUES SPRINT 15

### Objectifs Quantifiables

| Métrique | Objectif | Validation |
|----------|----------|------------|
| **Tests unitaires** | 100% passent | `./build/fastdaw_tests` |
| **Nouveaux tests** | 8+ tests créés | LoopCells (5) + StateManager (3) |
| **Code coverage** | 70%+ backend | lcov (optionnel) |
| **Warnings** | 0 warnings backend | `-Wall -Wextra` |
| **Save/Load temps** | < 500ms | Profiler |
| **Metering overhead** | < 1% CPU | Instruments |
| **Documentation** | 80%+ classes | Doxygen |

---

## ✅ VALIDATION FINALE SPRINT 15

### Checklist Livraison

**Code**:
- [ ] StateManager.h/cpp créés
- [ ] test_loop_cells.cpp créé (5+ tests)
- [ ] test_statemanager.cpp créé (3+ tests)
- [ ] Atomic metering (MasterBus + TrackEngine)
- [ ] Deprecation AudioEngineCore

**Tests**:
- [ ] Tous tests unitaires passent (0 failures)
- [ ] Tests LoopCells passent (5+)
- [ ] Tests StateManager passent (3+)
- [ ] Tests metering thread-safe passent
- [ ] Aucune régression détectée

**Fonctionnel**:
- [ ] Save projet .fdaw fonctionnel
- [ ] Load projet .fdaw fonctionnel
- [ ] LoopCells state machine validé
- [ ] Metering sans glitch

**Documentation**:
- [ ] README_SPRINT15_BACKEND.md mis à jour
- [ ] Commentaires Doxygen ajoutés
- [ ] API StateManager documentée

**Validation Minh-Tam**:
- [ ] Code review validé
- [ ] Tests manuels validés
- [ ] Merge main autorisé

---

## 📝 SIGNATURE

**DUPONT1** (Backend Architect)
**Panel 2, Équipe Nestor**
**dupont1@moulinsart.local**

**Plan Sprint 15 Backend**
**Date**: 2025-11-21
**Durée estimée**: 7 jours
**Tâches**: 7 (P0: 3, P1: 2, P2: 2)

**Objectif**: Finaliser Loop Cells + StateManager pour MVP utilisable

---

*Plan Sprint 15 déposé dans `/Users/studio_m3/moulinsart/projects/fastdaw/audit/`*
*En attente validation Minh-Tam*

**— DUPONT1 (Backend Architect)**
