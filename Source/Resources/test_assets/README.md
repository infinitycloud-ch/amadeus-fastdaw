# Test Assets - FastDAW Sprint 1

Ce dossier contient les fixtures audio pour les tests QA.

## Fichiers requis

### 1. sine_440hz_1sec.wav
- Format: WAV PCM 16-bit
- Sample rate: 44100 Hz
- Canaux: 2 (stéréo)
- Durée: 1.0 seconde
- Contenu: Onde sinusoïdale pure 440 Hz (La)

### 2. silence_1sec.wav
- Format: WAV PCM 16-bit
- Sample rate: 44100 Hz
- Canaux: 2 (stéréo)
- Durée: 1.0 seconde
- Contenu: Silence complet (tous samples = 0)

### 3. white_noise_500ms.wav
- Format: WAV PCM 16-bit
- Sample rate: 44100 Hz
- Canaux: 2 (stéréo)
- Durée: 0.5 seconde
- Contenu: Bruit blanc (amplitude ±0.5)

## Génération

Ces fichiers peuvent être générés avec:
- Audacity (Generate > Tone / Silence / Noise)
- Python + scipy.io.wavfile
- SimpleOscillator + Exporter (une fois implémenté)

## Usage

Ces fichiers sont utilisés par TestIntegration.cpp pour:
- Validation du chargement de fichiers audio
- Comparaison avec exports générés
- Tests de lecture multi-formats
