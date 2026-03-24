# PLAN DE TEST QA - SPRINT 3 PIANO ROLL MVP

**Date**: 2025-11-17
**QA Engineer**: TINTIN
**Sprint**: 3 - Piano Roll MVP (visuel uniquement)
**Statut**: 🟡 PRÉPARATION

---

## 📋 RÉSUMÉ SPRINT 3

**Objectif**: Affichage visuel des notes MIDI en temps réel

**Scope MVP**:
- ✅ Affichage rectangle à NoteOn
- ✅ Rectangle cesse de s'allonger à NoteOff
- ✅ Timeout 1 seconde → suppression automatique
- ✅ Rendering 60 FPS
- ❌ Pas d'édition
- ❌ Pas de grid
- ❌ Pas de zoom
- ❌ Pas de défilement

**Type de tests**: **VALIDATION VISUELLE MANUELLE UNIQUEMENT**

---

## 🧪 CAS DE TEST DÉFINIS

### T10 - NoteOn affiche rectangle visible

**Priorité**: P0
**Type**: Validation visuelle
**Composant**: PianoRollComponent

**Procédure**:
1. Lancer `fastdaw` (exécutable)
2. Ouvrir/activer Piano Roll (si nécessaire)
3. Jouer une note MIDI (via clavier MIDI ou déclencheur logiciel)
4. Observer l'interface

**Résultat attendu**:
- ✅ Un rectangle apparaît immédiatement dans le Piano Roll
- ✅ Position verticale correspond à la hauteur de note (pitch)
- ✅ Position horizontale correspond au temps actuel
- ✅ Rectangle visible avec couleur distincte

**Critères PASS**:
- Rectangle visible < 100ms après NoteOn
- Position pitch correcte (C4 au milieu, notes graves en bas, aiguës en haut)
- Rectangle distinct du background

**Notes**:
- Tester avec C4 (MIDI 60), A4 (MIDI 69), C5 (MIDI 72)
- Vérifier que rectangle ne disparaît PAS immédiatement

---

### T11 - NoteOff arrête l'allongement du rectangle

**Priorité**: P0
**Type**: Validation visuelle
**Composant**: PianoRollComponent

**Procédure**:
1. Lancer `fastdaw`
2. Jouer et MAINTENIR une note MIDI (~500ms)
3. Observer le rectangle s'allonger horizontalement
4. Relâcher la note (NoteOff)
5. Observer le rectangle

**Résultat attendu**:
- ✅ Rectangle s'allonge pendant que note est maintenue
- ✅ Rectangle CESSE de s'allonger à NoteOff
- ✅ Longueur finale = durée note jouée (~500ms)
- ✅ Rectangle reste visible après NoteOff (jusqu'à timeout)

**Critères PASS**:
- Allongement visible et fluide (60 FPS)
- Arrêt instantané à NoteOff
- Longueur proportionnelle à durée

**Notes**:
- Tester avec notes courtes (100ms), moyennes (500ms), longues (2s)
- Vérifier que longueur reflète durée réelle

---

### T12 - Timeout 1 seconde supprime rectangle

**Priorité**: P0
**Type**: Validation visuelle
**Composant**: PianoRollComponent

**Procédure**:
1. Lancer `fastdaw`
2. Jouer une note courte (NoteOn → NoteOff rapide)
3. Chronomètre: mesurer temps jusqu'à disparition
4. Observer le rectangle

**Résultat attendu**:
- ✅ Rectangle visible après NoteOff
- ✅ Rectangle disparaît ~1 seconde après NoteOff
- ✅ Disparition fluide (fade-out ou suppression instantanée selon implémentation)
- ✅ Mémoire libérée (pas d'accumulation infinie)

**Critères PASS**:
- Timeout entre 0.9s et 1.1s (tolérance ±100ms)
- Disparition complète (pas de "fantôme")
- Comportement cohérent pour toutes les notes

**Notes**:
- Tester avec plusieurs notes successives
- Vérifier que timeout démarre à NoteOff, pas NoteOn

---

### T13 - Rectangles multiples simultanés

**Priorité**: P0
**Type**: Validation visuelle
**Composant**: PianoRollComponent

**Procédure**:
1. Lancer `fastdaw`
2. Jouer un accord (3-4 notes simultanées)
   - Ex: C4 + E4 + G4 (Do majeur)
3. Observer l'affichage

**Résultat attendu**:
- ✅ Chaque note affiche un rectangle distinct
- ✅ Rectangles ne se chevauchent pas verticalement (pitches différents)
- ✅ Rectangles alignés horizontalement (démarrent au même temps)
- ✅ Tous les rectangles visibles simultanément

**Critères PASS**:
- 3+ rectangles visibles en même temps
- Positions pitch correctes pour chaque note
- Pas de confusion visuelle

**Notes**:
- Tester avec notes proches (demi-tons) et éloignées (octaves)

---

### T14 - Stress test: spam de notes ne crash pas

**Priorité**: P1
**Type**: Validation crash safety
**Composant**: PianoRollComponent + Track callback

**Procédure**:
1. Lancer `fastdaw`
2. Générer spam MIDI rapide:
   - Option A: Arpégiateur rapide (16th notes, 140 BPM)
   - Option B: Script MIDI envoyant 100 NoteOn/Off en 1 seconde
   - Option C: Glissando rapide sur clavier MIDI
3. Observer pendant 30 secondes
4. Arrêter spam et observer pendant 5 secondes supplémentaires

**Résultat attendu**:
- ✅ Application ne crash pas
- ✅ Interface reste responsive
- ✅ Rectangles s'affichent (même si illisibles à cause densité)
- ✅ Timeout continue de fonctionner (vieux rectangles disparaissent)
- ✅ Pas de freeze UI
- ✅ Frame rate reste acceptable (>30 FPS souhaité)

**Critères PASS**:
- Aucun crash pendant 30s spam
- UI répond aux actions utilisateur pendant spam
- Mémoire ne monte pas indéfiniment (vérifier Activity Monitor)

**Notes**:
- Si lag important: acceptable pour MVP, documenter
- Si crash: CRITIQUE, blocker Sprint 3

---

### T15 - Timer 60 FPS fonctionne

**Priorité**: P1
**Type**: Validation performance
**Composant**: PianoRollComponent (Timer)

**Procédure**:
1. Lancer `fastdaw`
2. Jouer une note maintenue (~2 secondes)
3. Observer l'allongement du rectangle
4. Vérifier fluidité visuelle

**Résultat attendu**:
- ✅ Rectangle s'allonge de manière fluide (pas de "sauts")
- ✅ Pas de stutter visible
- ✅ Rendering cohérent à ~60 FPS

**Critères PASS**:
- Allongement visuellement fluide
- Pas de tearing ou artifacts
- Frame rate stable

**Notes**:
- Utiliser JUCE Timer avec intervalle 16-17ms (≈60 FPS)
- Si lag: vérifier implémentation Timer JUCE

---

## 📊 RÉSUMÉ CAS DE TEST

| ID  | Test Case                          | Priorité | Type           | Durée estimée |
|-----|------------------------------------|----------|----------------|---------------|
| T10 | NoteOn affiche rectangle           | P0       | Visuel         | 2 min         |
| T11 | NoteOff arrête allongement         | P0       | Visuel         | 3 min         |
| T12 | Timeout 1s supprime rectangle      | P0       | Visuel         | 3 min         |
| T13 | Rectangles multiples simultanés    | P0       | Visuel         | 2 min         |
| T14 | Stress test spam notes             | P1       | Crash Safety   | 5 min         |
| T15 | Timer 60 FPS fonctionne            | P1       | Performance    | 2 min         |

**Total**: 6 tests, ~17 minutes de validation manuelle

---

## 🔧 CONFIGURATION REQUISE

### Matériel
- Clavier MIDI (recommandé) OU
- Clavier virtuel MIDI (ex: VMPK - Virtual MIDI Piano Keyboard)
- Moniteur ≥1080p (pour visibilité rectangles)

### Logiciel
- FastDAW exécutable compilé (build Release recommandé)
- Pilote MIDI configuré (CoreMIDI sur macOS)
- Chronomètre (pour T12)
- Activity Monitor / Task Manager (pour T14)

---

## 📝 PROCÉDURE D'EXÉCUTION

### Avant tests
```bash
# Build Release
cd /Users/studio_m3/moulinsart/projects/fastdaw
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build

# Lancer application
./build/fastdaw
```

### Checklist pré-test
- [ ] MIDI input configuré et testé
- [ ] Piano Roll visible dans UI
- [ ] Aucune erreur console au démarrage

### Pendant tests
1. Exécuter T10-T15 dans l'ordre
2. Noter résultats dans tableau ci-dessous
3. Capturer screenshots pour bugs visuels
4. Mesurer timings pour T12

### Après tests
- [ ] Remplir SPRINT3_QA_REPORT.md
- [ ] Créer tickets bugs si FAIL
- [ ] Valider avec Minh-Tam

---

## 📸 VALIDATION VISUELLE

### Points à vérifier visuellement

**Rectangle appearance**:
- [ ] Couleur distincte du background
- [ ] Bordures nettes (pas de blur)
- [ ] Taille adaptée au pitch range
- [ ] Anti-aliasing acceptable

**Rectangle behavior**:
- [ ] Apparition instantanée (< 100ms)
- [ ] Allongement fluide sans saccades
- [ ] Arrêt précis à NoteOff
- [ ] Disparition après timeout

**Performance**:
- [ ] Pas de lag UI
- [ ] Frame rate stable
- [ ] Pas de flicker
- [ ] Réactivité clavier MIDI

---

## 🐛 CRITÈRES ÉCHEC (FAIL)

Test **ÉCHOUE** si:
- Rectangle ne s'affiche PAS du tout (T10)
- Rectangle continue à s'allonger après NoteOff (T11)
- Timeout < 0.8s ou > 1.2s (T12)
- Crash pendant spam notes (T14)
- Frame rate < 20 FPS avec 1 note (T15)

---

## ✅ CRITÈRES SUCCÈS SPRINT 3

**Sprint 3 validé si**:
- ✅ T10-T13 tous PASS (fonctionnalités core)
- ✅ T14 PASS (crash safety)
- ⚠️ T15 peut être PARTIAL si lag mineur (MVP tolérant)

**Blockers critiques**:
- T10 FAIL → feature non-fonctionnelle
- T14 FAIL (crash) → instabilité critique

---

## 📋 TEMPLATE RAPPORT RÉSULTATS

```
### RÉSULTATS EXÉCUTION

**Date**: [DATE]
**Exécutant**: TINTIN
**Build**: [VERSION/COMMIT]

| Test | Statut | Notes |
|------|--------|-------|
| T10  | ⏳     | -     |
| T11  | ⏳     | -     |
| T12  | ⏳     | -     |
| T13  | ⏳     | -     |
| T14  | ⏳     | -     |
| T15  | ⏳     | -     |

**Bugs identifiés**: [LISTE]

**Recommandations**: [TEXTE]
```

---

## 🎯 RECOMMANDATIONS DUPONT2

### Implementation suggestions
1. **NoteOn/NoteOff events**: Utiliser `MidiMessage::isNoteOn()` / `isNoteOff()`
2. **Storage**: `std::vector<NoteRectangle>` avec timestamp
3. **Cleanup**: Itérer vector dans Timer, supprimer si `now - noteOffTime > 1.0s`
4. **Rendering**: `Graphics::fillRect()` pour chaque note active
5. **Performance**: Si lag avec >100 notes, limiter à 100 rectangles max

### Debugging aids
- Ajouter console log: "NoteOn pitch=X" / "NoteOff pitch=X"
- Afficher FPS counter dans UI (optionnel, debug mode)
- Compteur notes actives (ex: "Active: 12 notes")

---

## 📎 ANNEXES

### A. Exemple notes MIDI pour tests

| Note | MIDI# | Usage test           |
|------|-------|----------------------|
| C3   | 48    | Grave                |
| C4   | 60    | Middle C (référence) |
| A4   | 69    | La 440Hz             |
| C5   | 72    | Aigu                 |
| C6   | 84    | Très aigu            |

### B. Calcul timeout

```cpp
// Pseudo-code
struct NoteRectangle {
    int pitch;
    double startTime;
    double endTime;   // NoteOff time
    bool ended;
};

// Dans Timer callback (60 FPS)
void timerCallback() {
    double now = Time::getMillisecondCounterHiRes() / 1000.0;

    for (auto it = notes.begin(); it != notes.end(); ) {
        if (it->ended && (now - it->endTime) > 1.0) {
            it = notes.erase(it);  // Suppression après 1s
        } else {
            ++it;
        }
    }

    repaint();
}
```

### C. Frame rate monitoring

```cpp
// JUCE Timer pour 60 FPS
startTimer(16);  // ~60 FPS (1000ms / 60 = 16.67ms)
```

---

**Signature QA**: TINTIN
**Version plan**: Sprint 3 - v1.0
**Date**: 2025-11-17
