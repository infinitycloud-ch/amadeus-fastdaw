#pragma once

#include <functional>
#include <memory>
#include <JuceHeader.h>

namespace FastDAW {

// Forward declarations
class SimpleOscillator;
class FXChain;

/**
 * Track - Piste audio Sprint 2/3/4/5
 *
 * Gère une piste audio avec contrôles complets mixer
 * L'oscillateur est injecté via connect()
 *
 * Sprint 3: Callback MIDI pour notifier l'UI
 * Sprint 4: Solo/Arm + RMS/Peak metering
 * Sprint 5: Pan + FXChain + I/O stéréo
 */
class Track {
public:
    Track();
    ~Track();

    // === Setup ===
    void prepare(double sampleRate, int maxBufferSize);

    // Connecte un oscillateur à cette piste
    // L'oscillateur doit rester valide pendant toute la durée de vie de la piste
    void connect(SimpleOscillator* oscillator);

    // === Processing ===

    // Sprint 5: Traite un bloc audio stéréo avec MIDI
    // buffer: buffer stéréo (2 canaux)
    // numSamples: nombre de samples par canal
    // midiMessages: événements MIDI pour ce bloc
    void process(juce::AudioBuffer<float>& buffer, int numSamples, const juce::MidiBuffer& midiMessages);

    // === Contrôles mixer ===
    void setVolume(float volume);    // 0.0 à 1.0 (linéaire)
    void setMute(bool mute);         // Coupe le son
    void setSolo(bool solo);         // Solo (logique globale gérée par Mixer)
    void setArmed(bool armed);       // Arm recording

    // Sprint 5: Pan
    void setPan(float pan);          // -1.0 (L) à +1.0 (R), 0.0 = center
    float getPan() const { return m_pan; }

    // === Accesseurs état ===
    float getVolume() const { return m_volume; }
    bool isMuted() const { return m_mute; }
    bool isSolo() const { return m_solo; }
    bool isArmed() const { return m_armed; }

    // === Metering (lecture depuis UI thread) ===
    // Valeurs linéaires 0.0-1.0, UI peut convertir en dBFS
    float getLevelRMS() const { return m_levelRMS; }
    float getLevelPeak() const { return m_levelPeak; }

    // === FX Chain ===
    FXChain& getFXChain();

    // === Callback MIDI (Sprint 3) ===
    // Paramètres: (note, velocity, isNoteOn)
    // note: 0-127 (MIDI note number)
    // velocity: 0.0-1.0 (normalisé)
    // isNoteOn: true pour NoteOn, false pour NoteOff
    std::function<void(int note, float velocity, bool isNoteOn)> onMidiEvent;

private:
    SimpleOscillator* m_oscillator;  // Pointeur non-owning

    // Contrôles
    float m_volume;
    bool m_mute;
    bool m_solo;
    bool m_armed;
    float m_pan;  // -1.0 à +1.0

    // Metering (écrit par audio thread, lu par UI thread)
    float m_levelRMS;   // RMS smoothed
    float m_levelPeak;  // Peak avec decay

    // FX Chain
    std::unique_ptr<FXChain> m_fxChain;

    // Helpers
    void applyPan(juce::AudioBuffer<float>& buffer, int numSamples);
    void updateMetering(const juce::AudioBuffer<float>& buffer, int numSamples);
};

} // namespace FastDAW
