# FastDAW - Sprint 1 Backend

## Resume

Sprint 1 Backend - Moteur audio minimal en C++ pur (sans JUCE).

**Objectifs atteints:**
- Moteur audio standalone
- 1 piste audio avec oscillateur sinus 440 Hz
- Volume reglable (0.7 par defaut)
- Mute fonctionnel
- Export WAV offline (44.1kHz, 16-bit, stereo)

## Fichiers crees

```
fastdaw/
├── CMakeLists.txt                      # Configuration build
├── Source/
│   ├── main.cpp                        # Point d'entree test
│   └── AudioEngine/
│       ├── AudioEngineCore.h/.cpp      # Moteur principal
│       ├── Track.h/.cpp                # Piste audio
│       ├── SimpleOscillator.h/.cpp     # Generateur sinus
│       └── Exporter.h/.cpp             # Export WAV
└── README_SPRINT1_BACKEND.md           # Ce fichier
```

## Compilation

### Prerequisites
- CMake 3.15+
- Compilateur C++17 (clang, gcc, ou MSVC)

### Build

```bash
cd /Users/studio_m3/moulinsart/projects/fastdaw

# Genere les fichiers de build
cmake -B build -S .

# Compile
cmake --build build

# L'executable est genere: build/fastdaw_test
```

## Execution

### Lancer le test

```bash
cd /Users/studio_m3/moulinsart/projects/fastdaw
./build/fastdaw_test
```

### Sortie attendue

```
=== FastDAW Sprint 1 - Backend Test ===

Configuration:
  Piste 1: Oscillateur sinus 440 Hz
  Volume: 70%
  Mute: NON

Lancement de l'export WAV...
Export en cours...
  50%
  100%
Export termine: output.wav
  Format: 44100 Hz, 2 canaux, 16-bit
  Duree: 3 secondes

SUCCESS: Fichier genere -> output.wav

Pour ecouter:
  afplay output.wav   (macOS)
```

### Fichier genere

**Nom:** `output.wav`
**Emplacement:** Dossier courant (`/Users/studio_m3/moulinsart/projects/fastdaw/`)
**Format:** WAV 44.1kHz, 16-bit, stereo
**Contenu:** Sinus 440 Hz (La), 3 secondes, volume 70%

### Ecouter le fichier

```bash
# macOS
afplay output.wav

# Linux
aplay output.wav

# Windows
start output.wav
```

## Tests

### Test 1: Export normal
```bash
./build/fastdaw_test
# Verifie que output.wav est cree
# Ecoute: doit jouer un La (440 Hz) pendant 3 secondes
```

### Test 2: Modifier le volume
Editer `Source/main.cpp` ligne 13:
```cpp
track.setVolume(0.3f);  // Volume plus faible
```
Recompiler et tester.

### Test 3: Test mute
Editer `Source/main.cpp` ligne 14:
```cpp
track.setMute(true);  // Active mute
```
Recompiler: output.wav doit etre silencieux.

## Architecture technique

### AudioEngineCore
- Moteur audio principal
- Gere le sample rate et buffer size
- Dispatch les blocs audio vers les pistes

### Track
- Piste audio unique
- Contient 1 SimpleOscillator
- Parametres: volume (0.0-1.0), mute (bool)
- Genere audio stereo interleaved

### SimpleOscillator
- Generateur sinus basique
- Frequence: 440 Hz (La)
- Phase continue entre blocs

### Exporter
- Rendu offline deterministe
- Ecrit header WAV manuel (RIFF/WAVE)
- Conversion float32 -> int16
- Progress display pendant l'export

## Prochaines etapes (Sprint 2)

- Multi-pistes (8-12 pistes)
- MIDI routing
- FX chain (insert plugins)
- Master bus
- Support VSTi reel

## Notes techniques

- **Pas de dependances externes** (C++ standard uniquement)
- **Deterministe** (meme input = meme output WAV)
- **Portable** (compile sur macOS, Linux, Windows)
- **Memoire safe** (pas de leaks dans le rendering)

---

**Auteur:** DUPONT1
**Date:** 2025-11-17
**Sprint:** 1 - Backend minimal
**Statut:** COMPLET
