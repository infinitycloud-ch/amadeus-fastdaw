# FastDAW - Sprint 3 Backend

## Resume

Sprint 3 Backend - Callback MIDI pour notifier l'UI des NoteOn/NoteOff.

**Objectifs atteints:**
- Callback `onMidiEvent` exposé dans Track
- Méthode `processMidi()` pour parser les événements MIDI
- Pas de modification de la logique audio existante
- Signature `process()` inchangée

## Fichiers modifiés

```
fastdaw/Source/
├── Track.h       # Ajout processMidi() + callback onMidiEvent
└── Track.cpp     # Implémentation processMidi()
```

## API Track (nouvelles fonctionnalités)

### Callback MIDI

```cpp
namespace FastDAW {

class Track {
public:
    // Sprint 3: Callback MIDI vers UI
    // Paramètres:
    //   - note: 0-127 (MIDI note number)
    //   - velocity: 0.0-1.0 (normalisé)
    //   - isNoteOn: true pour NoteOn, false pour NoteOff
    std::function<void(int note, float velocity, bool isNoteOn)> onMidiEvent;

    // Sprint 3: Parse les événements MIDI et notifie l'UI
    void processMidi(const juce::MidiBuffer& midiMessages);
};

}
```

### Méthode processMidi()

**Signature** :
```cpp
void Track::processMidi(const juce::MidiBuffer& midiMessages);
```

**Comportement** :
1. Vérifie si `onMidiEvent` est défini
2. Parcourt tous les messages MIDI du buffer
3. Détecte NoteOn (0x90) et NoteOff (0x80)
4. Appelle `onMidiEvent(note, velocity, isNoteOn)` pour chaque événement

**Note** : Si `onMidiEvent` est nullptr, la méthode retourne immédiatement (pas d'overhead).

## Exemple d'utilisation

### Configuration du callback (UI side)

```cpp
#include "Track.h"

// Créer track
FastDAW::Track track;

// Configurer le callback MIDI
track.onMidiEvent = [](int note, float velocity, bool isNoteOn) {
    if (isNoteOn) {
        std::cout << "NoteOn: note=" << note
                  << " velocity=" << velocity << std::endl;
        // Ajouter note au piano roll UI
    } else {
        std::cout << "NoteOff: note=" << note << std::endl;
        // Retirer note du piano roll UI
    }
};
```

### Appel dans la boucle audio

```cpp
// Dans le callback audio (ou main loop)
void audioCallback(juce::MidiBuffer& midiBuffer, float* audioBuffer, int numSamples) {
    // 1. Parser MIDI et notifier UI
    track.processMidi(midiBuffer);

    // 2. Générer audio (inchangé)
    track.process(audioBuffer, numSamples);
}
```

### Exemple complet (main.cpp ou AudioEngine)

```cpp
#include <JuceHeader.h>
#include "Track.h"
#include "AudioEngine/SimpleOscillator.h"

class AudioEngineTest {
public:
    AudioEngineTest() {
        // Initialise oscillateur
        oscillator.prepare(48000.0);
        oscillator.setFrequency(440.0);

        // Connecte oscillateur à track
        track.connect(&oscillator);
        track.setVolume(0.7f);

        // Configure callback MIDI
        track.onMidiEvent = [this](int note, float velocity, bool isNoteOn) {
            handleMidiEvent(note, velocity, isNoteOn);
        };
    }

    void processAudio(juce::MidiBuffer& midi, float* audio, int numSamples) {
        // Parse MIDI
        track.processMidi(midi);

        // Génère audio
        track.process(audio, numSamples);
    }

private:
    void handleMidiEvent(int note, float velocity, bool isNoteOn) {
        if (isNoteOn) {
            // Notifier UI: nouvelle note
            // Ex: pianoRollComponent->addNote(note, velocity);
        } else {
            // Notifier UI: note terminée
            // Ex: pianoRollComponent->removeNote(note);
        }
    }

    FastDAW::SimpleOscillator oscillator;
    FastDAW::Track track;
};
```

## Intégration UI (DUPONT2)

### Connexion callback dans MainWindow

```cpp
// Dans MainWindow.cpp (DUPONT2)
class MainWindow {
public:
    void setupAudioEngine() {
        // Obtenir référence à Track
        auto& track = audioEngine->getTrack(0);

        // Connecter callback vers PianoRoll
        track.onMidiEvent = [this](int note, float velocity, bool isNoteOn) {
            // Thread-safe dispatch vers UI thread si nécessaire
            juce::MessageManager::callAsync([this, note, velocity, isNoteOn]() {
                pianoRollComponent->handleMidiEvent(note, velocity, isNoteOn);
            });
        };
    }

private:
    std::unique_ptr<PianoRollComponent> pianoRollComponent;
    std::unique_ptr<AudioEngine> audioEngine;
};
```

### Réception dans PianoRollComponent

```cpp
// Dans PianoRollComponent.cpp (DUPONT2)
class PianoRollComponent : public juce::Component {
public:
    void handleMidiEvent(int note, float velocity, bool isNoteOn) {
        if (isNoteOn) {
            activeNotes.push_back({note, velocity, juce::Time::getMillisecondCounter()});
        } else {
            // Retirer note de activeNotes
            activeNotes.erase(
                std::remove_if(activeNotes.begin(), activeNotes.end(),
                    [note](const auto& n) { return n.note == note; }),
                activeNotes.end()
            );
        }
        repaint();
    }

private:
    struct NoteInfo {
        int note;
        float velocity;
        int64_t timestamp;
    };
    std::vector<NoteInfo> activeNotes;
};
```

## Spécifications techniques

### Format MIDI

- **Note number** : 0-127
  - 60 = C4 (Do central)
  - 69 = A4 (La 440 Hz)
- **Velocity** : 0.0-1.0 (normalisé par JUCE)
  - 0.0 = silence
  - 1.0 = maximum
- **NoteOn** : `message.isNoteOn()` retourne true
- **NoteOff** : `message.isNoteOff()` retourne true

### Thread safety

⚠️ **Attention** : `processMidi()` est appelée dans le thread audio.

Si `onMidiEvent` met à jour l'UI, utiliser `juce::MessageManager::callAsync()` pour dispatcher vers le UI thread :

```cpp
track.onMidiEvent = [this](int note, float velocity, bool isNoteOn) {
    juce::MessageManager::callAsync([=]() {
        // Code UI ici (thread-safe)
        updatePianoRoll(note, velocity, isNoteOn);
    });
};
```

### Performance

- **Pas d'allocation** : `processMidi()` n'alloue pas de mémoire
- **Callback nullable** : si `onMidiEvent` est nullptr, retour immédiat
- **Overhead minimal** : simple parcours du MidiBuffer

## Workflow complet Sprint 3

```
MIDI Input Device
       ↓
   MidiBuffer
       ↓
Track::processMidi()  →  Parse NoteOn/NoteOff
       ↓
   onMidiEvent(note, velocity, isNoteOn)
       ↓
MessageManager::callAsync()  →  Dispatch UI thread
       ↓
PianoRollComponent::handleMidiEvent()
       ↓
   Update activeNotes[]
       ↓
   repaint()  →  Affichage visuel
```

## Tests

### Test 1 : Callback appelé correctement

```cpp
bool noteOnReceived = false;
track.onMidiEvent = [&](int note, float velocity, bool isNoteOn) {
    if (isNoteOn && note == 60 && velocity > 0.0f) {
        noteOnReceived = true;
    }
};

// Créer MidiBuffer avec NoteOn C4
juce::MidiBuffer midi;
midi.addEvent(juce::MidiMessage::noteOn(1, 60, 0.8f), 0);

track.processMidi(midi);

assert(noteOnReceived == true);
```

### Test 2 : Callback nullptr safe

```cpp
track.onMidiEvent = nullptr;

juce::MidiBuffer midi;
midi.addEvent(juce::MidiMessage::noteOn(1, 60, 0.8f), 0);

// Ne doit pas crash
track.processMidi(midi);  // OK
```

### Test 3 : NoteOff détecté

```cpp
bool noteOffReceived = false;
track.onMidiEvent = [&](int note, float velocity, bool isNoteOn) {
    if (!isNoteOn && note == 60) {
        noteOffReceived = true;
    }
};

juce::MidiBuffer midi;
midi.addEvent(juce::MidiMessage::noteOff(1, 60, 0.5f), 0);

track.processMidi(midi);

assert(noteOffReceived == true);
```

## Modifications apportées

### Track.h

```cpp
// Ajout includes
#include <functional>
#include <juce_audio_basics/juce_audio_basics.h>

// Ajout méthode
void processMidi(const juce::MidiBuffer& midiMessages);

// Ajout callback public
std::function<void(int note, float velocity, bool isNoteOn)> onMidiEvent;
```

### Track.cpp

```cpp
void Track::processMidi(const juce::MidiBuffer& midiMessages) {
    if (!onMidiEvent) {
        return;
    }

    for (const auto metadata : midiMessages) {
        auto message = metadata.getMessage();

        if (message.isNoteOn()) {
            int note = message.getNoteNumber();
            float velocity = message.getFloatVelocity();
            onMidiEvent(note, velocity, true);
        }
        else if (message.isNoteOff()) {
            int note = message.getNoteNumber();
            float velocity = message.getFloatVelocity();
            onMidiEvent(note, velocity, false);
        }
    }
}
```

## Prochaines étapes (Sprint 4+)

- Polyphonie dans SimpleOscillator (répondre aux NoteOn/NoteOff)
- Multi-pistes avec routing MIDI
- Piano roll éditable (UI)
- Enregistrement MIDI
- Quantization

## Notes

- **Aucun changement audio** : `process()` reste inchangé
- **Signature stable** : `process(float*, int)` non modifiée
- **Backward compatible** : si on n'utilise pas `processMidi()`, tout fonctionne comme avant
- **MVP Sprint 3** : affichage visuel uniquement, pas d'édition

---

**Auteur:** DUPONT1
**Date:** 2025-11-17
**Sprint:** 3 - Callback MIDI
**Statut:** COMPLET
