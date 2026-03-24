#include "MidiRouter.h"
#include "Mixer.h"
#include "TrackEngine.h"

namespace FastDAW {

MidiRouter::MidiRouter()
    : routingMode(RoutingMode::SELECTED)
    , selectedTrackIndex(0)
    , previousSelectedTrack(0)
{
}

MidiRouter::~MidiRouter() {
}

void MidiRouter::setRoutingMode(RoutingMode mode) {
    if (routingMode != mode) {
        // Changement de mode : envoyer AllNotesOff
        routingMode = mode;
    }
}

void MidiRouter::setSelectedTrack(int trackIndex) {
    if (selectedTrackIndex != trackIndex) {
        previousSelectedTrack = selectedTrackIndex;
        selectedTrackIndex = trackIndex;

        // Note: AllNotesOff sera envoyé dans routeMidi() si mode SELECTED
    }
}

void MidiRouter::routeMidi(juce::MidiBuffer& midiBuffer, Mixer& mixer) {
    // Détecte changement de piste sélectionnée
    if (routingMode == RoutingMode::SELECTED && selectedTrackIndex != previousSelectedTrack) {
        // Envoie AllNotesOff à l'ancienne piste
        if (previousSelectedTrack >= 0 && previousSelectedTrack < mixer.getNumTracks()) {
            sendAllNotesOff(previousSelectedTrack, mixer);
        }
        previousSelectedTrack = selectedTrackIndex;
    }

    // Applique routing selon mode
    applyRoutingMode(midiBuffer, mixer);
}

void MidiRouter::sendAllNotesOff(int trackIndex, Mixer& mixer) {
    auto* track = mixer.getTrack(trackIndex);
    if (!track) {
        return;
    }

    juce::MidiBuffer allNotesOff;
    for (int ch = 1; ch <= 16; ++ch) {
        allNotesOff.addEvent(juce::MidiMessage::allNotesOff(ch), 0);
    }

    // TODO: Envoyer à l'instrument de la piste
    // Pour l'instant, c'est géré par le graph lors du processBlock
}

void MidiRouter::sendAllNotesOffAllTracks(Mixer& mixer) {
    for (int i = 0; i < mixer.getNumTracks(); ++i) {
        sendAllNotesOff(i, mixer);
    }
}

//==============================================================================
// Private helpers

void MidiRouter::buildPerTrackBuffers(const juce::MidiBuffer& inputMidi, Mixer& mixer) {
    const int numTracks = mixer.getNumTracks();

    // Redimensionne buffers si nécessaire
    if (static_cast<int>(perTrackBuffers.size()) != numTracks) {
        perTrackBuffers.clear();
        perTrackBuffers.resize(numTracks);
    }

    // Clear tous les buffers
    for (auto& buf : perTrackBuffers) {
        buf.clear();
    }
}

void MidiRouter::applyRoutingMode(const juce::MidiBuffer& inputMidi, Mixer& mixer) {
    // SPRINT 44: Enforce Strict Channel Isolation (Cubase-style)
    // Instead of "Selected Track" receiving everything, we strictly map:
    // MIDI Ch 1 -> Track 1
    // MIDI Ch 2 -> Track 2
    // ...
    // MIDI Ch 16 -> Track 16
    
    // This effectively isolates tracks if the user sets their keyboards to different channels.
    routeChannelMap(inputMidi, mixer);
}

void MidiRouter::routeSelected(const juce::MidiBuffer& inputMidi, Mixer& mixer) {
    // Route tout le MIDI vers la piste sélectionnée uniquement

    if (selectedTrackIndex < 0 || selectedTrackIndex >= mixer.getNumTracks()) {
        return;
    }

    auto* track = mixer.getTrack(selectedTrackIndex);
    if (!track || !track->getInstrument()) {
        return;
    }

    // Callback MIDI events vers UI (Sprint 3 compat) + Active Notes (Sprint 10)
    if (track->onMidiEvent) {
        for (const auto metadata : inputMidi) {
            auto msg = metadata.getMessage();
            if (msg.isNoteOn()) {
                track->onMidiEvent(msg.getNoteNumber(), msg.getFloatVelocity(), true);
                track->updateActiveNotes(msg.getNoteNumber(), msg.getFloatVelocity(), true, msg.getChannel());
            } else if (msg.isNoteOff()) {
                track->onMidiEvent(msg.getNoteNumber(), msg.getFloatVelocity(), false);
                track->updateActiveNotes(msg.getNoteNumber(), 0.0f, false, msg.getChannel());
            }
        }
    }

    // Le MIDI sera traité par l'instrument dans le graph processBlock
}

void MidiRouter::routeArmed(const juce::MidiBuffer& inputMidi, Mixer& mixer) {
    // Route le MIDI vers toutes les pistes armées

    for (int i = 0; i < mixer.getNumTracks(); ++i) {
        auto* track = mixer.getTrack(i);
        if (!track || !track->isArmed() || !track->getInstrument()) {
            continue;
        }

        // Callback MIDI events vers UI + Active Notes (Sprint 10)
        if (track->onMidiEvent) {
            for (const auto metadata : inputMidi) {
                auto msg = metadata.getMessage();
                if (msg.isNoteOn()) {
                    track->onMidiEvent(msg.getNoteNumber(), msg.getFloatVelocity(), true);
                    track->updateActiveNotes(msg.getNoteNumber(), msg.getFloatVelocity(), true, msg.getChannel());
                } else if (msg.isNoteOff()) {
                    track->onMidiEvent(msg.getNoteNumber(), msg.getFloatVelocity(), false);
                    track->updateActiveNotes(msg.getNoteNumber(), 0.0f, false, msg.getChannel());
                }
            }
        }
    }

    // Le MIDI sera traité par les instruments dans le graph processBlock
}

void MidiRouter::routeChannelMap(const juce::MidiBuffer& inputMidi, Mixer& mixer) {
    // Route selon canal MIDI : canal 1 → piste 0, canal 2 → piste 1, etc.

    buildPerTrackBuffers(inputMidi, mixer);

    for (const auto metadata : inputMidi) {
        auto msg = metadata.getMessage();
        int midiChannel = msg.getChannel();  // 1-16

        if (midiChannel < 1 || midiChannel > 16) {
            continue;
        }

        int trackIndex = midiChannel - 1;  // 0-15

        if (trackIndex >= mixer.getNumTracks()) {
            continue;
        }

        auto* track = mixer.getTrack(trackIndex);
        if (!track || !track->getInstrument()) {
            continue;
        }

        // Ajoute message au buffer de cette piste
        perTrackBuffers[trackIndex].addEvent(msg, metadata.samplePosition);

        // Callback MIDI events vers UI + Active Notes (Sprint 10)
        if (track->onMidiEvent) {
            if (msg.isNoteOn()) {
                track->onMidiEvent(msg.getNoteNumber(), msg.getFloatVelocity(), true);
                track->updateActiveNotes(msg.getNoteNumber(), msg.getFloatVelocity(), true, msg.getChannel());
            } else if (msg.isNoteOff()) {
                track->onMidiEvent(msg.getNoteNumber(), msg.getFloatVelocity(), false);
                track->updateActiveNotes(msg.getNoteNumber(), 0.0f, false, msg.getChannel());
            }
        }
    }

    // Les buffers per-track seront utilisés par le graph
}

} // namespace FastDAW
