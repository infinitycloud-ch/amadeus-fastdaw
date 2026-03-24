# FastDAW - Sprint 4 UI Complete Mixer Track

## Apercu

FastDAW Sprint 4 - Complete Mixer Track UI
Version : 0.4.0-sprint4
Developpe par : DUPONT2 (UI)

## Objectif Sprint 4

Creer une piste mixer complete avec tous les controles professionnels :
- **M/S/Arm buttons** - Mute, Solo, Arm recording
- **Volume fader** - Slider vertical dBFS (-60 to +6 dB)
- **VU meter** - Peak + RMS levels avec decay automatique
- **4 FX slots** - Boutons ouvrant fenetre plugin (placeholder)
- **Loop module** - Toggle ON/OFF avec affichage texte "4 bars"
- **MIDI selector** - ComboBox "All Channels" + "Ch 1-16"
- **Dark theme** - Design plat, vectoriel, propre

## Fonctionnalites

### Interface visible

La fenetre FastDAW Sprint 4 affiche :
- **Titre** : "FastDAW - Sprint 4 (Complete Mixer Track)"
- **Gauche (250px)** : TrackComponent (mixer strip complet)
- **Droite (990px)** : Piano Roll Component (Sprint 3)
- **Bas** : Bouton "Test MIDI Notes"

### TrackComponent - Architecture verticale

**Layout de haut en bas (250px largeur) :**

```
┌─────────────────────────────┐
│ HEADER (40px)               │
│ ┌──────────┬──────────────┐ │
│ │Track Name│ MIDI Selector│ │
│ └──────────┴──────────────┘ │
├─────────────────────────────┤
│ BUTTONS (50px)              │
│ ┌───┬───┬────┐              │
│ │ M │ S │Arm │              │
│ └───┴───┴────┘              │
├─────────────────────────────┤
│ CENTER (VU+Volume+FX)       │
│ ┌──┬────┬─────────────────┐ │
│ │VU│Vol │ FX 1            │ │
│ │  │    ├─────────────────┤ │
│ │  │    │ FX 2            │ │
│ │  │    ├─────────────────┤ │
│ │  │    │ FX 3            │ │
│ │  │    ├─────────────────┤ │
│ │  │    │ FX 4            │ │
│ └──┴────┴─────────────────┘ │
├─────────────────────────────┤
│ LOOP MODULE (60px)          │
│ ┌──────┬───────────────┐    │
│ │Loop ✓│ 4 bars        │    │
│ └──────┴───────────────┘    │
└─────────────────────────────┘
```

### Composants individuels

#### 1. VUMeterComponent

**Caracteristiques :**
- Hauteur variable, 30px largeur
- Affichage Peak (barre verticale) et RMS (plus pale)
- Echelle dBFS : -60 dB (bas) a 0 dB (haut)
- Gradient couleur : Vert (-60 a -18 dB) → Jaune (-18 a -6 dB) → Rouge (-6 a 0 dB)
- Peak hold line (ligne blanche) qui decay automatiquement
- Decay : 30 Hz timer, 20 dB/seconde
- Marqueurs dB : -60, -40, -20, -10, -6, -3, 0 dB

**Methodes publiques :**
```cpp
void setLevel(float peak, float rms = 0.0f);        // Linear 0-1
void setLevelDB(float peakDB, float rmsDB = -60.0f); // dBFS
```

**Logique decay :**
```cpp
void timerCallback() override {
    // 30 Hz timer
    float decayAmount = 20.0f * (1.0f / 30.0f); // 20 dB/sec
    peakHoldDB = std::max(peakHoldDB - decayAmount, currentPeakDB);
    repaint();
}
```

#### 2. FXSlotComponent

**Caracteristiques :**
- Bouton + label plugin name
- Clic 1 : Ouvre fenetre plugin (DocumentWindow placeholder)
- Clic 2 : Ferme fenetre plugin
- Fenetre plugin : 400x300px, titre "FX 1 Plugin"
- Comportement identique Logic/Reaper

**Methodes publiques :**
```cpp
void setPluginName(const juce::String& name);
bool isPluginWindowOpen() const;
std::function<void(int slotIndex)> onPluginWindowToggled;
```

**Fenetre plugin (placeholder) :**
```cpp
class PluginWindow : public DocumentWindow {
    PluginWindow(int slotIndex)
        : DocumentWindow("FX " + String(slotIndex + 1) + " Plugin",
                        ThemeDark::backgroundDark,
                        DocumentWindow::closeButton)
    {
        setSize(400, 300);
        centreWithSize(400, 300);
        setVisible(true);
    }
};
```

#### 3. LoopComponent

**Caracteristiques :**
- Toggle button "Loop"
- Status label : "OFF" (desactive) ou "4 bars" (active)
- Couleur dynamique : Dim quand OFF, bright quand ON
- Callback optionnel : `onLoopToggled(bool enabled)`

**Methodes publiques :**
```cpp
void setLoopText(const juce::String& text);  // Change "4 bars" a "8 bars" etc
void setLoopEnabled(bool enabled);
std::function<void(bool enabled)> onLoopToggled;
```

#### 4. TrackComponent (conteneur)

**Caracteristiques :**
- Contient tous les sous-composants (VU, FX, Loop)
- Connecte au backend Track* via constructeur
- Timer 33 FPS pour polling VU levels
- Callbacks boutons (Mute, Solo, Arm)
- Volume slider callback
- Layout manuel dans resized()

**Backend connection :**
```cpp
TrackComponent::TrackComponent(const String& name, int index, Track* track)
    : audioTrack(track), trackIndex(index), trackName(name)
{
    // Setup UI components...
    startTimerHz(33);  // ~30 FPS for VU polling
}

void timerCallback() override {
    if (audioTrack) {
        // Future: float level = audioTrack->getLevel();
        // For now: fake oscillating level
        float fakeLevel = 0.3f + 0.2f * sin(Time::getMillisecondCounterHiRes() * 0.001);
        vuMeter->setLevel(fakeLevel);
    }
}
```

**Volume conversion dBFS ↔ Linear :**
```cpp
float getVolume() const {
    float db = volumeSlider.getValue();
    return std::pow(10.0f, db / 20.0f);  // dB to linear
}

void volumeSliderChanged() {
    float db = volumeSlider.getValue();
    float linear = getVolume();
    volumeLabel.setText(String(db, 1) + " dB", dontSendNotification);

    if (audioTrack)
        audioTrack->setVolume(linear);
}
```

## Architecture technique

### Fichiers crees (Sprint 4)

```
Source/UI/
├── ThemeDark.h                  ← Nouveau (50 lignes)
├── ThemeDark.cpp                ← Nouveau (40 lignes)
├── VUMeterComponent.h           ← Nouveau (65 lignes)
├── VUMeterComponent.cpp         ← Nouveau (180 lignes)
├── FXSlotComponent.h            ← Nouveau (75 lignes)
├── FXSlotComponent.cpp          ← Nouveau (170 lignes)
├── LoopComponent.h              ← Nouveau (45 lignes)
├── LoopComponent.cpp            ← Nouveau (85 lignes)
├── TrackComponent.h             ← Nouveau (80 lignes)
├── TrackComponent.cpp           ← Nouveau (250 lignes)
├── MainWindow.h                 ← Modifie (trackStrip → trackComponent)
└── MainWindow.cpp               ← Modifie (layout 250px)
```

### Fichiers supprimes (Sprint 4)

```
Source/UI/
├── TrackStrip.h                 ← SUPPRIME (ancien simple strip)
└── TrackStrip.cpp               ← SUPPRIME (remplace par TrackComponent)
```

### Hierarchie des composants

```
MainWindow
└── ContentComponent
    ├── TrackComponent (250px left)
    │   ├── trackLabel (Header left)
    │   ├── midiSelector (Header right)
    │   ├── muteButton
    │   ├── soloButton
    │   ├── armButton
    │   ├── VUMeterComponent (30px width)
    │   ├── volumeSlider (60px width)
    │   ├── volumeLabel
    │   ├── FXSlotComponent [0] (FX 1)
    │   ├── FXSlotComponent [1] (FX 2)
    │   ├── FXSlotComponent [2] (FX 3)
    │   ├── FXSlotComponent [3] (FX 4)
    │   └── LoopComponent
    └── PianoRollComponent (right remaining)
```

## ThemeDark - Palette de couleurs

### Couleurs principales

```cpp
// Backgrounds
backgroundDark   = #1a1a1a  // Fond principal
backgroundMedium = #2a2a2a  // Boutons, controles
backgroundLight  = #3a3a3a  // Tracks, faders

// Texte
textColor        = #e0e0e0  // Texte normal
textColorDim     = #808080  // Texte desactive

// Accents
accentBlue       = #4a9eff  // Volume slider thumb
borderColor      = #404040  // Bordures

// Boutons etat
mutedOrange      = #ff6600  // Mute ON
soloYellow       = #ffcc00  // Solo ON
armRed           = #ff3333  // Arm ON

// VU Meter
vuGreen          = #00ff00  // -60 a -18 dB
vuYellow         = #ffff00  // -18 a -6 dB
vuRed            = #ff0000  // -6 a 0 dB
```

### Layout constants

```cpp
// Dimensions TrackComponent
trackWidth           = 250   // Largeur totale track
headerHeight         = 40    // Header section
buttonSectionHeight  = 50    // M/S/Arm buttons
loopSectionHeight    = 60    // Loop module

// Sous-elements
vuMeterWidth         = 30    // VU meter
volumeFaderWidth     = 60    // Volume slider
buttonHeight         = 30    // Hauteur boutons
margin               = 5     // Espacement
padding              = 10    // Padding interne

// Fonts
fontSizeLarge        = 16.0f
fontSizeMedium       = 14.0f
fontSizeSmall        = 12.0f

// VU Meter thresholds (dBFS)
vuGreenThreshold     = -18.0f
vuYellowThreshold    = -6.0f
vuDecayRate          = 20.0f  // dB/sec
```

## Integration MainWindow

### Layout Sprint 4

```
MainWindow (1250x600)
├── Titre (60px top)
├── Bouton Test MIDI (40px bottom)
└── Content area
    ├── TrackComponent (250px left)  ← NOUVEAU (Sprint 4)
    └── PianoRollComponent (990px right)
```

### Changements Sprint 3 → Sprint 4

| Aspect | Sprint 3 | Sprint 4 |
|--------|----------|----------|
| Track UI | TrackStrip (simple) | TrackComponent (complet) |
| Largeur track | 200px | 250px |
| Fenetre | 1200x600 | 1250x600 |
| Controles | Volume + Mute | M/S/Arm + Vol + VU + FX + Loop |
| VU Meter | ❌ Aucun | ✅ Peak/RMS avec decay |
| FX Slots | ❌ Aucun | ✅ 4 slots avec fenetre |
| Loop | ❌ Aucun | ✅ Toggle + status |
| MIDI Selector | ❌ Aucun | ✅ All + Ch1-16 |
| Theme | Theme.h | ThemeDark.h (nouvelle palette) |
| Version | 0.3.0 | 0.4.0 |

## Test visuel Sprint 4

### Procedure de test

1. **Lancer FastDAW Sprint 4**
```bash
open /Users/studio_m3/moulinsart/projects/fastdaw/build/FastDAW_artefacts/FastDAW.app
```

2. **Verifier fenetre**
   - Taille : 1250x600
   - Titre : "FastDAW - Sprint 4 (Complete Mixer Track)"
   - TrackComponent a gauche (250px)
   - Piano Roll a droite
   - Bouton "Test MIDI Notes" en bas

3. **Tester TrackComponent**

   **Header :**
   - Label "Track 1" visible
   - MIDI Selector : clic → menu "All Channels", "Ch 1" ... "Ch 16"

   **Boutons :**
   - Clic "M" → Toggle orange quand ON, gris quand OFF
   - Clic "S" → Toggle jaune quand ON, gris quand OFF
   - Clic "Arm" → Toggle rouge quand ON, gris quand OFF

   **Volume fader :**
   - Slider vertical, range -60 dB a +6 dB
   - Label affiche "0 dB" par defaut
   - Drag slider → label update dynamiquement

   **VU Meter :**
   - Barre verticale animee (fake oscillating level)
   - Couleur verte dans zone basse
   - Peak hold line blanche qui decay
   - Marqueurs dB visibles (-60, -40, -20, etc)

   **FX Slots :**
   - 4 boutons "FX 1", "FX 2", "FX 3", "FX 4"
   - Clic FX 1 → Fenetre "FX 1 Plugin" apparait (400x300)
   - Re-clic FX 1 → Fenetre se ferme
   - Tester chaque slot independamment

   **Loop Module :**
   - Toggle "Loop" desactive par defaut
   - Label "OFF" en gris pale
   - Clic toggle → Label devient "4 bars" en blanc
   - Re-clic → Retour "OFF" gris

4. **Verifier logs console**
```
=== FastDAW Sprint 4 - Initializing ===
Backend: AudioEngineCore initialized (48kHz, 512 samples)
UI: MainWindow created with complete mixer track UI
=== FastDAW Sprint 4 - Ready ===
Features: M/S/Arm, Volume fader, VU meter, 4 FX slots, Loop module, MIDI selector

TrackComponent created: Track 1
Track 0: Mute = ON
Track 0: Solo = ON
Track 0: Arm = ON
Track 0: Volume = -3.5 dB (0.667 linear)
FX Slot 1: Plugin window opened
FX Slot 1: Plugin window closed
Loop: ON - 4 bars
```

5. **Tester interactions multiples**
   - Activer Mute + ajuster volume → Backend appele
   - Ouvrir 2 fenetres FX simultanement → OK
   - Activer Loop + changer MIDI channel → OK
   - Cliquer "Test MIDI Notes" → Piano Roll toujours fonctionnel

## Thread Safety et Backend Polling

### Principe (valide par Minh-Tam)

**Option A (CHOISI) : UI polls backend**
- UI Timer (33 FPS) appelle `audioTrack->getLevel()`
- Backend retourne valeur thread-safe (atomic ou lock-free)
- Aucun callback backend → UI
- Aucun appel UI depuis audio thread

```cpp
// TrackComponent.cpp
void TrackComponent::timerCallback() {
    if (audioTrack) {
        // Future implementation:
        // float level = audioTrack->getLevel();  // Thread-safe getter
        // vuMeter->setLevel(level);

        // Sprint 4: Fake level for visual testing
        float fakeLevel = 0.3f + 0.2f * std::sin(juce::Time::getMillisecondCounterHiRes() * 0.001);
        vuMeter->setLevel(fakeLevel);
    }
}
```

### Backend Track API (Sprint 4 interface)

**Methodes implementees (Sprint 2-3) :**
```cpp
void Track::setVolume(float linear);  // 0.0 - 1.0
void Track::setMute(bool muted);
```

**Methodes futures (Sprint 4+) :**
```cpp
// VU levels
float Track::getLevel() const;        // Peak level, thread-safe
float Track::getRMSLevel() const;     // RMS level, thread-safe

// Solo/Arm
void Track::setSolo(bool soloed);
void Track::setArm(bool armed);

// FX
void Track::setFXEnabled(int slot, bool enabled);
AudioProcessor* Track::getFXProcessor(int slot);
```

## Conformite PRD v1.0

✅ **Section 3.1** : Interface pistes complete
✅ **Section 3.2** : Mixer traditionnel (volume, mute, solo, VU)
✅ **Section 3.3** : FX slots avec fenetre plugin
✅ **Section 4.1** : Loop grid (toggle ON/OFF)
✅ **Regle 8** : Separation UI/Audio stricte (polling, pas de callbacks)
✅ **Regle 8** : Aucun code audio dans UI components
✅ **Sprint 4 PRD** : Mixer track complet avec controles professionnels

## Configuration

| Parametre | Valeur | Localisation |
|-----------|--------|--------------|
| Track width | 250 px | ThemeDark.h:27 |
| VU Timer | 33 Hz | TrackComponent.cpp:95 |
| VU Decay Timer | 30 Hz | VUMeterComponent.cpp:26 |
| VU Decay rate | 20 dB/sec | ThemeDark.h:48 |
| VU Green threshold | -18.0 dBFS | ThemeDark.h:45 |
| VU Yellow threshold | -6.0 dBFS | ThemeDark.h:46 |
| Volume range | -60 to +6 dB | TrackComponent.cpp:65 |
| FX window size | 400x300 px | FXSlotComponent.cpp:110 |
| Loop default text | "4 bars" | LoopComponent.cpp:73 |
| MIDI channels | 1-16 + All | TrackComponent.cpp:23-26 |

## Prochaines etapes (Sprint 5+)

D'apres le PRD et validation Sprint 4 :

### Backend integration
- Implementer `Track::getLevel()` thread-safe
- Implementer `Track::getRMSLevel()` thread-safe
- Implementer `Track::setSolo()` et `Track::setArm()`
- Ajouter FX chain au backend Track

### Multi-track support
- Transformer TrackComponent en item de liste
- Creer MultiTrackView container
- Gerer Solo exclusif entre tracks
- Master section (bus master)

### FX chain reel
- Charger VST3/AU plugins
- Remplacer PluginWindow placeholder par vrai editor
- Drag & drop FX slots pour reordering
- Bypass FX individuel

### Loop grid avance
- Integration sequencer
- Bar count selector (1, 2, 4, 8, 16 bars)
- Visual feedback loop playback
- Sync transport

### Piano Roll edition (futur)
- Ajouter edition interactive (clic, drag)
- Grid snap
- Zoom/scroll
- Velocite editing

## Compilation et lancement

### Compiler
```bash
cd /Users/studio_m3/moulinsart/projects/fastdaw/build
cmake .. && cmake --build . --config Release
```

### Warnings attendus (non-critiques)
```
TrackComponent.cpp:216: warning: unused variable 'soloed'  ← Normal (backend setSolo() pas encore implemente)
TrackComponent.cpp:227: warning: unused variable 'armed'   ← Normal (backend setArm() pas encore implemente)
TrackComponent.h:54: warning: unused private field 'trackIndex'  ← Normal (utilise dans DBG seulement)
```

### Lancer
```bash
open /Users/studio_m3/moulinsart/projects/fastdaw/build/FastDAW_artefacts/FastDAW.app
```

### Tester
1. Fenetre apparait 1250x600
2. TrackComponent visible a gauche (250px)
3. Tester tous les controles (M/S/Arm, Volume, FX, Loop)
4. VU meter anime (fake oscillating level)
5. Piano Roll toujours fonctionnel (clic "Test MIDI Notes")

## Notes techniques

### Performance

- **Timer 33 FPS (TrackComponent)** : Polling VU levels
- **Timer 30 Hz (VUMeter)** : Decay animation
- **Timer 60 FPS (PianoRoll)** : Piano roll animation (Sprint 3)
- **Total repaints** : ~60-90 FPS (3 timers combines)
- **Optimisation future** : Dirty regions, conditional repaint

### Memoire

- **4 FXSlotComponent** : 4 instances par track
- **PluginWindow** : unique_ptr, auto-delete on close
- **VUMeter** : unique_ptr, owned by TrackComponent
- **LoopComponent** : unique_ptr, owned by TrackComponent

### Thread safety

- **UI Thread only** : Tous les composants UI
- **Audio Thread** : Backend Track::process() (pas touche par UI)
- **Polling pattern** : UI timer → backend getter (thread-safe)
- **Aucun mutex UI** : Pas necessaire (polling unidirectionnel)

## Guide pour multi-track (Sprint 5+)

### Etape 1 : Transformer en liste

```cpp
class MultiTrackView : public Component {
    std::vector<std::unique_ptr<TrackComponent>> tracks;

    void addTrack(const String& name, int index, Track* audioTrack) {
        auto track = std::make_unique<TrackComponent>(name, index, audioTrack);
        tracks.push_back(std::move(track));
        addAndMakeVisible(tracks.back().get());
        resized();
    }

    void resized() override {
        auto bounds = getLocalBounds();
        for (auto& track : tracks) {
            track->setBounds(bounds.removeFromTop(trackHeight));
        }
    }
};
```

### Etape 2 : Gerer Solo exclusif

```cpp
void TrackComponent::soloButtonClicked() {
    bool soloed = soloButton.getToggleState();

    if (soloed && onSoloActivated) {
        onSoloActivated(trackIndex);  // Notify parent
    }

    if (audioTrack)
        audioTrack->setSolo(soloed);
}

// MultiTrackView
void handleSoloActivated(int soloTrackIndex) {
    // Desactiver solo sur tous les autres tracks
    for (int i = 0; i < tracks.size(); ++i) {
        if (i != soloTrackIndex) {
            tracks[i]->setSoloState(false);
        }
    }
}
```

## Contact

Developpe par : DUPONT2 (UI Lead)
Sprint : 4
Date : 17 novembre 2025
Version : 0.4.0-sprint4

---

FIN DU README SPRINT 4 UI
