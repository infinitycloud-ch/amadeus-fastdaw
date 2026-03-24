# ✅ CHECKLIST QA - SPRINT 3 PIANO ROLL MVP

**QA**: TINTIN
**Date**: 2025-11-17
**Durée estimée**: ~17 minutes

---

## 🚀 PRÉPARATION

```bash
# Build Release
cd /Users/studio_m3/moulinsart/projects/fastdaw
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build

# Lancer
./build/fastdaw
```

**Checklist pré-test**:
- [ ] MIDI input configuré et fonctionnel
- [ ] Piano Roll visible dans UI
- [ ] Aucune erreur au démarrage

---

## 📋 TESTS À EXÉCUTER

### ✅ T10 - Rectangle apparaît (2 min)

**Action**: Jouer 1 note MIDI (C4)

**Vérifier**:
- [ ] Rectangle visible immédiatement
- [ ] Position verticale = pitch correct
- [ ] Couleur distincte

**Résultat**: ⏳ PASS / FAIL

---

### ✅ T11 - Rectangle s'allonge et s'arrête (3 min)

**Action**: Maintenir note ~500ms puis relâcher

**Vérifier**:
- [ ] Rectangle s'allonge pendant note
- [ ] Allongement fluide (60 FPS)
- [ ] Arrêt immédiat à NoteOff
- [ ] Longueur = durée note

**Résultat**: ⏳ PASS / FAIL

---

### ✅ T12 - Timeout 1 seconde (3 min)

**Action**: Jouer note courte + chronomètre

**Vérifier**:
- [ ] Rectangle reste visible après NoteOff
- [ ] Disparaît après ~1 seconde
- [ ] Timeout entre 0.9s et 1.1s

**Timeout mesuré**: _____ ms

**Résultat**: ⏳ PASS / FAIL

---

### ✅ T13 - Notes multiples (2 min)

**Action**: Jouer accord (C4 + E4 + G4)

**Vérifier**:
- [ ] 3 rectangles visibles simultanément
- [ ] Positions pitch différentes
- [ ] Alignés horizontalement

**Résultat**: ⏳ PASS / FAIL

---

### ✅ T14 - Stress test spam (5 min)

**Action**: Spam MIDI rapide pendant 30 secondes

**Vérifier**:
- [ ] Pas de crash
- [ ] UI reste responsive
- [ ] Rectangles s'affichent
- [ ] Timeout continue de fonctionner
- [ ] Mémoire ne monte pas indéfiniment

**Mémoire avant**: _____ MB
**Mémoire pendant**: _____ MB
**Mémoire après**: _____ MB

**Résultat**: ⏳ PASS / FAIL

---

### ✅ T15 - Fluidité 60 FPS (2 min)

**Action**: Note maintenue ~2 secondes

**Vérifier**:
- [ ] Allongement fluide sans saccades
- [ ] Pas de stutter
- [ ] Rendering stable

**Résultat**: ⏳ PASS / FAIL

---

## 📊 RÉSUMÉ

| Test | Statut | Critique |
|------|--------|----------|
| T10  | ⏳     | OUI      |
| T11  | ⏳     | OUI      |
| T12  | ⏳     | OUI      |
| T13  | ⏳     | OUI      |
| T14  | ⏳     | OUI      |
| T15  | ⏳     | NON      |

**PASS**: __ / 6
**FAIL**: __ / 6

---

## ✅ VALIDATION FINALE

**Sprint 3 OK si**:
- ✅ T10-T14 tous PASS
- ⚠️ T15 peut être PARTIAL (lag mineur toléré)

**Blocker si**:
- ❌ T10 FAIL (feature non-fonctionnelle)
- ❌ T14 FAIL avec crash (instabilité)

---

**Sprint 3 validé**: ⏳ OUI / NON

**Notes bugs**: [Liste rapide]

**Remplir rapport complet**: SPRINT3_QA_REPORT.md
