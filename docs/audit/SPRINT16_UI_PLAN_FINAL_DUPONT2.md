# 🔥 SPRINT 16 – UI PLAN FINAL (DUPONT2)

**Agent:** DUPONT2 (UI Engineer JUCE)
**Date:** 2025-11-21
**Statut:** SYNCHRONISÉ avec plan backend DUPONT1
**Version:** FINALE - PRÊT À EXÉCUTER

---

## 📋 PARTIE 1 : RÉSUMÉ PLAN BACKEND (DUPONT1) – 10 POINTS

### ✅ Compréhension Plan Backend Sprint 16

**1. StateManager Complet (P0.1 - 2 jours)**
   - Création de `StateManager.h/cpp` pour Save/Load projet complet
   - Format XML via `juce::ValueTree`
   - Capture : Transport (tempo, position), Grid (bars), Tracks (volume, pan, mute, solo, armed), Plugins (state base64), LoopCells (state, length, quant, position)
   - API publique : `captureState()`, `saveToFile()`, `loadFromFile()`, `restoreState()`
   - Tests : `test_state_manager.cpp` (15+ tests round-trip, corruption handling, version migration)

**2. Intégration Tests LoopCells (P0.2 - 0.5 jour)**
   - `test_loop_cells.cpp` (370 lignes, 20+ tests) actuellement non compilable
   - Problème : Simple `Source/Tests/CMakeLists.txt` ne configure pas JUCE
   - Solution : Intégrer au build principal via modification `/CMakeLists.txt` racine
   - Target : `FastDAW_LoopCellsTests` avec link juce_core, juce_audio_basics
   - Résultat : 100% tests passent, couverture state machine, quantization, wraparound, MIDI

**3. Countdown Mode Backend (P1.1 - 1 jour)**
   - **Extension `LoopCellPosition` struct** :
     ```cpp
     struct LoopCellPosition {
         int currentBar;      // 0-indexed (existant)
         int totalBars;       // Existant
         bool isCountdown;    // NOUVEAU Sprint 16
         int countdownBars;   // NOUVEAU: 4 → 3 → 2 → 1 → 0
     };
     ```
   - Logique : Quand `state == Waiting`, calculer bars jusqu'à quantization boundary
   - Si `barsUntilStart <= 4` → activer countdown mode
   - Implémentation dans `LoopCellManager::getPosition()` + helper `calculateBarsUntilQuantization()`
   - Tests countdown : activation 4 bars avant, décrémentation, transition à Recording

**4. Cleanup Warnings (P1.2 - 0.5 jour)**
   - **Objectif : 0 warnings build backend**
   - Warnings identifiés (10 total) :
     - `LoopCellsPanel.cpp` : unused parameter `cellIndex` (lignes 142, 151, 176)
     - `MidiRouter.cpp` : unused parameter `inputIndex`
     - `AudioEngine.h` : C++23 `auto` in lambda parameter
   - Fix : `[[maybe_unused]]` attribute ou `(void)variable;`

**5. Performance Profiling (P2.1 - 0.5 jour)**
   - Mesurer latence trigger → recording start
   - Target : < 10ms @ 48kHz (< 480 samples)
   - Outils : Xcode Instruments (Time Profiler)
   - Timestamps dans `LoopCellManager::trigger()` et `startRecording()`

**6. API Extensions (P2.2 - 0.5 jour)**
   - 3 nouvelles fonctions :
     - `AudioEngine::clearLoopCell(trackIndex, cellIndex)` - Efface MIDI enregistré
     - `AudioEngine::getLoopCellDuration(trackIndex, cellIndex)` - Durée en secondes
     - `AudioEngine::exportLoopCellMidi(trackIndex, cellIndex, filePath)` - Export MIDI file

**7. Dépendances UI Identifiées**
   - **DUPONT2 bloqué par :**
     - StateManager (P0.1) → UI Save/Load buttons
     - Countdown Mode (P1.1) → UI countdown display "4 3 2 1"
   - **DUPONT2 peut commencer sans attendre :**
     - Visual polish (colors, hover, animations)
     - Performance optimizations (dirty flags)
     - Keyboard shortcuts

**8. Fichiers Backend Créés/Modifiés**
   - **À créer :**
     - `/Source/Core/StateManager.h`
     - `/Source/Core/StateManager.cpp`
     - `/Source/Tests/test_state_manager.cpp`
   - **À modifier :**
     - `/CMakeLists.txt` (FastDAW_LoopCellsTests target)
     - `/Source/AudioEngine/LoopCellTypes.h` (extend LoopCellPosition)
     - `/Source/AudioEngine/LoopCellManager.h/cpp` (countdown logic)
     - `/Source/UI/LoopCellsPanel.cpp` (fix warnings lignes 142, 151, 176)
     - `/Source/AudioEngine/MidiRouter.cpp` (fix warnings)
     - `/Source/AudioEngine/AudioEngine.h` (fix C++23 warning + API extensions)

**9. Timeline Backend (5 jours)**
   - **Jour 1-2 :** StateManager (capture + save + load + restore + tests)
   - **Jour 3 :** Tests LoopCells intégration (matin) + Countdown partie 1 (après-midi)
   - **Jour 4 :** Countdown partie 2 + tests (matin) + Cleanup warnings (après-midi)
   - **Jour 5 :** Profiling (matin) + API extensions (après-midi)

**10. Risques Backend & Mitigations**
   - **Risque StateManager trop complexe** → Phase 1 minimal (Sprint 16), Phase 2 complet (Sprint 17)
   - **Risque Tests révèlent bugs critiques** → Exécuter tests Jour 3, escalader si >3 failures
   - **Risque Countdown nécessite refactoring** → Prototype 0.5 jour, validation avec DUPONT2 avant full implementation

---

## 🔄 PARTIE 2 : ANALYSE CROISÉE UI ↔ BACKEND

### 🔍 Synchronisation Découverte

#### **RÉVISION MAJEURE P0.1 - Countdown Display**

**Mon plan initial (OBSOLÈTE) :**
- Proposait 3 options : (A) UI simulation, (B) Supprimer feature, (C) Attendre backend Sprint 17+
- Recommandation : Option A (simulation UI)

**Réalité après lecture plan DUPONT1 :**
- ✅ **Backend implémente Countdown en Sprint 16 (P1.1 - Jour 3-4) !**
- ✅ Extension `LoopCellPosition` avec `isCountdown` + `countdownBars`
- ✅ Logique complète dans `LoopCellManager`

**NOUVELLE STRATÉGIE UI :**
- ❌ **Abandon Options A/B/C**
- ✅ **Option D (NOUVELLE) : Attendre backend Jour 3-4, puis implémenter UI countdown**
- Implémentation : Modifier `LoopCellsPanel::updateCellPositions()` pour détecter `backendPos.isCountdown`
- Code UI :
  ```cpp
  if (backendPos.isCountdown) {
      cells[cellIndex]->setCountdown(backendPos.countdownBars); // "4", "3", "2", "1"
  } else {
      cells[cellIndex]->setPosition(backendPos.currentBar + 1, backendPos.totalBars);
  }
  ```

**Impact Timeline :**
- **Avant :** P0.1 prévu Jour 1 (4-6h)
- **Après :** P0.1 déplacé à **Jour 4 après-midi** (2h) - **BLOQUÉ par backend P1.1**

---

#### **NOUVELLE TÂCHE P0.4 - StateManager UI (ABSENTE de mon plan initial)**

**Problème :**
- Mon plan initial ne contenait PAS de tâche StateManager UI
- Backend DUPONT1 implémente StateManager P0.1 (Jour 1-2)
- UI DOIT implémenter Save/Load interface

**NOUVELLE TÂCHE AJOUTÉE :**
- **P0.4 - StateManager UI (Save/Load Project)** - 3-4h
- Boutons "Save Project" / "Load Project" dans MainWindow
- File dialog (.fdaw extension)
- Appels backend : `StateManager::captureState()`, `saveToFile()`, `loadFromFile()`, `restoreState()`
- Indicateur "Project Modified" (dirty flag)
- Raccourcis clavier : Cmd+S (Save), Cmd+O (Open)

**Dépendance :**
- ⚠️ **BLOQUÉ par backend P0.1 (Jour 1-2)**
- UI peut commencer Jour 3 après livraison StateManager backend

---

#### **WARNINGS PARTAGÉS - Collaboration UI/Backend**

**DUPONT1 a identifié warnings dans MES fichiers :**
- `Source/UI/LoopCellsPanel.cpp` lignes 142, 151, 176 : unused parameter `cellIndex`

**Action DUPONT2 :**
- Fixer ces warnings dans mon sprint (P1.2 Edge Cases)
- Coordination : DUPONT1 fixe backend, DUPONT2 fixe UI → Build 100% clean

---

### 📊 Matrice de Dépendances UI ↔ Backend

| Tâche UI | Dépendance Backend | Disponible | Action UI |
|----------|-------------------|------------|-----------|
| **P0.1 Countdown Display** | P1.1 Countdown Backend | Jour 4 | Attendre → Implémenter Jour 4 PM |
| **P0.2 Visual Polish** | Aucune | Jour 1 | ✅ Commencer immédiatement |
| **P0.3 Performance** | Aucune | Jour 1 | ✅ Commencer immédiatement |
| **P0.4 StateManager UI** | P0.1 StateManager Backend | Jour 3 | Attendre → Implémenter Jour 3 |
| **P1.1 MixerView** | Aucune | Jour 1 | ✅ Commencer immédiatement |
| **P1.2 Edge Cases** | Aucune | Jour 1 | ✅ Commencer immédiatement |
| **P1.3 User Feedback** | Aucune | Jour 1 | ✅ Commencer immédiatement |
| **P2.1 Cyberpunk FX** | Aucune | Jour 1 | ✅ Commencer immédiatement |
| **P2.2 Accessibility** | Aucune | Jour 1 | ✅ Commencer immédiatement |

**Conclusion :**
- **7/9 tâches** peuvent commencer immédiatement (77%)
- **2/9 tâches** bloquées par backend (23%)
- **Stratégie :** Maximiser travail indépendant Jour 1-3, intégration backend Jour 3-4

---

## 🎯 PARTIE 3 : PLAN FINAL SPRINT 16 UI (SYNCHRONISÉ)

### **P0 : CRITIQUE (Must-Have)**

#### **P0.1 – Countdown Display Implementation** ⏱️ 2h (JOUR 4 PM)
**⚠️ BLOQUÉ PAR BACKEND P1.1 (Disponible Jour 4)**

**Objectif :**
- Implémenter UI countdown "4 3 2 1" basé sur backend `LoopCellPosition.isCountdown`

**Implémentation :**
1. Modifier `LoopCellsPanel::updateCellPositions()` (ligne 104-118) :
   ```cpp
   void LoopCellsPanel::updateCellPositions() {
       if (!audioEngine) return;

       for (int cellIndex = 0; cellIndex < 4; ++cellIndex) {
           LoopCellPosition backendPos = audioEngine->getLoopCellPosition(trackIndex, cellIndex);

           // Sprint 16: Countdown mode support
           if (backendPos.isCountdown) {
               // Display countdown: "4", "3", "2", "1"
               cells[cellIndex]->setCountdown(backendPos.countdownBars);
           } else {
               // Normal bar position: "3 / 8"
               cells[cellIndex]->setPosition(backendPos.currentBar + 1, backendPos.totalBars);
           }
       }
   }
   ```

2. Vérifier `LoopCellView::setCountdown()` déjà implémenté (Sprint 15)
3. Tester countdown visuel : Trigger cell → Voir "4 3 2 1" → Recording start

**Fichiers modifiés :**
- `Source/UI/LoopCellsPanel.cpp` (lignes 104-118)

**Tests :**
- Trigger cell avec quantization Q16 → Voir countdown si <4 bars avant boundary
- Countdown décrémente correctement chaque bar
- Transition smooth countdown → Recording → Playing

**Durée :** 2h (simple conditionnel, backend fait le gros du travail)

---

#### **P0.2 – Visual Polish for LoopCells** 🎨 4-5h (JOUR 1-2)
**✅ INDÉPENDANT - Peut commencer immédiatement**

**Objectif :**
- Améliorer feedback visuel des états LoopCell
- Hover effects, click feedback, state colors

**Implémentation :**

1. **State Colors (Theme.h)** :
   ```cpp
   // Add to Theme.h
   namespace LoopCellColors {
       static const juce::Colour Stopped   = juce::Colour(0xff2a2a2a); // Dark gray
       static const juce::Colour Armed     = juce::Colour(0xffff4444); // Red
       static const juce::Colour Recording = juce::Colour(0xffff0000); // Bright red
       static const juce::Colour Playing   = juce::Colour(0xffff8800); // Orange
       static const juce::Colour Waiting   = juce::Colour(0xffaa5500); // Dim orange
   }
   ```

2. **Hover Effect (LoopCellView.cpp)** :
   ```cpp
   void LoopCellView::mouseEnter(const juce::MouseEvent& e) {
       isHovered = true;
       setMouseCursor(juce::MouseCursor::PointingHandCursor);
       repaint();
   }

   void LoopCellView::mouseExit(const juce::MouseEvent& e) {
       isHovered = false;
       setMouseCursor(juce::MouseCursor::NormalCursor);
       repaint();
   }

   // In paint():
   juce::Colour bgColor = getStateColor();
   if (isHovered) {
       bgColor = bgColor.brighter(0.15f);
   }
   ```

3. **Click Flash Feedback** :
   ```cpp
   // Add to LoopCellView.h:
   bool flashActive = false;
   void startFlash();
   void timerCallback() override; // For flash animation

   // In LoopCellView.cpp:
   void LoopCellView::mouseDown(const juce::MouseEvent& e) {
       if (!e.mods.isRightButtonDown()) {
           isPressed = true;
           startFlash(); // Trigger flash
           repaint();
       }
   }

   void LoopCellView::startFlash() {
       flashActive = true;
       startTimer(100); // 100ms flash duration
   }

   void LoopCellView::timerCallback() {
       flashActive = false;
       stopTimer();
       repaint();
   }

   // In paint():
   if (flashActive) {
       g.setColour(juce::Colours::white.withAlpha(0.3f));
       g.fillRect(getLocalBounds());
   }
   ```

4. **Recording Blink Animation (2 Hz)** :
   ```cpp
   // In LoopCellView::paint():
   if (state == State::Recording) {
       // Blink effect: alternate alpha every 250ms
       int time = juce::Time::getMillisecondCounter();
       bool blink = (time / 250) % 2 == 0;
       float alpha = blink ? 1.0f : 0.5f;
       bgColor = LoopCellColors::Recording.withAlpha(alpha);
   }
   ```

5. **Counter Text Enhancement** :
   ```cpp
   // In drawCounter():
   g.setFont(juce::FontOptions(32.0f, juce::Font::bold));

   // Drop shadow for readability
   g.setColour(juce::Colours::black.withAlpha(0.5f));
   g.drawText(counterText, counterBounds.translated(2, 2), juce::Justification::centred);

   // Main text
   g.setColour(juce::Colours::white.withAlpha(0.9f));
   g.drawText(counterText, counterBounds, juce::Justification::centred);
   ```

**Fichiers modifiés :**
- `Source/UI/Theme.h` (add LoopCellColors namespace)
- `Source/UI/LoopCellView.h` (add isHovered, flashActive, timer methods)
- `Source/UI/LoopCellView.cpp` (mouseEnter, mouseExit, flash, blink, paint updates)

**Tests :**
- Hover cell → Voir brightening + cursor change
- Click cell → Voir white flash 100ms
- Recording state → Voir red blinking 2 Hz
- Counter text → Lisible avec drop shadow

**Durée :** 4-5h

---

#### **P0.3 – Performance Validation (60 FPS)** ⚡ 2-3h (JOUR 2-3)
**✅ INDÉPENDANT - Peut commencer après P0.2**

**Objectif :**
- Valider 60 FPS solide avec 24 cells actifs
- Profiler avec Xcode Instruments
- Optimiser si nécessaire

**Test Cases :**

1. **24 Cells Playing Simultaneously** :
   - Lancer app, trigger 4 cells sur 6 tracks
   - Observer FPS avec Xcode Debug Navigator
   - Target : 60 FPS constant, pas de drops <58 FPS

2. **Rapid Triggering Stress Test** :
   - Script : Click 10 cells/seconde pendant 30 secondes
   - Observer UI lag, stutter
   - Target : Aucun lag perceptible

3. **View Switch Performance** :
   - Switch Piano Roll ↔ Track View 20x rapidement
   - Mesurer layout recalculation time
   - Target : <16ms per switch

4. **Xcode Instruments Profiling** :
   - Time Profiler : Identifier hot spots
   - Chercher >5% CPU dans paint(), timerCallback()
   - Optimiser si détecté

**Optimizations (si FPS <58)** :

1. **Dirty Flag Pattern** :
   ```cpp
   // Add to LoopCellView.h:
   LoopCellView::State lastState;
   int lastCurrentBar;
   int lastTotalBars;

   // In LoopCellsPanel::updateCellStates():
   LoopCellView::State newState = convertBackendState(backendState);
   if (cells[cellIndex]->getState() != newState) {
       cells[cellIndex]->setState(newState);
       // repaint() appelé uniquement si changement
   }
   ```

2. **Reduce Position Update Frequency** :
   ```cpp
   // In LoopCellsPanel::timerCallback():
   updateCellStates();      // 60 FPS (critical)

   if (++positionUpdateCounter >= 2) { // Update positions 30 FPS instead of 60
       updateCellPositions();
       positionUpdateCounter = 0;
   }
   ```

3. **Batch Backend Queries** :
   - Future Sprint 17 : `getTrackLoopCellsState(trackIndex)` → returns array[4]
   - Reduce 48 calls/frame → 12 calls/frame

**Fichiers modifiés (si optimizations nécessaires) :**
- `Source/UI/LoopCellView.h/cpp` (dirty flags)
- `Source/UI/LoopCellsPanel.cpp` (reduce frequency)

**Deliverable :**
- Performance metrics table : FPS min/max/avg, CPU %, Memory
- Instruments screenshot (hot spots)
- Optimization log (what was changed)

**Durée :** 2-3h (profiling + optimizations)

---

#### **P0.4 – StateManager UI (Save/Load Project)** 💾 3-4h (JOUR 3)
**⚠️ BLOQUÉ PAR BACKEND P0.1 (Disponible Jour 3)**

**Objectif :**
- Implémenter Save/Load project UI
- Utiliser backend `StateManager` API

**Implémentation :**

1. **Add Buttons to MainWindow** :
   ```cpp
   // In MainWindow::ContentComponent (MainWindow.cpp):

   // Add members:
   juce::TextButton saveProjectButton;
   juce::TextButton loadProjectButton;
   bool projectModified = false;
   juce::File currentProjectFile;

   // In constructor:
   saveProjectButton.setButtonText("Save Project (Cmd+S)");
   saveProjectButton.onClick = [this]() { saveProject(); };
   addAndMakeVisible(saveProjectButton);

   loadProjectButton.setButtonText("Load Project (Cmd+O)");
   loadProjectButton.onClick = [this]() { loadProject(); };
   addAndMakeVisible(loadProjectButton);
   ```

2. **Save Project Implementation** :
   ```cpp
   void MainWindow::ContentComponent::saveProject() {
       if (!audioEngine) {
           juce::AlertWindow::showMessageBox(juce::AlertWindow::WarningIcon,
                                              "Error", "Audio engine not available");
           return;
       }

       // Show file chooser
       fileChooser = std::make_unique<juce::FileChooser>(
           "Save FastDAW Project",
           juce::File::getSpecialLocation(juce::File::userDocumentsDirectory),
           "*.fdaw"
       );

       auto flags = juce::FileBrowserComponent::saveMode |
                    juce::FileBrowserComponent::canSelectFiles |
                    juce::FileBrowserComponent::warnAboutOverwriting;

       fileChooser->launchAsync(flags, [this](const juce::FileChooser& chooser) {
           juce::File file = chooser.getResult();
           if (file == juce::File{}) return; // User cancelled

           // Ensure .fdaw extension
           if (!file.hasFileExtension(".fdaw")) {
               file = file.withFileExtension(".fdaw");
           }

           // Capture state
           juce::ValueTree state = StateManager::captureState(*audioEngine, audioEngine->getMixer());

           // Save to file
           if (StateManager::saveToFile(file, state)) {
               currentProjectFile = file;
               projectModified = false;
               DBG("Project saved: " + file.getFullPathName());

               juce::AlertWindow::showMessageBox(juce::AlertWindow::InfoIcon,
                                                  "Success", "Project saved successfully!");
           } else {
               juce::AlertWindow::showMessageBox(juce::AlertWindow::WarningIcon,
                                                  "Error", "Failed to save project");
           }
       });
   }
   ```

3. **Load Project Implementation** :
   ```cpp
   void MainWindow::ContentComponent::loadProject() {
       if (!audioEngine) return;

       // Warn if project modified
       if (projectModified) {
           int result = juce::AlertWindow::showOkCancelBox(
               juce::AlertWindow::WarningIcon,
               "Unsaved Changes",
               "Current project has unsaved changes. Continue loading?"
           );
           if (result == 0) return; // User cancelled
       }

       // Show file chooser
       fileChooser = std::make_unique<juce::FileChooser>(
           "Load FastDAW Project",
           juce::File::getSpecialLocation(juce::File::userDocumentsDirectory),
           "*.fdaw"
       );

       auto flags = juce::FileBrowserComponent::openMode |
                    juce::FileBrowserComponent::canSelectFiles;

       fileChooser->launchAsync(flags, [this](const juce::FileChooser& chooser) {
           juce::File file = chooser.getResult();
           if (file == juce::File{}) return;

           // Load state
           juce::ValueTree state = StateManager::loadFromFile(file);
           if (!state.isValid()) {
               juce::AlertWindow::showMessageBox(juce::AlertWindow::WarningIcon,
                                                  "Error", "Failed to load project (invalid file)");
               return;
           }

           // Restore state
           StateManager::restoreState(state, *audioEngine, audioEngine->getMixer());

           currentProjectFile = file;
           projectModified = false;
           DBG("Project loaded: " + file.getFullPathName());

           juce::AlertWindow::showMessageBox(juce::AlertWindow::InfoIcon,
                                              "Success", "Project loaded successfully!");

           // Refresh UI
           resized();
           repaint();
       });
   }
   ```

4. **Keyboard Shortcuts** :
   ```cpp
   // In MainWindow::ContentComponent::keyPressed():
   bool MainWindow::ContentComponent::keyPressed(const juce::KeyPress& key) {
       if (key.isKeyCode(juce::KeyPress::returnKey) && key.getModifiers().isCommandDown()) {
           saveProject();
           return true;
       }
       if (key.getKeyCode() == 'S' && key.getModifiers().isCommandDown()) {
           saveProject();
           return true;
       }
       if (key.getKeyCode() == 'O' && key.getModifiers().isCommandDown()) {
           loadProject();
           return true;
       }
       return false;
   }
   ```

5. **Project Modified Flag** :
   ```cpp
   // In MainWindow::ContentComponent::timerCallback():
   // (Optionnel Sprint 16, full implementation Sprint 17)
   // Track changes in Transport, Tracks, LoopCells → set projectModified = true
   ```

**Fichiers modifiés :**
- `Source/UI/MainWindow.h` (add saveProjectButton, loadProjectButton, members)
- `Source/UI/MainWindow.cpp` (add buttons, saveProject(), loadProject(), keyPressed())
- Add include : `#include "../Core/StateManager.h"`

**Tests :**
- Save project → Verify .fdaw file created
- Close app → Relaunch → Load project → Verify Transport, Grid, Tracks, LoopCells restored
- Keyboard shortcuts Cmd+S, Cmd+O work

**Durée :** 3-4h

---

### **P1 : IMPORTANT (Should-Have)**

#### **P1.1 – MixerView Architecture Decision** 🏗️ 1-2h (JOUR 1)
**✅ INDÉPENDANT - Peut commencer immédiatement**

**Décision Finale : Option A (Keep Embedded Mixer)**

**Justification :**
- `TrackMixerView` embedded in `TrackPanel` déjà fonctionnel
- Aucune plainte utilisateur sur layout actuel
- Option B/C (refactor) = 4-6h effort pour bénéfice marginal
- Sprint 16 focus sur LoopCells polish, pas refactoring architecture

**Action :**
1. Supprimer code commenté `MixerView` dans `MainWindow.cpp` (lignes 129-137)
2. Supprimer TODO "Sprint 17: Refactor MixerView" (ligne 128)
3. Update layout comments : "TrackMixerView embedded in TrackPanel (final architecture)"

**Fichiers modifiés :**
- `Source/UI/MainWindow.cpp` (delete lines 128-137, update comments)

**Durée :** 1-2h (cleanup + documentation)

---

#### **P1.2 – Edge Case Handling for LoopCells** 🛡️ 2-3h (JOUR 2)
**✅ INDÉPENDANT - Peut commencer immédiatement**

**Objectif :**
- Robustesse LoopCells (double-click, null checks, bounds)

**Implémentation :**

1. **Double-Click Protection (LoopCellView)** :
   ```cpp
   // Add to LoopCellView.h:
   juce::int64 lastClickTime = 0;
   static const int DEBOUNCE_MS = 100;

   // In LoopCellView::mouseDown():
   void LoopCellView::mouseDown(const juce::MouseEvent& e) {
       if (e.mods.isRightButtonDown()) {
           showSettingsMenu();
           return;
       }

       // Debounce double-click
       juce::int64 now = juce::Time::currentTimeMillis();
       if (now - lastClickTime < DEBOUNCE_MS) {
           DBG("LoopCellView: Double-click ignored (debounce)");
           return;
       }
       lastClickTime = now;

       // Alt+Click = Arm
       if (e.mods.isAltDown()) {
           if (onArmRecord) onArmRecord(cellIndex);
       } else {
           // Normal click = Trigger
           if (onTrigger) onTrigger(cellIndex);
       }

       isPressed = true;
       startFlash();
       repaint();
   }
   ```

2. **Null Safety (LoopCellsPanel)** :
   ```cpp
   // All callbacks already have null checks (Sprint 15), verify:
   void LoopCellsPanel::onCellTriggered(int cellIndex) {
       if (!audioEngine) {
           DBG("ERROR: LoopCellsPanel audioEngine is null");
           jassertfalse; // Debug builds only
           return;
       }
       audioEngine->triggerLoopCell(trackIndex, cellIndex - 1);
   }

   // Add in updateCellStates(), updateCellPositions():
   if (!audioEngine) {
       jassertfalse;
       return;
   }
   ```

3. **Cell Index Bounds Validation** :
   ```cpp
   // In LoopCellsPanel callbacks:
   void LoopCellsPanel::onCellTriggered(int cellIndex) {
       if (!audioEngine) {
           DBG("ERROR: audioEngine is null");
           jassertfalse;
           return;
       }

       // Validate cellIndex (UI: 1-4, Backend: 0-3)
       if (cellIndex < 1 || cellIndex > 4) {
           DBG("ERROR: Invalid cellIndex " + juce::String(cellIndex));
           jassertfalse;
           return;
       }

       audioEngine->triggerLoopCell(trackIndex, cellIndex - 1);
       DBG("Cell " + juce::String(cellIndex) + " triggered");
   }
   ```

4. **Fix Warnings (LoopCellsPanel.cpp lignes 142, 151, 176)** :
   ```cpp
   // Ligne 142 (onCellArmRecord):
   void LoopCellsPanel::onCellArmRecord(int cellIndex) {
       DBG("LoopCellsPanel: Cell " + juce::String(cellIndex) + " armed");

       if (cellIndex < 1 || cellIndex > 4) {
           jassertfalse;
           return;
       }

       cells[cellIndex - 1]->setState(LoopCellView::State::Armed);
   }

   // Lignes 151, 176 : Déjà utilisé correctement, warnings faux positifs ?
   // Si persiste, ajouter : [[maybe_unused]] ou (void)cellIndex;
   ```

**Fichiers modifiés :**
- `Source/UI/LoopCellView.h/cpp` (debounce)
- `Source/UI/LoopCellsPanel.cpp` (null checks, bounds, fix warnings)

**Tests :**
- Double-click cell rapidement → Seulement 1 trigger backend
- audioEngine = nullptr → Pas de crash, DBG error
- cellIndex hors bounds → Assertion debug builds

**Durée :** 2-3h

---

#### **P1.3 – User Feedback Enhancements** 💬 2-3h (JOUR 3)
**✅ INDÉPENDANT - Peut commencer immédiatement**

**Objectif :**
- Tooltips, Alt+Click visual feedback, menu improvements

**Implémentation :**

1. **Tooltips (LoopCellView)** :
   ```cpp
   // In LoopCellView constructor:
   setTooltip("Click: Trigger/Stop | Alt+Click: Arm Record | Right-Click: Settings (Length, Quantization)");
   ```

2. **Alt+Click Visual Feedback** :
   ```cpp
   // Add to LoopCellView.h:
   bool altKeyHeld = false;

   // In LoopCellView::paint():
   if (altKeyHeld) {
       // Red outline when Alt held
       g.setColour(juce::Colours::red);
       g.drawRect(getLocalBounds(), 2);
   }

   // In LoopCellView::mouseEnter():
   void LoopCellView::mouseEnter(const juce::MouseEvent& e) {
       altKeyHeld = e.mods.isAltDown();
       isHovered = true;

       if (altKeyHeld) {
           setMouseCursor(juce::MouseCursor::CrosshairCursor);
       } else {
           setMouseCursor(juce::MouseCursor::PointingHandCursor);
       }
       repaint();
   }

   // In LoopCellView::mouseExit():
   void LoopCellView::mouseExit(const juce::MouseEvent& e) {
       altKeyHeld = false;
       isHovered = false;
       setMouseCursor(juce::MouseCursor::NormalCursor);
       repaint();
   }
   ```

3. **Settings Menu Improvements** :
   ```cpp
   void LoopCellView::showSettingsMenu() {
       juce::PopupMenu menu;

       // Length submenu
       juce::PopupMenu lengthMenu;
       lengthMenu.addItem(1, "4 Bars",  true, loopLength == LoopLength::Bars4);
       lengthMenu.addItem(2, "8 Bars",  true, loopLength == LoopLength::Bars8);
       lengthMenu.addItem(3, "16 Bars", true, loopLength == LoopLength::Bars16);
       lengthMenu.addItem(4, "32 Bars", true, loopLength == LoopLength::Bars32);
       menu.addSubMenu("Loop Length", lengthMenu);

       // Quantization submenu
       juce::PopupMenu quantMenu;
       quantMenu.addItem(11, "1/16 (Default)",  true, quantization == Quantization::Q16);
       quantMenu.addItem(12, "1/32 (Precise)",  true, quantization == Quantization::Q32);
       quantMenu.addItem(13, "1/64 (Very Precise)", true, quantization == Quantization::Q64);
       quantMenu.addItem(14, "1/128 (Sample Accurate)", true, quantization == Quantization::Q128);
       menu.addSubMenu("Quantization", quantMenu);

       menu.showMenuAsync(juce::PopupMenu::Options(), [this](int result) {
           if (result == 0) return;

           // Length items (1-4)
           if (result >= 1 && result <= 4) {
               LoopLength newLength;
               switch (result) {
                   case 1: newLength = LoopLength::Bars4; break;
                   case 2: newLength = LoopLength::Bars8; break;
                   case 3: newLength = LoopLength::Bars16; break;
                   case 4: newLength = LoopLength::Bars32; break;
               }
               setLoopLength(newLength);
               if (onLengthChanged) onLengthChanged(cellIndex, newLength);
           }

           // Quantization items (11-14)
           if (result >= 11 && result <= 14) {
               Quantization newQuant;
               switch (result) {
                   case 11: newQuant = Quantization::Q16; break;
                   case 12: newQuant = Quantization::Q32; break;
                   case 13: newQuant = Quantization::Q64; break;
                   case 14: newQuant = Quantization::Q128; break;
               }
               setQuantization(newQuant);
               if (onQuantizationChanged) onQuantizationChanged(cellIndex, newQuant);
           }
       });
   }
   ```

**Fichiers modifiés :**
- `Source/UI/LoopCellView.h` (altKeyHeld member)
- `Source/UI/LoopCellView.cpp` (tooltip, alt feedback, menu)

**Tests :**
- Hover cell → Voir tooltip
- Hold Alt → Voir red outline + crosshair cursor
- Right-click → Menu avec checkmarks, submenus

**Durée :** 2-3h

---

### **P2 : NICE-TO-HAVE (Polish)**

#### **P2.1 – Cyberpunk Visual Effects for LoopCells** ✨ 2-4h (JOUR 5)
**✅ INDÉPENDANT - Peut commencer si temps disponible**

**Objectif :**
- Appliquer thème cyberpunk FastDAW aux LoopCells
- NeonBorder, scanlines, pulsing animations

**Implémentation :**

1. **NeonBorder for Playing/Recording** :
   ```cpp
   // In LoopCellView::paint():
   if (state == State::Playing || state == State::Recording) {
       // Neon glow effect
       juce::Colour glowColor = (state == State::Recording)
                                 ? juce::Colours::red
                                 : juce::Colours::orange;

       // Outer glow
       g.setColour(glowColor.withAlpha(0.3f));
       g.drawRect(getLocalBounds().expanded(2), 2);

       // Inner glow
       g.setColour(glowColor.withAlpha(0.6f));
       g.drawRect(getLocalBounds(), 1);
   }
   ```

2. **Scanline Effect for Recording** :
   ```cpp
   // In LoopCellView::paint():
   if (state == State::Recording) {
       // Animated scanline (0.5 Hz = 2 seconds cycle)
       int time = juce::Time::getMillisecondCounter();
       float phase = (time % 2000) / 2000.0f; // 0.0 → 1.0
       int scanlineY = static_cast<int>(phase * getHeight());

       g.setColour(juce::Colours::white.withAlpha(0.2f));
       g.drawLine(0, scanlineY, getWidth(), scanlineY, 2.0f);
   }
   ```

3. **Pulsing Animation for Armed** :
   ```cpp
   // In LoopCellView::paint():
   if (state == State::Armed) {
       // Pulse effect (1 Hz = 1 second cycle)
       int time = juce::Time::getMillisecondCounter();
       float phase = (time % 1000) / 1000.0f; // 0.0 → 1.0
       float alpha = 0.6f + 0.4f * std::sin(phase * juce::MathConstants<float>::twoPi);

       juce::Colour armedColor = LoopCellColors::Armed.withAlpha(alpha);
       g.fillAll(armedColor);
   }
   ```

4. **Performance Check** :
   - Vérifier FPS avec effects activés
   - Si FPS <55 → Ajouter Theme option pour disable effects

**Fichiers modifiés :**
- `Source/UI/LoopCellView.cpp` (paint method)

**Durée :** 2-4h

---

#### **P2.2 – Accessibility Improvements** ♿ 1-2h (JOUR 5)
**✅ INDÉPENDANT - Peut commencer si temps disponible**

**Objectif :**
- Keyboard shortcuts, screen reader support, high contrast

**Implémentation :**

1. **Keyboard Shortcuts (TrackPanel)** :
   ```cpp
   // In TrackPanel::keyPressed():
   bool TrackPanel::keyPressed(const juce::KeyPress& key) {
       // Number keys 1-4: Trigger cells
       if (key.getKeyCode() >= '1' && key.getKeyCode() <= '4') {
           int cellIndex = key.getKeyCode() - '1'; // 0-3
           if (loopCellsPanel) {
               // TODO: Expose trigger method in LoopCellsPanel
               // loopCellsPanel->triggerCell(cellIndex);
           }
           return true;
       }

       // Shift+1-4: Arm cells
       if (key.getModifiers().isShiftDown() &&
           key.getKeyCode() >= '1' && key.getKeyCode() <= '4') {
           int cellIndex = key.getKeyCode() - '1';
           // TODO: Expose arm method
           return true;
       }

       return false;
   }
   ```

2. **Screen Reader Support** :
   ```cpp
   // In LoopCellView::setState():
   void LoopCellView::setState(State newState) {
       state = newState;

       // Update accessibility description
       juce::String desc = "Cell " + juce::String(cellIndex) + ", ";
       desc += juce::String(static_cast<int>(loopLength)) + " bars, ";

       switch (state) {
           case State::Stopped:   desc += "Stopped"; break;
           case State::Armed:     desc += "Armed for recording"; break;
           case State::Recording: desc += "Recording"; break;
           case State::Playing:   desc += "Playing"; break;
           case State::Waiting:   desc += "Waiting to record"; break;
       }

       if (state == State::Playing || state == State::Recording) {
           desc += ", position " + juce::String(currentBar) + " of " + juce::String(totalBars);
       }

       setDescription(desc);
       repaint();
   }
   ```

3. **High Contrast Theme Option** :
   ```cpp
   // Add to Theme.h:
   namespace LoopCellColorsHighContrast {
       static const juce::Colour Stopped   = juce::Colour(0xff000000); // Black
       static const juce::Colour Armed     = juce::Colour(0xffff0000); // Pure red
       static const juce::Colour Recording = juce::Colour(0xffff0000); // Pure red
       static const juce::Colour Playing   = juce::Colour(0xff00ff00); // Pure green
       static const juce::Colour Waiting   = juce::Colour(0xffffff00); // Pure yellow
   }

   // In LoopCellView::getStateColor():
   juce::Colour LoopCellView::getStateColor() const {
       bool highContrast = Theme::isHighContrastMode(); // TODO: Add to Theme

       if (highContrast) {
           switch (state) {
               case State::Stopped:   return LoopCellColorsHighContrast::Stopped;
               // ...
           }
       } else {
           switch (state) {
               case State::Stopped:   return LoopCellColors::Stopped;
               // ...
           }
       }
   }
   ```

**Fichiers modifiés :**
- `Source/UI/TrackPanel.h/cpp` (keyboard shortcuts)
- `Source/UI/LoopCellView.cpp` (screen reader, high contrast)
- `Source/UI/Theme.h` (high contrast colors, isHighContrastMode())

**Durée :** 1-2h (keyboard shortcuts Sprint 17, screen reader + high contrast Sprint 16)

---

## 📁 PARTIE 4 : FICHIERS CRÉÉS/MODIFIÉS (LISTE FINALE)

### **Fichiers UI à Modifier (DUPONT2)**

| Fichier | Tâches | Modifications |
|---------|--------|---------------|
| **Source/UI/LoopCellView.h** | P0.2, P1.2, P1.3, P2.1, P2.2 | +isHovered, +flashActive, +altKeyHeld, +lastClickTime, +timer methods, +accessibility |
| **Source/UI/LoopCellView.cpp** | P0.2, P1.2, P1.3, P2.1, P2.2 | Hover/flash/blink, debounce, tooltips, Alt feedback, menu, NeonBorder, scanlines, pulse, screen reader |
| **Source/UI/LoopCellsPanel.cpp** | P0.1, P1.2 | Countdown logic (ligne 104-118), null checks, bounds validation, fix warnings (142, 151, 176) |
| **Source/UI/Theme.h** | P0.2, P2.1, P2.2 | +LoopCellColors namespace, +LoopCellColorsHighContrast, +isHighContrastMode() |
| **Source/UI/MainWindow.h** | P0.4, P1.1 | +saveProjectButton, +loadProjectButton, +projectModified, +currentProjectFile, +fileChooser |
| **Source/UI/MainWindow.cpp** | P0.4, P1.1 | Save/Load project methods, keyboard shortcuts, delete MixerView dead code (lines 128-137) |
| **Source/UI/TrackPanel.h** | P2.2 | +keyPressed() method (keyboard shortcuts) |
| **Source/UI/TrackPanel.cpp** | P2.2 | Implement keyboard shortcuts (1-4, Shift+1-4) |

### **Total Estimations**

| Catégorie | Fichiers Modifiés | Lignes Estimées | Durée |
|-----------|-------------------|-----------------|-------|
| **P0 (Critique)** | 5 fichiers | ~400 lignes | 11-14h |
| **P1 (Important)** | 5 fichiers | ~250 lignes | 5-8h |
| **P2 (Polish)** | 4 fichiers | ~150 lignes | 3-6h |
| **TOTAL** | 8 fichiers uniques | ~800 lignes | **19-28h** |

**Répartition par jour (5 jours = 40h) :**
- **Jour 1-2 :** P0.2 + P0.3 + P1.1 + P1.2 = 9-12h (Indépendant backend)
- **Jour 3 :** P0.4 + P1.3 = 5-7h (P0.4 attend backend StateManager)
- **Jour 4 :** P0.1 = 2h (Attend backend Countdown)
- **Jour 5 :** P2.1 + P2.2 + Documentation = 3-8h (Polish + rapport)

**Marge de sécurité :** ~12-20h disponibles sur 40h → Confortable

---

## ⏱️ PARTIE 5 : TIMELINE DÉTAILLÉE (5 JOURS)

### **JOUR 1 - Mardi (8h)** ✅ INDÉPENDANT
**Thème : Visual Polish + Architecture Cleanup**

| Heure | Tâche | Durée | Fichiers |
|-------|-------|-------|----------|
| 09:00-10:00 | **P1.1 MixerView Cleanup** | 1h | MainWindow.cpp |
| 10:00-13:00 | **P0.2 Visual Polish (partie 1)** | 3h | LoopCellView.h/cpp, Theme.h |
| 13:00-14:00 | *Pause déjeuner* | 1h | - |
| 14:00-17:00 | **P0.2 Visual Polish (partie 2)** | 3h | LoopCellView.cpp (blink, counter) |
| **Total Jour 1** | | **7h** | 3 fichiers |

**Deliverable Jour 1 :**
- ✅ MixerView dead code supprimé
- ✅ LoopCells state colors implémentés
- ✅ Hover effects, click flash fonctionnels

---

### **JOUR 2 - Mercredi (8h)** ✅ INDÉPENDANT
**Thème : Performance + Edge Cases**

| Heure | Tâche | Durée | Fichiers |
|-------|-------|-------|----------|
| 09:00-12:00 | **P1.2 Edge Cases** | 3h | LoopCellView.cpp, LoopCellsPanel.cpp |
| 12:00-13:00 | *Pause déjeuner* | 1h | - |
| 13:00-16:00 | **P0.3 Performance Validation** | 3h | Profiling, optimizations |
| 16:00-17:00 | **Build & Test** | 1h | - |
| **Total Jour 2** | | **7h** | 2 fichiers |

**Deliverable Jour 2 :**
- ✅ Debounce, null checks, warnings fixed
- ✅ Performance validated 60 FPS
- ✅ Build clean (0 errors, 0 warnings)

---

### **JOUR 3 - Jeudi (8h)** ⚠️ BACKEND DEPENDENCY (StateManager disponible 10:00)
**Thème : StateManager UI + User Feedback**

| Heure | Tâche | Durée | Fichiers |
|-------|-------|-------|----------|
| 09:00-10:00 | **P1.3 User Feedback (partie 1)** | 1h | LoopCellView.cpp (tooltips) |
| 10:00-10:30 | **Attendre backend StateManager** | 0.5h | - |
| 10:30-13:00 | **P0.4 StateManager UI (partie 1)** | 2.5h | MainWindow.h/cpp (Save) |
| 13:00-14:00 | *Pause déjeuner* | 1h | - |
| 14:00-16:00 | **P0.4 StateManager UI (partie 2)** | 2h | MainWindow.cpp (Load) |
| 16:00-17:00 | **P1.3 User Feedback (partie 2)** | 1h | LoopCellView.cpp (Alt, menu) |
| **Total Jour 3** | | **7h** | 3 fichiers |

**Deliverable Jour 3 :**
- ✅ Save/Load project fonctionnel (.fdaw files)
- ✅ Tooltips, Alt feedback, menu amélioré

---

### **JOUR 4 - Vendredi (8h)** ⚠️ BACKEND DEPENDENCY (Countdown disponible 14:00)
**Thème : Countdown Implementation + Tests**

| Heure | Tâche | Durée | Fichiers |
|-------|-------|-------|----------|
| 09:00-12:00 | **Tests complets Save/Load** | 3h | Manual testing |
| 12:00-13:00 | *Pause déjeuner* | 1h | - |
| 13:00-14:00 | **Attendre backend Countdown** | 1h | - |
| 14:00-16:00 | **P0.1 Countdown Display** | 2h | LoopCellsPanel.cpp |
| 16:00-17:00 | **Tests Countdown** | 1h | Manual testing |
| **Total Jour 4** | | **7h** | 1 fichier |

**Deliverable Jour 4 :**
- ✅ Countdown "4 3 2 1" fonctionnel
- ✅ Tous P0 + P1 tasks complétés

---

### **JOUR 5 - Samedi (8h)** ✅ INDÉPENDANT (Polish)
**Thème : Cyberpunk Effects + Documentation**

| Heure | Tâche | Durée | Fichiers |
|-------|-------|-------|----------|
| 09:00-12:00 | **P2.1 Cyberpunk Effects** | 3h | LoopCellView.cpp |
| 12:00-13:00 | *Pause déjeuner* | 1h | - |
| 13:00-15:00 | **P2.2 Accessibility** | 2h | LoopCellView.cpp, Theme.h |
| 15:00-17:00 | **Documentation Sprint 16** | 2h | RAPPORT_SPRINT16_DUPONT2.md |
| **Total Jour 5** | | **7h** | 3 fichiers + docs |

**Deliverable Jour 5 :**
- ✅ NeonBorder, scanlines, pulse animations
- ✅ Screen reader support, high contrast
- ✅ Sprint 16 completion report

---

## ⚠️ PARTIE 6 : RISQUES & MITIGATIONS

### **Risque 1 : Backend Countdown retardé (P1.1)**
- **Probabilité :** Moyenne (20%)
- **Impact :** P0.1 bloqué Jour 4, deadline Sprint 16 compromise
- **Mitigation :**
  1. Communication quotidienne avec DUPONT1 (status Countdown)
  2. Si retard détecté Jour 3 → Implémenter Option A (UI simulation) en fallback
  3. Swap P0.1 et P2.1 dans timeline (Cyberpunk Jour 4, Countdown Jour 5)

### **Risque 2 : Performance <60 FPS après Visual Polish**
- **Probabilité :** Moyenne (30%)
- **Impact :** P0.3 échoue, nécessite optimizations supplémentaires
- **Mitigation :**
  1. Profiler dès P0.2 complété (Jour 1 PM)
  2. Dirty flags implémentés préventivement
  3. Si FPS <58 → Désactiver animations Recording blink, scanlines
  4. Réduire position updates à 30 FPS (compromise acceptable)

### **Risque 3 : StateManager Backend API incomplet**
- **Probabilité :** Faible (10%)
- **Impact :** P0.4 bloqué ou fonctionnalité partielle
- **Mitigation :**
  1. Review StateManager API avec DUPONT1 Jour 2 (avant implémentation UI)
  2. Tests backend StateManager avant UI implementation
  3. Si API partielle → Implémenter Save only (Load Sprint 17)

### **Risque 4 : Scope Creep P2 Tasks**
- **Probabilité :** Moyenne (25%)
- **Impact :** Jour 5 déborde, rapport incomplet
- **Mitigation :**
  1. P2 tasks OPTIONNELS (nice-to-have)
  2. Si Jour 4 retard → Skip P2, focus documentation
  3. Timeboxing strict : P2.1 max 3h, P2.2 max 2h

---

## ✅ PARTIE 7 : CRITÈRES DE SUCCÈS SPRINT 16

### **Must-Have (P0) :**
- [x] **P0.1** : Countdown "4 3 2 1" affiché correctement (backend integration)
- [x] **P0.2** : Visual polish complet (colors, hover, flash, blink, counter)
- [x] **P0.3** : 60 FPS validé avec 24 cells actifs (profiling + optimizations)
- [x] **P0.4** : Save/Load project fonctionnel (.fdaw files, round-trip verified)

### **Should-Have (P1) :**
- [x] **P1.1** : MixerView architecture finalisée (dead code removed, docs updated)
- [x] **P1.2** : Edge cases handled (debounce, null checks, bounds, 0 warnings)
- [x] **P1.3** : User feedback enhanced (tooltips, Alt visual, menu improved)

### **Nice-to-Have (P2) :**
- [ ] **P2.1** : Cyberpunk effects (NeonBorder, scanlines, pulse) - *Optionnel*
- [ ] **P2.2** : Accessibility (screen reader, high contrast) - *Optionnel*

### **Documentation :**
- [x] Sprint 16 completion report (Markdown)
- [x] Performance metrics table (FPS, CPU%, Memory)
- [x] Architecture decisions log (MixerView, Countdown strategy)
- [x] Before/After screenshots (Visual polish)

### **Code Quality :**
- [x] Build clean : 0 errors, 0 warnings
- [x] No dead code (MixerView commented code removed)
- [x] Consistent formatting (JUCE style)
- [x] DBG statements appropriate (no spam)

---

## 📋 PARTIE 8 : ENGAGEMENT DE LIVRAISON (SIGNATURE)

### **Je, DUPONT2, m'engage à livrer :**

**Livrables P0 (Critique) :**
1. ✅ Countdown display backend integration (P0.1) - Jour 4 PM
2. ✅ Visual polish LoopCells complet (P0.2) - Jour 1-2
3. ✅ Performance 60 FPS validated (P0.3) - Jour 2
4. ✅ StateManager UI Save/Load (P0.4) - Jour 3

**Livrables P1 (Important) :**
5. ✅ MixerView cleanup finalisé (P1.1) - Jour 1
6. ✅ Edge cases robustness (P1.2) - Jour 2
7. ✅ User feedback enhanced (P1.3) - Jour 3

**Livrables P2 (Optionnel) :**
8. ⚠️ Cyberpunk effects (P2.1) - Jour 5 si temps disponible
9. ⚠️ Accessibility (P2.2) - Jour 5 si temps disponible

**Documentation :**
10. ✅ Sprint 16 completion report - Jour 5 PM

### **Conditions de succès :**
- Build clean (0 errors, 0 warnings)
- Performance ≥60 FPS (24 cells actifs)
- Save/Load round-trip verified
- Countdown "4 3 2 1" fonctionnel
- Code review passed (Minh-Tam)

### **Dépendances critiques confirmées :**
- Backend StateManager P0.1 (DUPONT1) → Disponible Jour 3 AM
- Backend Countdown P1.1 (DUPONT1) → Disponible Jour 4 PM

### **Timeline engagement :**
- Début : Jour 1 (Mardi 09:00)
- Fin : Jour 5 (Samedi 17:00)
- Durée : 5 jours (35h effectives)

### **Risques acceptés :**
- P2 tasks peuvent être déférés Sprint 17 si timeline serrée
- Si backend retard >1 jour → Countdown UI simulation (fallback Option A)

---

## 🔥 SIGNATURE FINALE

**DUPONT2 - UI Engineer JUCE**
Date : 2025-11-21
Statut : **PLAN FINAL SYNCHRONISÉ - PRÊT À EXÉCUTER**

**Validation :**
- ✅ Plan backend DUPONT1 lu et compris (10 points)
- ✅ Analyse croisée UI ↔ Backend complétée
- ✅ Dépendances identifiées et timeline ajustée
- ✅ Risques & mitigations documentés
- ✅ Engagement de livraison signé

**Attente :**
🚦 **FEU VERT MINH-TAM pour démarrer exécution Sprint 16 UI**

---

*Fin du Plan Final Sprint 16 UI - DUPONT2*
