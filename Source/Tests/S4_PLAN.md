# PLAN DE TEST QA - SPRINT 4 MIXER / TRACK UI + BACKEND

**Date**: 2025-11-17
**QA Engineer**: TINTIN
**Sprint**: 4 - Mixer / Track UI + Backend Integration
**Statut**: 🟡 PRÉPARATION

---

## 📋 RÉSUMÉ SPRINT 4

**Objectif**: Valider l'intégration UI ↔ Backend pour Track component

**Composants testés**:
- **Backend**: Track (mute/solo/arm/volume + RMS/Peak)
- **UI**: Track UI (boutons M/S/A, slider volume, FX, Loop, VU meter)
- **Intégration**: Callbacks UI → Backend

**Type de tests**:
- Build & intégration
- Tests fonctionnels UI/Backend (validation manuelle + logs)
- Tests robustesse (crash safety, fuites mémoire)

---

## 🎯 SCOPE DE TEST

### 1. Build & Intégration (T16-T18)
- ✅ Build Debug + Release sans erreur
- ✅ FastDAW.app lance sans crash
- ✅ Pas de dépendances inattendues

### 2. Tests Fonctionnels UI/Backend (T19-T26)
- ✅ Mute: toggle UI → `Track::setMuted(bool)`
- ✅ Solo: toggle UI → backend (cohérence)
- ✅ Arm/OnAir: état visuel + toggles rapides
- ✅ Volume slider: clamp [0.0, 1.0] + mouvements rapides
- ✅ FX Slot: fenêtre plugin placeholder (ouverture/fermeture)
- ✅ Loop: toggle ON/OFF cohérent
- ✅ VU Meter: animation fluide, pas de blocage UI
- ✅ Intégration complète: multi-tracks simultanées

### 3. Tests Robustesse (T27-T30)
- ✅ Clics rapides simultanés (stress UI)
- ✅ Fuite mémoire (run longue durée)
- ✅ Logs/Asserts: aucun warning critique
- ✅ Performance UI: 60 FPS maintenu

---

## 🧪 CAS DE TEST DÉTAILLÉS

## SECTION 1 - BUILD & INTÉGRATION

### T16 - Build Debug + Release réussissent

**Priorité**: P0
**Type**: Build
**Composant**: Projet complet

**Procédure**:
```bash
# Build Debug
cd /Users/studio_m3/moulinsart/projects/fastdaw
cmake -B build_debug -DCMAKE_BUILD_TYPE=Debug
cmake --build build_debug

# Build Release
cmake -B build_release -DCMAKE_BUILD_TYPE=Release
cmake --build build_release
```

**Résultat attendu**:
- ✅ Compilation Debug: 0 erreur
- ✅ Compilation Release: 0 erreur
- ✅ Warnings: ≤5 warnings mineurs acceptables
- ✅ Binaires générés: `build_debug/fastdaw`, `build_release/fastdaw`

**Critères PASS**:
- Build Debug complète sans erreur
- Build Release complète sans erreur
- Aucun warning critique (type conversions, undefined behavior)

**Critères FAIL**:
- Erreur compilation
- Linking failed
- >20 warnings

---

### T17 - FastDAW.app lance sans crash

**Priorité**: P0
**Type**: Intégration
**Composant**: Application complète

**Procédure**:
```bash
# Lancer Debug
./build_debug/fastdaw

# Observer pendant 30 secondes
# Fermer proprement (Cmd+Q ou menu File→Quit)

# Répéter avec Release
./build_release/fastdaw
```

**Résultat attendu**:
- ✅ Application démarre < 5 secondes
- ✅ Fenêtre principale visible
- ✅ Track UI visible dans interface
- ✅ Aucun crash au démarrage
- ✅ Fermeture propre sans crash

**Critères PASS**:
- Lancement Debug + Release OK
- Pas de crash pendant 30s idle
- Fermeture propre

**Critères FAIL**:
- Crash au lancement
- Fenêtre ne s'affiche pas
- Crash à la fermeture

---

### T18 - Pas de dépendances inattendues

**Priorité**: P1
**Type**: Intégration
**Composant**: Build system

**Procédure**:
```bash
# Lister dépendances dynamiques (macOS)
otool -L build_release/fastdaw

# Ou (Linux)
ldd build_release/fastdaw
```

**Résultat attendu**:
- ✅ Dépendances attendues uniquement:
  - System libs (libc++, libSystem)
  - JUCE frameworks
  - Audio frameworks (CoreAudio, CoreMIDI sur macOS)
- ❌ Pas de libs inattendues (ex: boost, Qt, etc.)

**Critères PASS**:
- Seulement dépendances JUCE + system
- Pas de libs tierces non-validées

**Critères FAIL**:
- Dépendances non-autorisées présentes

---

## SECTION 2 - TESTS FONCTIONNELS UI/BACKEND

### T19 - Mute toggle UI → Backend

**Priorité**: P0
**Type**: Fonctionnel
**Composant**: Track UI → Track backend

**Procédure**:
1. Lancer FastDAW (Release mode)
2. Activer logs console si disponible
3. Cliquer sur bouton **M** (Mute)
4. Observer état visuel + logs
5. Cliquer à nouveau sur **M**
6. Répéter 5 fois rapidement

**Résultat attendu**:

**1er clic (Mute ON)**:
- ✅ Bouton **M** change d'état visuel (surbrillance/couleur)
- ✅ Log console: "Track::setMuted(true)" ou équivalent
- ✅ Backend state: `Track::isMuted() == true`

**2e clic (Mute OFF)**:
- ✅ Bouton **M** retourne à état normal
- ✅ Log console: "Track::setMuted(false)"
- ✅ Backend state: `Track::isMuted() == false`

**Clics rapides**:
- ✅ État visuel synchronisé avec backend
- ✅ Pas de crash
- ✅ Pas de désynchronisation UI/Backend

**Critères PASS**:
- Toggle fonctionne correctement
- État UI = état backend
- Clics rapides gérés sans crash

**Critères FAIL**:
- Bouton ne change pas d'état
- Backend non-appelé (pas de log)
- Crash lors toggles rapides
- Désynchronisation UI/Backend

---

### T20 - Solo toggle UI → Backend

**Priorité**: P0
**Type**: Fonctionnel
**Composant**: Track UI → Track backend

**Procédure**:
1. Cliquer sur bouton **S** (Solo)
2. Observer état visuel + logs
3. Cliquer à nouveau
4. Répéter toggles

**Résultat attendu**:
- ✅ Bouton **S** toggle état visuel
- ✅ Log: "Track::setSolo(true/false)"
- ✅ Backend cohérent: `Track::isSolo()` retourne état correct
- ✅ Pas de crash backend même si solo n'a pas d'effet audio (MVP)

**Critères PASS**:
- Toggle visuel OK
- Backend appelé correctement
- Pas de crash

**Critères FAIL**:
- Backend non-appelé
- Crash lors toggle
- État incohérent

---

### T21 - Arm / On Air état visuel + toggles rapides

**Priorité**: P0
**Type**: Fonctionnel + Robustesse
**Composant**: Track UI

**Procédure**:
1. Cliquer sur **A** (Arm/On Air)
2. Observer état visuel (bordure, couleur, indicateur)
3. Cliquer 10 fois rapidement (spam)
4. Observer stabilité

**Résultat attendu**:

**État visuel**:
- ✅ Bordure ou couleur change clairement (ex: rouge = On Air)
- ✅ Indicateur visuel distinct et lisible

**Toggles rapides**:
- ✅ Pas de crash
- ✅ État visuel suit correctement (même si rapide)
- ✅ Pas de freeze UI

**Critères PASS**:
- État visuel clair et distinct
- 10 toggles rapides sans crash
- UI reste responsive

**Critères FAIL**:
- État visuel ambigu ou invisible
- Crash lors spam
- Freeze UI

---

### T22 - Volume slider clamp + mouvements rapides

**Priorité**: P0
**Type**: Fonctionnel + Robustesse
**Composant**: Track UI → Track backend

**Procédure**:
1. Déplacer slider volume lentement de 0% à 100%
2. Observer valeur backend (logs ou debug)
3. Tester valeurs extrêmes:
   - Slider à 0%
   - Slider à 100%
4. Mouvements rapides (drag rapide haut-bas 10 fois)
5. Observer cohérence

**Résultat attendu**:

**Clamp [0.0, 1.0]**:
- ✅ Slider à 0% → `Track::setVolume(0.0)`
- ✅ Slider à 100% → `Track::setVolume(1.0)`
- ✅ Slider à 50% → `Track::setVolume(~0.5)`
- ✅ Pas de valeurs < 0.0 ou > 1.0

**Mouvements rapides**:
- ✅ Pas de glitch audio (si audio actif)
- ✅ Pas de crash
- ✅ Slider reste responsive
- ✅ Valeurs cohérentes (pas de sauts bizarres)

**Critères PASS**:
- Clamp fonctionnel [0.0, 1.0]
- Mouvements rapides gérés sans crash
- Pas de glitch UI

**Critères FAIL**:
- Valeurs hors range [0.0, 1.0]
- Crash lors mouvements rapides
- Slider bloqué ou non-responsive

---

### T23 - FX Slot fenêtre plugin placeholder

**Priorité**: P0
**Type**: Fonctionnel
**Composant**: Track UI → Plugin window

**Procédure**:
1. Cliquer sur slot **FX** (ou bouton FX)
2. Observer ouverture fenêtre
3. Fermer fenêtre
4. Répéter ouverture/fermeture 5 fois
5. Laisser fenêtre ouverte 30 secondes
6. Fermer

**Résultat attendu**:

**1er clic (ouverture)**:
- ✅ Fenêtre placeholder s'ouvre
- ✅ Contenu visible (même si placeholder vide)
- ✅ Fenêtre positionnable/redimensionnable (si applicable)

**2e clic (fermeture)**:
- ✅ Fenêtre se ferme proprement
- ✅ Pas de fenêtre "fantôme" restante

**Ouvertures/fermetures multiples**:
- ✅ Pas de fuite mémoire (vérifier Activity Monitor)
- ✅ Pas de crash après 5 cycles
- ✅ Fenêtre s'ouvre toujours correctement

**Critères PASS**:
- Fenêtre s'ouvre et se ferme proprement
- 5 cycles ouverture/fermeture sans crash
- Pas de fuite mémoire évidente

**Critères FAIL**:
- Fenêtre ne s'ouvre pas
- Crash lors fermeture
- Fuite mémoire (>50 MB après 5 cycles)
- Fenêtres fantômes

---

### T24 - Loop toggle ON/OFF cohérent

**Priorité**: P1
**Type**: Fonctionnel
**Composant**: Track UI

**Procédure**:
1. Cliquer sur bouton/indicateur **Loop**
2. Observer état visuel (texte, couleur)
3. Cliquer à nouveau
4. Vérifier cohérence état

**Résultat attendu**:
- ✅ État ON: texte/couleur indique "Loop ON"
- ✅ État OFF: retour à état normal
- ✅ Toggle ne casse rien (pas de crash)
- ✅ Texte cohérent avec état

**Critères PASS**:
- Toggle visuel clair
- Pas de crash
- Cohérence état

**Critères FAIL**:
- Texte/état incohérent
- Crash lors toggle

---

### T25 - VU Meter animation + pas de blocage UI

**Priorité**: P0
**Type**: Performance + Fonctionnel
**Composant**: Track UI (VU meter)

**Procédure**:
1. Jouer audio ou générer signal (si applicable)
2. Observer VU meter pendant 30 secondes
3. Vérifier animation fluide
4. Interagir avec UI pendant VU actif (cliquer boutons, déplacer slider)
5. Mesurer frame rate UI (observation visuelle)

**Résultat attendu**:

**Animation VU**:
- ✅ Niveaux RMS/Peak s'affichent
- ✅ Animation fluide (pas de saccades)
- ✅ Rafraîchissement raisonnable (~30-60 Hz)

**Pas de blocage UI**:
- ✅ Boutons restent cliquables pendant VU actif
- ✅ Slider volume responsive
- ✅ UI globale reste fluide (≥30 FPS)
- ✅ Pas de freeze UI

**Critères PASS**:
- VU meter animé correctement
- UI reste responsive
- Frame rate ≥30 FPS

**Critères FAIL**:
- VU meter ne bouge pas
- UI freeze pendant VU
- Frame rate <20 FPS
- Crash

---

### T26 - Intégration complète multi-tracks

**Priorité**: P0
**Type**: Intégration
**Composant**: Mixer complet

**Procédure**:
1. Si multi-tracks supportées: créer 3-4 tracks
2. Pour chaque track:
   - Toggle Mute
   - Toggle Solo
   - Ajuster volume
   - Observer VU meter
3. Vérifier que toutes fonctionnalités coexistent sans conflit
4. Observer stabilité globale

**Résultat attendu**:
- ✅ Chaque track indépendante (mute track 1 n'affecte pas track 2)
- ✅ Pas d'interférence entre contrôles
- ✅ VU meters de tous les tracks fonctionnent simultanément
- ✅ Pas de crash avec 4 tracks actives

**Critères PASS**:
- Multi-tracks fonctionnent indépendamment
- Pas de crash
- Cohérence globale

**Critères FAIL**:
- Contrôles interagissent de manière inattendue
- Crash avec >2 tracks
- Comportement incohérent

---

## SECTION 3 - TESTS ROBUSTESSE

### T27 - Clics rapides simultanés (stress UI)

**Priorité**: P1
**Type**: Robustesse
**Composant**: Track UI global

**Procédure**:
1. Pendant 10 secondes:
   - Cliquer rapidement et aléatoirement sur M, S, A, FX, Loop
   - Déplacer slider volume rapidement
   - Alterner entre tous les contrôles
2. Observer stabilité
3. Vérifier logs erreurs

**Résultat attendu**:
- ✅ Pas de crash
- ✅ UI reste responsive
- ✅ Pas de deadlock
- ✅ Pas d'erreur console critique

**Critères PASS**:
- 10 secondes spam sans crash
- UI responsive
- Aucune erreur critique

**Critères FAIL**:
- Crash
- Freeze UI >2 secondes
- Erreurs assertion/crash logs

---

### T28 - Fuite mémoire (run longue durée)

**Priorité**: P1
**Type**: Robustesse
**Composant**: Application complète

**Procédure**:
1. Lancer FastDAW
2. Mesurer mémoire initiale (Activity Monitor)
3. Pendant 5 minutes:
   - Jouer audio (si possible)
   - Toggle boutons aléatoirement
   - Ouvrir/fermer FX windows
   - Déplacer sliders
4. Mesurer mémoire après 5 minutes
5. Observer tendance

**Résultat attendu**:
- ✅ Mémoire augmente légèrement au début puis se stabilise
- ✅ Pas de croissance linéaire continue
- ✅ Augmentation < 50 MB après 5 minutes

**Métriques**:
| Temps | Mémoire | Delta  |
|-------|---------|--------|
| 0 min | ⏳ MB   | -      |
| 1 min | ⏳ MB   | ⏳ MB  |
| 5 min | ⏳ MB   | ⏳ MB  |

**Critères PASS**:
- Mémoire stable ou augmentation <50 MB
- Pas de croissance linéaire

**Critères FAIL**:
- Augmentation >100 MB en 5 min
- Croissance continue linéaire (fuite évidente)

---

### T29 - Logs/Asserts: aucun warning critique

**Priorité**: P1
**Type**: Robustesse
**Composant**: Logs système

**Procédure**:
1. Lancer FastDAW en mode Debug
2. Rediriger stdout/stderr vers fichier:
   ```bash
   ./build_debug/fastdaw 2>&1 | tee fastdaw_logs.txt
   ```
3. Utiliser application normalement (2 minutes)
4. Fermer application
5. Analyser `fastdaw_logs.txt`

**Résultat attendu**:
- ✅ Pas d'assertion failed
- ✅ Pas de "ERROR" / "CRITICAL"
- ⚠️ Warnings mineurs acceptables (ex: deprecated API)

**Critères PASS**:
- Aucune assertion failed
- Aucun ERROR/CRITICAL
- Warnings < 5 et non-critiques

**Critères FAIL**:
- Assertion failed présente
- Erreurs critiques loggées
- >10 warnings

---

### T30 - Performance UI: 60 FPS maintenu

**Priorité**: P2
**Type**: Performance
**Composant**: Rendering UI

**Procédure**:
1. Lancer FastDAW
2. Activer VU meters (jouer audio si possible)
3. Observer fluidité UI visuellement
4. Si possible, activer FPS counter (debug mode)
5. Mesurer frame rate pendant 30 secondes

**Résultat attendu**:
- ✅ UI fluide visuellement
- ✅ VU meters animés sans saccades
- ✅ Frame rate ≥30 FPS (idéal 60 FPS)
- ✅ Pas de stutter lors interactions

**Critères PASS**:
- Frame rate ≥30 FPS
- Fluidité visuelle acceptable
- Pas de stutter majeur

**Critères FAIL**:
- Frame rate <20 FPS
- Stutter constant
- UI saccadée

---

## 📊 RÉSUMÉ CAS DE TEST

### Build & Intégration
| ID  | Test Case                     | Priorité | Type        | Durée |
|-----|-------------------------------|----------|-------------|-------|
| T16 | Build Debug + Release OK      | P0       | Build       | 3 min |
| T17 | FastDAW.app lance sans crash  | P0       | Intégration | 2 min |
| T18 | Pas de dépendances bizarres   | P1       | Intégration | 2 min |

### Tests Fonctionnels UI/Backend
| ID  | Test Case                     | Priorité | Type        | Durée |
|-----|-------------------------------|----------|-------------|-------|
| T19 | Mute toggle UI → Backend      | P0       | Fonctionnel | 3 min |
| T20 | Solo toggle UI → Backend      | P0       | Fonctionnel | 2 min |
| T21 | Arm/OnAir état visuel         | P0       | Fonctionnel | 2 min |
| T22 | Volume slider clamp + rapide  | P0       | Fonctionnel | 3 min |
| T23 | FX Slot fenêtre plugin        | P0       | Fonctionnel | 3 min |
| T24 | Loop toggle cohérent          | P1       | Fonctionnel | 2 min |
| T25 | VU Meter animation fluide     | P0       | Performance | 3 min |
| T26 | Intégration multi-tracks      | P0       | Intégration | 5 min |

### Tests Robustesse
| ID  | Test Case                     | Priorité | Type        | Durée |
|-----|-------------------------------|----------|-------------|-------|
| T27 | Clics rapides simultanés      | P1       | Robustesse  | 2 min |
| T28 | Fuite mémoire (5 min run)     | P1       | Robustesse  | 6 min |
| T29 | Logs/Asserts propres          | P1       | Robustesse  | 3 min |
| T30 | Performance UI 60 FPS         | P2       | Performance | 2 min |

**Total**: 15 tests, ~43 minutes

---

## ✅ CRITÈRES SUCCÈS SPRINT 4

**Sprint 4 VALIDÉ si**:
- ✅ T16-T17 PASS (build + lancement)
- ✅ T19-T23, T25 PASS (fonctionnalités core UI/Backend)
- ✅ T26 PASS (intégration multi-tracks)
- ✅ T27-T28 PASS (robustesse crash + mémoire)
- ⚠️ T18, T24, T29, T30 peuvent être PARTIAL

**BLOCKER si**:
- ❌ T16 FAIL (build échoue)
- ❌ T17 FAIL (crash au lancement)
- ❌ T19-T22 FAIL (fonctionnalités core cassées)
- ❌ T27 FAIL avec crash (instabilité critique)

---

## 🔧 CONFIGURATION REQUISE

### Build
- CMake ≥3.15
- Compilateur C++17 (Clang/GCC/MSVC)
- JUCE installé et configuré

### Runtime
- macOS 10.15+ / Linux / Windows 10+
- Audio interface (optionnel pour VU meters)
- MIDI input (optionnel)

### Outils monitoring
- Activity Monitor / Task Manager (mémoire)
- Console / Terminal (logs)
- Chronomètre (durées test)

---

## 📝 PROCÉDURE EXÉCUTION

### Avant tests
```bash
# Build Debug
cd /Users/studio_m3/moulinsart/projects/fastdaw
cmake -B build_debug -DCMAKE_BUILD_TYPE=Debug
cmake --build build_debug

# Build Release
cmake -B build_release -DCMAKE_BUILD_TYPE=Release
cmake --build build_release
```

### Checklist pré-test
- [ ] Builds Debug + Release terminés
- [ ] Activity Monitor ouvert (monitoring mémoire)
- [ ] Terminal prêt pour logs
- [ ] Audio/MIDI configuré (si applicable)

### Pendant tests
1. Exécuter T16-T30 dans l'ordre
2. Noter résultats dans `S4_REPORT.md`
3. Capturer logs dans `S4_UI_TESTS.txt` et `S4_BACKEND_TESTS.txt`
4. Screenshots pour bugs visuels

### Après tests
- [ ] Remplir `S4_REPORT.md` complet
- [ ] Créer tickets bugs si FAIL
- [ ] Valider avec Minh-Tam

---

## 🐛 TEMPLATE BUGS

```
### Bug #[N]: [TITRE]
- **Sévérité**: [CRITIQUE / MAJEUR / MINEUR]
- **Composant**: [Track UI / Backend / Intégration]
- **Test**: T[XX]
- **Build**: [Debug / Release]
- **Description**: [Description détaillée]
- **Reproduction**:
  1. [Étape 1]
  2. [Étape 2]
- **Impact**: [Impact utilisateur/système]
- **Logs**: [Extrait logs pertinents]
- **Screenshot**: [Si applicable]
- **Recommandation**: [Fix suggéré]
- **Assigné à**: [DUPONT1 / DUPONT2]
```

---

**Signature QA**: TINTIN
**Version plan**: Sprint 4 - v1.0
**Date**: 2025-11-17
