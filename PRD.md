Parfait.
Voici **PRD v1.5 complet**, propre, structuré, prêt à coller tel-quel dans `PRD.md`.

C’est une version **professionnelle**, **agent-proof**, et **complètement adaptée** à ton workflow multi-agent Moulinsart (UAH).
Tu peux remplacer entièrement ton PRD actuel par celui-ci.

---

# **PRD.md — FASTDAW v1.5**

Product Requirements Document
Auteur : **[Author]**
Date : **17 novembre 2025**
Version : **1.5 — Agent-Ready**

---

# **1. Vision du produit**

FastDAW est un mini-DAW moderne, ultra-rapide, stable et modulaire, destiné à :

* jouer des instruments VSTi en temps réel
* router le MIDI de manière flexible
* gérer plusieurs pistes avec FX chain
* mixer proprement (volumes, mute, solo, master bus)
* exporter un fichier WAV déterministe
* éditer simplement du MIDI (piano roll A4)
* déclencher des loops synchronisées

Objectif : **simplicité + performance + fiabilité**.
Aucune complexité inutile.

---

# **2. Architecture globale**

FastDAW comporte **deux couches strictement séparées** :

---

## **2.1 Backend — Audio Engine (C++ / JUCE)**

➡ Assigné : **DUPONT1**

Responsable de :

* moteur audio JUCE
* gestion du sample rate et buffer size
* traitement bloc par bloc (`processBlock`)
* routing MIDI complet
* gestion multi-pistes
* FX chain séquentielle
* master bus
* export WAV offline
* scan & chargement VST3
* crash safety

RÈGLES :

* aucun code UI
* pas de state global non contrôlé
* traitement deterministic
* utiliser `AudioProcessorGraph`

---

## **2.2 UI — Interface JUCE (Frontend)**

➡ Assigné : **DUPONT2**

Responsable de :

* disposition des pistes
* mixer
* boutons : R / M / S
* sélection de la piste
* affichage et ouverture des plugins
* piano roll
* loop grid
* sélecteur d’interface audio
* thèmes visuels (2 styles)

RÈGLES :

* aucun traitement audio
* aucune manipulation d’`AudioBuffer`
* communication uniquement via backend API

---

## **2.3 QA — Tests & Validation**

➡ Assigné : **TINTIN**

Responsable de :

* tests unitaires C++
* tests d’intégration audio
* tests du rendu WAV
* tests multi-pistes et FX chain
* tests UI fonctionnels simples (clics, toggle)
* validation crash-free

---

# **3. Description fonctionnelle**

---

## **3.1 Pistes audio/MIDI**

Chaque piste contient :

* instrument (VST3) OU piste vide
* slider volume
* mute (M)
* solo (S)
* arm (R)
* 1–4 FX slots
* VU meter vertical
* sélection du device MIDI (par piste)
* ouverture/fermeture plugin via clic

### **Règles comportementales**

* clic sur piste → devient piste sélectionnée
* mute coupe immédiatement
* solo coupe tout sauf la piste
* arm n’est actif que si routing = Armed Tracks
* volume doit être appliqué dans le backend
* chaque plugin doit être traité dans l’ordre FX1 → FX4

---

## **3.2 Moteur MIDI (Routing Modes)**

### Mode 1 : **Selected Track**

Le MIDI est envoyé uniquement à la piste sélectionnée.

### Mode 2 : **Armed Tracks**

Toutes les pistes armées reçoivent le MIDI.

### Mode 3 : **Channel Map**

Canal MIDI 1 → Track 1
Canal MIDI 2 → Track 2

*etc.*

Changement instantané, sans drop audio.

---

## **3.3 FX Processing**

* jusqu’à 4 FX par piste
* traitement SEQUENTIEL strict
* chaque plugin est un `AudioProcessorGraph::Node`
* ouvertures dans une fenêtre flottante JUCE
* clic sur slot :

  * si fermé → ouvre
  * si ouvert → referme

---

## **3.4 Master Bus**

* master gain
* VU master
* FX master optionnels (limiter, compresseur)
* possibilité future d’ajouter EQ master

---

## **3.5 Export WAV (Offline)**

* rendu offline
* sample rate : 44.1 ou 48 kHz
* stéréo flottant
* rendu totalement déterministe
* export boucle A-B futur

---

## **3.6 Piano Roll (A4 / Sprint 6)**

Version MVP (Sprint 3 déjà réalisée) → doit évoluer en :

### Vue A4 :

* taille page fixe
* notation claire (type partition)
* zoom vertical/horizontal
* notes rectangles standards
* hauteur + longueur
* double-clic = création note
* drag = déplacer note
* lecture (playhead)
* couleur unique pour toutes les notes

---

## **3.7 Loop Grid**

Preview du comportement à coder :

* une seule loop par piste (Sprint 4 MVP)
* synchronisation automatique au tempo global
* affichage COUNTER 4 → 3 → 2 → 1
* support 1 / 2 / 4 / 8 / 16 mesures
* pas d’aiguille graphique
* loop color :

  * active → orange
  * inactive → gris

---

## **3.8 UI Design Systems**

### Style 1 : **Cyberpunk Dark** (par défaut)

* Fond : #0F0F0F
* Pistes : #1A1A1A
* Accent principal : orange vif (#FF8F3F)
* Accent secondaire : bleu (#4DA8FF)
* Armée (R) : halo orange neon
* FX actifs : orange
* VU : bleu → orange → rouge

### Style 2 : **Classique Papier A4**

* Fond : blanc cassé #F5F5F5
* Contrôles minimalistes
* Aucune glow

### Règles UI

* grid/flex layout
* aucune coordonnée absolue
* fenêtre plugin : `DocumentWindow`
* une seule fenêtre Piano Roll
* code UI lisible, simple

---

## **3.9 MIDI Device Selection**

Chaque piste doit afficher un **sélecteur MIDI per-track** :

```
Aucun
CASIO USB-MIDI
LUMI Keys
Loopback
Bluetooth MIDI
...
```

RÈGLES :

* backend expose `setTrackMidiDevice(trackIndex, deviceName)`
* changement à chaud
* pas d’auto-désactivation des autres pistes

---

## **3.10 Plugin Handling (Scan, Open/Close)**

### Scan :

* auto scan au lancement
* scan folders macOS :

  * /Library/Audio/Plug-Ins/VST3
  * ~/Library/Audio/Plug-Ins/VST3
* cache JSON des plugins scannés

### Open/Close :

* clic sur slot → ouvre plugin
* second clic → referme
* fenêtre flottante, redimensionnable

---

# **4. Sprints détaillés**

---

## **Sprint 1 — Backend minimal (TERMINÉ)**

* moteur audio
* device manager
* 1 piste VSTi
* volume + mute
* export WAV brut

---

## **Sprint 2 — Backend multipistes + FX (TERMINÉ)**

* 4 pistes minimum
* FX chain backend
* master bus
* routing MIDI complet
* stabilité 48kHz

---

## **Sprint 3 — Piano Roll MVP (TERMINÉ)**

* vue notes simple
* création note
* modification note
* callbacks vers backend

---

## **Sprint 4 — Mixer & Tracks UI (EN COURS)**

* TrackComponent complet
* FX slot UI
* VU meter
* volume slider
* mute/solo/arm
* sélection piste
* MIDI device per-track
* loop counter MVP

---

## **Sprint 5 — Multipistes UI + Arrange**

* duplication automatique 8–12 pistes
* layout scalable
* track inspector
* affichage master

---

## **Sprint 6 — Piano Roll complet A4**

* zoom avancé
* notation claire
* quantization affichée
* playhead animate

---

## **Sprint 7 — Plugin Host complet (VST3 UI)**

* scan
* open/close
* resize
* drag reorder FX

---

## **Sprint 8 — Export WAV avancé**

* export A-B
* normalisation optionnelle
* queue de rendu

---

## **Sprint 9 — Automation**

* volume
* pan
* plugin parameters
* lanes
* lignes interpolées

---

# **5. Contraintes techniques**

* C++17 minimum
* JUCE 7.x
* architecture modulaire
* backend <-> UI via façade API
* aucune dépendance exotique
* compatibilité macOS Apple Silicon

---

# **6. Structure projet attendue**

```
fastdaw/
 ├── Source/
 │    ├── AudioEngine/
 │    │     ├── Track.h/.cpp
 │    │     ├── Mixer.h/.cpp
 │    │     ├── FXChain.h/.cpp
 │    │     ├── MidiRouter.h/.cpp
 │    │     ├── MasterBus.h/.cpp
 │    │     └── Exporter.h/.cpp
 │    │
 │    ├── UI/
 │    │     ├── MainWindow.h/.cpp
 │    │     ├── TrackComponent.h/.cpp
 │    │     ├── MixerView.h/.cpp
 │    │     ├── FXSlotComponent.h/.cpp
 │    │     ├── VUMeterComponent.h/.cpp
 │    │     ├── PianoRollComponent.h/.cpp
 │    │     ├── LoopComponent.h/.cpp
 │    │     └── ThemeDark.h/.cpp
 │    │
 │    ├── Tests/
 │    │     ├── test_export.cpp
 │    │     ├── test_fx.cpp
 │    │     └── test_tracks.cpp
 │    │
 │    └── main.cpp
 │
 ├── PRD.md
 ├── config.json
 └── CMakeLists.txt
```

---

# **7. Dépendances & Versioning**

* JUCE 7.x
* CMake >= 3.23
* VST3 SDK supporté
* aucun plugin ajouté sans validation

---

# **8. Règles d’équipe agents**

* **DUPONT1** : backend uniquement
* **DUPONT2** : UI uniquement
* **TINTIN** : tests uniquement
* tous lisent PRD.md avant Sprint
* aucun fichier créé sans “GO” de [Author]
* réponses ASCII only
* chaque sprint commence par un PLAN
* [Author] valide chaque étape

---

# **FIN PRD v1.5**

---


🚀 SPRINT 10 — Piano Roll LIVE (MVP défilant)
Objectif : créer un Piano Roll animé qui suit le jeu en temps réel.

1. 🎯 OBJECTIFS FONCTIONNELS
10.1 Playback Visualization (LIVE)


Le PianoRoll scroll horizontal automatiquement.


Un curseur “playhead” mobile (fine ligne verticale).


Le curseur est synchronisé au métronome (tempo fixe 120 BPM pour MVP).


Le scroll doit être fluide (30–60 FPS).


10.2 LIVE Notes


Notes en cours (touches pressées maintenant) = affichage immédiat.


Les notes enregistrées continuent de s'afficher normalement.


Gestion d’un buffer “notes actives” thread-safe (backend → UI).


10.3 Multi-tracks (comme validé sprint 9)


Toujours max 4 pistes visibles dans la portée.


Couleur par piste (déjà en place).


Notes live apparaissent sur la bonne piste.


10.4 UI Controls (haut du Piano Roll)


Bouton Play / Stop (contrôle du playhead).


Curseur Zoom horizontal.


Toggle “Follow Playhead” (ON par défaut).



2. 🧱 ARCHITECTURE (PROPRE ET SIMPLE)
Backend (Dupont1)
N’ajoute PAS de moteur audio.
Nous utilisons uniquement :


le tempo global


l’horloge interne JUCE (Time::getMillisecondCounter())


notifications MIDI déjà existantes


Ajouts :


MidiTimeline::getCurrentBeat()
Renvoie la position courante en beats depuis startPlay().


AudioEngine : startPlay() / stopPlay()
Gère le début du “live scrolling”.


AudioEngine : getActiveNotes()
Renvoie 0–N notes en cours (pressées mais pas encore terminées).


Aucun conflit thread, car :


notes actives = petit vecteur protégé par un SpinLock très court


UI poll toutes les 16 ms (60 FPS)



UI (Dupont2)
1. PianoRollComponent :


Ajouter un timer (60 FPS).


Dans timerCallback() :


lire position playback (beat → pixel)


déplacer playhead


recalc scroll offset si Follow active


redessiner




2. Notes live :
Lors du paintNotes() :


fusion :
notes enregistrées + notes live
(simple concat, même structure)


3. Contrôles :


Play/Stop


Follow


Zoom


4. Layout :
Le Piano Roll garde la même hauteur (500 px validé).

3. 📦 FICHIERS À MODIFIER / CRÉER
Backend (Dupont1)


MidiTimeline.h/cpp (+80 lignes)


AudioEngine.h/cpp (+60 lignes)


TrackEngine.h/cpp (ajout active notes) (+40 lignes)


UI (Dupont2)


PianoRollComponent.h/cpp (+200 lignes)


MainWindow.cpp (+20 lignes)


Theme.h (couleur playhead)


QA (Tintin)


S10_PLAN_QA.md


S10_UI_TESTS.txt


S10_BACKEND_TESTS.txt



4. ⚠️ RISQUES & MITIGATION
Risque faible – Perf > 2000 notes
→ solution : culling notes hors écran (déjà prévu dans Sprint 9)
Risque faible – désynchro tempo
→ solution : tempo fixe global + Time::getMillisecondCounter()
Risque moyen – notes live multi-pistes
→ backend buffer très léger + filtres sur trackIndex

5. ⏱️ ESTIMATION


Backend : 1h30


UI : 2h


QA : 40 min


Documentation : 20 min
Total : ~4h30



6. 🟢 PRÊT POUR EXÉCUTION
Tout est clean, aucun conflit avec Sprint 9.
Tu peux envoyer les GO maintenant.

📩 MESSAGE “GO SPRINT 10” pour DUPONT2 (UI)
(copie-colle tel quel dans son panneau)
Bonjour DUPONT2,

Je valide entièrement ton plan Piano Roll Live (Sprint 10).

Tu peux commencer l’implémentation immédiatement selon :
– Timer 60 FPS
– Playhead animé
– Scrolling horizontal automatisé (Follow ON)
– Zoom horizontal
– Notes live fusionnées avec notes enregistrées
– Max 4 pistes visibles
– Contrôles en haut du Piano Roll
– Aucun changement backend requis en dehors des API déjà listées

Merci pour ta précision. GO pour Sprint 10 UI.


📩 MESSAGE “GO SPRINT 10” pour DUPONT1 (backend)
(à donner seulement si Dupont2 demande l’API — facultatif pour l’instant)
mais je le prépare :
Bonjour DUPONT1,

Je valide ton plan Sprint 10 Backend (API Piano Roll Live).

Tu peux commencer selon ton découpage :
Phase 1 : MidiTimeline getCurrentBeat()
Phase 2 : startPlay() / stopPlay() dans AudioEngine
Phase 3 : active notes buffer (thread-safe)
Phase 4 : exposition dans AudioEngine façade

Merci, GO pour Sprint 10 backend.


👉 Prochaine étape
Tu veux que je génère aussi le tableau “Dashboard Global du Projet” maintenant ?
Avec :


état de chaque sprint


état backend/UI/QA


liens entre composants


prévisions Sprint 11/12 ?


Je peux le faire en 2 minutes.
