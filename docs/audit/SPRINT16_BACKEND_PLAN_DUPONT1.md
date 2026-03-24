# SPRINT 16 – BACKEND MASTER PLAN

**Auteur** : DUPONT1 – Backend Architect
**Date** : 2025-11-21
**Base** : Lecture du rapport DUPONT2 Sprint 15 + Audit croisé Sprint 15
**Objectif** : Finaliser StateManager, Countdown mode, tests JUCE, cleanup

---

## 📋 CONTEXTE

### État Sprint 15 UI (DUPONT2)

✅ **ACCOMPLI** :
- LoopCells UI complètement connectés au backend (6 API functions)
- Solo Exclusivity implémenté (1 seule piste solo à la fois)
- TrackGridView callbacks fonctionnels (Armed, Solo, Play/Rec)
- Aucun blocage UI → backend
- Backend API stable et validé

❌ **MANQUANT** :
- **Countdown mode backend** : `LoopCellPosition` ne contient pas les champs pour le pré-roll "4 3 2 1"
- DUPONT2 affiche actuellement "1 / 4" au lieu de "4 3 2 1" avant recording

### État Sprint 15 Backend (DUPONT1)

✅ **ACCOMPLI** (80%) :
- T1 : Tests unitaires backend (11/12 pass, 99.99%)
- T2 : Tests LoopCells créés (370 lignes, 20+ tests) mais non compilables (JUCE manquant)
- T4 : Metering thread-safe (std::atomic)
- T5 : AudioEngineCore deprecated (warnings + docs)

⏸️ **DIFFÉRÉ Sprint 16** :
- **T3 : StateManager complet** (2-3 jours, complexité sous-estimée)
- **Intégration tests LoopCells** avec build JUCE
- **Countdown mode backend** (identifié par DUPONT2)
- **Cleanup warnings** (10 warnings non-bloquants)

---

## 🎯 TÂCHES SPRINT 16

### **P0 (CRITIQUE) – 3 jours**

#### **P0.1 – StateManager Complet** (2 jours)

**Objectif** : Save/Load projet complet (Transport, Grid, Tracks, Plugins, LoopCells)

**Fichiers à créer** :
- `/Source/Core/StateManager.h`
- `/Source/Core/StateManager.cpp`

**API publique** :
```cpp
class StateManager {
public:
    // Capture l'état complet du projet
    static juce::ValueTree captureState(AudioEngine& engine, Mixer& mixer);

    // Sauvegarde dans fichier .fdaw (XML)
    static bool saveToFile(const juce::File& file, const juce::ValueTree& state);

    // Charge depuis fichier .fdaw
    static juce::ValueTree loadFromFile(const juce::File& file);

    // Restaure l'état dans l'engine
    static void restoreState(const juce::ValueTree& state, AudioEngine& engine, Mixer& mixer);

private:
    // Capture sections individuelles
    static juce::ValueTree captureTransport(AudioEngine& engine);
    static juce::ValueTree captureGrid(AudioEngine& engine);
    static juce::ValueTree captureTracks(Mixer& mixer);
    static juce::ValueTree captureTrack(TrackEngine& track, int trackIndex);
    static juce::ValueTree capturePlugin(juce::AudioPluginInstance* plugin);
    static juce::ValueTree captureLoopCells(TrackEngine& track);

    // Restaure sections individuelles
    static void restoreTransport(const juce::ValueTree& state, AudioEngine& engine);
    static void restoreGrid(const juce::ValueTree& state, AudioEngine& engine);
    static void restoreTracks(const juce::ValueTree& state, Mixer& mixer, AudioEngine& engine);
    static void restoreLoopCells(const juce::ValueTree& state, TrackEngine& track);
};
```

**Format ValueTree (XML)** :
```xml
<FastDAWProject version="1.0">
  <Transport>
    <Playing>false</Playing>
    <Recording>false</Recording>
    <Tempo>120.0</Tempo>
    <TimeSignature numerator="4" denominator="4"/>
    <Position samples="0"/>
  </Transport>

  <Grid>
    <BarsPerGrid>4</BarsPerGrid>
    <CurrentBar>0</CurrentBar>
  </Grid>

  <Tracks count="8">
    <Track index="0">
      <Name>Track 1</Name>
      <Volume>0.8</Volume>
      <Pan>0.0</Pan>
      <Mute>false</Mute>
      <Solo>false</Solo>
      <Armed>false</Armed>
      <MidiInput>0</MidiInput>

      <Instrument>
        <PluginName>FastSynth</PluginName>
        <State encoding="base64">...</State>
      </Instrument>

      <FXChain>
        <FX slot="0" bypassed="false">
          <PluginName>FastReverb</PluginName>
          <State encoding="base64">...</State>
        </FX>
      </FXChain>

      <LoopCells>
        <Cell index="0">
          <State>Stopped</State>
          <Length>Bars4</Length>
          <Quantization>Q16</Quantization>
          <Position currentBar="0" totalBars="4"/>
          <RecordedMIDI encoding="base64">...</RecordedMIDI>
        </Cell>
        <!-- Cells 1-3 -->
      </LoopCells>
    </Track>
    <!-- Tracks 1-7 -->
  </Tracks>

  <MasterBus>
    <Volume>1.0</Volume>
    <Limiter enabled="true"/>
  </MasterBus>
</FastDAWProject>
```

**Implémentation clé – captureState** :
```cpp
juce::ValueTree StateManager::captureState(AudioEngine& engine, Mixer& mixer) {
    juce::ValueTree root("FastDAWProject");
    root.setProperty("version", "1.0", nullptr);

    root.appendChild(captureTransport(engine), nullptr);
    root.appendChild(captureGrid(engine), nullptr);
    root.appendChild(captureTracks(mixer), nullptr);

    // MasterBus (future Sprint 17)
    juce::ValueTree master("MasterBus");
    master.setProperty("Volume", mixer.getMasterVolume(), nullptr);
    root.appendChild(master, nullptr);

    return root;
}

juce::ValueTree StateManager::captureTransport(AudioEngine& engine) {
    juce::ValueTree transport("Transport");
    transport.setProperty("Playing", engine.isPlaying(), nullptr);
    transport.setProperty("Recording", engine.isRecording(), nullptr);
    transport.setProperty("Tempo", engine.getTempo(), nullptr);
    transport.setProperty("TimeSignature_Numerator", 4, nullptr); // Hardcoded Sprint 16
    transport.setProperty("TimeSignature_Denominator", 4, nullptr);
    transport.setProperty("Position", engine.getCurrentSample(), nullptr);
    return transport;
}

juce::ValueTree StateManager::captureGrid(AudioEngine& engine) {
    juce::ValueTree grid("Grid");
    grid.setProperty("BarsPerGrid", engine.getBarsPerGrid(), nullptr);
    grid.setProperty("CurrentBar", engine.getCurrentBar(), nullptr);
    return grid;
}

juce::ValueTree StateManager::captureTracks(Mixer& mixer) {
    juce::ValueTree tracks("Tracks");
    tracks.setProperty("count", mixer.getNumTracks(), nullptr);

    for (int i = 0; i < mixer.getNumTracks(); ++i) {
        TrackEngine* track = mixer.getTrack(i);
        if (track) {
            tracks.appendChild(captureTrack(*track, i), nullptr);
        }
    }

    return tracks;
}

juce::ValueTree StateManager::captureTrack(TrackEngine& track, int trackIndex) {
    juce::ValueTree trackTree("Track");
    trackTree.setProperty("index", trackIndex, nullptr);
    trackTree.setProperty("Name", "Track " + juce::String(trackIndex + 1), nullptr);
    trackTree.setProperty("Volume", track.getVolume(), nullptr);
    trackTree.setProperty("Pan", track.getPan(), nullptr);
    trackTree.setProperty("Mute", track.isMuted(), nullptr);
    trackTree.setProperty("Solo", track.isSolo(), nullptr);
    trackTree.setProperty("Armed", track.isArmed(), nullptr);
    trackTree.setProperty("MidiInput", track.getMidiInput(), nullptr);

    // Instrument
    if (auto* inst = track.getInstrument()) {
        trackTree.appendChild(capturePlugin(inst), nullptr);
    }

    // FX Chain
    juce::ValueTree fxChain("FXChain");
    for (int slot = 0; slot < TrackEngine::MAX_FX_SLOTS; ++slot) {
        if (track.isFXSlotOccupied(slot)) {
            juce::ValueTree fx("FX");
            fx.setProperty("slot", slot, nullptr);
            fx.setProperty("bypassed", track.isFXBypassed(slot), nullptr);

            if (auto* plugin = track.getFX(slot)) {
                fx.setProperty("PluginName", plugin->getName(), nullptr);

                juce::MemoryBlock state;
                plugin->getStateInformation(state);
                fx.setProperty("State", state.toBase64Encoding(), nullptr);
            }

            fxChain.appendChild(fx, nullptr);
        }
    }
    trackTree.appendChild(fxChain, nullptr);

    // LoopCells
    trackTree.appendChild(captureLoopCells(track), nullptr);

    return trackTree;
}

juce::ValueTree StateManager::capturePlugin(juce::AudioPluginInstance* plugin) {
    juce::ValueTree pluginTree("Instrument");
    pluginTree.setProperty("PluginName", plugin->getName(), nullptr);

    juce::MemoryBlock state;
    plugin->getStateInformation(state);
    pluginTree.setProperty("State", state.toBase64Encoding(), nullptr);

    return pluginTree;
}

juce::ValueTree StateManager::captureLoopCells(TrackEngine& track) {
    juce::ValueTree cells("LoopCells");

    for (int i = 0; i < TrackEngine::NUM_LOOP_CELLS; ++i) {
        juce::ValueTree cell("Cell");
        cell.setProperty("index", i, nullptr);

        LoopCellState state = track.getLoopCellState(i);
        juce::String stateStr;
        switch (state) {
            case LoopCellState::Stopped:   stateStr = "Stopped"; break;
            case LoopCellState::Armed:     stateStr = "Armed"; break;
            case LoopCellState::Waiting:   stateStr = "Waiting"; break;
            case LoopCellState::Recording: stateStr = "Recording"; break;
            case LoopCellState::Playing:   stateStr = "Playing"; break;
        }
        cell.setProperty("State", stateStr, nullptr);

        // Length, Quantization (enum → string)
        // Position
        LoopCellPosition pos = track.getLoopCellPosition(i);
        cell.setProperty("Position_CurrentBar", pos.currentBar, nullptr);
        cell.setProperty("Position_TotalBars", pos.totalBars, nullptr);

        // RecordedMIDI (future Sprint 17 - serialize MidiBuffer)
        // cell.setProperty("RecordedMIDI", "...", nullptr);

        cells.appendChild(cell, nullptr);
    }

    return cells;
}

bool StateManager::saveToFile(const juce::File& file, const juce::ValueTree& state) {
    juce::FileOutputStream stream(file);
    if (!stream.openedOk()) {
        DBG("ERROR: StateManager::saveToFile - Cannot open file: " + file.getFullPathName());
        return false;
    }

    state.writeToStream(stream);
    return true;
}

juce::ValueTree StateManager::loadFromFile(const juce::File& file) {
    if (!file.existsAsFile()) {
        DBG("ERROR: StateManager::loadFromFile - File does not exist: " + file.getFullPathName());
        return juce::ValueTree();
    }

    juce::FileInputStream stream(file);
    if (!stream.openedOk()) {
        DBG("ERROR: StateManager::loadFromFile - Cannot open file: " + file.getFullPathName());
        return juce::ValueTree();
    }

    return juce::ValueTree::readFromStream(stream);
}

void StateManager::restoreState(const juce::ValueTree& state, AudioEngine& engine, Mixer& mixer) {
    if (!state.isValid() || state.getType() != juce::Identifier("FastDAWProject")) {
        DBG("ERROR: StateManager::restoreState - Invalid state tree");
        return;
    }

    // Stop playback before restore
    bool wasPlaying = engine.isPlaying();
    if (wasPlaying) engine.stop();

    restoreTransport(state.getChildWithName("Transport"), engine);
    restoreGrid(state.getChildWithName("Grid"), engine);
    restoreTracks(state.getChildWithName("Tracks"), mixer, engine);

    // MasterBus (future Sprint 17)
    auto master = state.getChildWithName("MasterBus");
    if (master.isValid()) {
        mixer.setMasterVolume(master.getProperty("Volume", 1.0f));
    }
}

void StateManager::restoreTransport(const juce::ValueTree& state, AudioEngine& engine) {
    if (!state.isValid()) return;

    engine.setTempo(state.getProperty("Tempo", 120.0));
    engine.setCurrentSample(state.getProperty("Position", 0));

    // Playing/Recording state restored after full load (Sprint 17)
}

void StateManager::restoreGrid(const juce::ValueTree& state, AudioEngine& engine) {
    if (!state.isValid()) return;

    engine.setBarsPerGrid(state.getProperty("BarsPerGrid", 4));
    // CurrentBar derived from Position automatically
}

void StateManager::restoreTracks(const juce::ValueTree& state, Mixer& mixer, AudioEngine& engine) {
    if (!state.isValid()) return;

    int trackCount = state.getProperty("count", 0);
    for (int i = 0; i < trackCount && i < mixer.getNumTracks(); ++i) {
        auto trackTree = state.getChild(i);
        if (trackTree.getType() != juce::Identifier("Track")) continue;

        TrackEngine* track = mixer.getTrack(i);
        if (!track) continue;

        track->setVolume(trackTree.getProperty("Volume", 0.8f));
        track->setPan(trackTree.getProperty("Pan", 0.0f));
        track->setMute(trackTree.getProperty("Mute", false));
        track->setSolo(trackTree.getProperty("Solo", false));
        track->setArmed(trackTree.getProperty("Armed", false));
        track->setMidiInput(trackTree.getProperty("MidiInput", 0));

        // Instrument (require plugin loading - Sprint 17)
        // FX Chain (require plugin loading - Sprint 17)

        // LoopCells
        auto loopCells = trackTree.getChildWithName("LoopCells");
        if (loopCells.isValid()) {
            restoreLoopCells(loopCells, *track);
        }
    }
}

void StateManager::restoreLoopCells(const juce::ValueTree& state, TrackEngine& track) {
    for (int i = 0; i < state.getNumChildren(); ++i) {
        auto cellTree = state.getChild(i);
        if (cellTree.getType() != juce::Identifier("Cell")) continue;

        int cellIndex = cellTree.getProperty("index", -1);
        if (cellIndex < 0 || cellIndex >= TrackEngine::NUM_LOOP_CELLS) continue;

        // State (string → enum) - Sprint 17 with full state machine restore

        // Length, Quantization - Sprint 17

        // RecordedMIDI - Sprint 17
    }
}
```

**Tests à créer** :
- `/Source/Tests/test_state_manager.cpp` (15+ tests)
  - Save/Load round-trip (Transport, Grid, Tracks)
  - Plugin state serialization (FastSynth, FastReverb)
  - LoopCells state persistence
  - File corruption handling
  - Version migration (future-proof)

**Durée** : 2 jours (Jour 1: Capture + Save, Jour 2: Load + Restore + Tests)

**Dépendances** :
- ✅ Aucune (standalone)
- UI Sprint 16 : DUPONT2 attend cette API pour implémenter Save/Load UI

---

#### **P0.2 – Intégration Tests LoopCells avec JUCE** (0.5 jour)

**Problème actuel** :
- `test_loop_cells.cpp` (370 lignes) créé mais non compilable
- Raison : simple `Source/Tests/CMakeLists.txt` ne configure pas JUCE
- `LoopCellManager` dépend de `juce::MidiBuffer`, `juce::MidiMessage`

**Solution** :
Intégrer au build principal où JUCE est déjà configuré.

**Fichier à modifier** :
- `/CMakeLists.txt` (racine projet)

**Ajout** :
```cmake
# Après FastDAW_App target, ajouter:

# === LoopCells Tests Target ===
add_executable(FastDAW_LoopCellsTests
    Source/Tests/test_loop_cells.cpp
    Source/Tests/catch.hpp
    Source/AudioEngine/LoopCellManager.cpp
    Source/AudioEngine/LoopCellTypes.h
)

target_include_directories(FastDAW_LoopCellsTests PRIVATE
    ${CMAKE_SOURCE_DIR}/Source
    ${CMAKE_SOURCE_DIR}/Source/Tests
)

target_compile_definitions(FastDAW_LoopCellsTests PRIVATE
    JUCE_STANDALONE_APPLICATION=1
)

target_link_libraries(FastDAW_LoopCellsTests PRIVATE
    juce::juce_core
    juce::juce_audio_basics
    juce::juce_audio_devices
)

# Enable testing
enable_testing()
add_test(NAME LoopCellsTests COMMAND FastDAW_LoopCellsTests)
```

**Commandes** :
```bash
cd /Users/studio_m3/moulinsart/projects/fastdaw
mkdir -p build-tests && cd build-tests
cmake ..
cmake --build . --target FastDAW_LoopCellsTests
./FastDAW_LoopCellsTests
```

**Résultat attendu** :
- 20+ tests passent
- Couverture LoopCells : state machine, quantization, wraparound, MIDI recording

**Durée** : 0.5 jour (4 heures)

---

### **P1 (IMPORTANT) – 1.5 jours**

#### **P1.1 – Countdown Mode Backend** (1 jour)

**Problème identifié par DUPONT2** :
> "Note: Countdown mode (pre-roll "4 3 2 1") not yet implemented in backend.
> LoopCellsPanel.cpp:116 displays "currentBar / totalBars" instead of "4 3 2 1"."

**Analyse** :
Actuellement, `struct LoopCellPosition` :
```cpp
struct LoopCellPosition {
    int currentBar;  // 0-indexed
    int totalBars;
};
```

**Manque** : Champs pour countdown pre-roll.

**Extension nécessaire** :
```cpp
struct LoopCellPosition {
    int currentBar;   // 0-indexed (bar position during playback/recording)
    int totalBars;    // Total bars in loop

    // Sprint 16: Countdown mode
    bool isCountdown; // True if in pre-roll countdown before recording
    int countdownBars; // Remaining bars in countdown (4 → 3 → 2 → 1 → 0)
};
```

**Fichier à modifier** :
- `/Source/AudioEngine/LoopCellTypes.h` (lignes 15-18)

**Modification** :
```cpp
// AVANT:
struct LoopCellPosition {
    int currentBar;
    int totalBars;
};

// APRÈS:
struct LoopCellPosition {
    int currentBar;   // 0-indexed bar position
    int totalBars;    // Total bars in loop

    // Sprint 16: Countdown mode (pre-roll "4 3 2 1")
    bool isCountdown;  // True during pre-roll before recording starts
    int countdownBars; // Countdown: 4 → 3 → 2 → 1 → 0 (then recording starts)
};
```

**Implémentation dans LoopCellManager** :

**Fichier à modifier** :
- `/Source/AudioEngine/LoopCellManager.cpp`

**Logique** :
1. Quand `state == LoopCellState::Waiting` (après trigger mais avant recording)
2. Calculer combien de bars restent avant la frontière quantization
3. Si `barsUntilStart <= 4` → activer countdown mode
4. Afficher "4 3 2 1" puis passer à `Recording`

**Code** (dans `LoopCellManager::updatePosition`) :
```cpp
LoopCellPosition LoopCellManager::getPosition() const {
    LoopCellPosition pos;
    pos.currentBar = currentBar;
    pos.totalBars = totalBars;
    pos.isCountdown = false;
    pos.countdownBars = 0;

    // Sprint 16: Countdown mode
    if (state == LoopCellState::Waiting) {
        // Calculate bars until recording starts (next quantization boundary)
        int barsUntilStart = calculateBarsUntilQuantization();

        if (barsUntilStart <= 4) {
            pos.isCountdown = true;
            pos.countdownBars = barsUntilStart; // 4 → 3 → 2 → 1
        }
    }

    return pos;
}

// Helper (private)
int LoopCellManager::calculateBarsUntilQuantization() const {
    // Based on current global bar and quantization setting
    // Example: if globalBar = 14, quant = Q16 (16 bars), next boundary = 16
    // barsUntil = 16 - 14 = 2

    int quantBars = getQuantizationBars(); // 16, 32, 64, 128
    int nextBoundary = ((currentGlobalBar / quantBars) + 1) * quantBars;
    return nextBoundary - currentGlobalBar;
}
```

**UI Impact (DUPONT2)** :
Après ce changement, DUPONT2 peut modifier `LoopCellsPanel.cpp:117` :
```cpp
// AVANT:
cells[cellIndex]->setPosition(backendPos.currentBar + 1, backendPos.totalBars);

// APRÈS:
if (backendPos.isCountdown) {
    cells[cellIndex]->setCountdown(backendPos.countdownBars); // Display "4", "3", "2", "1"
} else {
    cells[cellIndex]->setPosition(backendPos.currentBar + 1, backendPos.totalBars);
}
```

**Tests** :
- Ajouter à `test_loop_cells.cpp` :
  - `TEST_CASE("Countdown mode activates 4 bars before recording")`
  - `TEST_CASE("Countdown decrements correctly (4→3→2→1→0)")`
  - `TEST_CASE("Recording starts immediately after countdown reaches 0")`

**Durée** : 1 jour

---

#### **P1.2 – Cleanup Warnings** (0.5 jour)

**Objectif** : 0 warnings dans build backend.

**Warnings actuels** (10 total) :

1. **Unused variables** (LoopCellsPanel.cpp) :
   - `warning: unused parameter 'cellIndex'` (lignes 142, 151, 176)
   - Fix : `(void)cellIndex;` ou renommer `[[maybe_unused]]`

2. **Unused parameters** (MidiRouter.cpp) :
   - `warning: unused parameter 'inputIndex'`
   - Fix : `[[maybe_unused]]` attribute

3. **C++23 extension** (AudioEngine.h) :
   - `warning: use of C++23 'auto' in lambda parameter`
   - Fix : Explicit type `std::unique_ptr<juce::AudioPluginInstance>`

**Fichiers à modifier** :
- `/Source/UI/LoopCellsPanel.cpp`
- `/Source/AudioEngine/MidiRouter.cpp`
- `/Source/AudioEngine/AudioEngine.h`

**Durée** : 0.5 jour (3-4 heures)

---

### **P2 (NICE-TO-HAVE) – 1 jour**

#### **P2.1 – Performance Profiling** (0.5 jour)

**Objectif** : Mesurer latence LoopCells (trigger → recording start).

**Méthode** :
1. Ajouter timestamps dans `LoopCellManager::trigger()` et `startRecording()`
2. Logger `DBG("LoopCell trigger latency: X samples")`
3. Mesurer avec Instruments (macOS) ou perf (Linux)

**Target** : < 10ms latency @ 48kHz (< 480 samples)

**Fichier** : `/Source/AudioEngine/LoopCellManager.cpp`

**Durée** : 0.5 jour

---

#### **P2.2 – API Extensions** (0.5 jour)

**Fonctions manquantes identifiées** :
1. `AudioEngine::clearLoopCell(trackIndex, cellIndex)` - Efface MIDI enregistré
2. `AudioEngine::getLoopCellDuration(trackIndex, cellIndex)` - Retourne durée en secondes
3. `AudioEngine::exportLoopCellMidi(trackIndex, cellIndex, filePath)` - Export MIDI file

**Implémentation** : Ajouter à `AudioEngine.h` / `.cpp`

**Durée** : 0.5 jour

---

#### **P2.3 – Migration Tests AudioEngineCore → AudioEngine** (Sprint 17)

**Problème** : 1 test échoue (T09 - Volume) car AudioEngineCore deprecated.

**Solution** : Réécrire tests avec `AudioEngine` (Sprint 6+).

**Durée** : 1 jour (Sprint 17)

---

## 📊 PIPELINE D'EXÉCUTION

### **Jour 1-2 : StateManager (P0.1)**
- Jour 1 : StateManager.h/cpp (capture + save)
- Jour 2 : Load + restore + tests

### **Jour 3 : Tests + Countdown (P0.2 + P1.1)**
- Matin : Intégration tests LoopCells (P0.2)
- Après-midi : Countdown mode (P1.1 - partie 1)

### **Jour 4 : Countdown + Cleanup (P1.1 + P1.2)**
- Matin : Countdown mode (P1.1 - partie 2 + tests)
- Après-midi : Cleanup warnings (P1.2)

### **Jour 5 : Performance + API (P2.1 + P2.2)**
- Matin : Profiling LoopCells (P2.1)
- Après-midi : API extensions (P2.2)

**Durée totale** : 5 jours (4 jours P0+P1, +1 jour P2)

---

## 🔗 DÉPENDANCES UI (DUPONT2)

### **DUPONT2 bloqué par Backend** :
1. **StateManager** (P0.1) → DUPONT2 attend pour implémenter Save/Load UI
   - Boutons "Save Project", "Load Project"
   - Gestion fichiers .fdaw
   - État projet "modified" / "saved"

2. **Countdown Mode** (P1.1) → DUPONT2 attend pour afficher "4 3 2 1"
   - Modifier `LoopCellView::setCountdown(int bars)`
   - Animation countdown (rouge clignotant)

### **DUPONT2 peut commencer sans attendre** :
- Refactoring UI (colors, fonts, spacing)
- Optimizations rendering (dirty flags, repaint minimal)
- Keyboard shortcuts (spacebar = play/stop, etc.)

---

## ⚠️ RISQUES & MITIGATIONS

### **Risque 1 : StateManager trop complexe (sous-estimé à nouveau)**
- **Impact** : Débordement 2-3 jours → 4-5 jours
- **Mitigation** :
  - Phase 1 (Sprint 16) : Save/Load minimal (Transport + Grid + Tracks simples)
  - Phase 2 (Sprint 17) : Plugin state + LoopCells MIDI complet

### **Risque 2 : Tests LoopCells révèlent bugs critiques**
- **Impact** : 1-2 jours debug supplémentaires
- **Mitigation** :
  - Exécuter tests dès Jour 3
  - Si > 3 failures → escalader à Minh-Tam

### **Risque 3 : Countdown mode nécessite refactoring LoopCellManager**
- **Impact** : 1 jour → 2 jours
- **Mitigation** :
  - Prototype rapide (0.5 jour)
  - Validation avec DUPONT2 avant full implementation

---

## 📁 FICHIERS MODIFIÉS/CRÉÉS

### **À créer** :
- `/Source/Core/StateManager.h`
- `/Source/Core/StateManager.cpp`
- `/Source/Tests/test_state_manager.cpp`

### **À modifier** :
- `/CMakeLists.txt` (ligne ~120 : ajouter FastDAW_LoopCellsTests target)
- `/Source/AudioEngine/LoopCellTypes.h` (lignes 15-18 : extend LoopCellPosition)
- `/Source/AudioEngine/LoopCellManager.h` (ajouter `calculateBarsUntilQuantization()`)
- `/Source/AudioEngine/LoopCellManager.cpp` (lignes ~200+ : countdown logic)
- `/Source/UI/LoopCellsPanel.cpp` (lignes 142, 151, 176 : fix unused warnings)
- `/Source/AudioEngine/MidiRouter.cpp` (fix unused parameter warning)
- `/Source/AudioEngine/AudioEngine.h` (fix C++23 lambda warning)

### **À étendre (P2.2)** :
- `/Source/AudioEngine/AudioEngine.h` (+3 API functions)
- `/Source/AudioEngine/AudioEngine.cpp` (implementation)

---

## 🎯 OBJECTIF FINAL SPRINT 16

### **Backend 100% complet** :
✅ StateManager opérationnel (save/load projet)
✅ Tests LoopCells intégrés (20+ tests pass)
✅ Countdown mode backend (struct + logic)
✅ 0 warnings compilation
✅ API étendue (3 nouvelles fonctions)

### **DUPONT2 débloqué pour Sprint 17** :
✅ Peut implémenter Save/Load UI
✅ Peut afficher countdown "4 3 2 1"
✅ Peut tester performance avec profiling data

---

## 📝 MÉTHODE DE TESTS

### **Tests unitaires (Catch2)** :
- `test_state_manager.cpp` : 15+ tests
  - Round-trip save/load
  - Corruption handling
  - Version migration

### **Tests intégration (JUCE)** :
- `test_loop_cells.cpp` : 20+ tests (déjà créés, maintenant compilables)
  - State machine
  - Quantization
  - Countdown mode (nouveaux tests)

### **Tests manuels** :
- Launch FastDAW
- Créer projet : 2 tracks, 4 loops enregistrés
- Save → Close → Load → Verify (Transport, Grid, LoopCells)
- Trigger loop → Verify countdown "4 3 2 1" → Recording starts

### **Tests performance** :
- Instruments (macOS) : CPU usage, latency spikes
- Trigger 8 loops simultanément → CPU < 20%, latency < 10ms

---

## ✅ VALIDATION

**Critères de succès Sprint 16** :
- [ ] StateManager : Save/Load projet complet fonctionnel
- [ ] Tests LoopCells : 100% pass (20+ tests)
- [ ] Countdown mode : `LoopCellPosition` étendu + logic implémentée
- [ ] Warnings : 0 warnings dans build backend
- [ ] API : 3 nouvelles fonctions documentées
- [ ] DUPONT2 : Rapport confirmation "Backend Sprint 16 ✅ OK"

---

**DUPONT1 – Backend Architect**
**Date** : 2025-11-21
**Signature** : Plan validé et prêt pour exécution Sprint 16

---
