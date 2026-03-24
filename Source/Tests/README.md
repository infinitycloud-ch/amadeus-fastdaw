# FastDAW Tests - Sprint 1
**TINTIN QA - Infrastructure de tests**

---

## 📁 Structure

```
Tests/
├── CMakeLists.txt              # Configuration build tests
├── TestRunner.cpp              # Main Catch2
├── catch.hpp                   # Framework Catch2 (placeholder)
├── TestSimpleOscillator.cpp    # Tests SimpleOscillator (actif)
├── TestTrack.cpp               # Tests Track (désactivé, attend DUPONT1)
├── TestExporter.cpp            # Tests Exporter (désactivé, attend DUPONT1)
├── TestIntegration.cpp         # Tests d'intégration (désactivés)
├── SPRINT1_QA_REPORT.md        # Rapport QA final
└── README.md                   # Ce fichier
```

---

## 🚀 BUILD & EXÉCUTION

### 1. Installer Catch2 (header-only)

**Option A - Téléchargement manuel**:
```bash
cd /Users/studio_m3/moulinsart/projects/fastdaw/Source/Tests
curl -L https://github.com/catchorg/Catch2/releases/download/v2.13.10/catch.hpp -o catch.hpp
```

**Option B - Utiliser placeholder existant**:
Le placeholder actuel permet une compilation minimale. Pour tests complets, utiliser Option A.

### 2. Build les tests

```bash
cd /Users/studio_m3/moulinsart/projects/fastdaw/Source/Tests

# Configure avec CMake
cmake -B build -DCMAKE_BUILD_TYPE=Debug

# Compile
cmake --build build

# Si erreurs de linking, vérifier que Track.cpp et Exporter.cpp existent
```

### 3. Exécuter les tests

```bash
# Tous les tests
./build/fastdaw_tests

# Tests spécifiques par tag
./build/fastdaw_tests "[oscillator]"
./build/fastdaw_tests "[track]"
./build/fastdaw_tests "[exporter]"
./build/fastdaw_tests "[integration]"

# Afficher liste des tests
./build/fastdaw_tests --list-tests

# Mode verbose
./build/fastdaw_tests -s
```

---

## 📊 ÉTAT DES TESTS

### ✅ Tests Actifs
- `TestSimpleOscillator.cpp` : Tests de SimpleOscillator (5 tests)

### ⏳ Tests Désactivés (attente code DUPONT1)
- `TestTrack.cpp` : Attend Track.h/cpp
- `TestExporter.cpp` : Attend Exporter.h/cpp
- `TestIntegration.cpp` : Attend Track + Exporter

Pour activer ces tests:
1. DUPONT1 livre Track.h/cpp et Exporter.h/cpp
2. Changer `#if 0` en `#if 1` dans les fichiers concernés
3. Rebuild

---

## 🐛 DEBUG

### Problème: Tests ne compilent pas

**Erreur**: `fatal error: AudioEngine/Track.h: No such file or directory`

**Solution**: Normal, Track.h n'existe pas encore. Tests sont désactivés via `#if 0`.

**Erreur**: `undefined reference to FastDAW::Track::...`

**Solution**: Vérifier que `Track.cpp` est bien listé dans `CMakeLists.txt` ligne 17.

### Problème: Tests passent tous (mais rien ne s'exécute)

**Cause**: Tests désactivés via `#if 0`.

**Solution**: Attendre code DUPONT1, puis activer tests en changeant `#if 0` → `#if 1`.

---

## 📝 AJOUT DE NOUVEAUX TESTS

### Template test unitaire

```cpp
#include "catch.hpp"
#include "AudioEngine/MonComposant.h"

TEST_CASE("MonComposant fait X", "[composant][unit][P0]") {
    MonComposant comp;

    SECTION("Cas nominal") {
        comp.doSomething();
        REQUIRE(comp.getResult() == expectedValue);
    }

    SECTION("Cas erreur") {
        comp.doSomethingBad();
        REQUIRE_FALSE(comp.isValid());
    }
}
```

### Template test d'intégration

```cpp
TEST_CASE("Workflow complet X -> Y", "[integration][P0]") {
    ComponentA compA;
    ComponentB compB;

    compA.process();
    compB.setInput(compA.getOutput());

    REQUIRE(compB.getResult() > 0.0f);
}
```

---

## 🎯 CRITÈRES DE SUCCÈS SPRINT 1

✅ Infrastructure tests créée
✅ Tests SimpleOscillator fonctionnels
⏳ Tests Track (attente DUPONT1)
⏳ Tests Exporter (attente DUPONT1)
⏳ Tests d'intégration (attente DUPONT1)
⏳ Export WAV validé manuellement

---

## 📞 CONTACT

**QA Engineer**: TINTIN
**Projet**: FastDAW Sprint 1
**Dossier agent**: `/Users/studio_m3/moulinsart/agents/tintin/`
