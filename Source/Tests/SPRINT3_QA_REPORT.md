# RAPPORT QA - SPRINT 3 PIANO ROLL MVP

**Date**: [À REMPLIR APRÈS EXÉCUTION]
**QA Engineer**: TINTIN
**Sprint**: 3 - Piano Roll MVP (visuel uniquement)
**Build testé**: [VERSION/COMMIT]
**Statut**: 🟡 EN ATTENTE EXÉCUTION

---

## 📋 RÉSUMÉ EXÉCUTIF

**Objectif Sprint 3**:
- Affichage visuel temps réel des notes MIDI
- MVP sans édition/zoom/grid/défilement
- Validation visuelle manuelle uniquement

**Type de tests**: **VALIDATION MANUELLE (pas de tests unitaires)**

**Résultat global**: ⏳ [PASS / FAIL / PARTIAL - à remplir]

---

## 🧪 RÉSULTATS TESTS VISUELS

### T10 - NoteOn affiche rectangle visible

**Statut**: ⏳ [PASS / FAIL]

**Procédure exécutée**:
- [ ] Lancé fastdaw
- [ ] Piano Roll visible
- [ ] Joué note MIDI C4 (60)
- [ ] Observé rectangle

**Résultats**:
- Rectangle visible: [OUI / NON]
- Délai apparition: [<100ms / >100ms / N/A]
- Position pitch correcte: [OUI / NON / N/A]
- Couleur distincte: [OUI / NON / N/A]

**Notes**:
[Commentaires, bugs visuels, screenshots...]

---

### T11 - NoteOff arrête allongement du rectangle

**Statut**: ⏳ [PASS / FAIL]

**Procédure exécutée**:
- [ ] Joué note maintenue ~500ms
- [ ] Observé allongement rectangle
- [ ] Relâché note (NoteOff)
- [ ] Vérifié arrêt allongement

**Résultats**:
- Rectangle s'allonge pendant note: [OUI / NON]
- Allongement fluide (60 FPS): [OUI / NON]
- Arrêt à NoteOff: [OUI / NON]
- Longueur proportionnelle durée: [OUI / NON]

**Notes**:
[Observations, mesures durée...]

---

### T12 - Timeout 1 seconde supprime rectangle

**Statut**: ⏳ [PASS / FAIL]

**Procédure exécutée**:
- [ ] Joué note courte (NoteOn→NoteOff rapide)
- [ ] Chronométré jusqu'à disparition
- [ ] Vérifié suppression complète

**Résultats**:
- Rectangle visible après NoteOff: [OUI / NON]
- Timeout mesuré: [_____ ms]
- Tolérance respectée (900-1100ms): [OUI / NON]
- Disparition complète: [OUI / NON]

**Mesures**:
| Essai | Timeout (ms) | Statut |
|-------|--------------|--------|
| 1     | ⏳           | -      |
| 2     | ⏳           | -      |
| 3     | ⏳           | -      |
| Moy.  | ⏳           | -      |

**Notes**:
[Observations timing, comportement...]

---

### T13 - Rectangles multiples simultanés

**Statut**: ⏳ [PASS / FAIL]

**Procédure exécutée**:
- [ ] Joué accord (C4 + E4 + G4)
- [ ] Vérifié affichage simultané
- [ ] Vérifié positions pitch

**Résultats**:
- Nombre rectangles visibles: [___]
- Rectangles distincts: [OUI / NON]
- Positions pitch correctes: [OUI / NON]
- Alignement horizontal: [OUI / NON]

**Notes**:
[Screenshots, observations chevauchement...]

---

### T14 - Stress test: spam notes ne crash pas

**Statut**: ⏳ [PASS / FAIL]

**Procédure exécutée**:
- [ ] Généré spam MIDI (méthode: _________)
- [ ] Observé pendant 30 secondes
- [ ] Vérifié stabilité post-spam
- [ ] Monitoré mémoire

**Résultats**:
- Crash pendant test: [OUI / NON]
- UI responsive: [OUI / NON]
- Rectangles affichés: [OUI / NON / PARTIELS]
- Timeout continue: [OUI / NON]
- Freeze UI: [OUI / NON]
- Mémoire stable: [OUI / NON]

**Métriques**:
- Mémoire avant spam: [___ MB]
- Mémoire pendant spam: [___ MB]
- Mémoire après spam (5s): [___ MB]
- Frame rate estimé: [___ FPS]

**Notes**:
[Performance observations, lag ressenti...]

---

### T15 - Timer 60 FPS fonctionne

**Statut**: ⏳ [PASS / FAIL]

**Procédure exécutée**:
- [ ] Joué note maintenue ~2 secondes
- [ ] Observé fluidité allongement
- [ ] Vérifié absence stutter

**Résultats**:
- Allongement fluide: [OUI / NON]
- Stutter visible: [OUI / NON]
- Frame rate stable: [OUI / NON]

**Notes**:
[Observations performance, artifacts...]

---

## 📊 RÉSUMÉ RÉSULTATS

| ID  | Test Case                       | Priorité | Statut | Notes brèves      |
|-----|---------------------------------|----------|--------|-------------------|
| T10 | NoteOn affiche rectangle        | P0       | ⏳     | -                 |
| T11 | NoteOff arrête allongement      | P0       | ⏳     | -                 |
| T12 | Timeout 1s supprime rectangle   | P0       | ⏳     | -                 |
| T13 | Rectangles multiples simultanés | P0       | ⏳     | -                 |
| T14 | Stress test spam notes          | P1       | ⏳     | -                 |
| T15 | Timer 60 FPS fonctionne         | P1       | ⏳     | -                 |

**Tests PASS**: ⏳ / 6
**Tests FAIL**: ⏳ / 6
**Tests PARTIAL**: ⏳ / 6

---

## 🐛 BUGS IDENTIFIÉS

### Bug #[N]: [TITRE]
- **Sévérité**: [CRITIQUE / MAJEUR / MINEUR]
- **Composant**: PianoRollComponent
- **Test**: T0X
- **Description**:
- **Reproduction**:
  1.
  2.
- **Impact**:
- **Screenshot**: [si applicable]
- **Recommandation**:
- **Assigné à**: DUPONT2

*(Répéter pour chaque bug)*

---

## 🔍 OBSERVATIONS TECHNIQUES

### PianoRollComponent
- ⏳ Implémentation callback onMidiEvent: [VALIDÉ / NON-VALIDÉ]
- ⏳ Storage notes dans vector: [EFFICACE / INEFFICACE]
- ⏳ Timer 60 FPS configuré: [OUI / NON]
- ⏳ Cleanup timeout fonctionnel: [OUI / NON]

### Performance
- ⏳ Frame rate sans notes: [___ FPS]
- ⏳ Frame rate avec 10 notes: [___ FPS]
- ⏳ Frame rate avec 50+ notes (spam): [___ FPS]
- ⏳ Consommation CPU idle: [___ %]
- ⏳ Consommation CPU spam: [___ %]

### Rendu visuel
- ⏳ Anti-aliasing: [BON / MOYEN / MAUVAIS]
- ⏳ Couleurs rectangles: [DISTINCTES / CONFUSES]
- ⏳ Lisibilité pitches: [BONNE / MOYENNE / MAUVAISE]

---

## ✅ RECOMMANDATIONS

### Pour DUPONT2 (UI)
1. [Recommandation issue de tests]
2. [Recommandation issue de tests]
3. [Recommandation issue de tests]

### Pour Sprint 4
1. [Améliorations futures]
2. [Améliorations futures]

### Optimisations suggérées
- [Si lag détecté pendant spam: limiter nombre rectangles]
- [Si timeout imprécis: ajuster logic Timer]
- [Si rendu flou: vérifier Graphics settings]

---

## 📸 CAPTURES ÉCRAN

*(Insérer screenshots pour chaque test)*

**T10 - NoteOn rectangle**:
![Screenshot T10](#)

**T11 - Allongement**:
![Screenshot T11](#)

**T12 - Timeout**:
![Screenshot T12](#)

**T13 - Multiples rectangles**:
![Screenshot T13](#)

**T14 - Stress test**:
![Screenshot T14](#)

---

## 📝 VALIDATION FINALE

### Critères de succès Sprint 3

- [ ] **T10 PASS**: Rectangle s'affiche à NoteOn
- [ ] **T11 PASS**: Allongement arrêté à NoteOff
- [ ] **T12 PASS**: Timeout 1s fonctionnel
- [ ] **T13 PASS**: Multiples notes simultanées OK
- [ ] **T14 PASS**: Pas de crash sous spam
- [ ] **T15 PASS/PARTIAL**: Timer 60 FPS (lag mineur toléré MVP)

### Blockers critiques

**Blockers identifiés**:
- [Liste des bugs critiques bloquants]

**Actions requises**:
1. [Actions DUPONT2]
2. [Actions re-test]

---

## 🎯 STATUT GLOBAL SPRINT 3

**Sprint 3 validé pour merge**: ⏳ [OUI / NON]

**Justification**:
[Explication décision validation/rejet]

**Prochaines étapes**:
1. [Étape 1]
2. [Étape 2]

---

## 📋 CONFIGURATION TEST

**Setup utilisé**:
- OS: macOS [VERSION]
- Build: [Release / Debug]
- MIDI input: [Clavier physique / Virtual MIDI]
- Moniteur: [Résolution]
- Date exécution: [DATE]

**Commandes utilisées**:
```bash
# Build
cd /Users/studio_m3/moulinsart/projects/fastdaw
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build

# Run
./build/fastdaw
```

---

**Signature QA**: TINTIN
**Date rapport**: [À REMPLIR]
**Version**: Sprint 3 - v1.0
