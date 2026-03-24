# 📋 PLAN SPRINT UI-B20 (DUPONT2)

**Date**: 21 novembre 2025
**Sprint**: UI-B20 - Intégration Backend B20
**Développeur**: DUPONT2 (UI Engineer)
**Référence Backend**: RAPPORT_BACKEND_B20_DUPONT1.md

---

## 🎯 OBJECTIF SPRINT UI-B20

Intégrer le backend B20 stabilisé de DUPONT1 dans l'UI FastDAW avec :
- Callbacks backend (AudioEngineListener)
- Badge HOT/ON AIR pulsant
- FX slots interactifs
- MIDI routing UI
- Layout optimisé (Master réduit, Instrument agrandi)
- Corrections S/M/R

---

## 📋 TÂCHES UI-B20

### ✅ U1 - Plan Sprint UI-B20
**Objectif**: Créer plan d'action structuré
**Livrable**: Ce fichier `PLAN_SPRINT_UI_B20_DUPONT2.md`

---

### 🔧 U2 - Implémenter AudioEngineListener dans TrackMixerView

**Objectif**: Connecter TrackMixerView aux callbacks backend

**Modifications**:
1. **TrackMixerView.h**:
   - Hériter de `AudioEngineListener`
   - Déclarer méthodes override: `onMuteChanged`, `onSoloChanged`, `onArmChanged`, `onFXSlotChanged`, `onMidiInputChanged`

2. **TrackMixerView.cpp**:
   - Constructor: `audioEngine->addListener(this)`
   - Destructor: `audioEngine->removeListener(this)`
   - Implémenter callbacks:
     ```cpp
     void TrackMixerView::onMuteChanged(int trackId, bool muted) {
         if (trackId != trackIdx) return;
         muteButton.setToggleState(muted, juce::dontSendNotification);
     }
     ```

**Fichiers**:
- `Source/UI/TrackMixerView.h` (+10 lignes)
- `Source/UI/TrackMixerView.cpp` (+40 lignes)

---

### 🔴 U3 - Badge HOT rouge pulsant (isTrackHot)

**Objectif**: Badge "ON AIR / HOT" rouge avec pulse quand track armed + audible

**Modifications**:
1. **TrackMixerView.h**:
   - Ajouter `bool isHot;`
   - Ajouter `juce::Rectangle<int> hotBadgeBounds;`
   - Timer 30 Hz pour pulse animation

2. **TrackMixerView.cpp**:
   - Paint: dessiner badge HOT si `isHot == true`
     ```cpp
     // HOT badge (pulse red @ 2 Hz)
     if (isHot) {
         int pulse = (juce::Time::getMillisecondCounter() / 250) % 2;
         float alpha = pulse ? 1.0f : 0.5f;
         g.setColour(juce::Colours::red.withAlpha(alpha));
         g.fillRoundedRectangle(hotBadgeBounds.toFloat(), 3.0f);
         g.drawText("HOT", hotBadgeBounds, juce::Justification::centred);
     }
     ```
   - updateFromBackend: `isHot = audioEngine->isTrackHot(trackIdx);`

**Fichiers**:
- `Source/UI/TrackMixerView.h` (+3 lignes)
- `Source/UI/TrackMixerView.cpp` (+25 lignes)

---

### 📏 U4 - Corriger taille Master fader (4× plus petit)

**Objectif**: Réduire largeur Master de 200px à 50px (comme track faders)

**Modifications**:
1. **MainWindow.cpp**:
   - `resized()`: Changer `removeFromRight(200)` → `removeFromRight(50)`

2. **MasterSection.cpp**:
   - `resized()`: Adapter layout pour 50px width
   - VU meter vertical (30px width max)
   - Volume fader vertical (reste)
   - Retirer padding horizontal excessif

**Fichiers**:
- `Source/UI/MainWindow.cpp` (+1 ligne)
- `Source/UI/MasterSection.cpp` (+10 lignes)

---

### 🎛️ U5 - FX slots cliquables (menu popup)

**Objectif**: Right-click FX slot ouvre menu (Bypass / Remove / Show Plugin)

**Modifications**:
1. **TrackMixerView.h**:
   - Ajouter `void mouseDown(const juce::MouseEvent& event) override;`

2. **TrackMixerView.cpp**:
   - `mouseDown()`: Détecter click dans fxSlotBounds[i]
   - Si clické, ouvrir PopupMenu:
     ```cpp
     juce::PopupMenu menu;
     if (isOccupied) {
         menu.addItem(1, "Show Plugin");
         menu.addItem(2, isBypassed ? "Un-Bypass" : "Bypass");
         menu.addItem(3, "Remove FX");
     } else {
         menu.addItem(10, "Load FX...");
     }
     int result = menu.show();
     ```
   - Appeler backend selon choix:
     - Bypass: `audioEngine->setFXBypass(trackIdx, slotIndex, !isBypassed)`
     - Remove: `audioEngine->removeFX(trackIdx, slotIndex)`
     - Show: `audioEngine->getFXPlugin(trackIdx, slotIndex)->getActiveEditor()->setVisible(true)`

**Fichiers**:
- `Source/UI/TrackMixerView.h` (+2 lignes)
- `Source/UI/TrackMixerView.cpp` (+50 lignes)

---

### 🔘 U6 - Réparer S/M/R (no crash + R orange pulse)

**Objectif**: Solo safe, ARM avec pulse orange

**Modifications**:
1. **TrackMixerView.cpp**:
   - `onSoloClicked()`: Remplacer `setTrackSolo` → `setTrackSoloSafe`
     ```cpp
     audioEngine->setTrackSoloSafe(trackIdx, solo);  // B20 safe wrapper
     ```

2. **ARM pulse orange**:
   - Paint: Si `armButton.getToggleState() == true`, dessiner pulse orange
     ```cpp
     if (armButton.getToggleState()) {
         int pulse = (juce::Time::getMillisecondCounter() / 300) % 2;
         auto armBounds = armButton.getBounds();
         g.setColour(juce::Colours::orange.withAlpha(pulse ? 0.8f : 0.3f));
         g.drawRoundedRectangle(armBounds.toFloat().expanded(2), 3.0f, 2.0f);
     }
     ```

**Fichiers**:
- `Source/UI/TrackMixerView.cpp` (+15 lignes)

---

### 🎹 U7 - Ajouter MIDI input selector (16px dropdown)

**Objectif**: Dropdown 16px pour sélectionner MIDI input par piste

**Modifications**:
1. **TrackMixerView.h**:
   - Ajouter `juce::ComboBox midiInputSelector;`

2. **TrackMixerView.cpp**:
   - Constructor: Setup combobox
     ```cpp
     midiInputSelector.addItem("Any", 1);
     midiInputSelector.addItem("Device 1", 2);
     midiInputSelector.addItem("Device 2", 3);
     // ... jusqu'à Device 8
     midiInputSelector.setSelectedId(1, juce::dontSendNotification);
     midiInputSelector.onChange = [this]() { onMidiInputChanged(); };
     addAndMakeVisible(midiInputSelector);
     ```
   - Resized: `midiInputSelector.setBounds(bounds.removeFromTop(16));`
   - Callback:
     ```cpp
     void onMidiInputChanged() {
         int selected = midiInputSelector.getSelectedId();
         MidiInputSource source = static_cast<MidiInputSource>(selected - 1);
         audioEngine->setTrackMidiInput(trackIdx, source);
     }
     ```
   - updateFromBackend: Sync selector
     ```cpp
     int currentInput = audioEngine->getTrackMidiInputIndex(trackIdx);
     midiInputSelector.setSelectedId(currentInput + 1, juce::dontSendNotification);
     ```

**Fichiers**:
- `Source/UI/TrackMixerView.h` (+2 lignes)
- `Source/UI/TrackMixerView.cpp` (+35 lignes)

---

### 🪟 U8 - Panneau flottant AudioDevice/Transport

**Objectif**: Réduire AudioDevicePanel + LoopPanel + TransportBar en petit panneau flottant

**Modifications**:
1. **MainWindow.h**:
   - Créer classe `FloatingControlPanel : public juce::Component`
   - Contient: AudioDevicePanel (réduit), TransportBar (compact)

2. **MainWindow.cpp**:
   - Constructor: Créer `floatingPanel` (150px width × 200px height)
   - Resized: Placer en bas-gauche
     ```cpp
     floatingPanel->setBounds(10, getHeight() - 210, 150, 200);
     ```
   - Supprimer audioDevicePanel + loopPanel + transportBar du layout principal

**Fichiers**:
- `Source/UI/MainWindow.h` (+15 lignes)
- `Source/UI/MainWindow.cpp` (+50 lignes)

---

### 🎸 U9 - Préparer bloc Instrument/VST (75% hauteur)

**Objectif**: Réserver 75% hauteur pour futur panneau Instrument/VST

**Modifications**:
1. **MainWindow.cpp**:
   - `resized()`: Calculer 75% de la hauteur totale
     ```cpp
     auto bounds = getLocalBounds();

     // Floating panel (bottom-left corner)
     floatingPanel->setBounds(10, bounds.getHeight() - 210, 150, 200);

     // Instrument/VST panel (75% height, centered)
     int instrumentHeight = bounds.getHeight() * 0.75;
     auto instrumentBounds = bounds.removeFromTop(instrumentHeight);
     // Pour l'instant, juste réserver l'espace avec placeholder
     instrumentPlaceholder.setBounds(instrumentBounds);

     // Track Grid (25% remaining)
     trackGridView->setBounds(bounds);
     ```

2. **MainWindow.h**:
   - Ajouter `juce::Component instrumentPlaceholder;` (temporaire)

**Fichiers**:
- `Source/UI/MainWindow.h` (+2 lignes)
- `Source/UI/MainWindow.cpp` (+20 lignes)

---

### 🏗️ U10 - Build + Rapport RAPPORT_UI_B20.md

**Objectif**: Build Release + génération rapport complet

**Actions**:
1. Build:
   ```bash
   cd /Users/studio_m3/moulinsart/projects/fastdaw/build
   cmake --build . --config Release
   ```

2. Vérifier:
   - FastDAW.app généré
   - Aucune erreur critique
   - Warnings acceptables

3. Générer rapport:
   - Fichiers modifiés (lignes avant/après)
   - Screenshots layout
   - Checklist validation
   - Tests manuels recommandés

**Livrable**:
- `audit/RAPPORT_UI_B20.md`

---

## 📊 RÉSUMÉ MODIFICATIONS PRÉVUES

| Fichier | Lignes ajoutées | Modifications principales |
|---------|-----------------|---------------------------|
| TrackMixerView.h | +17 | AudioEngineListener, HOT badge, MIDI selector |
| TrackMixerView.cpp | +190 | Callbacks, HOT pulse, FX menu, MIDI dropdown, ARM pulse |
| MasterSection.cpp | +11 | Layout 50px width |
| MainWindow.h | +17 | FloatingControlPanel, instrumentPlaceholder |
| MainWindow.cpp | +71 | Floating panel, Instrument bloc 75% |
| **TOTAL** | **+306** | **5 fichiers modifiés** |

---

## ✅ CHECKLIST VALIDATION

- [ ] AudioEngineListener implémenté (TrackMixerView)
- [ ] Callbacks backend connectés (mute, solo, arm, fx, midi)
- [ ] Badge HOT rouge pulsant visible quand armed + audible
- [ ] Master fader 50px (4× réduit)
- [ ] FX slots cliquables (menu bypass/remove/show)
- [ ] Solo safe (no crash)
- [ ] ARM pulse orange
- [ ] MIDI input selector 16px fonctionnel
- [ ] Floating panel AudioDevice/Transport (150×200px)
- [ ] Instrument bloc 75% hauteur réservé
- [ ] Build Release réussi
- [ ] Rapport complet généré

---

## 🎯 TESTS MANUELS REQUIS

### Test 1: Callbacks Backend
- [ ] Cliquer Solo → vérifier callback + sync UI
- [ ] Cliquer Mute → vérifier callback + sync UI
- [ ] Cliquer ARM → vérifier callback + pulse orange

### Test 2: Badge HOT
- [ ] ARM track → badge HOT apparaît (rouge pulse)
- [ ] Mute track armée → badge HOT disparaît
- [ ] Désarmer track → badge HOT disparaît

### Test 3: FX Slots
- [ ] Right-click slot vide → menu "Load FX"
- [ ] Right-click slot occupé → menu "Bypass / Remove / Show"
- [ ] Bypass FX → couleur change + callback
- [ ] Remove FX → slot devient vide + callback

### Test 4: MIDI Routing
- [ ] Dropdown "Any" par défaut
- [ ] Sélectionner "Device 1" → callback backend
- [ ] Backend change MIDI → UI sync dropdown

### Test 5: Layout
- [ ] Master fader 50px width
- [ ] Floating panel visible bas-gauche (150×200px)
- [ ] Instrument bloc 75% hauteur visible
- [ ] Track grid 25% hauteur restant

---

## 🚀 ORDRE D'EXÉCUTION

1. ✅ **U1** - Plan Sprint (ce fichier)
2. 🔧 **U2** - AudioEngineListener (fondation callbacks)
3. 🔴 **U3** - Badge HOT (feature visible)
4. 📏 **U4** - Master réduit (layout fix)
5. 🎛️ **U5** - FX cliquables (interactivité)
6. 🔘 **U6** - Réparer S/M/R (bug fixes)
7. 🎹 **U7** - MIDI selector (routing UI)
8. 🪟 **U8** - Floating panel (layout refactor)
9. 🎸 **U9** - Instrument bloc (layout preparation)
10. 🏗️ **U10** - Build + Rapport (validation)

**Durée estimée**: 3-4 heures

---

**Signature**: DUPONT2 (UI Engineer)
**Date**: 21 novembre 2025
**Référence**: RAPPORT_BACKEND_B20_DUPONT1.md, B20_TESTS_REQUIRED.md

---
