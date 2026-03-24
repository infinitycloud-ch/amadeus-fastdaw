# PLAN TESTS SPRINT 6 - FASTDAW
# MOTEUR AUDIO MULTIPISTE + UI CONTROLE

QA: TINTIN
Date: 2025-11-18
Sprint: 6

==============================================================================
OBJECTIF
==============================================================================

Valider le moteur audio multipiste (6 pistes) et l'UI de controle complete.

Fonctionnalites ciblees:
- Chargement 6 pistes simultanees
- Plugins VST (Pianoteq, Compresseur, Limiteur)
- Controles Mute/Solo/Armed
- MIDI routing (Selected, Armed, Channel Map)
- Metering (pistes + master)
- Robustesse (crash tests)

==============================================================================
SECTION 1 - TESTS MULTIPISTE (T100-T102)
==============================================================================

T100 - CHARGEMENT 6 PISTES
--------------------------
Priorite: P0
Type: Fonctionnel
Duree: 3 min

Procedure:
1. Lancer FastDAW
2. Creer 6 pistes
3. Verifier toutes visibles dans UI

Verification:
- 6 pistes affichees
- Chaque piste identifiable (numero/nom)
- UI scrollable si necessaire
- Pas de crash

Critere PASS:
- 6 pistes chargees et visibles

Critere FAIL:
- <6 pistes visibles
- Crash


T101 - LATENCE STABLE PIANOTEQ
-------------------------------
Priorite: P0
Type: Performance
Duree: 5 min

Procedure:
1. Track 1: charger Pianoteq VST
2. Ouvrir Pianoteq UI
3. Jouer notes MIDI (clavier MIDI ou Piano Roll)
4. Mesurer latence percue

Verification:
- Latence <20ms (inaudible)
- Latence stable (pas de variation)
- Audio smooth (pas de crackles)
- Pianoteq UI responsive

Critere PASS:
- Latence <20ms stable

Critere FAIL:
- Latence >50ms
- Variations audibles


T102 - MULTIPLE PLUGINS ACTIFS
-------------------------------
Priorite: P0
Type: Performance
Duree: 5 min

Procedure:
1. Track 1: Pianoteq
2. Track 2: Pianoteq
3. Track 3: Pianoteq
4. Jouer notes sur les 3 tracks simultanement

Verification:
- 3 instances Pianoteq fonctionnent
- Audio propre
- CPU <70%
- Pas de dropouts

Critere PASS:
- 3+ plugins actifs simultanement

Critere FAIL:
- Crash
- CPU >90%
- Audio crackles

==============================================================================
SECTION 2 - TESTS FX PROCESSING (T103-T105)
==============================================================================

T103 - COMPRESSEUR AFFECTE AUDIO
---------------------------------
Priorite: P0
Type: Fonctionnel
Duree: 3 min

Procedure:
1. Track 1: charger Pianoteq
2. Jouer note forte (velocity 127)
3. Noter niveau audio (VU meter)
4. Ajouter Compresseur (slot FX 1)
5. Configurer ratio 4:1, threshold -12dB
6. Rejouer meme note

Verification:
- Niveau audio reduit (compression visible)
- VU meter montre reduction
- Audio compresse audible
- Pas de distortion

Critere PASS:
- Compression audible et mesurable

Critere FAIL:
- Aucun changement audio


T104 - LIMITEUR PREVIENT CLIPPING
----------------------------------
Priorite: P0
Type: Fonctionnel
Duree: 3 min

Procedure:
1. Track 1: Pianoteq + volume fader 100%
2. Jouer notes fortissimo
3. Observer VU meter (peut depasser 0dBFS)
4. Ajouter Limiteur (slot FX 2)
5. Ceiling -0.1dBFS
6. Rejouer notes fortissimo

Verification:
- VU meter ne depasse jamais -0.1dBFS
- Audio limite (pas de clipping)
- Pas de distortion audible

Critere PASS:
- Peak meter <=-0.1dBFS toujours

Critere FAIL:
- Clipping audible
- Peak >0dBFS


T105 - FX CHAIN ORDRE RESPECTE
-------------------------------
Priorite: P0
Type: Fonctionnel
Duree: 3 min

Procedure:
1. Track 1: Pianoteq
2. FX slot 1: Compresseur
3. FX slot 2: Limiteur
4. Jouer audio

Verification:
- Ordre: Pianoteq → Comp → Limiteur → Output
- Audio traite dans bon ordre
- VU meters mesurent post-FX

Critere PASS:
- Ordre FX respecte

Critere FAIL:
- Ordre inverse ou incorrect

==============================================================================
SECTION 3 - TESTS CONTROLES PISTE (T106-T108)
==============================================================================

T106 - MUTE SILENCE IMMEDIAT
-----------------------------
Priorite: P0
Type: Fonctionnel
Duree: 2 min

Procedure:
1. Track 1: Pianoteq jouant note tenue
2. Cliquer bouton M (Mute)
3. Observer audio et VU meter

Verification:
- Silence immediat (<10ms)
- VU meter tombe a -inf dB
- Pas de click/pop audible
- Bouton M allume

Toggle Mute OFF:
- Audio revient immediatement
- Pas de click/pop

Critere PASS:
- Silence immediat, propre

Critere FAIL:
- Delai >50ms
- Click/pop audible


T107 - SOLO MUTE AUTRES TRACKS
-------------------------------
Priorite: P0
Type: Fonctionnel
Duree: 3 min

Procedure:
1. Creer 3 tracks avec audio/MIDI
2. Track 1, 2, 3 jouent simultanement
3. Cliquer Solo sur Track 3

Verification:
- Track 3 audible
- Track 1, 2 silencieuses (mutees par solo)
- Bouton S Track 3 allume
- Track 1, 2 grisees visuellement

Desolo Track 3:
- Toutes tracks redeviennent audibles

Critere PASS:
- Solo isole track correctement

Critere FAIL:
- Autres tracks restent audibles


T108 - ARMED RECOIT MIDI
-------------------------
Priorite: P0
Type: Fonctionnel
Duree: 3 min

Procedure:
1. Track 4: Pianoteq charge
2. Cliquer bouton A (Armed)
3. Jouer notes MIDI (clavier externe)

Verification:
- Track 4 recoit MIDI
- Pianoteq joue notes
- Bouton A allume (rouge)
- VU meter Track 4 reagit

Desarm Track 4:
- MIDI ne va plus a Track 4 (si routing = ARMED only)

Critere PASS:
- Armed recoit MIDI correctement

Critere FAIL:
- MIDI non recu

==============================================================================
SECTION 4 - TESTS MIDI ROUTING (T109-T111)
==============================================================================

T109 - MIDI ROUTING SELECTED
-----------------------------
Priorite: P0
Type: Fonctionnel
Duree: 3 min

Procedure:
1. Creer 3 tracks (Pianoteq)
2. Mode MIDI Routing: SELECTED
3. Selectionner Track 2 (cliquer sur track)
4. Jouer notes MIDI

Verification:
- Seule Track 2 recoit MIDI
- Track 1, 3 ne recoivent pas MIDI
- Track 2 highlighted (selectionnee)

Selectionner Track 1:
- MIDI route vers Track 1 uniquement

Critere PASS:
- MIDI suit selection track

Critere FAIL:
- MIDI va a toutes tracks


T110 - MIDI ROUTING ARMED
--------------------------
Priorite: P0
Type: Fonctionnel
Duree: 3 min

Procedure:
1. Creer 3 tracks
2. Mode MIDI Routing: ARMED
3. Armer Track 1 et Track 3 (pas Track 2)
4. Jouer notes MIDI

Verification:
- Track 1, 3 recoivent MIDI
- Track 2 ne recoit pas MIDI
- Seules tracks armees jouent

Desarmer Track 1:
- Seule Track 3 recoit MIDI

Critere PASS:
- MIDI va uniquement aux tracks armees

Critere FAIL:
- MIDI va a tracks non-armees


T111 - MIDI CHANNEL MAP
------------------------
Priorite: P0
Type: Fonctionnel
Duree: 5 min

Procedure:
1. Creer 3 tracks
2. Track 1: MIDI channel filter = Ch1
3. Track 2: MIDI channel filter = Ch2
4. Track 3: MIDI channel filter = All Channels
5. Envoyer MIDI Ch1 (ex: note C4)
6. Envoyer MIDI Ch2 (ex: note E4)

Verification:
- Track 1 recoit uniquement MIDI Ch1
- Track 2 recoit uniquement MIDI Ch2
- Track 3 recoit MIDI Ch1 + Ch2
- Pas de notes erronees

Critere PASS:
- Channel filtering fonctionne

Critere FAIL:
- Mauvais routage channels

==============================================================================
SECTION 5 - TESTS METERING (T112-T113)
==============================================================================

T112 - VU METERS PISTES COHERENTS
----------------------------------
Priorite: P0
Type: Fonctionnel
Duree: 3 min

Procedure:
1. Track 1: jouer signal test -12dBFS
2. Observer VU meter Track 1

Verification:
- RMS affiche ~-12dB (tolerance ±1dB)
- Peak affiche ~-12dB
- Peak >= RMS toujours
- Valeurs en dBFS

Tester 3 tracks simultanement:
- Chaque track a son propre meter
- Valeurs independantes

Critere PASS:
- Valeurs coherentes dBFS

Critere FAIL:
- Valeurs incorrectes
- Meters identiques (bug)


T113 - MASTER METER FONCTIONNE
-------------------------------
Priorite: P0
Type: Fonctionnel
Duree: 3 min

Procedure:
1. Track 1: -12dBFS
2. Track 2: -12dBFS
3. Observer Master meter (somme)

Verification:
- Master meter affiche niveau somme
- Valeur > niveau piste individuelle
- Peak correct
- RMS correct

Toutes tracks mute:
- Master meter -inf dB

Critere PASS:
- Master meter reflecte somme

Critere FAIL:
- Master meter freeze
- Valeurs incorrectes

==============================================================================
SECTION 6 - TESTS CRASH (T114-T117)
==============================================================================

T114 - OUVRIR/FERMER PLUGIN 10X
--------------------------------
Priorite: P0
Type: Robustesse
Duree: 3 min

Procedure:
1. Track 1: charger Pianoteq
2. Ouvrir fenetre Pianoteq UI
3. Fermer fenetre (X)
4. Repeter 10 fois

Verification:
- Aucun crash
- Fenetre s'ouvre/ferme proprement
- Pas de freeze UI
- Pas de fuite memoire visible

Critere PASS:
- 10 cycles sans crash

Critere FAIL:
- Crash
- Freeze UI


T115 - CHANGER PISTE EN JOUANT
-------------------------------
Priorite: P0
Type: Robustesse
Duree: 3 min

Procedure:
1. Track 1: Pianoteq jouant loop MIDI
2. Pendant lecture:
   - Cliquer Track 2
   - Cliquer Track 3
   - Cliquer Track 1
   - Repeter 10 fois

Verification:
- Aucun crash
- Audio continue sans interruption
- Selection track fonctionne
- Pas de freeze

Critere PASS:
- 10 changements sans crash

Critere FAIL:
- Crash
- Audio s'arrete


T116 - AJOUTER/SUPPRIMER FX EN LECTURE
---------------------------------------
Priorite: P0
Type: Robustesse
Duree: 5 min

Procedure:
1. Track 1: Pianoteq jouant loop
2. Pendant lecture:
   - Ajouter Compresseur slot 1
   - Attendre 2 sec
   - Supprimer Compresseur
   - Ajouter Limiteur slot 2
   - Supprimer Limiteur
   - Repeter 5 fois

Verification:
- Aucun crash
- Audio peut avoir brefs glitches (acceptable)
- UI responsive
- Pas de freeze

Critere PASS:
- 5 cycles sans crash

Critere FAIL:
- Crash
- Freeze UI


T117 - STRESS TEST COMPLET
---------------------------
Priorite: P1
Type: Robustesse
Duree: 10 min

Procedure:
1. Charger 6 tracks
2. Chaque track: Pianoteq + 2 FX
3. Jouer audio sur les 6 tracks
4. Pendant 5 minutes:
   - Toggle Mute/Solo aleatoirement
   - Ouvrir/fermer plugin windows
   - Changer selection track
   - Ajouter/supprimer FX

Verification:
- Aucun crash
- Audio continue
- UI responsive
- CPU <80%

Critere PASS:
- 5 minutes sans crash

Critere FAIL:
- Crash
- Freeze >5 sec

==============================================================================
RESUME PLAN TESTS SPRINT 6
==============================================================================

Total: 18 tests (T100-T117)

Section 1 - Multipiste: 3 tests (T100-T102)
Section 2 - FX Processing: 3 tests (T103-T105)
Section 3 - Controles Piste: 3 tests (T106-T108)
Section 4 - MIDI Routing: 3 tests (T109-T111)
Section 5 - Metering: 2 tests (T112-T113)
Section 6 - Crash Tests: 4 tests (T114-T117)

Duree estimee totale: ~55 minutes

Tests P0 (bloqueurs): 17 tests
Tests P1 (importants): 1 test

Tests unitaires C++: T112, T113 (metering)
Tests manuels: T100-T111, T114-T117

==============================================================================
CRITERES VALIDATION SPRINT 6
==============================================================================

PASS Sprint 6 si:
- Tous tests P0 PASS (17/17)
- Aucun crash dans crash tests
- Latence Pianoteq <20ms
- MIDI routing fonctionne (3 modes)
- Meters coherents

FAIL Sprint 6 si:
- Crash dans T114-T117
- Latence >50ms
- MIDI routing casse
- Meters incorrects

GO avec reserves si:
- 1-2 tests P1 FAIL
- Bugs mineurs UI

==============================================================================
FIN PLAN TESTS SPRINT 6
==============================================================================
