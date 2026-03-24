# FastDAW - Sprint 3 UI Piano Roll MVP

## Apercu

FastDAW Sprint 3 - Piano Roll MVP (Visual Only)
Version : 0.3.0-sprint3
Developpe par : DUPONT2 (UI)

## Objectif Sprint 3

Creer un Piano Roll visuel minimal :
- **Affiche les notes MIDI** sous forme de rectangles cyan
- **Aucune edition** - lecture seule
- **Aucune interaction** - pas de clic, pas de drag
- **Timer 60 FPS** pour animation dynamique
- **Disparition automatique** des notes anciennes
- **Bouton test** pour generer notes artificielles

## Fonctionnalites

### Interface visible

La fenetre FastDAW Sprint 3 affiche :
- **Titre** : "FastDAW - Sprint 3 (Piano Roll MVP)"
- **Gauche (200px)** : Track Strip (volume + mute)
- **Droite (1000px)** : Piano Roll Component
- **Bas** : Bouton "Test MIDI Notes"

### Piano Roll Component

**Caracteristiques :**
- Affichage 88 touches piano (A0 - C8)
- Lignes horizontales par octave (guide visuel)
- Notes affichees en rectangles cyan
- Notes actives : rectangles qui grandissent en temps reel
- Notes terminees : rectangles fixes
- Fade out progressif des notes anciennes (5 secondes)
- Suppression automatique apres 10 secondes

**Info affichee :**
- Temps ecoule (secondes)
- Nombre de notes stockees

## Architecture technique

### Fichiers crees (Sprint 3)

```
Source/UI/
├── PianoRollComponent.h       ← Nouveau (138 lignes)
├── PianoRollComponent.cpp     ← Nouveau (162 lignes)
├── MainWindow.h               ← Modifie (ajout PianoRoll)
└── MainWindow.cpp             ← Modifie (layout + bouton test)
```

### Structure PianoRollComponent

```cpp
class PianoRollComponent : public Component, private Timer {
    struct NoteRect {
        int pitch;          // 0-127
        float startTime;    // secondes
        float endTime;      // secondes (0 si actif)
        bool active;        // true = note joue encore
    };

    vector<NoteRect> notes;
    float currentTime;      // Timer incremente 60 FPS

    // Methodes publiques
    void addNoteOn(int pitch, float time);
    void addNoteOff(int pitch, float time);
    void clearNotes();
    float getCurrentTime() const;

private:
    void timerCallback() override;  // 60 FPS
    void paint(Graphics& g) override;
    float getPitchY(int pitch) const;
    Rectangle<float> getNoteRectangle(const NoteRect& note) const;
};
```

### Timer 60 FPS

```cpp
// Constructeur
PianoRollComponent::PianoRollComponent() {
    startTimerHz(60);  // 60 FPS
}

// Callback
void timerCallback() override {
    currentTime += 1.0f / 60.0f;  // Incremente temps

    // Supprime notes > 10 secondes
    notes.erase(
        remove_if(notes.begin(), notes.end(),
            [this](const NoteRect& note) {
                return !note.active && (currentTime - note.startTime) > 10.0f;
            }),
        notes.end()
    );

    repaint();  // Force redessin
}
```

### Rendu visuel

```cpp
void paint(Graphics& g) override {
    // Background dark
    g.fillAll(Theme::getBackgroundDark());

    // Lignes octaves (guides)
    for (int pitch = minPitch; pitch <= maxPitch; pitch += 12) {
        float y = getPitchY(pitch);
        g.drawLine(0, y, getWidth(), y, 1.0f);
    }

    // Dessiner toutes les notes
    for (const NoteRect& note : notes) {
        Rectangle<float> rect = getNoteRectangle(note);

        // Fade out progressif
        float age = currentTime - note.startTime;
        float alpha = note.active ? 1.0f : max(0.0f, 1.0f - (age / 5.0f));

        // Rectangle cyan
        g.setColour(Colour(0xff00aaff).withAlpha(alpha));
        g.fillRect(rect);

        // Bordure
        g.setColour(Colour(0xff0088dd).withAlpha(alpha));
        g.drawRect(rect, 1.0f);
    }
}
```

### Calcul position notes

```cpp
float getPitchY(int pitch) const {
    // Map MIDI pitch (21-108) to Y coordinate
    // Haut fenetre = pitch eleve, bas = pitch bas
    int totalPitches = maxPitch - minPitch;
    float pitchHeight = (getHeight() - 50) / totalPitches;
    return 30 + (maxPitch - pitch) * pitchHeight;
}

Rectangle<float> getNoteRectangle(const NoteRect& note) const {
    float y = getPitchY(note.pitch);
    float height = 8.0f;  // Hauteur fixe

    float x = note.startTime * pixelsPerSecond;  // 100 px/s

    // Largeur : note active = croissante, sinon fixe
    float width = note.active
        ? (currentTime - note.startTime) * pixelsPerSecond
        : (note.endTime - note.startTime) * pixelsPerSecond;

    width = max(width, 2.0f);  // Min 2px

    return Rectangle<float>(x, y - height/2, width, height);
}
```

## Integration MainWindow

### Layout Sprint 3

```
MainWindow (1200x600)
├── Titre (60px top)
├── Bouton Test MIDI (40px bottom)
└── Content area
    ├── TrackStrip (200px left)
    └── PianoRollComponent (remaining right)
```

### Bouton Test MIDI

```cpp
void testMidiButtonClicked() {
    float currentTime = pianoRoll->getCurrentTime();

    // Genere accord C majeur (C4, E4, G4)
    int notes[] = { 60, 64, 67 };

    for (int note : notes) {
        pianoRoll->addNoteOn(note, currentTime);
        pianoRoll->addNoteOff(note, currentTime + 1.0f);  // 1 seconde
    }
}
```

## Test visuel Sprint 3

### Procedure de test

1. **Lancer FastDAW Sprint 3**
```bash
open /Users/studio_m3/moulinsart/projects/fastdaw/build/FastDAW_artefacts/FastDAW.app
```

2. **Verifier fenetre**
   - Taille : 1200x600
   - Titre : "FastDAW - Sprint 3 (Piano Roll MVP)"
   - Track Strip a gauche
   - Piano Roll a droite (fond noir, lignes grises)
   - Bouton "Test MIDI Notes" en bas

3. **Cliquer bouton "Test MIDI Notes"**
   - 3 rectangles cyan apparaissent (C4, E4, G4)
   - Rectangles grandissent jusqu'a 1 seconde
   - Apres 1 seconde, rectangles fixes
   - Fade out progressif sur 5 secondes
   - Disparition apres 10 secondes

4. **Cliquer plusieurs fois**
   - Nouvelles notes s'ajoutent
   - Timer continue
   - Compteur de notes augmente

5. **Verifier logs console**
```
=== FastDAW Sprint 3 - Initializing ===
Backend: AudioEngineCore initialized (48kHz, 512 samples)
UI: MainWindow created with Piano Roll MVP
=== FastDAW Sprint 3 - Ready ===
Click 'Test MIDI Notes' button to see visual piano roll

PianoRoll: Note ON - Pitch 60 @ 2.45s
PianoRoll: Note ON - Pitch 64 @ 2.45s
PianoRoll: Note ON - Pitch 67 @ 2.45s
PianoRoll: Note OFF - Pitch 60 @ 3.45s (duration: 1.00s)
PianoRoll: Note OFF - Pitch 64 @ 3.45s (duration: 1.00s)
PianoRoll: Note OFF - Pitch 67 @ 3.45s (duration: 1.00s)
Test MIDI: Generated C major chord @ 2.45s
```

## Limitations Sprint 3 MVP

### Ce qui est INCLUS
✅ Affichage visuel notes MIDI
✅ Timer 60 FPS animation
✅ Rectangles cyan
✅ Fade out automatique
✅ Nettoyage memoire (suppression notes > 10s)
✅ Bouton test pour generation artificielle
✅ Logs console detailles

### Ce qui est EXCLU (future sprints)
❌ Edition notes (clic, drag, resize)
❌ Grille temporelle (snap)
❌ Zoom horizontal/vertical
❌ Defilement (scrolling)
❌ Selection notes
❌ Copier/coller
❌ Lecture depuis fichier MIDI
❌ Integration reelle callback Track::onMidiEvent
❌ Couleurs personnalisees par velocite
❌ Piano keys sidebar

## Conformite PRD v1.0

✅ **Section 3.6** : Piano Roll Sprint 3 - Grille ✅, Dessin notes ✅ (visuel), Zoom ❌ (exclus MVP)
✅ **Regle 8** : Separation UI/Audio stricte
✅ **Regle 8** : Pas de code audio dans PianoRollComponent
✅ **Sprint 3 PRD** : Interface complete (pistes ✅, mixer ⏳, piano roll ✅)

## Differences Sprint 2 → Sprint 3

| Aspect | Sprint 2 | Sprint 3 |
|--------|----------|----------|
| Interface | TrackStrip centre | TrackStrip gauche + PianoRoll droite |
| Fenetre | 800x600 | 1200x600 |
| Piano Roll | ❌ Aucun | ✅ Visual MVP |
| MIDI | ❌ Aucun | ✅ Test button |
| Timer | ❌ Aucun | ✅ 60 FPS |
| Version | 0.2.0 | 0.3.0 |

## Prochaines etapes (Sprint 4+)

D'apres le PRD :
- **Sprint 4** : Loop Grid (declenchement, stoppage, couleurs)
- **Sprint 5** : Automation (volume, parametres plugins)

Pour ameliorer Piano Roll (futur) :
- Connexion reelle Track::onMidiEvent callback
- Edition interactive (clic pour ajouter notes)
- Grille snap
- Zoom/scroll
- Piano keys sidebar
- Velocite colors

## Compilation et lancement

### Compiler
```bash
cd /Users/studio_m3/moulinsart/projects/fastdaw/build
cmake .. && cmake --build . --config Release
```

### Lancer
```bash
open /Users/studio_m3/moulinsart/projects/fastdaw/build/FastDAW_artefacts/FastDAW.app
```

### Tester
1. Fenetre apparait 1200x600
2. Cliquer "Test MIDI Notes"
3. Observer rectangles cyan apparaitre et grandir
4. Attendre fade out et disparition

## Configuration

| Parametre | Valeur | Localisation |
|-----------|--------|--------------|
| Timer FPS | 60 Hz | PianoRollComponent.cpp:11 |
| Pixels/seconde | 100 px/s | PianoRollComponent.h:75 |
| Note height | 8 px | PianoRollComponent.cpp:139 |
| Fade out duration | 5 secondes | PianoRollComponent.cpp:69 |
| Auto-cleanup | 10 secondes | PianoRollComponent.cpp:117 |
| Min pitch | 21 (A0) | PianoRollComponent.h:73 |
| Max pitch | 108 (C8) | PianoRollComponent.h:74 |
| Couleur notes | Cyan #00aaff | PianoRollComponent.cpp:64 |

## Notes techniques

### Gestion memoire

```cpp
// Suppression automatique notes anciennes
void timerCallback() {
    notes.erase(
        std::remove_if(notes.begin(), notes.end(),
            [this](const NoteRect& note) {
                return !note.active && (currentTime - note.startTime) > 10.0f;
            }),
        notes.end()
    );
}
```

### Performance

- **60 FPS timer** : repaint() 60 fois/seconde
- **Vector notes** : croissance dynamique, O(n) insertion
- **Cleanup automatique** : empeche memoire illimitee
- **Alpha blending** : fade out progressif sans suppression immediate

### Future optimisations (non Sprint 3)

- Spatial indexing pour notes (quadtree)
- Dirty regions pour repaint partiel
- Off-screen buffer pour notes statiques
- LOD (Level of Detail) pour zoom out

## Contact

Developpe par : DUPONT2 (UI Lead)
Sprint : 3
Date : 17 novembre 2025
Version : 0.3.0-sprint3

---

FIN DU README SPRINT 3 UI
