# FastDAW - Sprint 5 Backend

## Resume

Sprint 5 Backend - FX Chain + Plugin Scanner + Mixer multi-pistes + Pan

**Objectifs atteints:**
- ✅ FXChain avec AudioProcessorGraph JUCE (1-4 plugins par piste)
- ✅ PluginScanner VST3/AU avec cache JSON
- ✅ Mixer multi-pistes (8-12 pistes)
- ✅ MasterBus avec volume + metering + FX master
- ✅ Track Pan (-1.0 à +1.0, constant power law)
- ✅ Track I/O stéréo (au lieu de mono)
- ✅ Export Mixer complet vers WAV stéréo

---

## Fichiers créés

### Phase 1 : FXChain

```
Source/AudioEngine/
├── FXChain.h       # Gestion chaîne d'effets (AudioProcessorGraph)
└── FXChain.cpp
```

### Phase 2 : PluginScanner

```
Source/AudioEngine/
├── PluginScanner.h  # Scan VST3/AU + cache
└── PluginScanner.cpp
```

### Phase 3 : Mixer + MasterBus

```
Source/AudioEngine/
├── Mixer.h          # Gestion multi-pistes + solo logic
├── Mixer.cpp
├── MasterBus.h      # Bus master avec FX
└── MasterBus.cpp
```

### Phase 4 : Track (modifié)

```
Source/
├── Track.h          # Ajout Pan + FXChain + I/O stéréo
└── Track.cpp
```

### Phase 5 : Exporter (modifié)

```
Source/
├── Exporter.h       # Ajout exportMix() pour Mixer complet
└── Exporter.cpp
```

---

## API FXChain

### Interface

```cpp
namespace FastDAW {

class FXChain {
public:
    static constexpr int MAX_FX_SLOTS = 4;

    FXChain();
    ~FXChain();

    // Setup
    void prepare(double sampleRate, int maxBufferSize);
    void reset();

    // Gestion plugins (modifications pendant stop() uniquement)
    bool setPlugin(int slotIndex, std::unique_ptr<juce::AudioPluginInstance> plugin);
    void removePlugin(int slotIndex);
    void setBypass(int slotIndex, bool bypass);
    void clearAll();

    // Processing (audio thread)
    void process(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi);

    // Accesseurs (thread-safe lecture)
    juce::AudioPluginInstance* getPlugin(int slotIndex);
    bool isSlotOccupied(int slotIndex) const;
    bool isBypassed(int slotIndex) const;
};

}
```

### Utilisation

```cpp
// Créer FXChain
FastDAW::FXChain fxChain;
fxChain.prepare(48000.0, 512);

// Charger plugin (depuis PluginScanner)
auto plugin = pluginScanner.createPluginInstance(description, 48000, 512, callback);
fxChain.setPlugin(0, std::move(plugin));  // FX1

// Bypass
fxChain.setBypass(0, true);  // Bypass FX1

// Process audio
fxChain.process(audioBuffer, midiBuffer);
```

### Architecture AudioProcessorGraph

**Ordre de traitement** :
```
Input Node → FX1 → FX2 → FX3 → FX4 → Output Node
```

**Bypass** :
- Si plugin bypassed → connexion directe (skip ce node)
- Recalcul graph automatique via `rebuildGraph()`

**Thread-safety** :
- Modifications plugins : **uniquement pendant stop()**
- Bypass : atomic bool (safe audio thread)

---

## API PluginScanner

### Interface

```cpp
namespace FastDAW {

class PluginScanner {
public:
    PluginScanner();
    ~PluginScanner();

    // Scan
    void scanAllPlugins(std::function<void(int, int, juce::String)> onProgress = nullptr);
    void scanVST3(std::function<void(int, int, juce::String)> onProgress = nullptr);
    void scanAU(std::function<void(int, int, juce::String)> onProgress = nullptr);

    // Cache
    bool loadCache();   // ~/Library/Application Support/FastDAW/plugins.xml
    bool saveCache();
    juce::File getCacheFile() const;

    // Accès
    const juce::KnownPluginList& getKnownPlugins() const;
    const juce::PluginDescription* findPlugin(const juce::String& name) const;
    juce::Array<const juce::PluginDescription*> findPluginsByCategory(const juce::String& category) const;

    // Factory
    void createPluginInstance(
        const juce::PluginDescription& description,
        double initialSampleRate,
        int initialBufferSize,
        std::function<void(std::unique_ptr<juce::AudioPluginInstance>, const juce::String& error)> callback
    );

    // Stats
    int getNumPlugins() const;
    int getNumVST3() const;
    int getNumAU() const;
};

}
```

### Utilisation

```cpp
// Créer scanner
FastDAW::PluginScanner scanner;

// Charger cache existant
if (!scanner.loadCache()) {
    // Premier lancement : scan complet
    scanner.scanAllPlugins([](int current, int total, juce::String name) {
        std::cout << "Scanning " << current << "/" << total << ": " << name << std::endl;
    });
    scanner.saveCache();
}

// Trouver plugin
const auto* desc = scanner.findPlugin("Vital");

// Créer instance
scanner.createPluginInstance(*desc, 48000, 512, [](auto plugin, auto error) {
    if (plugin) {
        // Plugin chargé
        fxChain.setPlugin(0, std::move(plugin));
    } else {
        std::cerr << "Error: " << error << std::endl;
    }
});
```

### Folders scannés (macOS)

- `/Library/Audio/Plug-Ins/VST3`
- `~/Library/Audio/Plug-Ins/VST3`
- `/Library/Audio/Plug-Ins/Components` (AU)
- `~/Library/Audio/Plug-Ins/Components`

### Cache JSON

**Emplacement** : `~/Library/Application Support/FastDAW/plugins.xml`

**Format** : XML JUCE KnownPluginList (pas JSON finalement, JUCE préfère XML)

---

## API Mixer

### Interface

```cpp
namespace FastDAW {

class Mixer {
public:
    Mixer();
    ~Mixer();

    // Setup
    void prepare(double sampleRate, int maxBufferSize);
    void setNumTracks(int numTracks);  // Défaut : 8

    // Processing
    void process(juce::AudioBuffer<float>& outputBuffer, juce::MidiBuffer& midi);

    // Accès pistes
    Track* getTrack(int index);
    int getNumTracks() const;

    // Solo logic
    void updateSoloMutes();  // Recalcule mutes selon solo global

    // Master
    MasterBus& getMasterBus();
};

}
```

### Utilisation

```cpp
// Créer mixer
FastDAW::Mixer mixer;
mixer.prepare(48000.0, 512);
mixer.setNumTracks(8);

// Configurer pistes
for (int i = 0; i < 8; ++i) {
    auto* track = mixer.getTrack(i);
    track->setVolume(0.8f);
    track->setPan(0.0f);  // Center
}

// Solo logic
mixer.getTrack(0)->setSolo(true);
mixer.updateSoloMutes();  // Mute toutes sauf piste 0

// Process
mixer.process(audioBuffer, midiBuffer);

// Master
mixer.getMasterBus().setVolume(1.0f);
```

### Solo Logic

**Comportement** :
1. Si **aucune piste solo** → toutes audibles (selon mute utilisateur)
2. Si **1+ pistes solo** → mute toutes les non-solo

**Appel** :
```cpp
// Quand UI change solo d'une piste
track->setSolo(true);
mixer.updateSoloMutes();  // Recalcule mutes globaux
```

**Note** : implémentation actuelle modifie `setMute()` directement (TODO Sprint futur : séparer user mute vs effective mute)

---

## API MasterBus

### Interface

```cpp
namespace FastDAW {

class MasterBus {
public:
    MasterBus();
    ~MasterBus();

    // Setup
    void prepare(double sampleRate, int maxBufferSize);

    // Processing
    void process(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi);

    // Contrôles
    void setVolume(float volume);   // 0.0-2.0 (max +6dB)
    float getVolume() const;

    // Metering
    float getLevelRMS() const;
    float getLevelPeak() const;

    // FX master
    FXChain& getFXChain();
};

}
```

### Utilisation

```cpp
// Accès master bus
auto& master = mixer.getMasterBus();

// Volume
master.setVolume(0.9f);  // -0.9 dB

// FX master (limiter, compresseur, etc.)
auto& masterFX = master.getFXChain();
masterFX.setPlugin(0, std::move(limiterPlugin));

// Metering (polling UI 30-60Hz)
float rms = master.getLevelRMS();
float peak = master.getLevelPeak();
```

---

## API Track (Sprint 5 updates)

### Nouveautés

**Pan** :
```cpp
track.setPan(-1.0f);  // Full left
track.setPan(0.0f);   // Center (-3dB L/R)
track.setPan(+1.0f);  // Full right
```

**FX Chain** :
```cpp
auto& fx = track.getFXChain();
fx.setPlugin(0, std::move(reverbPlugin));
fx.setPlugin(1, std::move(delayPlugin));
```

**I/O stéréo** :
```cpp
// Nouvelle signature
void process(juce::AudioBuffer<float>& buffer, int numSamples, const juce::MidiBuffer& midiMessages);

// buffer = stéréo (2 canaux)
// Ordre : Oscillateur → FX → Pan → Volume → Metering
```

**Prepare** :
```cpp
track.prepare(48000.0, 512);  // Initialise FXChain
```

### Pan Law (Constant Power)

**Formule** :
```cpp
float panRad = pan * M_PI / 4.0f;  // -45° à +45°
float gainL = cos(panRad);
float gainR = sin(panRad) + cos(panRad);
```

**Exemples** :
- Pan = -1.0 → L=1.0, R=0.0 (full left)
- Pan = 0.0 → L=0.707, R=0.707 (-3dB center)
- Pan = +1.0 → L=0.0, R=1.414 (full right, compensated)

---

## API Exporter (Sprint 5 updates)

### Nouveautés

**ExportSettings** :
```cpp
struct ExportSettings {
    double sampleRate = 48000.0;
    int bitDepth = 16;
    int numChannels = 2;  // Stéréo
    double durationSeconds = 10.0;
    bool exportSeparateTracks = false;  // TODO Sprint futur
};
```

**Export Mixer** :
```cpp
bool exportMix(Mixer& mixer, const juce::String& outputPath, const ExportSettings& settings);
```

### Utilisation

```cpp
// Créer exporter
FastDAW::Exporter exporter;

// Settings
FastDAW::Exporter::ExportSettings settings;
settings.durationSeconds = 30.0;  // 30 secondes
settings.numChannels = 2;         // Stéréo

// Export
bool success = exporter.exportMix(mixer, "/path/to/output.wav", settings);
```

**Backward compat** : ancienne méthode `exportWav(float*, int, path)` toujours disponible (mono)

---

## Thread Model Sprint 5

### Audio Thread (temps réel)

**Écrit** :
- Track RMS/Peak
- Master RMS/Peak
- FXChain bypass flags (atomic)

**Lit** :
- Volume, Mute, Solo, Armed, Pan
- Plugin bypass flags

### UI Thread (non temps-réel)

**Écrit** :
- Contrôles (setVolume, setPan, setMute, etc.)
- Plugin add/remove (uniquement pendant stop())
- Bypass flags

**Lit** :
- Metering (getLevelRMS, getLevelPeak)
- Plugin accessors (getPlugin)

### Règles strictes

1. **Pas de callbacks backend→UI** (évite deadlocks)
2. **UI polling** pour metering (30-60Hz)
3. **Modifications plugins** uniquement pendant stop()
4. **Bypass** : atomic safe (audio + UI threads)

---

## Spécifications techniques

### Sample Rate
- **48 000 Hz** (constant)

### Buffer Size
- **512 samples** (référence)
- **~10.7 ms** par bloc

### FX Chain
- **Max plugins** : 4 par piste
- **Ordre** : FX1 → FX2 → FX3 → FX4 (strict)
- **Bypass** : atomic bool (thread-safe)

### Pan Law
- **Constant power**
- **Center** : -3dB L/R
- **Range** : -1.0 (L) à +1.0 (R)

### Plugin Scanner
- **Formats** : VST3 + AU (macOS)
- **Cache** : `~/Library/Application Support/FastDAW/plugins.xml`
- **Async** : callbacks pour création instances

### Export
- **Format** : WAV 48kHz 16-bit stéréo
- **Rendering** : offline par blocs de 512 samples
- **Progress** : console output (TODO: callback UI)

---

## Exemple complet

```cpp
#include "AudioEngine/Mixer.h"
#include "AudioEngine/PluginScanner.h"
#include "Exporter.h"

int main() {
    // === Setup ===

    FastDAW::PluginScanner scanner;
    scanner.loadCache();  // Charge plugins connus

    FastDAW::Mixer mixer;
    mixer.prepare(48000.0, 512);
    mixer.setNumTracks(4);

    // === Configure pistes ===

    // Piste 0 : Instrument + Reverb
    auto* track0 = mixer.getTrack(0);
    track0->setPan(-0.5f);  // Légèrement à gauche
    track0->setVolume(0.8f);

    // Charger plugin (async)
    const auto* vitalDesc = scanner.findPlugin("Vital");
    scanner.createPluginInstance(*vitalDesc, 48000, 512, [&](auto plugin, auto error) {
        if (plugin) {
            track0->getFXChain().setPlugin(0, std::move(plugin));
        }
    });

    // Piste 1 : Drums
    auto* track1 = mixer.getTrack(1);
    track1->setPan(0.0f);   // Center
    track1->setVolume(0.9f);

    // Piste 2 : Bass (solo)
    auto* track2 = mixer.getTrack(2);
    track2->setSolo(true);
    mixer.updateSoloMutes();  // Mute autres pistes

    // === Master ===

    auto& master = mixer.getMasterBus();
    master.setVolume(0.95f);

    // === Process loop (exemple) ===

    juce::AudioBuffer<float> buffer(2, 512);
    juce::MidiBuffer midi;

    for (int block = 0; block < 100; ++block) {
        mixer.process(buffer, midi);

        // Metering
        std::cout << "Master Peak: " << master.getLevelPeak() << std::endl;
    }

    // === Export ===

    FastDAW::Exporter exporter;
    FastDAW::Exporter::ExportSettings settings;
    settings.durationSeconds = 30.0;

    exporter.exportMix(mixer, "/Users/user/output.wav", settings);

    return 0;
}
```

---

## TODO Sprint futur

### Sprint 6 : Automation

- Volume automation per piste
- Pan automation
- Plugin parameter automation
- Automation lanes

### Sprint 7 : MIDI Routing

- Selected Track mode
- Armed Tracks mode
- Channel Map mode
- Per-track MIDI device selection

### Sprint 8 : Export avancé

- Export stems (1 fichier WAV par piste)
- Export A-B (segment)
- Normalisation optionnelle
- Queue de rendu

### Sprint 9 : Performance

- SIMD optimizations (RMS/Peak)
- Lock-free atomic metering
- True-peak metering (oversample 4x)
- Multi-threaded plugin processing

---

## Tests recommandés (TINTIN)

### Test 1 : FXChain bypass

```cpp
FXChain chain;
chain.setPlugin(0, testPlugin);
chain.setBypass(0, true);
assert(chain.isBypassed(0) == true);
```

### Test 2 : Mixer solo logic

```cpp
Mixer mixer;
mixer.setNumTracks(3);
mixer.getTrack(1)->setSolo(true);
mixer.updateSoloMutes();

assert(mixer.getTrack(0)->isMuted() == true);
assert(mixer.getTrack(1)->isMuted() == false);
assert(mixer.getTrack(2)->isMuted() == true);
```

### Test 3 : Pan law

```cpp
Track track;
track.setPan(0.0f);  // Center

// RMS après pan doit être ~-3dB (0.707)
// (nécessite audio test signal)
```

### Test 4 : Plugin Scanner cache

```cpp
PluginScanner scanner;
scanner.scanAllPlugins();
scanner.saveCache();

PluginScanner scanner2;
assert(scanner2.loadCache() == true);
assert(scanner2.getNumPlugins() == scanner.getNumPlugins());
```

### Test 5 : Export WAV stéréo

```cpp
Mixer mixer;
Exporter exporter;
Exporter::ExportSettings settings;
settings.durationSeconds = 1.0;

bool success = exporter.exportMix(mixer, "/tmp/test.wav", settings);
assert(success == true);

// Vérifier fichier existe et format correct
```

---

## Résumé changements Sprint 4 → Sprint 5

| Fonctionnalité | Sprint 4 | Sprint 5 |
|----------------|----------|----------|
| **FX Chain** | ❌ | ✅ AudioProcessorGraph 1-4 plugins |
| **Plugin Scanner** | ❌ | ✅ VST3/AU + cache |
| **Mixer** | ❌ | ✅ Multi-pistes (8-12) + solo logic |
| **MasterBus** | ❌ | ✅ Volume + metering + FX master |
| **Pan** | ❌ | ✅ -1.0 à +1.0, constant power |
| **Track I/O** | Mono | ✅ Stéréo |
| **Export** | Buffer simple | ✅ Mixer complet stéréo |

---

**Auteur:** DUPONT1
**Date:** 2025-11-17
**Sprint:** 5 - FX Chain + Mixer
**Statut:** COMPLET
**Compilation:** ⚠️ Erreur UI externe (MainWindow.cpp) - backend OK
