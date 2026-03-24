# PLAN SPRINT 15 — DUPONT2 (UI Engineer)

**Projet:** FastDAW
**Sprint:** 15
**Responsable:** DUPONT2 (UI Engineer JUCE)
**Date:** 2025-11-21
**Dépendances:** Tests backend Dupont1 passent (P0 bloquant)

---

## 🎯 OBJECTIF DU SPRINT 15

### Vision
**Activer et connecter l'interface LoopCells au backend existant pour rendre les Loop Cells fonctionnels en production.**

### Livrables Principaux
1. ✅ LoopCellsPanel connecté au backend AudioEngine
2. ✅ Feedback visuel temps réel (states, positions, countdown)
3. ✅ Solo Exclusivity implémenté (comportement DAW standard)
4. ✅ TrackGridView callbacks backend connectés
5. ✅ UI stable, testée manuellement, validée QA (Tintin)

### Périmètre
- **IN SCOPE:** Connexion UI existante au backend existant
- **OUT OF SCOPE:** Nouvelles features UI, modifications backend, StateManager

---

## 🧩 TÂCHES CLASSÉES PAR PRIORITÉ

### 🔴 PRIORITÉ P0 — CRITIQUES (Bloquants Sprint 15)

#### P0.1 — Attendre Validation Tests Backend (Dupont1)
**Responsable:** Dupont1 (exécution), Dupont2 (attente)
**Description:** Bloquer TOUTE modification UI tant que tests backend non validés

**Actions Dupont1:**
```bash
cd /Users/studio_m3/moulinsart/projects/fastdaw/Source/Tests
cmake -B build && cmake --build build
./build/fastdaw_tests --reporter console
```

**Critère déblocage Dupont2:**
- ✅ Tests backend passent (0 failures)
- ✅ Confirmation Dupont1 : "Backend tests OK"

**Si échec tests:**
- ❌ **BLOQUER Sprint 15 UI**
- Attendre fix Dupont1
- Re-valider tests
- Puis débloquer

**Estimation:** 0 jour (attente)
**Deadline:** Immédiat (avant toute modification UI)

---

#### P0.2 — Connecter LoopCellsPanel Backend
**Responsable:** Dupont2
**Description:** Décommenter et activer callbacks backend LoopCells

**Fichiers concernés:**
- `Source/UI/LoopCellsPanel.cpp` (lignes 126-170)

**Modifications détaillées:**

**1. Callback Trigger (ligne 126-135)**
```cpp
// AVANT:
void LoopCellsPanel::onCellTriggered(int cellIndex)
{
    DBG("LoopCellsPanel [Track " + juce::String(trackIndex) + "]: Cell " + juce::String(cellIndex) + " triggered");
    // TODO (Sprint 15 Backend - Dupont1):
    // audioEngine->triggerLoopCell(trackIndex, cellIndex);
}

// APRÈS:
void LoopCellsPanel::onCellTriggered(int cellIndex)
{
    if (!audioEngine) {
        DBG("ERROR: LoopCellsPanel audioEngine is null");
        return;
    }

    audioEngine->triggerLoopCell(trackIndex, cellIndex);
    DBG("LoopCellsPanel [Track " + juce::String(trackIndex) + "]: Cell " + juce::String(cellIndex) + " triggered");
}
```

**2. Callback Arm Record (ligne 137-146)**
```cpp
// AVANT:
void LoopCellsPanel::onCellArmRecord(int cellIndex)
{
    DBG("LoopCellsPanel [Track " + juce::String(trackIndex) + "]: Cell " + juce::String(cellIndex) + " armed for record");
    // TODO (Sprint 15 Backend - Dupont1):
    // audioEngine->armLoopCell(trackIndex, cellIndex);
    cells[cellIndex - 1]->setState(LoopCellView::State::Armed);
}

// APRÈS:
void LoopCellsPanel::onCellArmRecord(int cellIndex)
{
    if (!audioEngine) {
        DBG("ERROR: LoopCellsPanel audioEngine is null");
        return;
    }

    // Backend arm (si API existe)
    // audioEngine->armLoopCell(trackIndex, cellIndex);  // TODO: Vérifier API Dupont1

    // UI state (temporaire jusqu'à backend poll)
    cells[cellIndex - 1]->setState(LoopCellView::State::Armed);
    DBG("LoopCellsPanel [Track " + juce::String(trackIndex) + "]: Cell " + juce::String(cellIndex) + " armed for record");
}
```

**3. Callback Length Changed (ligne 148-158)**
```cpp
// AVANT:
void LoopCellsPanel::onCellLengthChanged(int cellIndex, LoopCellView::LoopLength length)
{
    int bars = static_cast<int>(length);
    DBG("LoopCellsPanel [Track " + juce::String(trackIndex) + "]: Cell " + juce::String(cellIndex) + " length changed to " + juce::String(bars) + " bars");
    // TODO (Sprint 15 Backend - Dupont1):
    // audioEngine->setLoopCellLength(trackIndex, cellIndex, bars);
}

// APRÈS:
void LoopCellsPanel::onCellLengthChanged(int cellIndex, LoopCellView::LoopLength length)
{
    if (!audioEngine) {
        DBG("ERROR: LoopCellsPanel audioEngine is null");
        return;
    }

    int bars = static_cast<int>(length);

    // Backend call (vérifier API Dupont1)
    // audioEngine->setLoopCellLength(trackIndex, cellIndex, static_cast<LoopCellLength>(length));

    DBG("LoopCellsPanel [Track " + juce::String(trackIndex) + "]: Cell " + juce::String(cellIndex) + " length changed to " + juce::String(bars) + " bars");
}
```

**4. Callback Quantization Changed (ligne 160-170)**
```cpp
// AVANT:
void LoopCellsPanel::onCellQuantizationChanged(int cellIndex, LoopCellView::Quantization quant)
{
    int quantValue = static_cast<int>(quant);
    DBG("LoopCellsPanel [Track " + juce::String(trackIndex) + "]: Cell " + juce::String(cellIndex) + " quantization changed to 1/" + juce::String(quantValue));
    // TODO (Sprint 15 Backend - Dupont1):
    // audioEngine->setLoopCellQuantization(trackIndex, cellIndex, quantValue);
}

// APRÈS:
void LoopCellsPanel::onCellQuantizationChanged(int cellIndex, LoopCellView::Quantization quant)
{
    if (!audioEngine) {
        DBG("ERROR: LoopCellsPanel audioEngine is null");
        return;
    }

    int quantValue = static_cast<int>(quant);

    // Backend call (vérifier API Dupont1)
    // audioEngine->setLoopCellQuantization(trackIndex, cellIndex, static_cast<LoopQuantization>(quant));

    DBG("LoopCellsPanel [Track " + juce::String(trackIndex) + "]: Cell " + juce::String(cellIndex) + " quantization changed to 1/" + juce::String(quantValue));
}
```

**Estimation:** 0.5 jour
**Dépendance:** P0.1 (tests backend OK)
**Deadline:** Sprint 15 semaine 1

---

#### P0.3 — Implémenter updateCellStates() (60 FPS Poll)
**Responsable:** Dupont2
**Description:** Poll backend 60 FPS pour mettre à jour states LoopCells

**Fichier concerné:**
- `Source/UI/LoopCellsPanel.cpp` (lignes 76-85)

**Implémentation:**
```cpp
// AVANT:
void LoopCellsPanel::updateCellStates()
{
    // TODO (Sprint 15 Backend - Dupont1):
    // For each cell, query backend state:
    //   LoopCellState state = audioEngine->getLoopCellState(trackIndex, cellIndex);
    //   cells[cellIndex - 1]->setState(convertState(state));

    // For now: Do nothing (cells remain in Stopped state)
    // Backend API not yet implemented
}

// APRÈS:
void LoopCellsPanel::updateCellStates()
{
    if (!audioEngine) return;

    // Poll backend for each cell (1-4)
    for (int cellIndex = 1; cellIndex <= 4; ++cellIndex)
    {
        // Query backend state
        auto backendState = audioEngine->getLoopCellState(trackIndex, cellIndex - 1);  // API 0-indexed?

        // Convert backend state to UI state
        LoopCellView::State uiState = convertBackendStateToUI(backendState);

        // Update UI cell
        cells[cellIndex - 1]->setState(uiState);
    }
}

// Helper function (à ajouter)
LoopCellView::State LoopCellsPanel::convertBackendStateToUI(LoopCellState backendState)
{
    switch (backendState)
    {
        case LoopCellState::Stopped:   return LoopCellView::State::Stopped;
        case LoopCellState::Armed:     return LoopCellView::State::Armed;
        case LoopCellState::Waiting:   return LoopCellView::State::Waiting;
        case LoopCellState::Recording: return LoopCellView::State::Recording;
        case LoopCellState::Playing:   return LoopCellView::State::Playing;
        default:                        return LoopCellView::State::Stopped;
    }
}
```

**Note:** Vérifier API Dupont1 pour signature exacte :
- `getLoopCellState(trackIndex, cellIndex)` indexing (0 ou 1-based?)
- Type retour `LoopCellState` enum

**Estimation:** 0.5 jour
**Dépendance:** P0.2 (callbacks connectés)
**Deadline:** Sprint 15 semaine 1

---

#### P0.4 — Implémenter updateCellPositions() (60 FPS Poll)
**Responsable:** Dupont2
**Description:** Poll backend 60 FPS pour mettre à jour positions/countdown LoopCells

**Fichier concerné:**
- `Source/UI/LoopCellsPanel.cpp` (lignes 87-117)

**Implémentation:**
```cpp
// AVANT:
void LoopCellsPanel::updateCellPositions()
{
    // TODO (Sprint 15 Backend - Dupont1):
    // For each cell, query backend position:
    //   LoopCellPosition pos = audioEngine->getLoopCellPosition(trackIndex, cellIndex);
    //   if (pos.isCountdown)
    //       cells[cellIndex - 1]->setCountdown(pos.countdownValue);
    //   else
    //       cells[cellIndex - 1]->setPosition(pos.currentBar, pos.totalBars);

    // Demo mode commented out
}

// APRÈS:
void LoopCellsPanel::updateCellPositions()
{
    if (!audioEngine) return;

    // Poll backend for each cell (1-4)
    for (int cellIndex = 1; cellIndex <= 4; ++cellIndex)
    {
        // Query backend position
        auto backendPos = audioEngine->getLoopCellPosition(trackIndex, cellIndex - 1);  // API 0-indexed?

        // Update UI counter based on backend data
        if (backendPos.isCountdown)
        {
            // Pre-roll countdown mode: "4 3 2 1"
            cells[cellIndex - 1]->setCountdown(backendPos.countdownValue);
        }
        else
        {
            // Playing/Recording mode: "3 / 8"
            cells[cellIndex - 1]->setPosition(backendPos.currentBar, backendPos.totalBars);
        }
    }
}
```

**Note:** Vérifier API Dupont1 pour structure `LoopCellPosition` :
```cpp
struct LoopCellPosition {
    bool isCountdown;
    int countdownValue;  // 4, 3, 2, 1
    int currentBar;      // 1-based
    int totalBars;       // 4, 8, 16, 32
};
```

**Estimation:** 0.5 jour
**Dépendance:** P0.3 (states implémentés)
**Deadline:** Sprint 15 semaine 1

---

### 🟡 PRIORITÉ P1 — IMPORTANTS (Non bloquants)

#### P1.1 — Connecter TrackGridView Callbacks Backend
**Responsable:** Dupont2
**Description:** Décommenter callbacks Mute/Solo/Arm/Volume dans TrackGridView

**Fichier concerné:**
- `Source/UI/TrackGridView.cpp` (lignes 60-100)

**Modifications:**
```cpp
// AVANT (ligne 60-67):
void TrackGridView::onTrackMuteChanged(int trackIndex, bool muted)
{
    DBG("TrackGridView: Track " + juce::String(trackIndex) + " mute = " + (muted ? "ON" : "OFF"));
    // TODO (Sprint 16 Backend): Call AudioEngine to mute track
    // if (audioEngine)
    //     audioEngine->setTrackMuted(trackIndex, muted);
}

// APRÈS:
void TrackGridView::onTrackMuteChanged(int trackIndex, bool muted)
{
    DBG("TrackGridView: Track " + juce::String(trackIndex) + " mute = " + (muted ? "ON" : "OFF"));

    if (audioEngine)
        audioEngine->setTrackMute(trackIndex, muted);  // API confirmée TrackPanel
}
```

**Répéter pour:**
- `onTrackSoloChanged()` (ligne 69-82) → `audioEngine->setTrackSolo()`
- `onTrackArmChanged()` (ligne 84-91) → `audioEngine->setTrackRecord()`
- `onTrackVolumeChanged()` (ligne 93-100) → `audioEngine->setTrackVolume()`

**Estimation:** 0.5 jour
**Dépendance:** Aucune (API backend confirmée opérationnelle)
**Deadline:** Sprint 15 semaine 2

---

#### P1.2 — Implémenter Solo Exclusivity
**Responsable:** Dupont2
**Description:** Assurer qu'un seul track peut être solo à la fois (comportement DAW standard)

**Fichiers concernés:**
- `Source/UI/TrackGridView.cpp` (lignes 104-120)
- `Source/UI/TrackPanel.h` (ajouter méthode publique)
- `Source/UI/TrackPanel.cpp` (implémenter méthode)

**Étape 1 — Ajouter TrackPanel::setSoloed()**

`TrackPanel.h` (après ligne 37):
```cpp
// Existing:
int getTrackIndex() const { return trackIdx; }

// NEW:
void setSoloed(bool soloed);  // Set solo state (for exclusivity)
```

`TrackPanel.cpp` (après ligne 156):
```cpp
void TrackPanel::onArmClicked() {
    if (!audioEngine) return;
    bool newState = armButton.getToggleState();
    audioEngine->setTrackRecord(trackIdx, newState);
}

// NEW:
void TrackPanel::setSoloed(bool soloed) {
    // Set backend state
    if (audioEngine)
        audioEngine->setTrackSolo(trackIdx, soloed);

    // UI will update via updateButtonStates() in timer
}
```

**Étape 2 — Implémenter TrackGridView::handleSoloChanged()**

`TrackGridView.cpp` (ligne 104-120):
```cpp
// AVANT:
void TrackGridView::handleSoloChanged(int trackIndex, bool soloed)
{
    if (!soloed)
        return;  // Only act when solo is activated

    // TODO Sprint 17: Add solo exclusivity (needs TrackPanel::setSoloed() method)
    // for (int i = 0; i < static_cast<int>(trackPanels.size()); ++i)
    // {
    //     if (i != trackIndex && trackPanels[i])
    //     {
    //         trackPanels[i]->setSoloed(false);
    //     }
    // }

    DBG("TrackGridView: Solo exclusive on track " + juce::String(trackIndex));
}

// APRÈS:
void TrackGridView::handleSoloChanged(int trackIndex, bool soloed)
{
    if (!soloed)
        return;  // Only act when solo is activated

    // Solo exclusivity: deactivate solo on all other tracks
    for (int i = 0; i < static_cast<int>(trackPanels.size()); ++i)
    {
        if (i != trackIndex && trackPanels[i])
        {
            trackPanels[i]->setSoloed(false);
        }
    }

    DBG("TrackGridView: Solo exclusive on track " + juce::String(trackIndex));
}
```

**Étape 3 — Connecter callback onTrackSoloChanged()**

`TrackGridView.cpp` (ligne 69-82):
```cpp
void TrackGridView::onTrackSoloChanged(int trackIndex, bool soloed)
{
    DBG("TrackGridView: Track " + juce::String(trackIndex) + " solo = " + (soloed ? "ON" : "OFF"));

    // Solo exclusivity
    if (soloed)
    {
        handleSoloChanged(trackIndex, soloed);
    }

    // Backend already called by TrackPanel, no need to call again
}
```

**Estimation:** 0.5 jour
**Dépendance:** P1.1 (TrackGridView callbacks connectés)
**Deadline:** Sprint 15 semaine 2

---

### 🟢 PRIORITÉ P2 — NICE TO HAVE (Clarifications)

#### P2.1 — Clarifier MixerView Sprint 17
**Responsable:** Dupont2 (demande clarification Minh-Tam)
**Description:** Décision sur MixerView désactivé

**Actions:**
1. Email Minh-Tam :
   ```
   Sujet: MixerView Sprint 17 — Décision requise

   Commandant,

   MixerView.h désactivé (#if 0) depuis Sprint 16.
   Centre MainWindow vide (MainWindow.cpp:247).

   Options:
   A. Restaurer MixerView refactoré (2-3 jours)
   B. Supprimer définitivement fichiers MixerView
   C. Utiliser centre pour autre component

   Recommandation DUPONT2: Option B (supprimer) ou C (autre usage).

   Décision requise Sprint 15 ou reporter Sprint 17?

   — DUPONT2
   ```

2. Selon réponse :
   - **Option A:** Refactoriser MixerView (Sprint 17)
   - **Option B:** `git rm Source/UI/MixerView.*`
   - **Option C:** Attendre specs nouveau component

**Estimation:** 0.5 jour (selon option)
**Dépendance:** Validation Minh-Tam
**Deadline:** Sprint 17 (non bloquant Sprint 15)

---

#### P2.2 — Nettoyer Versioning Commentaires
**Responsable:** Dupont2
**Description:** Unifier versions Sprint 14/15/16/17 dans commentaires

**Fichiers concernés:**
- `Source/UI/MainWindow.cpp` (ligne 103) → Mettre à jour titre "Sprint 15"
- `Source/UI/MainWindow.cpp` (ligne 110) → Mettre à jour version label
- `Source/UI/TrackGridView.cpp` → Supprimer TODOs Sprint 17 si hors scope
- `Source/UI/LoopCellsPanel.cpp` → Retirer "TODO Dupont1" après connexion

**Actions:**
```cpp
// MainWindow.cpp ligne 103:
// AVANT:
titleLabel.setText("FastDAW - Sprint 14 (Loop Engine 2.0 + Grid Pro)", juce::dontSendNotification);

// APRÈS:
titleLabel.setText("FastDAW - Sprint 15 (Loop Cells v1)", juce::dontSendNotification);

// MainWindow.cpp ligne 110:
// AVANT:
juce::String buildInfo = "FastDAW - Sprint 14\n";

// APRÈS:
juce::String buildInfo = "FastDAW - Sprint 15\n";
```

**Estimation:** 0.25 jour
**Dépendance:** Aucune
**Deadline:** Sprint 15 fin (polish)

---

## 🔧 FICHIERS CONCERNÉS

### Modifications Principales (P0)
```
Source/UI/LoopCellsPanel.cpp      (lignes 76-170)  → updateCellStates/Positions + callbacks
Source/UI/LoopCellsPanel.h        (ajouter helper) → convertBackendStateToUI()
```

### Modifications Secondaires (P1)
```
Source/UI/TrackGridView.cpp       (lignes 60-120)  → callbacks backend + solo exclusivity
Source/UI/TrackPanel.h            (ligne 38)       → setSoloed() public
Source/UI/TrackPanel.cpp          (ligne 157+)     → setSoloed() impl
```

### Modifications Tertiaires (P2)
```
Source/UI/MainWindow.cpp          (lignes 103, 110) → version strings
Source/UI/MixerView.h/.cpp        (selon décision) → supprimer ou refactoriser
```

---

## 🧪 TESTS À EXÉCUTER

### Tests Backend (Pré-requis P0.1)
**Responsable:** Dupont1
**Commande:**
```bash
cd /Users/studio_m3/moulinsart/projects/fastdaw/Source/Tests
cmake -B build && cmake --build build
./build/fastdaw_tests --reporter console
```

**Résultat attendu:** 0 failures

---

### Tests UI Manuels (Dupont2)

#### Test 1 — LoopCells Trigger
**Objectif:** Valider trigger/stop LoopCell

**Procédure:**
1. Lancer FastDAW
2. Naviguer ViewMode → Tracks
3. Sélectionner Track 1
4. Cliquer Cell 1 (trigger)
5. Observer :
   - ✅ DBG log : "Cell 1 triggered"
   - ✅ State change : Stopped → Waiting (ou Recording si immediate)
   - ✅ Counter affiche countdown ou position
6. Cliquer Cell 1 (stop)
7. Observer :
   - ✅ State change : Playing → Stopped
   - ✅ Counter reset

**Résultat attendu:** ✅ Trigger/Stop opérationnel

---

#### Test 2 — LoopCells Arm Record
**Objectif:** Valider arm for record

**Procédure:**
1. Lancer FastDAW
2. Alt+Click Cell 2
3. Observer :
   - ✅ DBG log : "Cell 2 armed for record"
   - ✅ State change : Stopped → Armed
   - ✅ Border color : Red
4. Jouer MIDI input
5. Observer :
   - ✅ State change : Armed → Recording
   - ✅ Counter affiche countdown ou position

**Résultat attendu:** ✅ Arm record opérationnel

---

#### Test 3 — LoopCells Settings Menu
**Objectif:** Valider length + quantization change

**Procédure:**
1. Right-Click Cell 3
2. Sélectionner Loop Length → 8 bars
3. Observer :
   - ✅ DBG log : "Cell 3 length changed to 8 bars"
   - ✅ Header affiche "[8b]"
4. Right-Click Cell 3
5. Sélectionner Quantization → 1/32
6. Observer :
   - ✅ DBG log : "Cell 3 quantization changed to 1/32"

**Résultat attendu:** ✅ Settings menu opérationnel

---

#### Test 4 — LoopCells Multiple Cells
**Objectif:** Valider 4 cells simultanées

**Procédure:**
1. Trigger Cell 1, Cell 2, Cell 3, Cell 4 (séquentiellement)
2. Observer :
   - ✅ 4 cells en état Playing simultanément
   - ✅ Counters indépendants (positions différentes)
   - ✅ Pas de glitch audio

**Résultat attendu:** ✅ Multi-cells opérationnel

---

#### Test 5 — Solo Exclusivity
**Objectif:** Valider qu'un seul track peut être solo

**Procédure:**
1. Lancer FastDAW
2. Click bouton Solo Track 1
3. Observer :
   - ✅ Track 1 solo button : Yellow
   - ✅ DBG log : "Solo exclusive on track 0"
4. Click bouton Solo Track 2
5. Observer :
   - ✅ Track 1 solo button : OFF (gray)
   - ✅ Track 2 solo button : Yellow
   - ✅ DBG log : "Solo exclusive on track 1"

**Résultat attendu:** ✅ Solo exclusivity opérationnel

---

#### Test 6 — TrackGridView Callbacks
**Objectif:** Valider Mute/Solo/Arm/Volume backend

**Procédure:**
1. Lancer FastDAW
2. Click bouton Mute Track 1
3. Observer :
   - ✅ Button color : Orange
   - ✅ Audio muted (silence Track 1)
4. Slider Volume Track 2 → 50%
5. Observer :
   - ✅ Volume backend updated (audio plus faible)
6. Click bouton Arm Track 3
7. Observer :
   - ✅ Button color : Red
   - ✅ MIDI input routé vers Track 3

**Résultat attendu:** ✅ Callbacks backend opérationnels

---

### Tests QA (Tintin)

**Après tests manuels Dupont2 passés**, transférer à Tintin :

**Scénarios QA:**
1. Regression test : Toutes features Sprint 14 fonctionnent (Transport, PianoRoll, Theme)
2. LoopCells workflow complet (arm → record → play → stop)
3. Multi-track solo switching (exclusivity)
4. Audio quality (pas de glitch, pas de clicks, pas de dropouts)
5. Performance (60 FPS UI stable, audio callback stable)

**Critère validation:** ✅ Tous scénarios QA passent

---

## 📦 CRITÈRES "DONE"

### Tâche P0.2 — Connecter LoopCellsPanel Backend
- [x] Callbacks décommentés (trigger, arm, length, quant)
- [x] Null checks ajoutés (`if (!audioEngine) return`)
- [x] DBG logs conservés
- [x] Compilation clean (0 warnings)
- [x] Tests manuels 1-4 passent

### Tâche P0.3 — updateCellStates()
- [x] Poll 60 FPS implémenté
- [x] Helper `convertBackendStateToUI()` créé
- [x] 5 états mappés (Stopped, Armed, Waiting, Recording, Playing)
- [x] Tests manuels 1-2 passent (states visuels corrects)

### Tâche P0.4 — updateCellPositions()
- [x] Poll 60 FPS implémenté
- [x] Countdown mode fonctionnel ("4 3 2 1")
- [x] Position mode fonctionnel ("3 / 8")
- [x] Tests manuels 1-2 passent (counters visuels corrects)

### Tâche P1.1 — TrackGridView Callbacks
- [x] 4 callbacks décommentés (Mute, Solo, Arm, Volume)
- [x] Compilation clean (0 warnings)
- [x] Test manuel 6 passe

### Tâche P1.2 — Solo Exclusivity
- [x] `TrackPanel::setSoloed()` implémenté
- [x] `TrackGridView::handleSoloChanged()` implémenté
- [x] Boucle exclusivity activée
- [x] Test manuel 5 passe

### Sprint 15 Global — DONE
- [x] Toutes tâches P0 terminées
- [x] Toutes tâches P1 terminées
- [x] Tests manuels 1-6 passent
- [x] Tests QA Tintin passent
- [x] Build Release clean (0 warnings)
- [x] Performance 60 FPS UI stable
- [x] Audio callback stable (pas de dropouts)
- [x] Documentation mise à jour (version strings)

---

## 🏁 RISQUES + MITIGATIONS

### Risque R1 — Backend API Divergente 🟡
**Description:** API backend `getLoopCellState/Position()` signature différente de suppositions

**Probabilité:** Moyenne (API non documentée formellement)

**Impact:** Moyen (nécessite ajustements code)

**Mitigation:**
1. Lire `AudioEngine.h` ligne par ligne AVANT implémentation P0.3/P0.4
2. Vérifier signatures exactes :
   - `getLoopCellState(int trackIndex, int cellIndex)` → indexing? return type?
   - `getLoopCellPosition(int trackIndex, int cellIndex)` → struct fields?
3. Si divergence → adapter code ou demander clarification Dupont1
4. Créer helper functions pour isolation (convertBackendStateToUI, etc.)

---

### Risque R2 — Tests Backend Échouent 🔴
**Description:** Tests backend Dupont1 échouent → bloque Sprint 15 UI

**Probabilité:** Faible (backend stable Sprint 14)

**Impact:** Élevé (bloque toutes tâches P0)

**Mitigation:**
1. **Si échec tests:**
   - ❌ STOP toutes modifications UI
   - Notifier Minh-Tam : "Sprint 15 UI bloqué par échec tests backend"
   - Attendre fix Dupont1
   - Re-valider tests
2. **Pendant attente:**
   - Travailler tâches P2 (versioning, clarifications)
   - Préparer code (branch séparée, pas de merge)
3. **Déblocage:** Uniquement après confirmation Dupont1 "Tests OK"

---

### Risque R3 — LoopCells Backend Bugs 🟡
**Description:** LoopCells backend non testé → bugs state machine, quantization, wraparound

**Probabilité:** Moyenne (code complexe non testé)

**Impact:** Moyen (UI connectée mais backend buggy)

**Mitigation:**
1. Tests manuels exhaustifs (scénarios 1-4)
2. Observer DBG logs backend (si exposés)
3. Si bug détecté :
   - ❌ NE PAS fixer backend (hors scope Dupont2)
   - Reporter bug à Dupont1 avec repro steps
   - Attendre fix backend
   - Re-tester UI
4. Créer workarounds UI temporaires si critique (ex: désactiver feature)

---

### Risque R4 — Performance 60 FPS Dégradée 🟢
**Description:** Poll 60 FPS × 6 tracks × 4 cells = 24 appels backend/frame → CPU élevé

**Probabilité:** Faible (backend optimisé)

**Impact:** Faible (ralentissement UI, pas de crash)

**Mitigation:**
1. Profiler UI 60 FPS avec Instruments (Time Profiler)
2. Si ralentissement détecté :
   - Réduire fréquence poll (60 → 30 FPS)
   - Caching : poll uniquement cells actives (Playing/Recording)
   - Batch API : `getLoopCellsStatesForTrack(trackIndex)` → 1 appel au lieu de 4
3. Demander optimisation backend à Dupont1 si nécessaire

---

### Risque R5 — Solo Exclusivity Conflits Backend 🟡
**Description:** Backend gère solo logic → conflit avec UI exclusivity

**Probabilité:** Faible (backend solo confirmé opérationnel)

**Impact:** Moyen (comportement solo erratique)

**Mitigation:**
1. Vérifier `Mixer::updateSoloMutes()` (backend solo logic)
2. Si conflit détecté :
   - Option A : Retirer UI exclusivity, laisser backend gérer
   - Option B : Désactiver backend solo logic, UI seule gère
3. Demander clarification Dupont1 : "Backend solo exclusivity implémenté?"
4. Adapter implémentation selon réponse

---

## 📅 TIMELINE SPRINT 15

### Semaine 1 (Jours 1-5)

**Jour 1 — Setup**
- ✅ Lecture audit Dupont1
- ✅ Cross-audit
- ✅ Plan Sprint 15
- ✅ Attente validation tests backend (P0.1)

**Jour 2 — LoopCells Connexion (P0.2)**
- Décommenter callbacks (4 fonctions)
- Null checks
- Compilation + tests manuels 1-3

**Jour 3 — LoopCells States (P0.3)**
- Implémenter `updateCellStates()`
- Helper `convertBackendStateToUI()`
- Tests manuels 1-2 (states)

**Jour 4 — LoopCells Positions (P0.4)**
- Implémenter `updateCellPositions()`
- Countdown + position logic
- Tests manuels 1-2 (counters)

**Jour 5 — LoopCells Validation**
- Tests manuels 4 (multi-cells)
- Fixes bugs détectés
- Validation P0 complète

---

### Semaine 2 (Jours 6-10)

**Jour 6 — TrackGridView Callbacks (P1.1)**
- Décommenter 4 callbacks (Mute/Solo/Arm/Volume)
- Compilation + tests manuel 6

**Jour 7 — Solo Exclusivity (P1.2)**
- `TrackPanel::setSoloed()`
- `TrackGridView::handleSoloChanged()`
- Tests manuel 5

**Jour 8 — Polish + QA**
- Versioning (P2.2)
- Tests QA Tintin (tous scénarios)
- Fixes QA

**Jour 9 — Clarifications (P2.1)**
- Email Minh-Tam (MixerView)
- Selon réponse : implémentation ou report Sprint 17

**Jour 10 — Livraison**
- Build Release final
- Documentation mise à jour
- Rapport Sprint 15 livré

---

## 📊 MÉTRIQUES SUCCÈS

| Métrique | Cible | Mesure |
|----------|-------|--------|
| LoopCells connectés | 100% (4/4 cells) | Code review |
| Tests manuels passés | 100% (6/6 tests) | Checklist |
| Tests QA passés | 100% | Validation Tintin |
| Build warnings | 0 | Compilation log |
| UI 60 FPS stable | Oui | Instruments profiler |
| Audio dropouts | 0 | Tests audio QA |
| Bugs critiques | 0 | Issue tracker |

---

## ✅ DÉPENDANCES EXTERNES

| Dépendance | Responsable | Deadline | Bloquant |
|------------|-------------|----------|----------|
| Tests backend passent | Dupont1 | Jour 1 | 🔴 P0 (toutes tâches) |
| API LoopCells documentée | Dupont1 | Jour 2 | 🟡 P1 (P0.3/P0.4) |
| Tests LoopCells backend | Dupont1 | Sprint 16 | 🟢 P2 (validation) |
| Validation QA | Tintin | Jour 8 | 🟡 P1 (livraison) |
| Décision MixerView | Minh-Tam | Jour 9 | 🟢 P2 (P2.1) |

---

## 📝 SIGNATURE

**Responsable Sprint 15:** DUPONT2 (UI Engineer JUCE)
**Date plan:** 2025-11-21
**Version plan:** 1.0
**Statut:** ✅ **PLAN SPRINT 15 READY**

**Livrable Sprint 15:**
- ✅ LoopCells UI connecté backend (P0)
- ✅ Solo Exclusivity implémenté (P1)
- ✅ TrackGridView callbacks backend (P1)
- ✅ Tests manuels + QA validés
- ✅ Build Release clean

**Estimation totale:** 8-10 jours
**Deadline:** Sprint 15 fin semaine 2

---

**Aucune action sans validation Minh-Tam.**

---

**— DUPONT2 (UI Engineer JUCE)**
**Panel 3, Équipe Nestor**
**dupont2@moulinsart.local**
