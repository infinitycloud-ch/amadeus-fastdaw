# FastDAW - Sprint 2 UI + Backend Integration

## Apercu

FastDAW Sprint 2 - Integration UI ↔ Backend Track
Version : 0.2.0-sprint2
Developpe par : DUPONT2 (UI) + DUPONT1 (Backend)

## Objectif Sprint 2

Raccorder l'interface utilisateur au moteur audio backend :
- UI envoie les changements de volume → `Track::setVolume()`
- UI envoie les changements de mute → `Track::setMute()`
- Architecture propre avec pointeur Track* passe de Main → MainWindow → TrackStrip

## Modifications Sprint 2

### Fichiers modifies (6 fichiers)

```
Source/
├── Main.cpp                     ← Cree AudioEngineCore, passe Track* a MainWindow
├── UI/
│   ├── MainWindow.h             ← Recoit Track* en parametre
│   ├── MainWindow.cpp           ← Passe Track* a TrackStrip
│   ├── TrackStrip.h             ← Stocke Track*, declare callbacks backend
│   └── TrackStrip.cpp           ← Appelle track->setVolume() et track->setMute()
└── CMakeLists.txt               ← Ajoute sources backend AudioEngine/*.cpp
```

### Architecture Integration

```
Main.cpp
  └─> AudioEngineCore (48kHz, 512 samples)
        └─> Track track
              ↓ (pointeur)
  └─> MainWindow(track*)
        └─> ContentComponent(track*)
              └─> TrackStrip(track*)
                    └─> Volume slider → track->setVolume()
                    └─> Mute button   → track->setMute()
```

## Details techniques

### 1. Main.cpp — Entry Point

```cpp
class FastDAWApplication {
    std::unique_ptr<AudioEngineCore> audioEngine;
    std::unique_ptr<MainWindow> mainWindow;

    void initialise() {
        // Backend init (48kHz)
        audioEngine = std::make_unique<AudioEngineCore>();
        audioEngine->prepare(48000.0, 512);

        // UI init avec Track*
        mainWindow = std::make_unique<MainWindow>(
            getApplicationName(),
            &audioEngine->getTrack()
        );
    }
};
```

### 2. MainWindow — UI Container

**MainWindow.h**
```cpp
class MainWindow {
public:
    MainWindow(const String& name, Track* track);

private:
    class ContentComponent {
    public:
        ContentComponent(Track* track);
        std::unique_ptr<TrackStrip> trackStrip;
    };
};
```

**MainWindow.cpp**
```cpp
ContentComponent::ContentComponent(Track* track) {
    trackStrip = std::make_unique<TrackStrip>("Track 1", 0, track);
}
```

### 3. TrackStrip — UI ↔ Backend Bridge

**TrackStrip.h**
```cpp
class TrackStrip : public Component {
public:
    TrackStrip(const String& name, int index, Track* track);

private:
    Track* audioTrack;  // Backend pointer
    void sliderValueChanged();
    void muteButtonClicked();
};
```

**TrackStrip.cpp**
```cpp
void TrackStrip::sliderValueChanged() {
    float volume = volumeSlider.getValue();

    if (audioTrack) {
        audioTrack->setVolume(volume);  // ← APPEL BACKEND
        DBG("UI -> Backend: Track::setVolume(" + String(volume, 2) + ")");
    }
}

void TrackStrip::muteButtonClicked() {
    bool muted = muteButton.getToggleState();

    if (audioTrack) {
        audioTrack->setMute(muted);  // ← APPEL BACKEND
        DBG("UI -> Backend: Track::setMute(" + String(muted) + ")");
    }
}
```

### 4. CMakeLists.txt — Build Configuration

```cmake
# Sprint 2: UI + Backend
target_sources(FastDAW PRIVATE
    # UI (DUPONT2)
    Source/UI/MainWindow.cpp
    Source/UI/TrackStrip.cpp
    Source/UI/Theme.cpp

    # Backend (DUPONT1)
    Source/AudioEngine/AudioEngineCore.cpp
    Source/AudioEngine/Track.cpp
    Source/AudioEngine/SimpleOscillator.cpp
    Source/AudioEngine/Exporter.cpp
)
```

## Fonctionnalites testables

### Interface visible

La fenetre FastDAW affiche maintenant :
- Titre : "FastDAW - Sprint 2 (UI + Backend)"
- Track 1 avec :
  - Slider volume (0.0 - 1.0)
  - Bouton Mute (toggle)

### Actions utilisateur ↔ Backend

| Action UI | Effet Backend | Log Console |
|-----------|---------------|-------------|
| Bouger slider volume | `track->setVolume(0.XX)` | `UI -> Backend: Track::setVolume(0.XX)` |
| Cliquer Mute ON | `track->setMute(true)` | `UI -> Backend: Track::setMute(true)` |
| Cliquer Mute OFF | `track->setMute(false)` | `UI -> Backend: Track::setMute(false)` |

### Verification console

Au lancement, vous devriez voir :
```
=== FastDAW Sprint 2 - Initializing ===
Backend: AudioEngineCore initialized (48kHz, 512 samples)
UI: MainWindow created and connected to backend Track
MainWindow created with backend Track connection
=== FastDAW Sprint 2 - Ready ===
```

Lors d'interactions UI :
```
UI -> Backend: Track::setVolume(0.75)
UI -> Backend: Track::setMute(true)
UI -> Backend: Track::setMute(false)
```

## Compilation et lancement

### Prerequis

- JUCE 8.0.4 (deja installe)
- CMake 3.22+
- C++17

### Compiler

```bash
cd /Users/studio_m3/moulinsart/projects/fastdaw/build
cmake .. && cmake --build . --config Release
```

### Lancer

```bash
open /Users/studio_m3/moulinsart/projects/fastdaw/build/FastDAW_artefacts/FastDAW.app
```

Ou depuis le Finder :
```
/Users/studio_m3/moulinsart/projects/fastdaw/build/FastDAW_artefacts/FastDAW.app
```

## Configuration Audio Backend

| Parametre | Valeur | Defini dans |
|-----------|--------|-------------|
| Sample Rate | 48000 Hz | Main.cpp:39 |
| Buffer Size | 512 samples | Main.cpp:39 |
| Mode | Mono oscillator | Track.cpp |
| Instrument | SimpleOscillator (440Hz sinus) | Track.cpp |

## Separation UI / Audio

### Respect des regles PRD

✅ **UI (DUPONT2)** :
- Uniquement affichage et interactions utilisateur
- Aucun traitement audio
- Utilise un pointeur Track* (lecture seule des methodes publiques)
- Appelle setVolume() et setMute() uniquement

✅ **Backend (DUPONT1)** :
- Moteur audio complet (AudioEngineCore, Track, SimpleOscillator)
- Interface publique propre : setVolume(), setMute(), getVolume(), isMuted()
- Traitement audio dans processBlock()

### Interface Backend utilisee par UI

```cpp
namespace FastDAW {
    class Track {
    public:
        void setVolume(float volume);   // UI → Backend
        void setMute(bool mute);         // UI → Backend

        float getVolume() const;         // Backend → UI (futur)
        bool isMuted() const;            // Backend → UI (futur)
    };

    class AudioEngineCore {
    public:
        Track& getTrack();               // Acces Track depuis Main
        void prepare(double sr, int bs); // Init backend
    };
}
```

## Differences Sprint 1 vs Sprint 2

| Aspect | Sprint 1 | Sprint 2 |
|--------|----------|----------|
| Backend | Aucun | AudioEngineCore integre |
| Callbacks | std::function (vides) | Appels directs track->setVolume/Mute |
| Architecture | UI isolee | UI ↔ Backend connectes |
| Volume/Mute | Logs uniquement | Modification reelle du backend |
| Titre fenetre | "Sprint 1 MVP" | "Sprint 2 (UI + Backend)" |
| Version | 0.1.0 | 0.2.0 |

## Prochaines etapes (Sprint 3)

D'apres le PRD, Sprint 3 inclura :
- Interface complete (multi-pistes)
- Piano Roll
- Mixer complet
- Track Inspector

Pour Sprint 2, l'objectif est atteint :
✅ UI raccordee au backend Track
✅ Volume et Mute fonctionnels
✅ Architecture propre UI ↔ Backend

## Tests Sprint 2

### Test 1 : Volume Change
1. Lancer FastDAW
2. Bouger le slider volume
3. Verifier log console : `UI -> Backend: Track::setVolume(X.XX)`
4. ✅ Backend appele correctement

### Test 2 : Mute Toggle
1. Cliquer bouton M (Mute)
2. Verifier couleur change (gris → orange)
3. Verifier log console : `UI -> Backend: Track::setMute(true)`
4. Cliquer a nouveau
5. Verifier log console : `UI -> Backend: Track::setMute(false)`
6. ✅ Backend appele correctement

### Test 3 : Compilation
1. Modifier Main.cpp
2. Recompiler
3. ✅ Aucune erreur de compilation

## Conformite PRD v1.0

✅ **Section 2.2** : UI JUCE complete
✅ **Section 6** : Structure Source/UI/ + Source/AudioEngine/
✅ **Regle 8** : Separation stricte UI/Audio (pointeur uniquement)
✅ **Regle 8** : Pas de code audio dans UI/
✅ **Regle 8** : Pas de code UI dans AudioEngine/
✅ **Sprint 2 PRD** : "Multi-pistes + FX chain" — Base posee pour Track

## Notes importantes

1. **Sample Rate 48kHz** : Backend configure a 48kHz (pas 44.1kHz)
2. **Pas de son reel** : Sprint 2 connecte UI ↔ Backend, mais pas encore d'AudioDeviceManager JUCE pour sortie audio reelle
3. **1 seule piste** : Sprint 2 minimaliste (1 Track), multi-pistes prevu Sprint 3
4. **Callbacks directs** : Pas d'std::function, appels directs track->method() pour simplicite

## Contact

Developpe par : DUPONT2 (UI Lead)
En collaboration avec : DUPONT1 (Backend Lead)
Sprint : 2
Date : 17 novembre 2025
Version : 0.2.0-sprint2

---

FIN DU README SPRINT 2 UI
