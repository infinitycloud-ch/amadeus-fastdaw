# PLAN TESTS SPRINT 7 - FASTDAW
# INTEGRATION VISUELLE ET FONCTIONNELLE 6 PISTES

QA: TINTIN
Date: 2025-11-18
Sprint: 7

==============================================================================
OBJECTIF
==============================================================================

Valider l'integration visuelle et fonctionnelle des 6 pistes.
Focus: Coherence UI-Backend, selection exclusive, etats visuels corrects.

Fonctionnalites ciblees:
- Selection exclusive (1 rectangle orange)
- Mute visible + validation backend
- Solo correct (autres mutees)
- Arm ON-AIR visible et persistant
- Volume slider + valeur affichee
- FX slots opens/closes (placeholder)
- MIDI selector change visible
- Backend setTrackVolume/Mute/Solo
- MIDI routing selected-track
- Pas de fuite memoire
- Export WAV fonctionne toujours

==============================================================================
SECTION 1 - TESTS UI INTEGRATION (T120-T126)
==============================================================================

T120 - SELECTION EXCLUSIVE
---------------------------
Priorite: P0
Type: UI/UX
Duree: 2 min

Procedure:
1. Creer 6 pistes
2. Cliquer Track 1
3. Verifier Track 1 rectangle orange
4. Cliquer Track 3
5. Verifier Track 3 rectangle orange
6. Verifier Track 1 rectangle normal (plus orange)

Verification:
- 1 seul rectangle orange a la fois
- Selection change visuellement
- Cliquer meme track garde selection

Critere PASS:
- Selection exclusive respectee

Critere FAIL:
- Multiple rectangles oranges
- Selection ne change pas


T121 - MUTE VISIBLE ET BACKEND STATE
-------------------------------------
Priorite: P0
Type: UI + Backend
Duree: 3 min

Procedure:
1. Track 1: cliquer bouton M (Mute)
2. Verifier UI:
   - Bouton M allume
   - Track grisee visuellement
3. Verifier Backend (logs):
   - Log "Track::setMute(true)"
   - Log "Track::isMuted() = true"
4. Toggle Mute OFF
5. Verifier UI + Backend coherents

Verification:
- UI montre etat mute
- Backend etat = UI etat
- Coherence totale

Critere PASS:
- UI et Backend synchronises

Critere FAIL:
- UI dit mute, backend dit non-mute


T122 - SOLO CORRECT (AUTRES MUTE)
----------------------------------
Priorite: P0
Type: UI + Backend
Duree: 3 min

Procedure:
1. Creer 3 tracks
2. Track 2: cliquer Solo
3. Verifier UI:
   - Bouton S Track 2 allume
   - Track 1, 3 grisees (mutees par solo)
4. Verifier Backend:
   - Track 2: isAudible = true
   - Track 1, 3: isAudible = false
5. Desolo Track 2
6. Verifier toutes audibles

Verification:
- Solo UI correct
- Backend solo logic correcte
- Autres tracks mutees

Critere PASS:
- Solo isole track, backend coherent

Critere FAIL:
- Autres tracks audibles


T123 - ARM ON-AIR VISIBLE ET PERSISTANT
----------------------------------------
Priorite: P0
Type: UI
Duree: 2 min

Procedure:
1. Track 3: cliquer bouton A (Arm)
2. Verifier UI:
   - Bouton A allume (rouge/ON-AIR)
   - Indicateur ON-AIR visible
3. Changer selection (cliquer Track 1)
4. Verifier Arm Track 3 toujours visible
5. Desarmer Track 3
6. Verifier Arm eteint

Verification:
- Arm visible clairement
- Arm persiste meme si track non-selectionnee
- Toggle fonctionne

Critere PASS:
- Arm visible et persistant

Critere FAIL:
- Arm invisible apres deselection


T124 - VOLUME SLIDER VISIBLE + VALEUR AFFICHEE
-----------------------------------------------
Priorite: P0
Type: UI
Duree: 2 min

Procedure:
1. Track 1: localiser Volume slider (vertical)
2. Drag slider a 50%
3. Verifier valeur affichee: 50% ou 0.5 ou -6dB
4. Drag slider a 0%
5. Verifier valeur: 0% ou -inf dB
6. Drag slider a 100%
7. Verifier valeur: 100% ou 0dB

Verification:
- Slider visible
- Valeur numerique affichee
- Valeur correspond position slider

Critere PASS:
- Slider + valeur coherents

Critere FAIL:
- Pas de valeur affichee
- Valeur incorrecte


T125 - FX SLOTS OPENS/CLOSES (PLACEHOLDER)
-------------------------------------------
Priorite: P0
Type: UI
Duree: 3 min

Procedure:
1. Track 1: localiser FX slots (4 slots inline)
2. Cliquer slot 1 (vide, placeholder)
3. Verifier menu/dialog ouvre
4. Fermer menu (ESC ou clic ailleurs)
5. Verifier menu ferme

Si plugin charge:
6. Cliquer nom plugin slot 1
7. Verifier fenetre plugin ouvre
8. Fermer fenetre plugin
9. Verifier fenetre ferme

Verification:
- FX slots clickables
- Menu/dialog ouvre/ferme
- Fenetre plugin ouvre/ferme (si plugin)

Critere PASS:
- Opens/closes fonctionne

Critere FAIL:
- Slots non-clickables
- Menu ne ferme pas


T126 - MIDI SELECTOR CHANGE VISIBLE
------------------------------------
Priorite: P0
Type: UI
Duree: 2 min

Procedure:
1. Track 1: localiser MIDI selector (haut droite track)
2. Cliquer MIDI selector
3. Verifier menu: All Channels, Ch1-Ch16
4. Selectionner Ch5
5. Verifier affichage: Ch5
6. Selectionner All Channels
7. Verifier affichage: All Channels

Verification:
- MIDI selector visible
- Menu 17 options
- Selection change affichage

Critere PASS:
- MIDI selector fonctionne, affichage correct

Critere FAIL:
- Pas de feedback visuel

==============================================================================
SECTION 2 - TESTS BACKEND INTEGRATION (T127-T132)
==============================================================================

T127 - setTrackVolume() FONCTIONNE
-----------------------------------
Priorite: P0
Type: Backend
Duree: 2 min

Procedure:
1. Track 1: setVolume(0.5f)
2. Verifier logs: "Track::setVolume(0.5)"
3. Verifier getVolume() = 0.5f
4. Jouer audio
5. Verifier niveau reduit (VU meter)

Verification:
- setVolume() accepte valeur
- getVolume() retourne meme valeur
- Audio affecte

Critere PASS:
- Volume fonctionne backend

Critere FAIL:
- getVolume() != setVolume()


T128 - setTrackMute() ETAT CORRECT
-----------------------------------
Priorite: P0
Type: Backend
Duree: 2 min

Procedure:
1. Track 1: setMute(true)
2. Verifier logs: "Track::setMute(true)"
3. Verifier isMuted() = true
4. Process audio
5. Verifier output = silence

Verification:
- setMute() change etat
- isMuted() retourne etat correct
- Audio mutee

Critere PASS:
- Mute backend coherent

Critere FAIL:
- isMuted() incorrect


T129 - setTrackSolo() ETAT CORRECT
-----------------------------------
Priorite: P0
Type: Backend
Duree: 3 min

Procedure:
1. Creer 3 tracks
2. Track 2: setSolo(true)
3. Mixer: updateSoloMuteLogic()
4. Verifier logs:
   - Track 0: isAudible = false
   - Track 1: isAudible = true (solo)
   - Track 2: isAudible = false

Verification:
- Solo logic correcte
- isAudible() correct pour toutes tracks
- Autres tracks mutees par solo

Critere PASS:
- Solo backend correct

Critere FAIL:
- isAudible() incorrect


T130 - SELECTED-TRACK MIDI ROUTING
-----------------------------------
Priorite: P0
Type: Backend
Duree: 3 min

Procedure:
1. Mode MIDI routing: SELECTED
2. Selectionner Track 2
3. Envoyer MIDI note
4. Verifier logs:
   - "MIDI routed to track 1" (index 1 = Track 2)
5. Changer selection Track 3
6. Envoyer MIDI note
7. Verifier "MIDI routed to track 2"

Verification:
- MIDI va uniquement a track selectionnee
- Routing suit selection
- Autres tracks ne recoivent pas

Critere PASS:
- MIDI routing selected-track OK

Critere FAIL:
- MIDI va a mauvaise track


T131 - AUCUNE FUITE MEMOIRE
----------------------------
Priorite: P0
Type: Robustesse
Duree: 5 min

Procedure:
1. Lancer FastDAW
2. Noter memoire initiale: ___ MB (Activity Monitor)
3. Pendant 5 minutes:
   - Creer/supprimer tracks
   - Toggle Mute/Solo/Arm
   - Changer selection
   - Modifier volume
4. Noter memoire finale: ___ MB
5. Delta = Memoire finale - Memoire initiale

Verification:
- Delta <100 MB
- Pas de croissance lineaire continue
- Memoire plateau apres activite

Critere PASS:
- Delta <100 MB

Critere FAIL:
- Croissance >100 MB
- Tendance lineaire (fuite)


T132 - EXPORT WAV RESTE OK
---------------------------
Priorite: P0
Type: Fonctionnel
Duree: 3 min

Procedure:
1. Track 1: charger instrument/audio
2. Jouer audio
3. Menu: File → Export WAV
4. Choisir destination: /tmp/test_s7.wav
5. Exporter
6. Verifier fichier existe
7. Lire fichier (lecteur audio)
8. Verifier audio correct

Verification:
- Export fonctionne
- Fichier WAV valide
- Audio identique lecture

Critere PASS:
- Export WAV fonctionne toujours

Critere FAIL:
- Export echoue
- Fichier corrompu

==============================================================================
RESUME PLAN TESTS SPRINT 7
==============================================================================

Total: 13 tests (T120-T132)

Section 1 - Tests UI Integration: 7 tests (T120-T126)
Section 2 - Tests Backend Integration: 6 tests (T127-T132)

Duree estimee totale: ~35 minutes

Tests P0 (bloqueurs): 13 tests
Tests manuels uniquement (pas de tests unitaires C++)

Tests UI obligatoires (commandant):
- T120: Selection exclusive
- T121: Mute visible + backend state
- T122: Solo correct
- T123: Arm ON-AIR visible
- T124: Volume slider + valeur
- T125: FX slots opens/closes
- T126: MIDI selector change

Tests Backend obligatoires (commandant):
- T127: setTrackVolume()
- T128: setTrackMute()
- T129: setTrackSolo()
- T130: Selected-Track MIDI routing
- T131: Aucune fuite memoire
- T132: Export WAV OK

==============================================================================
CRITERES VALIDATION SPRINT 7
==============================================================================

PASS Sprint 7 si:
- Tous tests P0 PASS (13/13)
- Selection exclusive fonctionne
- UI-Backend toujours synchronises
- MIDI routing selected-track correct
- Pas de fuite memoire
- Export WAV fonctionne

FAIL Sprint 7 si:
- Selection non-exclusive
- Desynchronisation UI-Backend
- MIDI routing casse
- Fuite memoire >100 MB
- Export WAV casse

GO avec reserves si:
- 1 test P1 FAIL (aucun P1 dans Sprint 7)
- Bugs mineurs UI cosmetiques

==============================================================================
FIN PLAN TESTS SPRINT 7
==============================================================================
