# PLAN TESTS SPRINT 8 - FASTDAW
# VALIDATION UI 6 PISTES + HOOKS BACKEND

QA: TINTIN
Date: 2025-11-18
Sprint: 8
Projet: /Users/studio_m3/moulinsart/projects/fastdaw

==============================================================================
OBJECTIF
==============================================================================

Valider integration UI 6 pistes avec hooks backend DUPONT1.

Verification:
- 6 pistes affichees correctement UI
- Controles UI (M/S/R, volume, MIDI selector) appellent backend
- Comportement Mute/Solo correct
- Routing MIDI vers pistes (mode SELECTED TRACK minimum)
- Aucun crash
- Export WAV fonctionne toujours
- Aucune regression backend

==============================================================================
SECTION 1 - TESTS UI AFFICHAGE (T140-T142)
==============================================================================

T140 - AFFICHAGE 6 PISTES
--------------------------
Priorite: P0
Type: UI/UX
Duree: 2 min

Procedure:
1. Lancer FastDAW Release
2. Observer interface principale

Verification:
- 6 strips de piste visibles
- Chaque piste identifiable (numero/nom)
- Layout vertical ou horizontal coherent
- Pas de chevauchement
- Scrolling fonctionne si necessaire
- Tous composants visibles par piste:
  - Boutons M/S/R
  - Volume fader
  - VU meter
  - MIDI selector

Critere PASS:
- 6 pistes completes affichees

Critere FAIL:
- <6 pistes visibles
- Composants manquants


T141 - SELECTION PISTE VISUELLE
--------------------------------
Priorite: P0
Type: UI
Duree: 2 min

Procedure:
1. Cliquer Track 1
2. Observer highlight (rectangle orange ou equivalent)
3. Cliquer Track 2, 3, 4, 5, 6 successivement

Verification:
- Clic change selection visuellement
- 1 seule piste highlighted a la fois
- Highlight clair et visible
- Selection persiste

Critere PASS:
- Selection exclusive visible

Critere FAIL:
- Multi-selection
- Pas de feedback visuel


T142 - COMPOSANTS UI PAR PISTE
-------------------------------
Priorite: P0
Type: UI
Duree: 3 min

Procedure:
1. Pour chaque piste (1-6):
   - Localiser bouton M (Mute)
   - Localiser bouton S (Solo)
   - Localiser bouton R/A (Record/Arm)
   - Localiser volume fader (slider vertical)
   - Localiser VU meter
   - Localiser MIDI selector (dropdown)

Verification:
- Tous composants presents par piste
- Composants alignes verticalement
- Labels clairs (M/S/R)
- Volume fader draggable
- VU meter anime
- MIDI selector clickable

Critere PASS:
- Tous composants presents et fonctionnels

Critere FAIL:
- Composants manquants
- Composants non-interactifs

==============================================================================
SECTION 2 - TESTS UI CONTROLES → BACKEND (T143-T147)
==============================================================================

T143 - BOUTON MUTE → setTrackMuted()
-------------------------------------
Priorite: P0
Type: UI→Backend
Duree: 3 min

Procedure:
1. Lancer FastDAW Debug (logs actifs)
2. Track 1: cliquer bouton M
3. Observer logs console

Verification Backend:
- Log "setTrackMuted(0, true)" present (index 0 = Track 1)
- Log "Track 0: muted = true"
- Pas d'erreur

4. Re-cliquer M (toggle OFF)
5. Observer logs:
   - Log "setTrackMuted(0, false)"

6. Tester sur Track 3:
   Cliquer M
   - Log "setTrackMuted(2, true)" (index 2 = Track 3)

Verification Audio:
- Jouer signal sur Track 1 mutee
- Audio silencieuse effectivement

Critere PASS:
- setTrackMuted() appele avec bon index
- Audio mutee effectivement

Critere FAIL:
- Pas de log setTrackMuted
- Mauvais index piste


T144 - BOUTON SOLO → setTrackSolo()
------------------------------------
Priorite: P0
Type: UI→Backend
Duree: 3 min

Procedure:
1. Track 2: cliquer bouton S
2. Observer logs:
   - Log "setTrackSolo(1, true)" (index 1 = Track 2)
   - Log "updateSoloMuteLogic()"

Verification:
- Autres pistes mutees par solo
- Log "Track 0: audible = false"
- Log "Track 1: audible = true" (solo)
- Log "Track 2-5: audible = false"

3. Desolo Track 2
4. Observer logs:
   - Log "setTrackSolo(1, false)"
   - Log "All tracks: audible = true"

Critere PASS:
- setTrackSolo() appele
- Solo logic backend correcte

Critere FAIL:
- Pas de log setTrackSolo
- Solo logic incorrecte


T145 - VOLUME FADER → setTrackVolume()
---------------------------------------
Priorite: P0
Type: UI→Backend
Duree: 3 min

Procedure:
1. Track 1: drag volume fader a 50%
2. Observer logs:
   - Log "setTrackVolume(0, 0.5)" ou equivalent

3. Drag fader a 0%
   - Log "setTrackVolume(0, 0.0)"

4. Drag fader a 100%
   - Log "setTrackVolume(0, 1.0)"

5. Tester sur Track 4:
   Drag fader a 75%
   - Log "setTrackVolume(3, 0.75)"

Verification Audio:
- Jouer signal test 440 Hz
- Volume change audible

Critere PASS:
- setTrackVolume() appele avec valeur correcte [0.0, 1.0]
- Audio volume change

Critere FAIL:
- Pas de log setTrackVolume
- Valeur hors range


T146 - RECORD ARM → setTrackArmed()
------------------------------------
Priorite: P0
Type: UI→Backend
Duree: 2 min

Procedure:
1. Track 3: cliquer bouton R/A (Arm)
2. Observer logs:
   - Log "setTrackArmed(2, true)" (index 2 = Track 3)

3. Verifier indicateur ON-AIR visible UI
4. Desarmer Track 3
   - Log "setTrackArmed(2, false)"

Critere PASS:
- setTrackArmed() appele
- Indicateur ON-AIR visible

Critere FAIL:
- Pas de log setTrackArmed


T147 - MIDI SELECTOR → setTrackMidiInput()
-------------------------------------------
Priorite: P0
Type: UI→Backend
Duree: 3 min

Procedure:
1. Track 1: cliquer MIDI selector dropdown
2. Observer menu sources disponibles:
   - "All Channels"
   - "Ch1" - "Ch16"
   - Sources MIDI hardware (ex: "CASIO", "Virtual")

3. Selectionner "CASIO"
4. Observer logs:
   - Log "setTrackMidiInput(0, 'CASIO')" ou ID source

5. Selectionner "Ch5"
   - Log "setTrackMidiInput(0, 'Ch5')" ou equivalent

6. Tester sur Track 2:
   Selectionner "Virtual"
   - Log "setTrackMidiInput(1, 'Virtual')"

Verification MIDI:
- Envoyer MIDI depuis source CASIO
- Seule Track 1 recoit MIDI
- Track 2 ne recoit pas (source differente)

Critere PASS:
- setTrackMidiInput() appele avec bon index piste
- Source MIDI correcte

Critere FAIL:
- Pas de log setTrackMidiInput
- MIDI va a mauvaise piste

==============================================================================
SECTION 3 - TESTS COMPORTEMENT MUTE/SOLO (T148-T149)
==============================================================================

T148 - MUTE COMPORTEMENT
-------------------------
Priorite: P0
Type: Fonctionnel
Duree: 3 min

Procedure:
1. Jouer signal sine 440 Hz sur Track 1, 2, 3
2. Mute Track 2
3. Ecouter audio

Verification:
- Track 1, 3 audibles
- Track 2 silencieuse
- VU meter Track 2 a -inf dB

4. Mute Track 1 et Track 3
   - Toutes tracks silencieuses
   - Master output silence

5. Unmute Track 2
   - Track 2 audible
   - Track 1, 3 toujours silencieuses

Critere PASS:
- Mute coupe uniquement piste concernee

Critere FAIL:
- Mute affecte autres pistes
- Audio audible malgre mute


T149 - SOLO COMPORTEMENT EXCLUSIF
----------------------------------
Priorite: P0
Type: Fonctionnel
Duree: 3 min

Procedure:
1. Jouer audio sur Track 1, 2, 3
2. Solo Track 2

Verification:
- Seule Track 2 audible
- Track 1, 3 mutees automatiquement (par solo)
- VU meters Track 1, 3 a -inf dB
- Bouton S Track 2 allume

3. Solo Track 4 (en plus de Track 2)
   - Track 2 ET Track 4 audibles
   - Track 1, 3, 5, 6 mutees

4. Desolo toutes tracks
   - Toutes tracks audibles (si non-mutees manuellement)

Critere PASS:
- Solo exclusif (autres mutees)
- Multi-solo possible (2+ solos = audibles)

Critere FAIL:
- Solo n'affecte pas autres pistes
- Desolo ne restaure pas

==============================================================================
SECTION 4 - TESTS ROUTING MIDI (T150-T151)
==============================================================================

T150 - ROUTING MIDI MODE SELECTED TRACK
----------------------------------------
Priorite: P0
Type: Fonctionnel
Duree: 3 min

Procedure:
1. Mode MIDI routing: SELECTED TRACK (par defaut)
2. Selectionner Track 1 (cliquer)
3. Envoyer MIDI note (clavier MIDI ou virtuel)

Verification:
- Seule Track 1 recoit MIDI
- Log "MIDI routed to track 0"
- Track 2-6 ne recoivent pas MIDI

4. Selectionner Track 3
5. Envoyer MIDI note
   - Seule Track 3 recoit MIDI
   - Log "MIDI routed to track 2"

Critere PASS:
- MIDI va uniquement a piste selectionnee

Critere FAIL:
- MIDI va a toutes pistes
- MIDI va a mauvaise piste


T151 - ROUTING MIDI PAR SOURCE
-------------------------------
Priorite: P1
Type: Fonctionnel
Duree: 3 min

Procedure:
1. Track 1: MIDI selector → "CASIO"
2. Track 2: MIDI selector → "Virtual"
3. Envoyer MIDI depuis CASIO

Verification:
- Seule Track 1 recoit MIDI
- Track 2 ne recoit pas

4. Envoyer MIDI depuis Virtual
   - Seule Track 2 recoit MIDI
   - Track 1 ne recoit pas

Critere PASS:
- Chaque piste recoit uniquement sa source

Critere FAIL:
- Mauvais routage source

==============================================================================
SECTION 5 - TESTS ROBUSTESSE (T152-T153)
==============================================================================

T152 - AUCUN CRASH INTERACTIONS UI
-----------------------------------
Priorite: P0
Type: Robustesse
Duree: 5 min

Procedure:
1. Pendant 3 minutes, faire rapidement:
   - Cliquer M/S/R sur pistes 1-6 aleatoirement
   - Drag volume faders
   - Changer selection piste
   - Changer MIDI selectors
   - Jouer audio simultanement

Verification:
- Aucun crash
- UI responsive
- Pas de freeze
- Logs sans erreur CRITICAL

Critere PASS:
- 3 minutes sans crash

Critere FAIL:
- Crash
- Freeze UI >2 sec


T153 - BUILD PROPRE
--------------------
Priorite: P0
Type: Build
Duree: 2 min

Procedure:
1. Build Debug:
   cmake -B build_debug -DCMAKE_BUILD_TYPE=Debug
   cmake --build build_debug

2. Build Release:
   cmake -B build_release -DCMAKE_BUILD_TYPE=Release
   cmake --build build_release

Verification:
- Build Debug: 0 erreur
- Build Release: 0 erreur
- Warnings: <10 (acceptable)

Critere PASS:
- Builds propres

Critere FAIL:
- Erreur compilation
- >20 warnings

==============================================================================
SECTION 6 - TESTS NON-REGRESSION (T154-T155)
==============================================================================

T154 - EXPORT WAV TOUJOURS OK
------------------------------
Priorite: P0
Type: Non-regression
Duree: 3 min

Procedure:
1. Jouer audio sur Track 1
2. Menu: File → Export WAV
3. Exporter: /tmp/test_sprint8.wav

Verification:
- Export reussit
- Fichier cree
- Taille >0 bytes
- Format WAV valide (file command)
- Audio identique lecture

Critere PASS:
- Export WAV fonctionne

Critere FAIL:
- Export echoue
- Fichier corrompu


T155 - TESTS BACKEND EXISTANTS PASS
------------------------------------
Priorite: P0
Type: Non-regression
Duree: 5 min

Procedure:
1. Lancer tous tests backend:
   ./build_debug/fastdaw_tests

Verification:
- Tous tests precedents PASS
- Tests Sprint 1-7 toujours OK
- Aucune regression

Critere PASS:
- Tous tests existants PASS

Critere FAIL:
- 1+ test echoue (regression)

==============================================================================
RESUME PLAN TESTS SPRINT 8
==============================================================================

Total: 16 tests (T140-T155)

Section 1 - Tests UI Affichage: 3 tests (T140-T142)
Section 2 - Tests UI→Backend: 5 tests (T143-T147)
Section 3 - Tests Mute/Solo: 2 tests (T148-T149)
Section 4 - Tests Routing MIDI: 2 tests (T150-T151)
Section 5 - Tests Robustesse: 2 tests (T152-T153)
Section 6 - Tests Non-regression: 2 tests (T154-T155)

Duree estimee totale: ~40 minutes

Tests P0 (bloqueurs): 14 tests
Tests P1 (importants): 1 test

Focus critique:
- Verification hooks UI→Backend (T143-T147)
- Comportement Mute/Solo correct (T148-T149)
- MIDI routing SELECTED TRACK (T150)

==============================================================================
CRITERES SUCCES SPRINT 8
==============================================================================

OBLIGATOIRES (P0):
- 6 pistes visibles et interactives
- Mute/Solo/Volume/MIDI par piste fonctionnels
- UI appelle setTrackMuted/Solo/Volume/Armed/MidiInput correctement
- Routing MIDI SELECTED TRACK fonctionne
- Aucun crash
- Build propre
- Export WAV OK
- Aucune regression tests existants

OPTIONNELS (P1):
- Routing MIDI par source (T151)
- Edge cases documentes

==============================================================================
FIN PLAN TESTS SPRINT 8
==============================================================================
