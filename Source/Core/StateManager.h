#pragma once

#include <JuceHeader.h>

// Forward declarations
namespace FastDAW {
    class AudioEngine;
    class Mixer;
    class TrackEngine;
}

namespace FastDAW {

/**
 * StateManager - Gestionnaire de sauvegarde/chargement projet (Sprint 16)
 *
 * Responsabilités :
 * - Capture l'état complet du projet (Transport, Grid, Tracks, Plugins, LoopCells)
 * - Sauvegarde dans fichier .fdaw (format XML via juce::ValueTree)
 * - Charge depuis fichier .fdaw
 * - Restaure l'état dans AudioEngine + Mixer
 *
 * Format :
 * - XML basé sur juce::ValueTree
 * - Structure hiérarchique (FastDAWProject → Transport/Grid/Tracks/MasterBus)
 * - Plugin state serialized en base64
 * - MIDI data serialized en base64 (Sprint 17)
 *
 * Thread-safety :
 * - Capture/Save : UI thread uniquement (pause audio avant capture)
 * - Load/Restore : UI thread uniquement (pause audio avant restore)
 *
 * Sprint 16 MVP :
 * - Transport (tempo, position, time signature)
 * - Grid (bars per grid, current bar)
 * - Tracks (volume, pan, mute, solo, armed, MIDI input)
 * - LoopCells (state, length, quantization, position)
 *
 * Sprint 17 :
 * - Plugin state (instruments + FX) - getStateInformation/setStateInformation
 * - MIDI data dans LoopCells (MidiBuffer → base64)
 * - Project metadata (name, author, creation date, version)
 */
class StateManager {
public:
    //==========================================================================
    // Public API

    /**
     * captureState - Capture l'état complet du projet
     *
     * @param engine    AudioEngine instance
     * @param mixer     Mixer instance
     * @return          ValueTree contenant l'état complet
     *
     * Thread-safety : UI thread uniquement (arrêter playback avant)
     */
    static juce::ValueTree captureState(AudioEngine& engine, Mixer& mixer);

    /**
     * saveToFile - Sauvegarde ValueTree dans fichier .fdaw (XML)
     *
     * @param file      Fichier destination
     * @param state     ValueTree à sauvegarder
     * @return          true si succès, false si erreur
     *
     * Thread-safety : UI thread uniquement
     */
    static bool saveToFile(const juce::File& file, const juce::ValueTree& state);

    /**
     * loadFromFile - Charge ValueTree depuis fichier .fdaw (XML)
     *
     * @param file      Fichier source
     * @return          ValueTree chargé (invalid si erreur)
     *
     * Thread-safety : UI thread uniquement
     */
    static juce::ValueTree loadFromFile(const juce::File& file);

    /**
     * restoreState - Restaure l'état du projet dans AudioEngine + Mixer
     *
     * @param state     ValueTree contenant l'état
     * @param engine    AudioEngine instance
     * @param mixer     Mixer instance
     *
     * Thread-safety : UI thread uniquement (arrêter playback avant)
     *
     * Note : Plugin loading (Sprint 17) nécessite async loading
     */
    static void restoreState(const juce::ValueTree& state, AudioEngine& engine, Mixer& mixer);

private:
    //==========================================================================
    // Capture (State → ValueTree)

    static juce::ValueTree captureTransport(AudioEngine& engine);
    static juce::ValueTree captureGrid(AudioEngine& engine);
    static juce::ValueTree captureTracks(Mixer& mixer);
    static juce::ValueTree captureTrack(TrackEngine& track, int trackIndex);
    static juce::ValueTree capturePlugin(juce::AudioPluginInstance* plugin);
    static juce::ValueTree captureLoopCells(TrackEngine& track);

    //==========================================================================
    // Restore (ValueTree → State)

    static void restoreTransport(const juce::ValueTree& state, AudioEngine& engine);
    static void restoreGrid(const juce::ValueTree& state, AudioEngine& engine);
    static void restoreTracks(const juce::ValueTree& state, Mixer& mixer, AudioEngine& engine);
    static void restoreLoopCells(const juce::ValueTree& state, TrackEngine& track);

    //==========================================================================
    // Helpers

    static juce::String loopCellStateToString(int stateEnum);
    static int stringToLoopCellState(const juce::String& str);

    static juce::String loopCellLengthToString(int lengthEnum);
    static int stringToLoopCellLength(const juce::String& str);

    static juce::String loopQuantizationToString(int quantEnum);
    static int stringToLoopQuantization(const juce::String& str);
};

} // namespace FastDAW
