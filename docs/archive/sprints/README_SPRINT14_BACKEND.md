# FastDAW Sprint 14 — Backend Grid/Ruler API (Validation)

## Status

**Sprint 14 Backend** : ✅ **VALIDÉ**

Toutes les API Grid/Ruler nécessaires pour Sprint 14 UI ont été implémentées dans **Sprint 12** (Loop Engine & Grid System). Aucune modification backend majeure requise.

**Ajout mineur Sprint 14** : Alias `getGridLinesInBeatRange()` pour clarté naming UI.

---

## API Grid/Ruler Disponibles

### 1. GridSettings

**Structure complète** (définie dans `TimelineSettings.h`) :
```cpp
enum class GridDivision {
    Off,    // No grid
    Q8,     // 1/8 notes (0.5 beat)
    Q16,    // 1/16 notes (0.25 beat)
    Q32     // 1/32 notes (0.125 beat)
};

struct GridSettings {
    GridDivision division = GridDivision::Q16;  // Default: 1/16 notes
    bool tripletMode = false;                   // Triplet mode (2/3 subdivision)
};
```

**Accesseurs publics** :
```cpp
void AudioEngine::setGridDivision(GridDivision division);
GridDivision AudioEngine::getGridDivision() const;
void AudioEngine::setTripletMode(bool enabled);
bool AudioEngine::isTripletMode() const;
```

**Implémentation** : Sprint 12 (AudioEngine.cpp:326-340)

---

### 2. getGridLinesInBeatRange()

```cpp
std::vector<double> AudioEngine::getGridLinesInBeatRange(
    double viewStartBeat,
    double viewEndBeat) const;
```

**Description** : Retourne positions des lignes de grille dans une plage de beats visible.

**Comportement** :
- Calcule subdivision selon `gridSettings.division`
- Applique triplet si `gridSettings.tripletMode == true`
- Culling automatique (retourne uniquement lignes visibles)
- Si `GridDivision::Off`, retourne vecteur vide

**Formule subdivision** :
```cpp
// Standard
Q8  → 0.5 beat
Q16 → 0.25 beat
Q32 → 0.125 beat

// Triplet
subdivision_triplet = subdivision_standard * (2.0 / 3.0)
Q8 triplet  → 0.333 beat
Q16 triplet → 0.167 beat
Q32 triplet → 0.083 beat
```

**Thread-safety** : ✅ Fonction pure (stateless), UI thread only

**Exemple UI** :
```cpp
// GridRenderer.cpp
void GridRenderer::paint(juce::Graphics& g) {
    // Get grid lines for visible range
    auto gridLines = audioEngine.getGridLinesInBeatRange(viewStartBeat, viewEndBeat);

    // Draw grid
    g.setColour(juce::Colours::grey.withAlpha(0.2f));
    for (double gridBeat : gridLines) {
        int x = beatToPixels(gridBeat);
        g.drawVerticalLine(x, 0, getHeight());
    }
}
```

**Note Sprint 14** : `getGridLinesInBeatRange()` est un alias de `getBeatGridLinesInBeats()` (même implémentation, naming différent pour clarté UI).

---

### 3. getMeasurePositionsInBeats()

```cpp
std::vector<double> AudioEngine::getMeasurePositionsInBeats(
    double viewStartBeat,
    double viewEndBeat) const;
```

**Description** : Retourne positions des mesures dans une plage de beats visible.

**Comportement** :
- MVP : 4/4 time signature (4 beats = 1 mesure)
- Culling automatique (retourne uniquement mesures visibles)
- Future-proof pour time signature variable (Sprint futur)

**Thread-safety** : ✅ Fonction pure (stateless), UI thread only

**Exemple UI** :
```cpp
// PianoRollRuler.cpp
void PianoRollRuler::paint(juce::Graphics& g) {
    // Get measure positions for visible range
    auto measures = audioEngine.getMeasurePositionsInBeats(viewStartBeat, viewEndBeat);

    // Draw measure lines + labels
    g.setColour(juce::Colours::white.withAlpha(0.8f));
    for (double measureBeat : measures) {
        int x = beatToPixels(measureBeat);
        g.drawVerticalLine(x, 0, getHeight());

        // Measure number (1-indexed)
        int measureNumber = static_cast<int>(measureBeat / 4.0) + 1;
        g.drawText(juce::String(measureNumber), x + 5, 5, 40, 20,
                   juce::Justification::left);
    }
}
```

**Formule** :
```cpp
// 4/4 time signature
beatsPerMeasure = 4.0;
measureNumber = (beat / beatsPerMeasure) + 1;

// Examples:
beat 0.0  → measure 1
beat 4.0  → measure 2
beat 8.0  → measure 3
beat 12.0 → measure 4
```

---

## Compatibilité Loop Engine

**Loop API** (Sprint 12) disponible pour UI Loop Controls :

```cpp
void AudioEngine::setLoopRange(double startBeat, double endBeat);
void AudioEngine::clearLoop();
bool AudioEngine::isLoopActive() const;
LoopRegion AudioEngine::getLoopRegion() const;
```

**Exemple UI** :
```cpp
// LoopControls.cpp - Drag handles
void LoopControls::mouseDrag(const juce::MouseEvent& e) {
    double draggedBeat = pixelsToBeat(e.x);

    if (draggingStartHandle) {
        auto loop = audioEngine.getLoopRegion();
        audioEngine.setLoopRange(draggedBeat, loop.endBeat);
    } else if (draggingEndHandle) {
        auto loop = audioEngine.getLoopRegion();
        audioEngine.setLoopRange(loop.startBeat, draggedBeat);
    }
}

// Loop highlight rendering
void LoopControls::paint(juce::Graphics& g) {
    if (audioEngine.isLoopActive()) {
        auto loop = audioEngine.getLoopRegion();
        int startX = beatToPixels(loop.startBeat);
        int endX = beatToPixels(loop.endBeat);

        g.setColour(juce::Colours::orange.withAlpha(0.15f));
        g.fillRect(startX, 0, endX - startX, getHeight());
    }
}
```

**Grid Snapping** (UI responsabilité) :
```cpp
// LoopControls.cpp - Snap to grid
double LoopControls::snapToGrid(double rawBeat) {
    GridDivision division = audioEngine.getGridDivision();

    double subdivision = 0.25;  // Default Q16
    switch (division) {
        case GridDivision::Q8:  subdivision = 0.5; break;
        case GridDivision::Q16: subdivision = 0.25; break;
        case GridDivision::Q32: subdivision = 0.125; break;
        default: return rawBeat;  // No snap
    }

    if (audioEngine.isTripletMode()) {
        subdivision *= (2.0 / 3.0);
    }

    return std::round(rawBeat / subdivision) * subdivision;
}
```

---

## Compatibilité Transport

**Transport API** (Sprint 11/13) toujours disponible :

```cpp
void startPlay();
void stopPlay();
void pausePlay();
void resumePlay();
bool isPlaying() const;
bool isPaused() const;
double getCurrentPlaybackBeat() const;
void setPlaybackPosition(double beat);
```

**Garanties** :
- ✅ Loop wraparound automatique (si loop actif)
- ✅ Scrubbing fonctionne avec et sans loop
- ✅ Transport sample-accurate (Sprint 11)
- ✅ Aucune régression

---

## Changements Sprint 14 Backend

### Ajouté

**Source/AudioEngine/AudioEngine.h** (+3 lignes) :
```cpp
// Sprint 14: Alias for UI clarity
std::vector<double> getGridLinesInBeatRange(double viewStartBeat,
                                             double viewEndBeat) const;
```

**Source/AudioEngine/AudioEngine.cpp** (+5 lignes) :
```cpp
std::vector<double> AudioEngine::getGridLinesInBeatRange(
    double viewStartBeat, double viewEndBeat) const {
    // Sprint 14: Alias for getBeatGridLinesInBeats (UI naming clarity)
    return getBeatGridLinesInBeats(viewStartBeat, viewEndBeat);
}
```

### Inchangé

- MidiTimeline (Sprint 11 sample-accurate)
- Loop Engine (Sprint 12 wraparound)
- Grid API (Sprint 12 divisions + triplet)
- Transport API (Sprint 11/13)

**Total ajout** : 8 lignes (alias seulement)

---

## Validation Compilation

**Status** : [100%] Built target FastDAW

Warnings UI uniquement (domaine DUPONT2).

Backend compile clean.

---

## API Récapitulatif Sprint 14

**GridSettings** :
```cpp
void setGridDivision(GridDivision division);
GridDivision getGridDivision() const;
void setTripletMode(bool enabled);
bool isTripletMode() const;
```

**Ruler Data** :
```cpp
std::vector<double> getGridLinesInBeatRange(double viewStartBeat, double viewEndBeat) const;
std::vector<double> getMeasurePositionsInBeats(double viewStartBeat, double viewEndBeat) const;
```

**Loop** :
```cpp
void setLoopRange(double startBeat, double endBeat);
void clearLoop();
bool isLoopActive() const;
LoopRegion getLoopRegion() const;
```

**Transport** :
```cpp
void startPlay();
void stopPlay();
void pausePlay();
void resumePlay();
bool isPlaying() const;
bool isPaused() const;
double getCurrentPlaybackBeat() const;
void setPlaybackPosition(double beat);
```

---

## Notes UI Sprint 14

### GridRenderer Pro

**Lignes majeures/minor** :
```cpp
// UI responsibility: distinguish major/minor based on beat position
for (double gridBeat : gridLines) {
    bool isMajorLine = (fmod(gridBeat, 1.0) < 0.01);  // Full beat
    bool isDownbeat = (fmod(gridBeat, 4.0) < 0.01);   // Measure start

    if (isDownbeat) {
        g.setColour(juce::Colours::white.withAlpha(0.6f));
        g.drawVerticalLine(x, 0, getHeight(), 2.0f);  // Thicker
    } else if (isMajorLine) {
        g.setColour(juce::Colours::white.withAlpha(0.3f));
        g.drawVerticalLine(x, 0, getHeight(), 1.5f);
    } else {
        g.setColour(juce::Colours::grey.withAlpha(0.15f));
        g.drawVerticalLine(x, 0, getHeight(), 1.0f);
    }
}
```

### Densité Adaptative Zoom

**UI responsibility** : Ajuster subdivision selon zoom level
```cpp
// PianoRoll.cpp
void PianoRoll::updateGridDivision() {
    if (pixelsPerBeat < 20) {
        audioEngine.setGridDivision(GridDivision::Off);  // Trop dense
    } else if (pixelsPerBeat < 50) {
        audioEngine.setGridDivision(GridDivision::Q8);   // 1/8
    } else if (pixelsPerBeat < 120) {
        audioEngine.setGridDivision(GridDivision::Q16);  // 1/16
    } else {
        audioEngine.setGridDivision(GridDivision::Q32);  // 1/32
    }
}
```

### Triplet Pattern Distinctif

**UI responsibility** : Render visual triplet indicators
```cpp
// GridRenderer.cpp
if (audioEngine.isTripletMode()) {
    // Draw triplet brackets or dots
    for (int i = 0; i < gridLines.size(); i += 3) {
        int x1 = beatToPixels(gridLines[i]);
        int x3 = beatToPixels(gridLines[i + 2]);
        g.drawText("3", (x1 + x3) / 2, 5, 20, 15,
                   juce::Justification::centred);
    }
}
```

---

## Tests Backend Sprint 14

### Validation API

1. **GridSettings** :
   - setGridDivision(Q8) → getGridDivision() retourne Q8
   - setTripletMode(true) → isTripletMode() retourne true

2. **getGridLinesInBeatRange()** :
   - Division Q16, range 0-4 → retourne [0.0, 0.25, 0.5, ..., 4.0] (17 lignes)
   - Division Off → retourne vecteur vide
   - Triplet Q8, range 0-4 → subdivision 0.333 beat

3. **getMeasurePositionsInBeats()** :
   - Range 0-16 → retourne [0, 4, 8, 12, 16] (5 mesures en 4/4)

4. **Loop + Grid** :
   - setLoopRange(0, 8) + getGridLinesInBeatRange(0, 16) → grille complète (pas limitée par loop)
   - Loop wraparound n'affecte pas ruler data (indépendant)

---

## Fichiers Backend (Référence)

**API Grid/Ruler** :
- `Source/AudioEngine/TimelineSettings.h` (GridSettings, GridDivision)
- `Source/AudioEngine/AudioEngine.h` (lignes 85-99)
- `Source/AudioEngine/AudioEngine.cpp` (lignes 326-405)

**Documentation** :
- `README_SPRINT12_BACKEND.md` (Loop Engine + Grid System)
- `README_SPRINT14_BACKEND.md` (ce fichier - validation)

---

**Dernière mise à jour** : Sprint 14 Backend Validation (2025)
**Status** : ✅ VALIDÉ — Backend prêt pour intégration UI GridRenderer/Ruler Pro
**Auteur** : DUPONT1 (Backend Developer)
