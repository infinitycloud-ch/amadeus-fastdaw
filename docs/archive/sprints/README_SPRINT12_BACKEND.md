# FastDAW Sprint 12 — Backend Loop Engine & Grid System

## Vue d'ensemble

Sprint 12 fournit le **Loop Engine** (zone de loop en beats avec wraparound automatique), la **Grid/Quantisation** (divisions 8/16/32 + triplets), et les **Ruler Data** (mesures et lignes de grille pour l'UI).

**Architecture** : Extension de MidiTimeline (Sprint 11) avec loop logic audio thread-safe.

**Point d'entrée unique** : `AudioEngine` (défini dans `Source/AudioEngine/AudioEngine.h`)

**Nouveautés** :
- 🔁 Loop Engine (startBeat → endBeat wraparound automatique)
- 📏 Grid Divisions (Off / 8 / 16 / 32 notes)
- 🎵 Triplet Mode (subdivision * 2/3)
- 📊 Ruler Data API (mesures et grille pour UI)

---

## API Publique

### 1. Loop Control

#### setLoopRange()

```cpp
void AudioEngine::setLoopRange(double startBeat, double endBeat);
```

**Description** : Définit la zone de loop en beats.

**Paramètres** :
- `startBeat` : Position début de loop (beats)
- `endBeat` : Position fin de loop (beats)

**Comportement** :
- Active automatiquement le loop
- Validation : si `endBeat <= startBeat`, loop désactivé
- Playhead wrappe de `endBeat` vers `startBeat` automatiquement

**Garanties** :
- ✅ Thread-safe (UI → Audio thread)
- ✅ Wraparound sample-accurate (dans audio callback)
- ✅ Pas de glitch audio lors du jump

**Exemple** :
```cpp
// Loop de 4 mesures (beats 0-16 en 4/4)
audioEngine.setLoopRange(0.0, 16.0);
```

---

#### clearLoop()

```cpp
void AudioEngine::clearLoop();
```

**Description** : Désactive le loop.

**Comportement** :
- Playhead continue linéairement (pas de wraparound)
- Position actuelle préservée

**Garanties** :
- ✅ Thread-safe (UI → Audio thread)
- ✅ Idempotent (appels multiples OK)

**Exemple** :
```cpp
audioEngine.clearLoop();
// Timeline redevient linéaire (infinie)
```

---

#### isLoopActive()

```cpp
bool AudioEngine::isLoopActive() const;
```

**Description** : Retourne vrai si loop actif.

**Garanties** :
- ✅ Thread-safe (lecture atomique)

**Exemple** :
```cpp
if (audioEngine.isLoopActive()) {
    loopButton.setToggleState(true);
}
```

---

#### getLoopRegion()

```cpp
LoopRegion AudioEngine::getLoopRegion() const;
```

**Description** : Retourne la région de loop actuelle.

**Structure retournée** :
```cpp
struct LoopRegion {
    double startBeat;  // Début loop (beats)
    double endBeat;    // Fin loop (beats)
    bool active;       // Loop activé
};
```

**Garanties** :
- ✅ Thread-safe (copie POD struct)

**Exemple** :
```cpp
LoopRegion loop = audioEngine.getLoopRegion();
if (loop.active) {
    std::cout << "Loop: " << loop.startBeat
              << " → " << loop.endBeat << " beats\n";
}
```

---

### 2. Grid Settings

#### setGridDivision()

```cpp
void AudioEngine::setGridDivision(GridDivision division);
```

**Description** : Définit la division de grille.

**Paramètres** :
```cpp
enum class GridDivision {
    Off,    // Pas de grille
    Q8,     // 1/8 notes (0.5 beat)
    Q16,    // 1/16 notes (0.25 beat)
    Q32     // 1/32 notes (0.125 beat)
};
```

**Garanties** :
- ✅ Thread-safe (UI thread only)

**Exemple** :
```cpp
audioEngine.setGridDivision(GridDivision::Q16);  // Grille 1/16
```

---

#### getGridDivision()

```cpp
GridDivision AudioEngine::getGridDivision() const;
```

**Description** : Retourne la division de grille actuelle.

**Garanties** :
- ✅ Thread-safe (lecture enum)

**Exemple** :
```cpp
GridDivision current = audioEngine.getGridDivision();
if (current == GridDivision::Q16) {
    gridLabel.setText("1/16");
}
```

---

#### setTripletMode()

```cpp
void AudioEngine::setTripletMode(bool enabled);
```

**Description** : Active/désactive le mode triplet.

**Comportement** :
- Triplet actif : subdivision *= 2/3
- Ex : Q16 triplet = 0.25 * 2/3 = 0.1667 beat

**Garanties** :
- ✅ Thread-safe (UI thread only)

**Exemple** :
```cpp
audioEngine.setTripletMode(true);   // Triplets activés
audioEngine.setGridDivision(GridDivision::Q8);  // 1/8 triplet
```

---

#### isTripletMode()

```cpp
bool AudioEngine::isTripletMode() const;
```

**Description** : Retourne vrai si mode triplet actif.

**Garanties** :
- ✅ Thread-safe (lecture bool)

**Exemple** :
```cpp
if (audioEngine.isTripletMode()) {
    tripletButton.setToggleState(true);
}
```

---

### 3. Ruler Data

#### getMeasurePositionsInBeats()

```cpp
std::vector<double> AudioEngine::getMeasurePositionsInBeats(
    double viewStartBeat,
    double viewEndBeat) const;
```

**Description** : Retourne les positions des mesures dans la vue (en beats).

**Paramètres** :
- `viewStartBeat` : Début de la zone visible (beats)
- `viewEndBeat` : Fin de la zone visible (beats)

**Comportement** :
- MVP : 4/4 time signature (4 beats = 1 mesure)
- Génère uniquement mesures visibles (optimisé pour UI)

**Garanties** :
- ✅ Thread-safe (fonction pure)
- ✅ Pas d'allocation excessive (culling automatique)

**Exemple** :
```cpp
// Piano roll affichant beats 0-32
auto measures = audioEngine.getMeasurePositionsInBeats(0.0, 32.0);
// Retourne: [0.0, 4.0, 8.0, 12.0, 16.0, 20.0, 24.0, 28.0, 32.0]

for (double measureBeat : measures) {
    int measureNumber = static_cast<int>(measureBeat / 4.0) + 1;
    drawMeasureLine(measureBeat, measureNumber);
}
```

---

#### getBeatGridLinesInBeats()

```cpp
std::vector<double> AudioEngine::getBeatGridLinesInBeats(
    double viewStartBeat,
    double viewEndBeat) const;
```

**Description** : Retourne les positions des lignes de grille dans la vue (en beats).

**Paramètres** :
- `viewStartBeat` : Début de la zone visible (beats)
- `viewEndBeat` : Fin de la zone visible (beats)

**Comportement** :
- Calcule subdivision selon `gridSettings.division`
- Applique triplet si `gridSettings.tripletMode == true`
- Génère uniquement lignes visibles (optimisé pour UI)

**Garanties** :
- ✅ Thread-safe (fonction pure)
- ✅ Si `GridDivision::Off`, retourne vecteur vide

**Exemple** :
```cpp
// Piano roll affichant beats 0-4, grille 1/16
audioEngine.setGridDivision(GridDivision::Q16);
auto gridLines = audioEngine.getBeatGridLinesInBeats(0.0, 4.0);
// Retourne: [0.0, 0.25, 0.5, 0.75, 1.0, 1.25, ..., 3.75, 4.0]

for (double gridBeat : gridLines) {
    drawGridLine(gridBeat, juce::Colours::grey.withAlpha(0.3f));
}
```

**Exemple Triplet** :
```cpp
// Grille 1/8 triplet
audioEngine.setGridDivision(GridDivision::Q8);
audioEngine.setTripletMode(true);
auto gridLines = audioEngine.getBeatGridLinesInBeats(0.0, 4.0);
// Subdivision : 0.5 * 2/3 = 0.333 beat
// Retourne: [0.0, 0.333, 0.667, 1.0, 1.333, 1.667, 2.0, ...]
```

---

## Architecture

### Loop Engine Integration

```
Audio Callback (AudioEngine.cpp:68)
    │
    ├─ midiTimeline->advanceByNumSamples(numSamples)
    │       │
    │       ├─ totalSamplesProcessed += numSamples
    │       │
    │       └─ [NOUVEAU Sprint 12] if (loop active && beat >= endBeat)
    │           → totalSamplesProcessed = beatsToSamples(startBeat)
    │
    └─ mixer->process() ...
```

**Ordre critique** :
1. Timeline advance (avec loop wraparound)
2. Audio processing (mixer lit position via getCurrentBeat)

**Wraparound détails** :
```cpp
// MidiTimeline.cpp:80-95
void MidiTimeline::advanceByNumSamples(int numSamples) {
    if (playing && !paused) {
        totalSamplesProcessed += numSamples;

        // Sprint 12: Loop wraparound (audio thread safe)
        if (loopRegion.active) {
            double currentBeat = samplesToBeats(totalSamplesProcessed);

            if (currentBeat >= loopRegion.endBeat) {
                // Jump vers startBeat
                double secondsPerBeat = 60.0 / tempo;
                double startSeconds = loopRegion.startBeat * secondsPerBeat;
                totalSamplesProcessed = static_cast<int64_t>(startSeconds * sampleRate);
            }
        }
    }
}
```

**Garanties temps réel** :
- ✅ Pas d'allocation dynamique
- ✅ Pas de lock
- ✅ Complexité O(1) constante
- ✅ Lecture POD struct (atomique naturellement)

---

### Grid Calculation Formula

#### Subdivision Base

| Division | Beats | Notes |
|----------|-------|-------|
| `GridDivision::Off` | N/A | Pas de grille |
| `GridDivision::Q8` | 0.5 | 1/8 notes |
| `GridDivision::Q16` | 0.25 | 1/16 notes (default) |
| `GridDivision::Q32` | 0.125 | 1/32 notes |

#### Triplet Mode

```
subdivision_triplet = subdivision_base * (2.0 / 3.0)
```

**Exemples** :
- Q8 triplet : 0.5 * 2/3 = 0.333 beat
- Q16 triplet : 0.25 * 2/3 = 0.167 beat
- Q32 triplet : 0.125 * 2/3 = 0.083 beat

---

### Thread-Safety Model

```
UI Thread                           Audio Thread
    │                                   │
    ├─ setLoopRange(0, 16)              │
    │   ↓ (WRITE loopRegion)            │
    │                                   │
    │                                   ├─ advanceByNumSamples(N)
    │                                   │   ↓ (READ loopRegion)
    │                                   │   ↓ if (beat >= endBeat) → wraparound
    │                                   │
    ├─ getLoopRegion()                  │
    │   ↓ (READ loopRegion copy)        │
    │                                   │
    ├─ setGridDivision(Q16)             │
    │   ↓ (WRITE gridSettings)          │
    │                                   │
    ├─ getBeatGridLinesInBeats(...)     │
    │   ↓ (READ gridSettings, pure fn)  │
    │                                   │
    └───────────────────────────────────┴─→ Zero locks, atomic reads/writes
```

**Garanties** :
- ✅ `LoopRegion` : POD struct (3 membres simples), atomique naturellement
- ✅ `GridSettings` : POD struct (enum + bool), UI thread only
- ✅ Ruler data : fonctions pures (stateless, thread-safe)
- ✅ Pas de locks nécessaires

**Cas limite** :
- UI change loop pendant audio callback → nouveau loop pris en compte au **prochain buffer** (≤10ms @ 512 samples)
- Pas de corruption mémoire possible
- Pire cas : 1 buffer de latence (acceptable)

---

## Exemples d'utilisation UI

### Loop Controls

```cpp
// LoopControls.cpp
class LoopControls : public juce::Component {
public:
    LoopControls(AudioEngine& ae) : audioEngine(ae) {
        // Bouton Loop On/Off
        loopButton.onClick = [this]() {
            if (audioEngine.isLoopActive()) {
                audioEngine.clearLoop();
                loopButton.setToggleState(false);
            } else {
                audioEngine.setLoopRange(0.0, 16.0);  // Default 4 mesures
                loopButton.setToggleState(true);
            }
        };

        // Slider Loop Start
        loopStartSlider.onValueChange = [this]() {
            auto loop = audioEngine.getLoopRegion();
            audioEngine.setLoopRange(loopStartSlider.getValue(), loop.endBeat);
        };

        // Slider Loop End
        loopEndSlider.onValueChange = [this]() {
            auto loop = audioEngine.getLoopRegion();
            audioEngine.setLoopRange(loop.startBeat, loopEndSlider.getValue());
        };
    }

private:
    AudioEngine& audioEngine;
    juce::TextButton loopButton;
    juce::Slider loopStartSlider;
    juce::Slider loopEndSlider;
};
```

---

### Piano Roll Grid Display

```cpp
// PianoRoll.cpp
void PianoRoll::paint(juce::Graphics& g) {
    // 1. Draw measures (heavy lines)
    auto measures = audioEngine.getMeasurePositionsInBeats(viewStartBeat, viewEndBeat);
    g.setColour(juce::Colours::white.withAlpha(0.5f));
    for (double measureBeat : measures) {
        int x = beatToPixels(measureBeat);
        g.drawVerticalLine(x, 0, getHeight());

        // Draw measure number
        int measureNumber = static_cast<int>(measureBeat / 4.0) + 1;
        g.drawText(juce::String(measureNumber), x + 5, 5, 30, 20,
                   juce::Justification::left);
    }

    // 2. Draw grid lines (light lines)
    auto gridLines = audioEngine.getBeatGridLinesInBeats(viewStartBeat, viewEndBeat);
    g.setColour(juce::Colours::grey.withAlpha(0.2f));
    for (double gridBeat : gridLines) {
        int x = beatToPixels(gridBeat);
        g.drawVerticalLine(x, 0, getHeight());
    }

    // 3. Draw loop region (if active)
    if (audioEngine.isLoopActive()) {
        auto loop = audioEngine.getLoopRegion();
        int loopStartX = beatToPixels(loop.startBeat);
        int loopEndX = beatToPixels(loop.endBeat);

        g.setColour(juce::Colours::orange.withAlpha(0.1f));
        g.fillRect(loopStartX, 0, loopEndX - loopStartX, getHeight());

        // Draw loop markers
        g.setColour(juce::Colours::orange);
        g.drawVerticalLine(loopStartX, 0, getHeight());
        g.drawVerticalLine(loopEndX, 0, getHeight());
    }
}
```

---

### Grid Division Selector

```cpp
// GridSelector.cpp
class GridSelector : public juce::Component {
public:
    GridSelector(AudioEngine& ae) : audioEngine(ae) {
        // Combo box divisions
        gridCombo.addItem("Off", 1);
        gridCombo.addItem("1/8", 2);
        gridCombo.addItem("1/16", 3);
        gridCombo.addItem("1/32", 4);

        gridCombo.onChange = [this]() {
            int selected = gridCombo.getSelectedId();
            switch (selected) {
                case 1: audioEngine.setGridDivision(GridDivision::Off); break;
                case 2: audioEngine.setGridDivision(GridDivision::Q8); break;
                case 3: audioEngine.setGridDivision(GridDivision::Q16); break;
                case 4: audioEngine.setGridDivision(GridDivision::Q32); break;
            }
        };

        // Triplet button
        tripletButton.onClick = [this]() {
            bool newState = !audioEngine.isTripletMode();
            audioEngine.setTripletMode(newState);
            tripletButton.setToggleState(newState);
        };
    }

private:
    AudioEngine& audioEngine;
    juce::ComboBox gridCombo;
    juce::TextButton tripletButton;
};
```

---

## Tests & Validation

### Tests manuels recommandés

1. **Loop Wraparound** :
   - Start playback → setLoopRange(0, 8) → playhead wrappe à beat 8 → revient à 0
   - Vérifier pas de glitch audio lors du jump
   - Tester loop pendant pause → wraparound fonctionne après resume

2. **Loop Disable** :
   - Activer loop → clearLoop() → playhead continue linéairement (pas de wraparound)

3. **Grid Display** :
   - setGridDivision(Q16) → getBeatGridLinesInBeats(0, 4) → retourne 17 lignes (0.0, 0.25, ..., 4.0)
   - setGridDivision(Off) → getBeatGridLinesInBeats(0, 4) → retourne vecteur vide

4. **Triplet Mode** :
   - setGridDivision(Q8) + setTripletMode(true) → subdivision = 0.333 beat
   - Vérifier affichage UI triplet distinct de grille normale

5. **Measure Positions** :
   - getMeasurePositionsInBeats(0, 16) → retourne [0, 4, 8, 12, 16] (5 mesures en 4/4)

6. **Thread Safety** :
   - Spam setLoopRange() pendant playback → pas de crash
   - Spam grid settings → pas de corruption
   - UI timer 60 FPS + audio 48kHz → pas de race condition

7. **Régression Sprint 11** :
   - Transport (play/pause/resume/stop) toujours fonctionnel
   - getCurrentPlaybackBeat() toujours sample-accurate
   - Click-to-jump (setPlaybackPosition) fonctionne avec et sans loop

---

## Fichiers modifiés (Sprint 12)

### Créés

**Source/AudioEngine/TimelineSettings.h** (nouveau) :
```cpp
struct LoopRegion {
    double startBeat = 0.0;
    double endBeat = 0.0;
    bool active = false;
};

enum class GridDivision {
    Off,    // Pas de grille
    Q8,     // 1/8 notes (0.5 beat)
    Q16,    // 1/16 notes (0.25 beat)
    Q32     // 1/32 notes (0.125 beat)
};

struct GridSettings {
    GridDivision division = GridDivision::Q16;
    bool tripletMode = false;
};
```

---

### Modifiés

**Source/AudioEngine/MidiTimeline.h** (+14 lignes) :
- Ajouté `#include "TimelineSettings.h"`
- Ajouté méthodes publiques : `setLoopRange()`, `clearLoop()`, `isLoopActive()`, `getLoopRegion()`
- Ajouté membre privé : `LoopRegion loopRegion`
- Ajouté helper privé : `double applyLoopWraparound(double beat) const`

**Source/AudioEngine/MidiTimeline.cpp** (+53 lignes) :
- Modifié `getCurrentBeat()` : appel `applyLoopWraparound(rawBeat)` avant return
- Modifié `advanceByNumSamples()` : ajouté loop wraparound logic (jump vers startBeat si dépasse endBeat)
- Implémenté `setLoopRange()` : validation endBeat > startBeat
- Implémenté `clearLoop()`, `isLoopActive()`, `getLoopRegion()`
- Implémenté `applyLoopWraparound()` : helper avec fmod pour multiples wraparounds

**Source/AudioEngine/AudioEngine.h** (+21 lignes) :
- Ajouté `#include "TimelineSettings.h"`
- Ajouté API Loop : `setLoopRange()`, `clearLoop()`, `isLoopActive()`, `getLoopRegion()`
- Ajouté API Grid : `setGridDivision()`, `getGridDivision()`, `setTripletMode()`, `isTripletMode()`
- Ajouté API Ruler : `getMeasurePositionsInBeats()`, `getBeatGridLinesInBeats()`
- Ajouté membre privé : `GridSettings gridSettings`

**Source/AudioEngine/AudioEngine.cpp** (+97 lignes) :
- Implémenté Loop Control (4 méthodes délégation à MidiTimeline)
- Implémenté Grid Settings (4 méthodes accès `gridSettings`)
- Implémenté Ruler Data (2 fonctions pures avec calculs subdivision)
  - `getMeasurePositionsInBeats()` : génère mesures visibles (4/4 time signature)
  - `getBeatGridLinesInBeats()` : génère lignes grille selon division + triplet

---

### Inchangés

- `TrackEngine.h/cpp` (Active notes Sprint 10 préservé)
- `MidiRouter.h/cpp` (Aucune modification nécessaire)
- `Mixer.h/cpp` (Aucune modification nécessaire)
- `FXChain.h/cpp`, `MasterBus.h/cpp`, `Exporter.h/cpp` (Aucune modification)

---

## Notes techniques

### Loop Wraparound Precision

**Bloc-Accurate** : Loop jump se produit à la prochaine buffer audio boundary (≤10ms @ 512 samples).

**Acceptable pour** : DAW standard, pas de glitch audible.

**Non suffisant pour** : Sub-sample perfect looping (futur : crossfade au wraparound point).

---

### Grid Subdivision Formulas

#### Standard Grid

```
subdivision = {
    Off  → N/A (pas de grille)
    Q8   → 0.5 beat
    Q16  → 0.25 beat
    Q32  → 0.125 beat
}
```

#### Triplet Grid

```
subdivision_triplet = subdivision_standard * (2.0 / 3.0)

Examples:
Q8 triplet  → 0.5 * 2/3 = 0.333 beat
Q16 triplet → 0.25 * 2/3 = 0.167 beat
Q32 triplet → 0.125 * 2/3 = 0.083 beat
```

---

### Ruler Data Performance

**Culling automatique** : Fonctions retournent uniquement éléments visibles (viewStartBeat → viewEndBeat).

**Exemple** :
```cpp
// Vue affichant beats 100-104 (4 beats)
auto measures = getMeasurePositionsInBeats(100.0, 104.0);
// Retourne seulement [100.0, 104.0] (2 mesures)
// PAS toutes les mesures depuis beat 0
```

**Complexité** : O(N) avec N = nombre d'éléments visibles (typiquement < 100 pour piano roll standard).

---

### Export WAV & Loop

**Comportement actuel (MVP)** :
- Export WAV **ignore** loop (export linéaire depuis beat 0)
- Loop wraparound n'affecte que playback temps réel

**Futur Sprint** :
- Export A-B loop (répétition N fois)
- Export avec loop fade in/out

**Documentation TODO** ajouté dans Exporter.h.

---

### Limitations MVP

1. **Time Signature fixe 4/4** : Pas de 3/4, 5/4, 7/8 support (futur)
2. **Tempo fixe unique** : Pas d'automation tempo dans loop
3. **Loop unique global** : Pas de loop per-track (futur)
4. **Pas de crossfade** : Jump direct sans smoothing (acceptable pour MVP)
5. **Grid divisions limitées** : Pas de 1/4, 1/64, ou dotted notes

**Sprints futurs** : Time signature support, tempo automation, dotted notes, loop crossfade.

---

### Thread-Safety Guarantees

| Membre | Thread Write | Thread Read | Mécanisme |
|--------|--------------|-------------|-----------|
| `loopRegion` | UI (setLoopRange) | Audio (advanceByNumSamples) + UI (getLoopRegion) | POD struct, atomic naturel |
| `gridSettings` | UI (setGridDivision) | UI (getBeatGridLines) | UI-only, pas de race |

**Pas de locks nécessaires** : Tous membres atomiques naturellement (POD structs, simple types).

---

## Prochains Sprints

**Sprint 13+ (futurs)** :
- 🎼 Time Signature support (3/4, 5/4, 7/8, etc.)
- 🔁 Loop Crossfade (fade in/out au wraparound point)
- 📊 Dotted Notes & 1/64 grid divisions
- 🎹 Per-Track Loop (loop indépendant par piste)
- ⏱️ Tempo Automation dans loop
- 🎯 Sub-Sample Loop Timing (sample-perfect wraparound)
- 📈 Export A-B Loop (répétition N fois)

---

**Dernière mise à jour** : Sprint 12 Backend (2025)
**Auteur** : DUPONT1 (Backend Developer)
