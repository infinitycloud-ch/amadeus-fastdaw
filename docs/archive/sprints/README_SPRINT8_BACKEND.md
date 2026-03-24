# FastDAW Sprint 8 — Backend API Documentation

## Vue d'ensemble

Sprint 8 fournit une **API backend centralisée** pour contrôler les 6 pistes audio depuis l'UI.

**Point d'entrée unique** : `AudioEngine` (défini dans `Source/AudioEngine/AudioEngine.h`)

---

## API Publique

### 1. Contrôle Volume

```cpp
void AudioEngine::setTrackVolume(int trackId, float gainLinear);
```

**Description** : Définit le volume d'une piste.

**Paramètres** :
- `trackId` : Index de la piste (0-5 pour 6 pistes)
- `gainLinear` : Gain linéaire (0.0 = silence, 1.0 = unité)

**Garanties** :
- ✅ `gainLinear` automatiquement clampé dans [0.0-1.0]
- ✅ `trackId` invalide → no-op (pas de crash)
- ✅ Thread-safe (UI → Audio thread)

**Exemple** :
```cpp
audioEngine.setTrackVolume(0, 0.7f);  // Piste 0 à 70%
audioEngine.setTrackVolume(5, 1.5f);  // Clampé à 1.0 (100%)
```

---

### 2. Contrôle Mute

```cpp
void AudioEngine::setTrackMute(int trackId, bool mute);
void AudioEngine::setTrackMuted(int trackId, bool muted);  // Alias
```

**Description** : Active/désactive le mute d'une piste.

**Paramètres** :
- `trackId` : Index de la piste (0-5)
- `mute`/`muted` : `true` = piste muette, `false` = piste audible

**Garanties** :
- ✅ `trackId` invalide → no-op (pas de crash)
- ✅ Thread-safe (UI → Audio thread)
- ✅ Les deux variantes (`setTrackMute` / `setTrackMuted`) sont strictement équivalentes

**Exemple** :
```cpp
audioEngine.setTrackMuted(0, true);   // Mute piste 0
audioEngine.setTrackMute(1, false);   // Unmute piste 1
```

**Note** : `setTrackMuted()` est un alias ajouté pour cohérence avec la convention UI.

---

### 3. Contrôle Solo

```cpp
void AudioEngine::setTrackSolo(int trackId, bool solo);
```

**Description** : Active/désactive le solo d'une piste.

**Comportement** : Si une ou plusieurs pistes sont en solo, **toutes les autres sont automatiquement mutées**.

**Paramètres** :
- `trackId` : Index de la piste (0-5)
- `solo` : `true` = solo activé, `false` = solo désactivé

**Garanties** :
- ✅ `trackId` invalide → no-op (pas de crash)
- ✅ Thread-safe (UI → Audio thread)
- ✅ Appelle automatiquement `mixer->updateSoloMutes()` pour recalculer les mutes effectifs

**Exemple** :
```cpp
audioEngine.setTrackSolo(2, true);  // Solo piste 2 → pistes 0,1,3,4,5 mutées automatiquement
audioEngine.setTrackSolo(2, false); // Désactive solo → pistes 0,1,3,4,5 reviennent à leur état mute original
```

**Note** : La logique solo est **exclusive** (mode DAW classique).

---

### 4. Contrôle Record Arm

```cpp
void AudioEngine::setTrackRecord(int trackId, bool record);
```

**Description** : Active/désactive le record arm d'une piste.

**Paramètres** :
- `trackId` : Index de la piste (0-5)
- `record` : `true` = piste armée pour enregistrement, `false` = désarmée

**Garanties** :
- ✅ `trackId` invalide → no-op (pas de crash)
- ✅ Thread-safe (UI → Audio thread)

**Exemple** :
```cpp
audioEngine.setTrackRecord(0, true);  // Arme piste 0 pour enregistrement
```

**Note** : Utilisé par le MIDI routing mode `ARMED` (toutes les pistes armées reçoivent MIDI).

---

### 5. Contrôle MIDI Input

```cpp
void AudioEngine::setTrackMidiInput(int trackId, int midiInputIndex);
```

**Description** : Définit la source MIDI d'une piste.

**Paramètres** :
- `trackId` : Index de la piste (0-5)
- `midiInputIndex` : Index de la source MIDI
  - `0` = **All MIDI Inputs** (global, par défaut)
  - `1+` = Device-specific ID (ex: 1 = CASIO USB-MIDI, 2 = Built-in)

**Garanties** :
- ✅ `trackId` invalide → no-op (pas de crash)
- ✅ Thread-safe (UI → Audio thread)

**Exemple** :
```cpp
audioEngine.setTrackMidiInput(0, 0);  // Piste 0 écoute tous les devices MIDI
audioEngine.setTrackMidiInput(1, 1);  // Piste 1 écoute uniquement device ID 1 (CASIO)
```

**Note** : Pour MVP Sprint 8, la valeur est **stockée** mais le filtrage n'est pas encore implémenté dans `MidiRouter` (sprint futur).

---

## Architecture

```
UI Thread                    Audio Thread
    │                            │
    ├─ setTrackVolume(id, val)   │
    │       ↓                     │
    │   AudioEngine               │
    │       ↓                     │
    │   Mixer::getTrack(id)       │
    │       ↓                     │
    │   TrackEngine::setVolume()  │
    │                             │
    └─────────────────────────────┼─→ graph.processBlock()
                                  │       (lit volume atomiquement)
                                  ↓
                              Audio Output
```

**Flux de données** :
1. **UI Thread** appelle `AudioEngine::setTrackXXX()`
2. **AudioEngine** valide les ranges et délègue à `Mixer`
3. **Mixer** récupère le `TrackEngine` correspondant
4. **TrackEngine** met à jour son état interne
5. **Audio Thread** lit l'état dans `graph.processBlock()`

---

## Thread-Safety

### Garanties

✅ **Tous les setters sont UI thread safe** :
- Pas de locks/mutex nécessaires
- Pas de risque de deadlock
- Pas de race condition critique

### Mécanisme

**Types simples** : `float volume`, `bool mute`, `int midiInputIndex`
- Lecture/écriture atomique garantie par CPU moderne (x86_64, ARM64)
- Audio thread **lit**, UI thread **écrit**
- Pas de modification simultanée → pas de race condition

**Types atomiques** : `std::atomic<bool> fxBypassed`
- FX bypass utilise déjà des atomics explicites
- Garantie stricte de synchronisation mémoire

**Validation robuste** :
- `trackId` vérifié avant accès (0-5)
- `getTrack()` retourne `nullptr` si invalide → early return
- `gainLinear` clampé [0.0-1.0] avant écriture

### Anti-Crash Guarantees

| Cas limite | Comportement |
|------------|--------------|
| `trackId < 0` | No-op (return immédiat) |
| `trackId >= 6` | No-op (return immédiat) |
| `volume < 0.0` | Clampé à 0.0 |
| `volume > 1.0` | Clampé à 1.0 |
| UI spam setters | OK (idempotent, pas de corruption mémoire) |
| `mixer == nullptr` | Crash évité par validation dans `getMixer()` |

**Conclusion** : L'UI peut **spammer** les setters sans risque de crash ou corruption.

---

## Exemples d'utilisation UI

### Setup initial (6 pistes)

```cpp
// Dans MainWindow.cpp ou équivalent
AudioEngine audioEngine;

void MainWindow::setupTracks() {
    for (int i = 0; i < 6; ++i) {
        auto* trackStrip = new TrackStrip(i, audioEngine);
        addAndMakeVisible(trackStrip);
    }
}
```

### Fader Volume (UI callback)

```cpp
void TrackStrip::sliderValueChanged(juce::Slider* slider) {
    if (slider == &volumeSlider) {
        float gainLinear = slider->getValue();  // 0.0-1.0
        audioEngine.setTrackVolume(trackIndex, gainLinear);
    }
}
```

### Bouton Mute (UI callback)

```cpp
void TrackStrip::muteButtonClicked() {
    bool newMuteState = !isMuted;
    isMuted = newMuteState;

    muteButton.setToggleState(isMuted, juce::dontSendNotification);
    audioEngine.setTrackMuted(trackIndex, isMuted);
}
```

### Bouton Solo (UI callback)

```cpp
void TrackStrip::soloButtonClicked() {
    bool newSoloState = !isSolo;
    isSolo = newSoloState;

    soloButton.setToggleState(isSolo, juce::dontSendNotification);
    audioEngine.setTrackSolo(trackIndex, isSolo);

    // Note: updateSoloMutes() est appelé automatiquement par le backend
}
```

### Sélecteur MIDI Input (UI callback)

```cpp
void TrackStrip::midiInputChanged(int selectedIndex) {
    // selectedIndex : 0 = "All Inputs", 1 = "CASIO USB-MIDI", etc.
    audioEngine.setTrackMidiInput(trackIndex, selectedIndex);
}
```

---

## Tests & Validation

### Tests manuels recommandés

1. **Volume** :
   - Vérifier clamp [0.0-1.0] (envoyer 1.5 → résultat 1.0)
   - Vérifier trackId invalide (envoyer trackId=10 → no crash)

2. **Mute/Solo** :
   - Solo piste 0 → pistes 1-5 mutées automatiquement
   - Désactiver solo → pistes reviennent à état mute original
   - Spam mute/unmute → pas de corruption

3. **MIDI Input** :
   - Changer source MIDI → valeur stockée (pas encore de filtrage actif)

4. **Thread safety** :
   - Spam UI setters pendant playback → audio reste stable

### Export WAV (régression)

✅ Export WAV existant préservé (Exporter.h/cpp inchangé)

```cpp
ExportSettings settings;
settings.sampleRate = 48000.0;
settings.bitDepth = 16;
settings.numChannels = 2;
settings.durationSeconds = 10.0;

bool success = exporter.exportMix(mixer, "/path/to/output.wav", settings);
```

---

## Fichiers modifiés (Sprint 8)

### Modifiés

- `Source/AudioEngine/AudioEngine.h` (+4 lignes : alias + commentaires)
- `Source/AudioEngine/AudioEngine.cpp` (+20 lignes : validations + alias)

### Créés

- `README_SPRINT8_BACKEND.md` (ce fichier)

### Inchangés

- `TrackEngine.h/cpp` (API déjà complète depuis Sprint 7)
- `Mixer.h/cpp` (API déjà complète depuis Sprint 6/7)
- `MidiRouter.h/cpp` (pas de modification nécessaire)
- `Exporter.h/cpp` (export WAV préservé)

---

## Notes techniques

### Convention MIDI Input Index

| Index | Device |
|-------|--------|
| 0 | **All MIDI Inputs** (global, par défaut) |
| 1 | CASIO USB-MIDI (exemple) |
| 2 | Built-in MIDI (exemple) |
| N | Device-specific ID |

**Note** : Le mapping exact dépend de la configuration système et sera géré par `MidiRouter` dans un sprint futur.

### Conversion dB ↔ Linéaire

Si l'UI veut afficher des valeurs en dB :

```cpp
// UI → Backend (dB → linéaire)
float gainLinear = juce::Decibels::decibelsToGain(dbValue);
audioEngine.setTrackVolume(trackIndex, gainLinear);

// Backend → UI (linéaire → dB)
float dbValue = juce::Decibels::gainToDecibels(track->getVolume());
volumeLabel.setText(juce::String(dbValue, 1) + " dB");
```

**Note** : Le backend travaille **uniquement en linéaire** (0.0-1.0). La conversion dB est responsabilité de l'UI.

---

## Prochains Sprints

**Sprint 9+ (futurs)** :
- Metering backend → UI (RMS + Peak)
- Callback `connectUIToTrack()` pour sync automatique
- MIDI Input filtering dans `MidiRouter` (actuellement stocké seulement)
- Plugin window management (déjà supporté : `trackEngine->getFX(slot)->createEditorIfNeeded()`)

---

**Dernière mise à jour** : Sprint 8 Backend (2025)
**Auteur** : DUPONT1 (Backend Developer)
