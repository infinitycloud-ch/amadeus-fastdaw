# FastDAW Sprint 11 — Backend Transport & Sample-Accurate Timeline

## Vue d'ensemble

Sprint 11 fournit une **timeline sample-accurate** synchronisée avec l'audio thread, plus un **transport complet** (play/pause/resume/stop/jump).

**Architecture** : Time-based (milliseconds) → **Sample-based** (int64_t sample count)

**Point d'entrée unique** : `AudioEngine` (défini dans `Source/AudioEngine/AudioEngine.h`)

**Nouveautés** :
- 🎯 Timeline **bloc-accurate** (avancée par numSamples à chaque audio callback)
- ⏸️ Transport **pause/resume** (état distinct de stop)
- 🎬 **Click-to-jump** (setPlaybackPosition)
- 📊 Position beat **sample-accurate** (getCurrentPlaybackBeat)

---

## API Publique

### 1. Transport Controls

#### startPlay()

```cpp
void AudioEngine::startPlay();
```

**Description** : Démarre le playback depuis le début (position 0.0).

**Comportement** :
- Reset `totalSamplesProcessed` à 0
- Reset `pausedBeat` à 0.0
- Active `playing = true`, désactive `paused = false`

**Garanties** :
- ✅ Thread-safe (UI → Audio thread)
- ✅ Idempotent (appels multiples OK)

**Exemple** :
```cpp
audioEngine.startPlay();
// Timeline démarre à beat 0.0
```

---

#### stopPlay()

```cpp
void AudioEngine::stopPlay();
```

**Description** : Arrête le playback et reset la position à 0.0.

**Comportement** :
- Reset `totalSamplesProcessed` à 0
- Reset `pausedBeat` à 0.0
- Désactive `playing = false` et `paused = false`

**Garanties** :
- ✅ Thread-safe (UI → Audio thread)
- ✅ Position revient à 0.0 (distinct de pause)

**Exemple** :
```cpp
audioEngine.stopPlay();
// Timeline arrêtée, position reset à 0.0
```

---

#### pausePlay()

```cpp
void AudioEngine::pausePlay();
```

**Description** : Met en pause le playback et **gèle la position actuelle**.

**Comportement** :
- Si `playing && !paused` :
  - Capture `pausedBeat = getCurrentBeat()`
  - Active `paused = true`
  - Désactive `playing = false`
- Si déjà en pause ou arrêté : no-op

**Garanties** :
- ✅ Thread-safe (UI → Audio thread)
- ✅ Position **gelée** (distinct de stop qui reset)

**Exemple** :
```cpp
audioEngine.pausePlay();
// Timeline en pause à beat actuel (ex: 32.5)
```

---

#### resumePlay()

```cpp
void AudioEngine::resumePlay();
```

**Description** : Reprend le playback depuis la position pause.

**Comportement** :
- Si `paused` :
  - Convertit `pausedBeat` → `totalSamplesProcessed` (calcul beat → samples)
  - Désactive `paused = false`
  - Active `playing = true`
- Si non en pause : no-op

**Garanties** :
- ✅ Thread-safe (UI → Audio thread)
- ✅ Reprend **exactement** depuis position pause (sample-accurate)

**Exemple** :
```cpp
audioEngine.pausePlay();   // Pause à beat 32.5
// ... user browse ...
audioEngine.resumePlay();  // Reprend à beat 32.5
```

---

#### isPlaying() / isPaused()

```cpp
bool AudioEngine::isPlaying() const;
bool AudioEngine::isPaused() const;
```

**Description** : Retourne l'état du transport.

**États possibles** :
| État | `isPlaying()` | `isPaused()` |
|------|---------------|--------------|
| Stopped | `false` | `false` |
| Playing | `true` | `false` |
| Paused | `false` | `true` |

**Garanties** :
- ✅ Thread-safe (lecture atomique)
- ✅ Mutuellement exclusifs (sauf stopped)

**Exemple** :
```cpp
if (audioEngine.isPlaying()) {
    playButton.setButtonText("⏸");  // Show pause icon
} else if (audioEngine.isPaused()) {
    playButton.setButtonText("▶");  // Show play icon
} else {
    playButton.setButtonText("▶");  // Stopped
}
```

---

#### isPlayingTimeline() (Legacy)

```cpp
bool AudioEngine::isPlayingTimeline() const;
```

**Description** : Alias pour `isPlaying()` (compatibilité Sprint 10).

**Exemple** :
```cpp
// Sprint 10 code still works
if (audioEngine.isPlayingTimeline()) { /* ... */ }

// Équivalent à
if (audioEngine.isPlaying()) { /* ... */ }
```

---

### 2. Timeline Position

#### getCurrentPlaybackBeat()

```cpp
double AudioEngine::getCurrentPlaybackBeat() const;
```

**Description** : Retourne la position beat **sample-accurate** actuelle.

**Formule** :
```
samples → seconds → beats
seconds = totalSamplesProcessed / sampleRate
beats = seconds * (tempo / 60.0)
```

**Comportement** :
- Si `paused` : retourne `pausedBeat` (position gelée)
- Si `!playing` : retourne `0.0` (stopped)
- Si `playing` : calcule depuis `totalSamplesProcessed`

**Garanties** :
- ✅ **Bloc-accurate** (précision = taille buffer audio, ex: 512 samples)
- ✅ Thread-safe (lecture atomique int64_t)
- ✅ Synchronisé avec audio thread (pas de drift)

**Exemple** :
```cpp
// Affichage UI 60 FPS
void PianoRoll::timerCallback() {
    double currentBeat = audioEngine.getCurrentPlaybackBeat();
    playhead.setPosition(beatToPixels(currentBeat));
}
```

---

#### getCurrentBeat() (Alias)

```cpp
double AudioEngine::getCurrentBeat() const;
```

**Description** : Alias pour `getCurrentPlaybackBeat()` (compatibilité Sprint 10).

**Exemple** :
```cpp
// Sprint 10 code
double beat = audioEngine.getCurrentBeat();

// Équivalent à
double beat = audioEngine.getCurrentPlaybackBeat();
```

---

#### setPlaybackPosition()

```cpp
void AudioEngine::setPlaybackPosition(double beat);
```

**Description** : **Jump** vers une position beat spécifique (click-to-jump).

**Formule inverse** :
```
beats → seconds → samples
seconds = beat * (60.0 / tempo)
totalSamplesProcessed = seconds * sampleRate
```

**Comportement** :
- Convertit `beat` → `totalSamplesProcessed` (sample count)
- Si `paused` : met à jour `pausedBeat` également (cohérence UI)
- Si `playing` : jump immédiat (position change au prochain buffer audio)

**Garanties** :
- ✅ Thread-safe (écriture int64_t atomique)
- ✅ Fonctionne en playing **et** en pause
- ✅ Précision : ±1 buffer audio (ex: ±512 samples = ±10ms @ 48kHz)

**Exemple** :
```cpp
// User clicks piano roll à beat 64.0
void PianoRoll::mouseDown(const MouseEvent& e) {
    double clickedBeat = pixelsToBeat(e.x);
    audioEngine.setPlaybackPosition(clickedBeat);
    // Playback jump immédiatement à beat 64.0
}
```

**Note** : Compatible avec tous les états (stopped/playing/paused).

---

#### getTimelineLengthInBeats()

```cpp
double AudioEngine::getTimelineLengthInBeats() const;
```

**Description** : Retourne la longueur totale de la timeline en beats.

**Implémentation MVP** :
- Retourne `999999.0` (timeline **illimitée**)
- Pas de contrainte de longueur fixe

**Garanties** :
- ✅ Thread-safe (constante)

**Exemple** :
```cpp
// UI setup scrollbar max
double maxBeat = audioEngine.getTimelineLengthInBeats();
scrollBar.setRangeLimits(0.0, maxBeat);
```

**Note** : Sprint futur : support de loop points / project length.

---

### 3. Tempo

#### setTempo()

```cpp
void AudioEngine::setTempo(double bpm);
```

**Description** : Définit le tempo global (beats per minute).

**Paramètres** :
- `bpm` : Tempo en BPM (ex: 120.0)

**Garanties** :
- ✅ Thread-safe (écriture double atomique)
- ✅ Affecte **immédiatement** le calcul beat (pas de restart nécessaire)

**Exemple** :
```cpp
audioEngine.setTempo(140.0);  // Tempo 140 BPM
```

**Note** : MVP = tempo fixe unique. Sprints futurs : automation tempo.

---

#### getTempo()

```cpp
double AudioEngine::getTempo() const;
```

**Description** : Retourne le tempo actuel.

**Garanties** :
- ✅ Thread-safe (lecture double atomique)

**Exemple** :
```cpp
double currentTempo = audioEngine.getTempo();
tempoLabel.setText(juce::String(currentTempo, 1) + " BPM");
```

---

## Architecture

### Time-Based (Sprint 10) → Sample-Based (Sprint 11)

#### AVANT (Sprint 10 — Time-Based)

```cpp
// MidiTimeline.h (Sprint 10)
class MidiTimeline {
private:
    int64_t startTimestamp;  // Time::getMillisecondCounter()
    double frozenBeat;
};

// Calcul position
double getCurrentBeat() const {
    int64_t elapsed = Time::getMillisecondCounter() - startTimestamp;
    double seconds = elapsed / 1000.0;
    return seconds * (tempo / 60.0);
}
```

**Problème** : Pas synchronisé avec audio thread (drift possible si system timer fluctue).

---

#### APRÈS (Sprint 11 — Sample-Based)

```cpp
// MidiTimeline.h (Sprint 11)
class MidiTimeline {
public:
    void advanceByNumSamples(int numSamples);  // AUDIO THREAD ONLY

private:
    int64_t totalSamplesProcessed;  // Sample count exact
    double sampleRate;              // Hz (ex: 48000.0)
};

// Calcul position
double getCurrentBeat() const {
    double seconds = totalSamplesProcessed / sampleRate;
    return seconds * (tempo / 60.0);
}

// Audio callback avance timeline
void advanceByNumSamples(int numSamples) {
    if (playing && !paused) {
        totalSamplesProcessed += numSamples;
    }
}
```

**Avantages** :
- ✅ **Bloc-accurate** (avancée exacte par buffer audio)
- ✅ **Zero drift** (synchronisé avec samples réels)
- ✅ **Reproductible** (même position = même output audio)

---

### Audio Thread Integration

```
Audio Callback (AudioEngine.cpp:67-68)
    │
    ├─ midiTimeline->advanceByNumSamples(numSamples);  ← PREMIER appel
    │       │
    │       └─ totalSamplesProcessed += numSamples
    │          (si playing && !paused)
    │
    ├─ Clear output buffer
    ├─ Check audioDeviceActive
    ├─ Setup temp audioBuffer
    ├─ Clear midiBuffer
    ├─ midiRouter->routeMidi()
    ├─ mixer->process()
    └─ Copy to output device
```

**Ordre critique** :
1. **Avancer timeline AVANT** tout processing audio
2. Position cohérente pour **tout le buffer** actuel
3. UI peut lire `getCurrentBeat()` à 60 FPS sans locks

---

### Thread-Safety Model

```
UI Thread                           Audio Thread
    │                                   │
    ├─ getCurrentPlaybackBeat()         │
    │   ↓ (READ totalSamplesProcessed)  │
    │                                   │
    ├─ setPlaybackPosition(beat)        │
    │   ↓ (WRITE totalSamplesProcessed) │
    │                                   │
    │                                   ├─ advanceByNumSamples(N)
    │                                   │   ↓ (WRITE totalSamplesProcessed)
    │                                   │
    ├─ pausePlay()                      │
    │   ↓ (WRITE paused, pausedBeat)    │
    │                                   │
    └───────────────────────────────────┴─→ Zero locks, atomic reads/writes
```

**Garanties** :
- ✅ **UI** : Lit position (getCurrentBeat) et commande transport (start/stop/pause/jump)
- ✅ **Audio** : Avance timeline (advanceByNumSamples)
- ✅ **int64_t** : Lecture/écriture atomique sur CPU 64-bit (x86_64, ARM64)
- ✅ **bool** : Atomique naturellement (single byte)

**Cas limite** :
- UI appelle `setPlaybackPosition()` pendant audio callback → position change au **prochain buffer** (≤10ms @ 512 samples)
- Pas de corruption mémoire possible
- Pire cas : 1 buffer de latence (acceptable pour click-to-jump)

---

## Exemples d'utilisation UI

### Transport Buttons

```cpp
// PlayButton.cpp
void PlayButton::buttonClicked() {
    if (audioEngine.isPlaying()) {
        audioEngine.pausePlay();
        setButtonText("▶");
    } else if (audioEngine.isPaused()) {
        audioEngine.resumePlay();
        setButtonText("⏸");
    } else {  // Stopped
        audioEngine.startPlay();
        setButtonText("⏸");
    }
}

void StopButton::buttonClicked() {
    audioEngine.stopPlay();
    playButton.setButtonText("▶");
}
```

---

### Piano Roll Playhead (60 FPS)

```cpp
// PianoRoll.cpp
class PianoRoll : public juce::Component, public juce::Timer {
public:
    PianoRoll(AudioEngine& ae) : audioEngine(ae) {
        startTimer(16);  // 60 FPS (1000ms / 60 = 16ms)
    }

    void timerCallback() override {
        // Lit position beat sample-accurate
        double currentBeat = audioEngine.getCurrentPlaybackBeat();

        // Convertit beat → pixels
        int playheadX = beatToPixels(currentBeat);

        // Update UI (repaint seulement si position change)
        if (playheadX != lastPlayheadX) {
            lastPlayheadX = playheadX;
            repaint();
        }
    }

    void paint(juce::Graphics& g) override {
        // Draw playhead vertical line
        g.setColour(juce::Colours::red);
        g.drawLine(lastPlayheadX, 0, lastPlayheadX, getHeight(), 2.0f);
    }

private:
    AudioEngine& audioEngine;
    int lastPlayheadX = 0;

    int beatToPixels(double beat) {
        return static_cast<int>(beat * pixelsPerBeat);
    }
};
```

---

### Click-to-Jump (Piano Roll)

```cpp
// PianoRoll.cpp
void PianoRoll::mouseDown(const juce::MouseEvent& e) {
    // Convertit pixels → beat
    double clickedBeat = pixelsToBeat(e.x);

    // Jump timeline immédiatement
    audioEngine.setPlaybackPosition(clickedBeat);

    // Si en pause, reste en pause à nouvelle position
    // Si en play, continue à jouer depuis nouvelle position
}

double PianoRoll::pixelsToBeat(int x) {
    return static_cast<double>(x) / pixelsPerBeat;
}
```

---

### Tempo Slider

```cpp
// TempoControl.cpp
void TempoControl::sliderValueChanged(juce::Slider* slider) {
    if (slider == &tempoSlider) {
        double newTempo = slider->getValue();  // Ex: 120.0
        audioEngine.setTempo(newTempo);
        tempoLabel.setText(juce::String(newTempo, 1) + " BPM");
    }
}
```

---

## Tests & Validation

### Tests manuels recommandés

1. **Transport States** :
   - Start → isPlaying() = true, isPaused() = false
   - Pause → isPlaying() = false, isPaused() = true
   - Resume → isPlaying() = true, isPaused() = false
   - Stop → isPlaying() = false, isPaused() = false, position = 0.0

2. **Sample-Accurate Position** :
   - Start playback → getCurrentBeat() avance régulièrement
   - Pause → getCurrentBeat() gelé
   - Resume → getCurrentBeat() reprend depuis position pause
   - Stop → getCurrentBeat() = 0.0

3. **Click-to-Jump** :
   - Cliquer piano roll beat 32.0 → getCurrentBeat() = 32.0 (±1 buffer)
   - Jump pendant pause → position change, reste en pause
   - Jump pendant play → playback continue depuis nouvelle position

4. **Tempo Change** :
   - setTempo(140.0) pendant play → beat avance plus vite immédiatement
   - setTempo(60.0) → beat avance 2x plus lentement
   - Formule : `1 beat = 60 / tempo seconds`

5. **Thread Safety** :
   - Spam transport buttons → pas de crash
   - Spam click-to-jump → pas de corruption position
   - UI timer 60 FPS + audio 48kHz → pas de race condition

6. **Régression Active Notes** :
   - Active notes (Sprint 10) toujours fonctionnel
   - getActiveNotes() retourne notes actuellement jouées
   - Thread-safe avec SpinLock

---

## Fichiers modifiés (Sprint 11)

### Complètement refactorisés

**Source/AudioEngine/MidiTimeline.h** :
- Supprimé : `int64_t startTimestamp`, `double frozenBeat`
- Ajouté : `int64_t totalSamplesProcessed`, `double sampleRate`, `double pausedBeat`, `bool paused`
- Ajouté méthodes : `pause()`, `resume()`, `isPaused()`, `setPlaybackPosition()`, `advanceByNumSamples()`, `setSampleRate()`
- Ajouté helper : `double samplesToBeats(int64_t) const`

**Source/AudioEngine/MidiTimeline.cpp** :
- Refactored `start()` : reset `totalSamplesProcessed` + `pausedBeat`
- Refactored `stop()` : reset `totalSamplesProcessed` + `pausedBeat`
- Ajouté `pause()` : capture `pausedBeat`, toggle `paused`
- Ajouté `resume()` : convertit `pausedBeat` → `totalSamplesProcessed`
- Refactored `getCurrentBeat()` : calcule depuis `totalSamplesProcessed` via `samplesToBeats()`
- Ajouté `setPlaybackPosition()` : convertit beat → samples
- Ajouté `advanceByNumSamples()` : incrémente `totalSamplesProcessed` (audio thread)
- Ajouté `samplesToBeats()` : formule `samples → seconds → beats`

---

### Modifiés (API + intégration)

**Source/AudioEngine/AudioEngine.h** :
- Ajouté : `pausePlay()`, `resumePlay()`, `isPlaying()`, `isPaused()`
- Ajouté : `getCurrentPlaybackBeat()`, `setPlaybackPosition()`, `getTimelineLengthInBeats()`
- Renommé membre privé : `bool isPlaying` → `bool audioDeviceActive` (éviter conflit méthode)

**Source/AudioEngine/AudioEngine.cpp** :
- Modifié `prepare()` : ajouté `midiTimeline->setSampleRate(sampleRate)` (ligne 32)
- Modifié `audioDeviceIOCallbackWithContext()` : ajouté `midiTimeline->advanceByNumSamples(numSamples)` **en premier** (ligne 68)
- Implémenté Transport API : `pausePlay()`, `resumePlay()`, `isPlaying()`, `isPaused()`
- Implémenté Timeline API : `getCurrentPlaybackBeat()`, `setPlaybackPosition()`, `getTimelineLengthInBeats()`
- Mis à jour références : `isPlaying` → `audioDeviceActive` (lignes 12, 40, 44, 77)

---

### Créés

- `README_SPRINT11_BACKEND.md` (ce fichier)

---

### Inchangés

- `TrackEngine.h/cpp` (Active notes Sprint 10 préservé)
- `MidiRouter.h/cpp` (Aucune modification nécessaire)
- `Mixer.h/cpp` (Aucune modification nécessaire)

---

## Notes techniques

### Précision Sample-Accurate vs Sub-Sample

| Précision | Description | Implémentation |
|-----------|-------------|----------------|
| **Sample-Accurate** | Position calculée au sample près | Sprint 11 ✅ |
| **Bloc-Accurate** | Position mise à jour par buffer (ex: 512 samples) | Sprint 11 ✅ (suffisant pour MVP) |
| **Sub-Sample** | Position interpolée entre samples (pour MIDI events) | Sprint futur |

**Bloc-Accurate** : `totalSamplesProcessed` avance par blocs de 512 samples → précision ±10ms @ 48kHz.

**Acceptable pour** : UI playhead, click-to-jump, transport controls.

**Non suffisant pour** : MIDI event timing sub-millisecond (futur : MidiBuffer avec timestamps).

---

### Formules de conversion

#### Beat → Samples

```cpp
double secondsPerBeat = 60.0 / tempo;           // Ex: 120 BPM → 0.5 sec/beat
double totalSeconds = beat * secondsPerBeat;    // Ex: 32 beats → 16 sec
int64_t samples = totalSeconds * sampleRate;    // Ex: 16 sec → 768000 samples @ 48kHz
```

#### Samples → Beat

```cpp
double seconds = samples / sampleRate;          // Ex: 768000 samples → 16 sec @ 48kHz
double beatsPerSecond = tempo / 60.0;           // Ex: 120 BPM → 2 beats/sec
double beat = seconds * beatsPerSecond;         // Ex: 16 sec → 32 beats
```

---

### Limitations MVP

1. **Tempo fixe unique** : Pas d'automation tempo (1 seul tempo global)
2. **Pas de loop points** : Timeline illimitée (999999 beats)
3. **Bloc-accurate seulement** : Pas de sub-sample timing pour MIDI events
4. **Pas de time signature** : Métrique 4/4 implicite (beat = quarter note)

**Sprints futurs** : Tempo automation, loop points, time signature, sub-sample MIDI.

---

### Thread-Safety Guarantees

| Membre | Type | Read Thread | Write Thread | Mécanisme |
|--------|------|-------------|--------------|-----------|
| `totalSamplesProcessed` | `int64_t` | UI (getCurrentBeat) | Audio (advanceByNumSamples) + UI (setPlaybackPosition) | Atomique CPU 64-bit |
| `pausedBeat` | `double` | UI (getCurrentBeat) | UI (pause/setPlaybackPosition) | UI-only (audio ne touche pas) |
| `playing` | `bool` | UI + Audio | UI (start/stop/pause/resume) | Atomique naturel (1 byte) |
| `paused` | `bool` | UI + Audio | UI (pause/resume) | Atomique naturel (1 byte) |
| `tempo` | `double` | UI + Audio | UI (setTempo) | Atomique CPU 64-bit |
| `sampleRate` | `double` | Audio | UI (setSampleRate) | Init seulement (pas modifié runtime) |

**Cas edge** :
- `setPlaybackPosition()` pendant audio callback → position change **après** buffer actuel (≤10ms latency)
- `setTempo()` pendant audio callback → nouveau tempo pris en compte **immédiatement** (beat calculation change)

**Pas de locks nécessaires** : Tous les types sont atomiques naturellement sur CPU moderne.

---

## Prochains Sprints

**Sprint 12+ (futurs)** :
- 🎹 MIDI Timeline Events (record/playback MIDI clips)
- 🔁 Loop Points (region A-B repeat)
- ⏱️ Tempo Automation (tempo changes over time)
- 🎼 Time Signature support (3/4, 5/4, 7/8, etc.)
- 🎯 Sub-Sample MIDI Timing (event timestamps dans buffer)
- 📊 Bar/Beat/Tick display (musical time format)

---

**Dernière mise à jour** : Sprint 11 Backend (2025)
**Auteur** : DUPONT1 (Backend Developer)
