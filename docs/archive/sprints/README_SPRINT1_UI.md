# FastDAW - Sprint 1 UI

## Apercu

FastDAW Sprint 1 - Interface utilisateur minimale fonctionnelle
Version : 0.1.0-sprint1
Developpe par : DUPONT2

## Fonctionnalites Sprint 1

Interface graphique JUCE standalone avec :
- Fenetre principale 800x600 pixels (taille fixe)
- 1 piste affichee
- Slider de volume (0.0 - 1.0, defaut 0.75)
- Bouton Mute (toggle on/off)
- Theme sombre professionnel
- Callbacks prepares pour integration audio future (DUPONT1)

## Structure du projet

```
fastdaw/
├── Source/
│   ├── Main.cpp                    # Entry point JUCE standalone
│   ├── MainBackendTest.cpp         # Backend test (DUPONT1, sauvegarde)
│   └── UI/
│       ├── MainWindow.h/.cpp       # Fenetre principale
│       ├── TrackStrip.h/.cpp       # Composant piste
│       └── Theme.h/.cpp            # LookAndFeel personnalise
├── CMakeLists.txt                  # Configuration build JUCE UI
├── CMakeLists_backend.txt          # Backend test config (sauvegarde)
└── README_SPRINT1_UI.md            # Ce fichier
```

## Prerequis

### JUCE Framework

**Installation requise :**

```bash
cd /Users/studio_m3/moulinsart/projects/fastdaw
git clone https://github.com/juce-framework/JUCE.git --branch 7.0.12 --depth 1
```

### Outils de compilation

- CMake 3.22+
- Xcode (macOS) ou Visual Studio (Windows) ou GCC/Clang (Linux)
- C++17 compatible compiler

## Instructions de compilation

### 1. Cloner JUCE (si pas deja fait)

```bash
cd /Users/studio_m3/moulinsart/projects/fastdaw
git clone https://github.com/juce-framework/JUCE.git --branch 7.0.12 --depth 1
```

### 2. Generer les fichiers de build

```bash
mkdir build
cd build
cmake ..
```

### 3. Compiler

**macOS / Linux :**
```bash
cmake --build . --config Release
```

**Windows :**
```bash
cmake --build . --config Release
```

### 4. Lancer l'application

**macOS :**
```bash
./build/FastDAW_artefacts/Release/FastDAW.app/Contents/MacOS/FastDAW
```

Ou double-cliquer sur `FastDAW.app` dans le Finder.

**Linux :**
```bash
./build/FastDAW_artefacts/Release/FastDAW
```

**Windows :**
```bash
.\build\FastDAW_artefacts\Release\FastDAW.exe
```

## Utilisation

### Elements visibles

1. **Titre** : "FastDAW - Sprint 1 MVP"
2. **Track Strip** (centre de la fenetre) :
   - Label : "Track 1"
   - Bouton "M" : Mute toggle
   - Slider vertical : Volume (0.0 - 1.0)
   - Label "Volume" en bas

### Interactions testables

**Slider de volume :**
- Cliquer-glisser pour ajuster
- Affiche la valeur en temps reel
- Log console : `Track 0 volume changed: X.XX`

**Bouton Mute :**
- Cliquer pour activer/desactiver
- Couleur change : gris (off) -> orange (on)
- Log console : `Track 0 mute: ON/OFF`

### Verification console

Ouvrez la console/terminal pour voir les logs :

```
FastDAW Sprint 1 - Initializing UI
FastDAW Sprint 1 - UI ready
Track 0 volume changed: 0.75
Track 0 mute: ON
```

## Notes d'integration audio (DUPONT1)

### Points d'integration prepares

**Dans Main.cpp (lignes 45-52) :**
```cpp
// INTEGRATION POINT for DUPONT1:
// audioEngine = std::make_unique<AudioEngine>();
// mainWindow->setAudioEngineCallbacks(
//     [this](int track, float vol) { audioEngine->setVolume(track, vol); },
//     [this](int track, bool mute) { audioEngine->setMute(track, mute); }
// );
```

**Dans MainWindow.h/.cpp :**
- Methode `setAudioEngineCallbacks()` prete
- Connecte automatiquement les callbacks UI -> Backend

**Dans TrackStrip.h/.cpp :**
- `std::function<void(int, float)> onVolumeChanged`
- `std::function<void(int, bool)> onMuteToggled`

### Prochaines etapes (Sprint 2)

1. DUPONT1 cree AudioEngine API
2. Main.cpp instancie AudioEngine
3. Appel setAudioEngineCallbacks() avec lambdas
4. Son fonctionnel sur ajustements UI

## Troubleshooting

### Erreur : JUCE not found

```
CMake Error: add_subdirectory given source "JUCE" which is not an existing directory
```

**Solution :**
```bash
git clone https://github.com/juce-framework/JUCE.git --branch 7.0.12 --depth 1
```

### Erreur de compilation : JuceHeader.h not found

Verifier que JUCE est bien dans le dossier racine du projet :
```bash
ls -la JUCE/modules/
```

### Fenetre ne s'affiche pas

Verifier les logs console pour erreurs JUCE.
Sur macOS, autoriser l'app dans Preferences Systeme > Securite.

## Fichiers sauvegardes (backend DUPONT1)

Les fichiers backend de test ont ete preserves :
- `Source/MainBackendTest.cpp` - Test backend original
- `CMakeLists_backend.txt` - Config backend originale

Pour compiler le test backend :
```bash
cp CMakeLists_backend.txt CMakeLists.txt
cmake --build build
```

## Conformite PRD

✅ Section 2.2 : UI JUCE implementee
✅ Section 6 : Structure Source/UI/ respectee
✅ Separation UI/Audio stricte
✅ Callbacks prepares pour integration
✅ Pas de code audio dans UI

## Contact

Developpe par : DUPONT2 (UI Lead)
Sprint : 1
Date : 17 novembre 2025
Version : 0.1.0-sprint1

---

FIN DU README SPRINT 1 UI
