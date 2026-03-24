# FastDAW - Sprint 2 Backend

## Resume

Sprint 2 Backend - Track et Exporter avec injection de dependances.

**Objectifs atteints:**
- Track avec injection d'oscillateur via `connect()`
- Volume et mute fonctionnels
- Exporter WAV mono 48kHz 16-bit PCM
- Separation claire backend/UI

## Fichiers crees

```
fastdaw/Source/
├── Track.h                   # Interface Track
├── Track.cpp                 # Implementation Track
├── Exporter.h                # Interface Exporter
└── Exporter.cpp              # Implementation Exporter
```

## API Track

### Interface

```cpp
namespace FastDAW {

class Track {
public:
    Track();
    ~Track();

    // Connecte un oscillateur a cette piste
    void connect(SimpleOscillator* oscillator);

    // Traite un bloc audio mono
    void process(float* buffer, int numSamples);

    // Controles
    void setVolume(float volume);  // 0.0 a 1.0
    void setMute(bool mute);

    // Accesseurs
    float getVolume() const;
    bool isMuted() const;
};

}
```

### Exemple d'utilisation

```cpp
#include "Track.h"
#include "AudioEngine/SimpleOscillator.h"

// Cree oscillateur
FastDAW::SimpleOscillator osc;
osc.prepare(48000.0);
osc.setFrequency(440.0);  // La 440 Hz

// Cree track
FastDAW::Track track;
track.connect(&osc);
track.setVolume(0.7f);
track.setMute(false);

// Genere audio
float buffer[512];
track.process(buffer, 512);
```

### Comportement

- **Sans oscillateur connecte** : genere silence
- **Mute actif** : genere silence
- **Normal** : oscillateur → volume → buffer mono

## API Exporter

### Interface

```cpp
namespace FastDAW {

class Exporter {
public:
    Exporter();
    ~Exporter();

    // Exporte un buffer vers WAV
    bool exportWav(const float* buffer, int numSamples, const std::string& path);

    // Constantes
    static constexpr int SAMPLE_RATE = 48000;
    static constexpr int BITS_PER_SAMPLE = 16;
    static constexpr int NUM_CHANNELS = 1;  // Mono
};

}
```

### Exemple d'utilisation

```cpp
#include "Exporter.h"

// Genere buffer audio (48kHz)
const int duration = 3;  // secondes
const int numSamples = 48000 * duration;
float* buffer = new float[numSamples];

// ... remplir buffer avec audio ...

// Exporte
FastDAW::Exporter exporter;
bool success = exporter.exportWav(buffer, numSamples, "output.wav");

delete[] buffer;
```

### Format WAV

- **Sample rate** : 48 000 Hz (48kHz)
- **Channels** : 1 (mono)
- **Bit depth** : 16-bit PCM
- **Conversion** : float [-1.0, 1.0] → int16_t [-32768, 32767]

## Exemple complet

```cpp
#include "Track.h"
#include "Exporter.h"
#include "AudioEngine/SimpleOscillator.h"

int main() {
    const int sampleRate = 48000;
    const int duration = 3;  // 3 secondes
    const int bufferSize = 512;
    const int totalSamples = sampleRate * duration;

    // Cree oscillateur
    FastDAW::SimpleOscillator osc;
    osc.prepare(sampleRate);
    osc.setFrequency(440.0);

    // Cree track
    FastDAW::Track track;
    track.connect(&osc);
    track.setVolume(0.7f);
    track.setMute(false);

    // Genere audio complet
    float* fullBuffer = new float[totalSamples];
    int samplesProcessed = 0;

    while (samplesProcessed < totalSamples) {
        int samplesToProcess = std::min(bufferSize, totalSamples - samplesProcessed);
        track.process(fullBuffer + samplesProcessed, samplesToProcess);
        samplesProcessed += samplesToProcess;
    }

    // Exporte
    FastDAW::Exporter exporter;
    bool success = exporter.exportWav(fullBuffer, totalSamples, "output.wav");

    delete[] fullBuffer;

    return success ? 0 : 1;
}
```

## Integration UI (DUPONT2)

### Callbacks suggeres

L'UI (Main.cpp) pourra appeler le backend via des callbacks :

```cpp
// Dans MainWindow ou MainComponent
void onVolumeChanged(int trackIndex, float volume) {
    // Appel backend
    audioEngine->getTrack(trackIndex).setVolume(volume);
}

void onMuteToggled(int trackIndex, bool mute) {
    // Appel backend
    audioEngine->getTrack(trackIndex).setMute(mute);
}

void onExportRequested(const std::string& path) {
    // Genere buffer depuis audioEngine
    // Exporte via Exporter
}
```

### Point d'integration

`Main.cpp` (DUPONT2) contient un placeholder :

```cpp
// INTEGRATION POINT for DUPONT1:
// When audio engine is ready (future sprint), initialize it here:
//
// audioEngine = std::make_unique<AudioEngine>();
// mainWindow->setAudioEngineCallbacks(...);
```

L'integration complete sera faite dans un prochain sprint.

## Tests

### Test Track

```bash
# Verifier volume
track.setVolume(0.5f);
assert(track.getVolume() == 0.5f);

# Verifier mute
track.setMute(true);
assert(track.isMuted() == true);
```

### Test Exporter

```bash
# Generer buffer test
float buffer[48000];  // 1 seconde a 48kHz
for (int i = 0; i < 48000; ++i) {
    buffer[i] = sin(2.0 * M_PI * 440.0 * i / 48000.0);
}

# Exporter
Exporter exporter;
bool success = exporter.exportWav(buffer, 48000, "test.wav");
assert(success == true);

# Verifier fichier
# file test.wav → doit afficher "WAVE audio, Microsoft PCM, 16 bit, mono 48000 Hz"
```

## Specifications techniques

### Track

- **Injection** : pointeur non-owning (l'oscillateur est gere par le code appelant)
- **Thread-safety** : non thread-safe (utiliser dans un seul thread audio)
- **Allocation** : aucune allocation dans `process()`
- **Volume** : clamp automatique [0.0, 1.0]

### Exporter

- **Format** : RIFF WAVE, PCM non compresse
- **Endianness** : little-endian (standard WAV)
- **Clipping** : clamp automatique [-1.0, 1.0] avant conversion int16
- **Precision** : 32767.0f pour eviter overflow a +1.0

## Architecture

```
SimpleOscillator (AudioEngine/)
       ↓
    connect()
       ↓
     Track  →  process()  →  float buffer (mono)
       ↓
   Exporter  →  exportWav()  →  WAV file (48kHz mono 16-bit)
```

## Prochaines etapes (Sprint 3)

- Multi-pistes (8-12 tracks)
- AudioEngineCore avec gestion multi-tracks
- MIDI routing
- FX chain
- Master bus

## Notes

- **48kHz** : sample rate standard du moteur FastDAW
- **512 samples** : buffer size de reference pour les tests
- **Mono** : export mono pour Sprint 2, stereo prevu Sprint 3+
- **Pas de JUCE** : Track et Exporter sont en C++ pur

---

**Auteur:** DUPONT1
**Date:** 2025-11-17
**Sprint:** 2 - Track + Exporter
**Statut:** COMPLET
