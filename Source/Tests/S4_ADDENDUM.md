# ADDENDUM TESTS SPRINT 4 - VALIDATIONS OFFICIELLES

**Date**: 2025-11-17
**QA**: TINTIN
**Ref**: Validations Sprint 4 Minh-Tam

---

## 🎯 SPÉCIFICATIONS VALIDÉES

### 1. TrackComponent UI (nouveau)
- ✅ Remplace ancien Trackstrip
- ✅ Layout vertical compact 250px largeur
- ✅ Composants:
  - Mute/Solo/Arm en haut
  - 4 FX slots inline
  - Slider volume vertical
  - Meter vertical (Peak haut, RMS bas)
  - MIDI selector haut droite

### 2. Backend Track::process
- ✅ Signature: `process(float* buffer, int numSamples, const MidiBuffer& midiMessages)`
- ✅ 48 kHz, 512 samples
- ✅ Remonte niveaux Peak/RMS

### 3. Metering
- ✅ Peak: instantané (max abs sample)
- ✅ RMS: smoothing 10-60ms
- ✅ Valeurs normalisées dBFS
- ✅ UI polling 60 FPS (Timer) - thread-safe

### 4. MIDI Selector
- ✅ Valeurs: "All Channels", "Ch1", "Ch2", ..., "Ch16"

### 5. Thread-Safety
- ✅ Backend NE call PAS UI
- ✅ UI fait polling (safe)

---

## 🧪 TESTS ADDITIONNELS SPÉCIFIQUES

### T25-A - VU Meter Peak instantané

**Procédure**:
1. Jouer signal audio (440Hz sine)
2. Observer Peak meter
3. Vérifier réactivité instantanée

**Vérifier**:
- ☐ Peak reflète max abs sample immédiatement
- ☐ Pas de lag visible
- ☐ Valeur Peak ≥ valeur RMS

**Critère PASS**:
- Peak instantané (réaction <16ms @ 60 FPS)

---

### T25-B - VU Meter RMS smoothing

**Procédure**:
1. Jouer signal audio
2. Observer RMS meter
3. Comparer avec Peak (doit être plus lent)
4. Arrêter signal brutalement
5. Observer décroissance RMS

**Vérifier**:
- ☐ RMS smoothed (réaction plus lente que Peak)
- ☐ Smoothing 10-60ms (observation visuelle)
- ☐ RMS décroît progressivement après arrêt signal

**Critère PASS**:
- RMS visiblement smoothed
- Décroissance progressive observable

---

### T25-C - VU Meter valeurs dBFS

**Procédure**:
1. Jouer signal test connu (ex: -6dBFS sine)
2. Observer valeur affichée sur meter (si numérique)
3. Vérifier cohérence

**Vérifier**:
- ☐ Valeurs en dBFS (pas en linéaire 0.0-1.0)
- ☐ Signal -6dBFS affiché ≈ -6dB
- ☐ Silence = -inf dB (ou minimum meter)
- ☐ Full scale (0dBFS) = top meter

**Critère PASS**:
- Valeurs cohérentes avec dBFS attendu

---

### T25-D - Thread-safety UI polling

**Procédure**:
1. Activer VU meters (audio joue)
2. Pendant 30 secondes:
   - Cliquer boutons UI rapidement
   - Déplacer sliders
   - Ouvrir/fermer FX windows
3. Observer stabilité

**Vérifier**:
- ☐ Pas de crash
- ☐ Pas de freeze UI
- ☐ VU meters continuent à s'animer fluidement
- ☐ Aucune erreur thread-safety dans logs

**Critère PASS**:
- 30 sec interactions sans crash
- Pas d'erreur "accessing UI from audio thread" ou similaire

---

### T31 - MIDI Selector valeurs

**Priorité**: P0
**Type**: Fonctionnel
**Durée**: 2 min

**Procédure**:
1. Localiser MIDI Selector (haut droite Track UI)
2. Cliquer pour ouvrir dropdown/menu
3. Vérifier liste valeurs

**Vérifier**:
- ☐ "All Channels" présent
- ☐ "Ch1" présent
- ☐ "Ch2" ... "Ch16" présents
- ☐ Total: 17 options (All + 16 channels)
- ☐ Sélection fonctionne (change état)

**Critère PASS**:
- 17 options présentes
- Sélection fonctionnelle

**Critère FAIL**:
- Options manquantes
- Sélection ne fonctionne pas

---

### T32 - Layout TrackComponent 250px

**Priorité**: P1
**Type**: UI/UX
**Durée**: 2 min

**Procédure**:
1. Mesurer largeur TrackComponent (règle ou inspector UI)
2. Vérifier disposition verticale:
   - Mute/Solo/Arm en haut
   - 4 FX slots inline (vertical)
   - Slider volume vertical
   - Meter vertical
   - MIDI selector haut droite

**Vérifier**:
- ☐ Largeur ≈ 250px (tolérance ±10px)
- ☐ Layout vertical compact
- ☐ Tous composants visibles sans scroll
- ☐ Lisibilité OK

**Critère PASS**:
- Largeur 240-260px
- Layout conforme description

**Critère FAIL**:
- Largeur >270px ou <230px
- Composants manquants ou mal disposés

---

### T33 - Backend Track::process signature

**Priorité**: P0
**Type**: Backend
**Durée**: 3 min

**Procédure**:
1. Vérifier Track.h
2. Chercher signature `process()`

**Vérifier**:
```cpp
void process(float* buffer, int numSamples, const MidiBuffer& midiMessages);
```

- ☐ Signature exacte conforme
- ☐ Paramètre `buffer`: float*
- ☐ Paramètre `numSamples`: int
- ☐ Paramètre `midiMessages`: const MidiBuffer&

**Critère PASS**:
- Signature conforme OPTION A validée

**Critère FAIL**:
- Signature différente

---

## 📊 RÉSUMÉ TESTS ADDITIONNELS

| ID   | Test Case                        | Priorité | Durée |
|------|----------------------------------|----------|-------|
| T25-A| VU Peak instantané               | P0       | 2 min |
| T25-B| VU RMS smoothing                 | P0       | 2 min |
| T25-C| VU valeurs dBFS                  | P0       | 2 min |
| T25-D| Thread-safety UI polling         | P0       | 2 min |
| T31  | MIDI Selector valeurs            | P0       | 2 min |
| T32  | Layout TrackComponent 250px      | P1       | 2 min |
| T33  | Backend process() signature      | P0       | 3 min |

**Total addendum**: 7 tests, ~15 minutes

---

## ✅ CRITÈRES VALIDATION AJUSTÉS

**Sprint 4 VALIDÉ si**:
- ✅ T16-T17 PASS (build + launch)
- ✅ T19-T23, T25 + T25-A/B/C/D PASS (fonctionnalités + metering)
- ✅ T26 PASS (multi-tracks)
- ✅ T27-T28 PASS (robustesse)
- ✅ T31 PASS (MIDI selector)
- ✅ T33 PASS (backend signature)
- ⚠️ T32 peut être PARTIAL si layout mineur écart

**BLOCKER si**:
- ❌ T25-D FAIL (thread-safety cassée)
- ❌ T33 FAIL (signature backend incorrecte)

---

## 📝 CHECKLIST VALIDATION OFFICIELLE

Points validés par Minh-Tam:
- [x] Trackstrip supprimé → nouveau TrackComponent
- [x] setMute() garde nom (backward compat)
- [x] Backend 48 kHz, 512 samples
- [x] Peak instantané, RMS smoothed 10-60ms
- [x] Thread-safety: UI polling 60 FPS
- [x] VST: clic→open, re-clic→close
- [x] Layout vertical 250px
- [x] MIDI selector: All Channels + Ch1-Ch16
- [x] Backend process(buffer, numSamples, midiMessages)

**GO POUR IMPLÉMENTATION VALIDÉ**

---

**Signature QA**: TINTIN
**Date**: 2025-11-17
