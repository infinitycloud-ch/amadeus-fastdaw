# FastDAW Sprint 13 — Backend Transport API (Validation)

## Status

**Sprint 13 Backend** : ✅ **VALIDÉ**

Toutes les API transport nécessaires pour Sprint 13 UI ont été implémentées dans **Sprint 11** (sample-accurate timeline) et sont compatibles avec **Sprint 12** (Loop Engine).

**Aucune modification backend requise pour Sprint 13.**

---

## API Transport Disponibles

### 1. Transport Controls

```cpp
void AudioEngine::startPlay();
void AudioEngine::stopPlay();
void AudioEngine::pausePlay();
void AudioEngine::resumePlay();
```

**Description** :
- `startPlay()` : Démarre playback depuis début (reset position à 0.0)
- `stopPlay()` : Arrête playback et reset position à 0.0
- `pausePlay()` : Pause playback et gèle position actuelle
- `resumePlay()` : Reprend playback depuis position pause

**Garanties** :
- ✅ Thread-safe (UI → Audio thread)
- ✅ Idempotent (appels multiples OK)
- ✅ Compatible Loop Engine (Sprint 12)

**Exemple UI** :
```cpp
// TransportBar.cpp
void TransportBar::playButtonClicked() {
    if (audioEngine.isPlaying()) {
        audioEngine.pausePlay();
        playButton.setButtonText("Play");
    } else if (audioEngine.isPaused()) {
        audioEngine.resumePlay();
        playButton.setButtonText("Pause");
    } else {
        audioEngine.startPlay();
        playButton.setButtonText("Pause");
    }
}

void TransportBar::stopButtonClicked() {
    audioEngine.stopPlay();
    playButton.setButtonText("Play");
}
```

---

### 2. Transport State

```cpp
bool AudioEngine::isPlaying() const;
bool AudioEngine::isPaused() const;
```

**Description** :
- `isPlaying()` : Retourne vrai si playback actif
- `isPaused()` : Retourne vrai si playback en pause

**États possibles** :
| État | isPlaying() | isPaused() |
|------|-------------|------------|
| Stopped | false | false |
| Playing | true | false |
| Paused | false | true |

**Garanties** :
- ✅ Thread-safe (lecture atomique)
- ✅ Mutuellement exclusifs (sauf stopped)

**Exemple UI** :
```cpp
// TransportBar.cpp - UI update timer
void TransportBar::timerCallback() {
    if (audioEngine.isPlaying()) {
        playButton.setColour(juce::TextButton::buttonColourId,
                             juce::Colours::orange);
    } else if (audioEngine.isPaused()) {
        playButton.setColour(juce::TextButton::buttonColourId,
                             juce::Colours::yellow);
    } else {
        playButton.setColour(juce::TextButton::buttonColourId,
                             juce::Colours::grey);
    }
}
```

---

### 3. Playback Position

```cpp
double AudioEngine::getCurrentPlaybackBeat() const;
double AudioEngine::getCurrentBeat() const;  // Alias
```

**Description** : Retourne position playback actuelle en beats (sample-accurate).

**Formule** :
```
samples → seconds → beats
seconds = totalSamplesProcessed / sampleRate
beats = seconds * (tempo / 60.0)
```

**Garanties** :
- ✅ **Sample-accurate** (synchronisé avec audio thread)
- ✅ **Bloc-accurate** (précision = taille buffer, ex: ±10ms @ 512 samples)
- ✅ Thread-safe (lecture int64_t atomique)
- ✅ Compatible Loop (retourne position dans loop si actif)

**Exemple UI** :
```cpp
// TransportBar.cpp - Affichage position
void TransportBar::timerCallback() {
    double currentBeat = audioEngine.getCurrentPlaybackBeat();

    // Format : "Beat 32.5"
    positionLabel.setText("Beat " + juce::String(currentBeat, 1),
                          juce::dontSendNotification);
}
```

**Exemple Piano Roll** :
```cpp
// PianoRoll.cpp - Playhead animation 60 FPS
void PianoRoll::timerCallback() {
    double currentBeat = audioEngine.getCurrentPlaybackBeat();
    int playheadX = beatToPixels(currentBeat);

    if (playheadX != lastPlayheadX) {
        lastPlayheadX = playheadX;
        repaint();  // Redraw playhead
    }
}
```

---

### 4. Scrubbing (Click-to-Jump)

```cpp
void AudioEngine::setPlaybackPosition(double beat);
```

**Description** : Jump vers une position beat spécifique.

**Formule inverse** :
```
beats → seconds → samples
seconds = beat * (60.0 / tempo)
totalSamplesProcessed = seconds * sampleRate
```

**Comportement** :
- Fonctionne en stopped / playing / paused
- Si paused : met à jour pausedBeat également
- Si playing : jump immédiat (pris en compte au prochain buffer audio)

**Garanties** :
- ✅ Thread-safe (écriture int64_t atomique)
- ✅ Précision : ±1 buffer audio (≤10ms @ 512 samples)
- ✅ Compatible Loop (wraparound automatique si actif)

**Exemple UI** :
```cpp
// PianoRoll.cpp - Click scrubbing
void PianoRoll::mouseDown(const juce::MouseEvent& e) {
    double clickedBeat = pixelsToBeat(e.x);
    audioEngine.setPlaybackPosition(clickedBeat);

    // Playback jump immédiatement à cette position
    // Si en play, continue depuis nouvelle position
    // Si en pause, reste en pause à nouvelle position
}

void PianoRoll::mouseDrag(const juce::MouseEvent& e) {
    // Scrubbing continu pendant drag
    double draggedBeat = pixelsToBeat(e.x);
    audioEngine.setPlaybackPosition(draggedBeat);
}
```

---

### 5. Tempo

```cpp
void AudioEngine::setTempo(double bpm);
double AudioEngine::getTempo() const;
```

**Description** :
- `setTempo()` : Définit tempo global (BPM)
- `getTempo()` : Retourne tempo actuel

**Garanties** :
- ✅ Thread-safe (double atomique)
- ✅ Affecte immédiatement calcul beat position

**Exemple UI** :
```cpp
// TransportBar.cpp - Affichage BPM
void TransportBar::timerCallback() {
    double currentTempo = audioEngine.getTempo();
    tempoLabel.setText(juce::String(currentTempo, 1) + " BPM",
                       juce::dontSendNotification);
}

// BPM Slider
void TransportBar::tempoSliderChanged() {
    double newTempo = tempoSlider.getValue();
    audioEngine.setTempo(newTempo);
}
```

---

## Workflow UI Sprint 13

### Setup Transport Bar

```cpp
// TransportBar.h
class TransportBar : public juce::Component, public juce::Timer {
public:
    TransportBar(AudioEngine& ae) : audioEngine(ae) {
        startTimer(16);  // 60 FPS

        playButton.onClick = [this]() { handlePlayPause(); };
        stopButton.onClick = [this]() { handleStop(); };
    }

    void timerCallback() override {
        updatePosition();
        updateState();
    }

private:
    void handlePlayPause() {
        if (audioEngine.isPlaying()) {
            audioEngine.pausePlay();
        } else if (audioEngine.isPaused()) {
            audioEngine.resumePlay();
        } else {
            audioEngine.startPlay();
        }
    }

    void handleStop() {
        audioEngine.stopPlay();
    }

    void updatePosition() {
        double beat = audioEngine.getCurrentPlaybackBeat();
        positionLabel.setText("Beat " + juce::String(beat, 1),
                              juce::dontSendNotification);
    }

    void updateState() {
        if (audioEngine.isPlaying()) {
            playButton.setButtonText("Pause");
        } else {
            playButton.setButtonText("Play");
        }
    }

    AudioEngine& audioEngine;
    juce::TextButton playButton;
    juce::TextButton stopButton;
    juce::Label positionLabel;
    juce::Label tempoLabel;
};
```

---

### Integration Piano Roll

```cpp
// PianoRoll.cpp - Playhead sync
class PianoRoll : public juce::Component, public juce::Timer {
public:
    PianoRoll(AudioEngine& ae) : audioEngine(ae) {
        startTimer(16);  // 60 FPS
    }

    void timerCallback() override {
        if (audioEngine.isPlaying()) {
            double beat = audioEngine.getCurrentPlaybackBeat();
            playheadPosition = beatToPixels(beat);
            repaint();
        }
    }

    void paint(juce::Graphics& g) override {
        // Draw playhead vertical line
        g.setColour(juce::Colours::red);
        g.drawLine(playheadPosition, 0, playheadPosition, getHeight(), 2.0f);
    }

    void mouseDown(const juce::MouseEvent& e) override {
        // Click-to-jump scrubbing
        double clickedBeat = pixelsToBeat(e.x);
        audioEngine.setPlaybackPosition(clickedBeat);
    }

private:
    AudioEngine& audioEngine;
    float playheadPosition = 0.0f;
};
```

---

## Thread-Safety Garanties

| API | Thread Write | Thread Read | Mécanisme |
|-----|--------------|-------------|-----------|
| startPlay/stop/pause/resume | UI | Audio | Atomique (bool) |
| getCurrentPlaybackBeat | Audio | UI | Atomique (int64_t) |
| setPlaybackPosition | UI | Audio | Atomique (int64_t) |
| setTempo/getTempo | UI | Audio + UI | Atomique (double) |
| isPlaying/isPaused | UI | UI | Atomique (bool) |

**Pas de locks nécessaires** : Tous membres atomiques naturellement.

---

## Compatibilité Loop Engine (Sprint 12)

Transport API fonctionne **automatiquement** avec Loop :

```cpp
// Loop actif : beats 0-16
audioEngine.setLoopRange(0.0, 16.0);

// Playback wrappe automatiquement
audioEngine.startPlay();
// getCurrentPlaybackBeat() : 0.0 → 16.0 → 0.0 → 16.0 (repeat)

// Scrubbing dans loop
audioEngine.setPlaybackPosition(8.0);  // Jump beat 8
// Playback continue, wrappe à beat 16 → 0
```

**Aucun code UI supplémentaire requis** pour gérer loop.

---

## Tests Validation Sprint 13

### Tests manuels recommandés UI

1. **Transport Buttons** :
   - Play → isPlaying() = true
   - Pause → isPaused() = true
   - Resume → isPlaying() = true
   - Stop → isPlaying() = false, position = 0.0

2. **Position Display** :
   - Start play → position affichée avance régulièrement
   - Pause → position gelée
   - Resume → position reprend depuis pause
   - Stop → position = 0.0

3. **Scrubbing** :
   - Click piano roll beat 32 → getCurrentBeat() = 32.0
   - Drag scrubbing → position suit mouse
   - Scrub pendant play → playback continue depuis nouvelle position

4. **BPM Display** :
   - getTempo() affiche 120.0 BPM (default)
   - Change tempo → beat advance rate change

5. **UI Timer 60 FPS** :
   - Playhead anime fluide (pas de saccades)
   - CPU usage stable (< 5% pour timer)

---

## Fichiers Backend (Référence)

**API Transport** :
- `Source/AudioEngine/AudioEngine.h` (lignes 58-74)
- `Source/AudioEngine/AudioEngine.cpp` (lignes 232-289)
- `Source/AudioEngine/MidiTimeline.h` (Sprint 11)
- `Source/AudioEngine/MidiTimeline.cpp` (Sprint 11)

**Documentation** :
- `README_SPRINT11_BACKEND.md` (Transport sample-accurate)
- `README_SPRINT12_BACKEND.md` (Loop Engine)
- `README_SPRINT13_BACKEND.md` (ce fichier)

---

## Prochains Sprints (Post-13)

**Sprint 14+ (futurs)** :
- Record MIDI (arm + capture)
- Metronome (click track)
- Timeline markers
- BPM automation

**Note** : Transport API actuelle **compatible** avec ces futures features (pas de refactoring requis).

---

**Dernière mise à jour** : Sprint 13 Backend Validation (2025)
**Status** : ✅ VALIDÉ — Backend prêt pour intégration UI
**Auteur** : DUPONT1 (Backend Developer)
