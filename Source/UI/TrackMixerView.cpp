#include "TrackMixerView.h"
#include "TrackPanel.h" // SPRINT 44 FIX
#include "../AudioEngine/AudioEngine.h"
#include "../AudioEngine/TrackEngine.h"
#include "../AudioEngine/Mixer.h"
#include "../AudioEngine/MeteringProcessor.h"
#include "Theme.h"
#include "ThemeManager.h"

namespace FastDAW {

TrackMixerView::TrackMixerView(AudioEngine* engine, int trackIndex)
    : audioEngine(engine)
    , trackIdx(trackIndex)
    , isClipping(false)
    , isHot(false)
{
    // Configure fader horizontal
    volumeSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    volumeSlider.setRange(0.0, 1.0, 0.01);
    
    float currentVol = 0.7f;
    if (audioEngine) {
        currentVol = audioEngine->getTrackGain(trackIndex);
    }
    volumeSlider.setValue(currentVol, juce::dontSendNotification);
    
    volumeSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    volumeSlider.onValueChange = [this]() { onVolumeChanged(); };
    addAndMakeVisible(volumeSlider);

    // Volume dB label
    volumeDbLabel.setText("0.0 dB", juce::dontSendNotification);
    volumeDbLabel.setJustificationType(juce::Justification::centred);
    volumeDbLabel.setFont(juce::FontOptions(20.0f, juce::Font::bold));
    volumeDbLabel.setColour(juce::Label::textColourId, ThemeManager::getColor(ColorToken::AccentPrimary));
    volumeDbLabel.setColour(juce::Label::backgroundColourId, ThemeManager::getColor(ColorToken::FaderTrack));
    addAndMakeVisible(volumeDbLabel);

    // MIDI input selector
    midiInputSelector.addItem("Any", 1);
    if (audioEngine) {
        auto deviceNames = audioEngine->getMidiDeviceNames();
        for (int i = 0; i < deviceNames.size(); ++i) {
            midiInputSelector.addItem(deviceNames[i], i + 2);
        }
    }
    midiInputSelector.setSelectedId(1, juce::dontSendNotification);
    midiInputSelector.onChange = [this]() { onMidiInputChanged(); };
    midiInputSelector.setColour(juce::ComboBox::backgroundColourId, ThemeManager::getColor(ColorToken::ButtonNormal));
    midiInputSelector.setColour(juce::ComboBox::textColourId, ThemeManager::getColor(ColorToken::TextPrimary));
    midiInputSelector.setColour(juce::ComboBox::outlineColourId, ThemeManager::getColor(ColorToken::PanelBorder));
    midiInputSelector.setJustificationType(juce::Justification::centred);
    midiInputSelector.setLookAndFeel(&midiSelectorLookAndFeel);  // BIGGER FONT (14px bold)
    addAndMakeVisible(midiInputSelector);

    // Buttons
    soloButton.setButtonText("S");
    soloButton.setClickingTogglesState(true);
    soloButton.setColour(juce::TextButton::buttonColourId, ThemeManager::getColor(ColorToken::ButtonNormal));
    soloButton.setColour(juce::TextButton::buttonOnColourId, ThemeManager::getColor(ColorToken::AccentSecondary));
    soloButton.setColour(juce::TextButton::textColourOffId, ThemeManager::getColor(ColorToken::TextPrimary));
    soloButton.setColour(juce::TextButton::textColourOnId, juce::Colours::black);
    soloButton.onClick = [this]() { onSoloClicked(); };
    addAndMakeVisible(soloButton);

    muteButton.setButtonText("M");
    muteButton.setClickingTogglesState(true);
    muteButton.setColour(juce::TextButton::buttonColourId, ThemeManager::getColor(ColorToken::ButtonNormal));
    muteButton.setColour(juce::TextButton::buttonOnColourId, ThemeManager::getColor(ColorToken::Warning));
    muteButton.setColour(juce::TextButton::textColourOffId, ThemeManager::getColor(ColorToken::TextPrimary));
    muteButton.setColour(juce::TextButton::textColourOnId, juce::Colours::white);
    muteButton.onClick = [this]() { onMuteClicked(); };
    addAndMakeVisible(muteButton);

    armButton.setButtonText("R");
    armButton.setClickingTogglesState(true);
    armButton.setColour(juce::TextButton::buttonColourId, ThemeManager::getColor(ColorToken::ButtonNormal));
    armButton.setColour(juce::TextButton::buttonOnColourId, ThemeManager::getColor(ColorToken::Record));
    armButton.setColour(juce::TextButton::textColourOffId, ThemeManager::getColor(ColorToken::TextPrimary));
    armButton.setColour(juce::TextButton::textColourOnId, juce::Colours::white);
    armButton.onClick = [this]() { onArmClicked(); };
    addAndMakeVisible(armButton);

    vuMeter = std::make_unique<VUMeterComponent>();
    addAndMakeVisible(vuMeter.get());

    if (audioEngine) {
        audioEngine->addListener(this);
    }

    updateFromBackend();
}

TrackMixerView::~TrackMixerView() {
    midiInputSelector.setLookAndFeel(nullptr);  // Clear before LookAndFeel is destroyed
    if (audioEngine) {
        audioEngine->removeListener(this);
    }
}

void TrackMixerView::paint(juce::Graphics& g) {
    g.fillAll(ThemeManager::getColor(ColorToken::PanelBackground));
    // Option B: Pas de bordure sur le mixer (subtil)

    if (isClipping && !clipIndicatorBounds.isEmpty()) {
        auto clipRect = clipIndicatorBounds.toFloat();
        g.setColour(juce::Colours::red.withAlpha(0.2f)); g.fillEllipse(clipRect.expanded(6.0f));
        g.setColour(juce::Colours::red.withAlpha(0.4f)); g.fillEllipse(clipRect.expanded(4.0f));
        g.setColour(juce::Colours::red.withAlpha(0.7f)); g.fillEllipse(clipRect.expanded(2.0f));
        g.setColour(juce::Colours::red); g.fillEllipse(clipRect);
    }

    for (int i = 0; i < NUM_FX_SLOTS; ++i) {
        if (!fxSlotBounds[i].isEmpty()) {
            drawFXSlot(g, fxSlotBounds[i], i);
        }
    }

    if (isHot && !hotBadgeBounds.isEmpty()) {
        auto hotRect = hotBadgeBounds.toFloat();
        int time = juce::Time::getMillisecondCounter();
        bool pulse = (time / 500) % 2 == 0;
        float alpha = pulse ? 1.0f : 0.6f;

        g.setColour(juce::Colours::orange.withAlpha(0.2f)); g.fillRoundedRectangle(hotRect.expanded(6.0f), 5.0f);
        g.setColour(juce::Colours::orange.withAlpha(0.4f)); g.fillRoundedRectangle(hotRect.expanded(4.0f), 4.0f);
        g.setColour(juce::Colours::orange.withAlpha(0.6f * alpha)); g.fillRoundedRectangle(hotRect.expanded(2.0f), 3.5f);
        g.setColour(juce::Colours::orange.withAlpha(alpha)); g.fillRoundedRectangle(hotRect, 3.0f);
        g.setColour(juce::Colours::darkorange); g.drawRoundedRectangle(hotRect, 3.0f, 1.5f);
        g.setColour(juce::Colours::black);
        g.setFont(juce::FontOptions(20.0f, juce::Font::bold));  // +2pt for readability
        g.drawText("ON AIR", hotBadgeBounds, juce::Justification::centred);
    }

    if (armButton.getToggleState()) {
        int time = juce::Time::getMillisecondCounter();
        bool pulse = (time / 300) % 2 == 0;
        auto armBounds = armButton.getBounds().toFloat();
        g.setColour(juce::Colours::orange.withAlpha(pulse ? 0.8f : 0.3f));
        g.drawRoundedRectangle(armBounds.expanded(2), 3.0f, 2.0f);
    }
}

void TrackMixerView::resized() {
    auto bounds = getLocalBounds().reduced(4);

    hotBadgeBounds = bounds.removeFromTop(20);
    bounds.removeFromTop(2);

    auto fxArea = bounds.removeFromBottom(4 * 60 + 3 * 4);
    for (int i = 3; i >= 0; --i) {
        fxSlotBounds[i] = fxArea.removeFromBottom(60).reduced(2, 0);
        if (i > 0) fxArea.removeFromBottom(4);
    }
    bounds.removeFromBottom(4);

    midiInputSelector.setBounds(bounds.removeFromBottom(22).reduced(2, 0));  // BIGGER (was 16px)
    bounds.removeFromBottom(2);

    auto buttonArea = bounds.removeFromBottom(25);
    int buttonWidth = buttonArea.getWidth() / 3;
    soloButton.setBounds(buttonArea.removeFromLeft(buttonWidth).reduced(2, 0));
    muteButton.setBounds(buttonArea.removeFromLeft(buttonWidth).reduced(2, 0));
    armButton.setBounds(buttonArea.reduced(2, 0));
    bounds.removeFromBottom(2);

    auto vuArea = bounds.removeFromTop(30);
    clipIndicatorBounds = vuArea.removeFromTop(8).withSizeKeepingCentre(8, 8);
    vuArea.removeFromTop(2);
    vuMeter->setBounds(vuArea);
    bounds.removeFromTop(4);

    volumeDbLabel.setBounds(bounds.removeFromTop(24));
    bounds.removeFromTop(4);

    auto faderBounds = bounds.removeFromTop(20);
    volumeSlider.setBounds(faderBounds.reduced(4, 0));
}

void TrackMixerView::updateFromBackend() {
    if (!audioEngine) return;

    float levelPeak = 0.0f;
    float levelRMS = 0.0f;

    // SPRINT 44 FIX: Always use Standard Mixer metering
    auto* track = audioEngine->getMixer().getTrack(trackIdx);
    if (track) {
        levelPeak = track->getLevelPeak();
        levelRMS = track->getLevelRMS();
    }

    vuMeter->setLevel(levelPeak, levelRMS);
    vuMeter->setBorderColor(juce::Colour(0xFF444444)); // Default grey

    float currentVolume = static_cast<float>(volumeSlider.getValue());
    float db = linearToDb(currentVolume);
    volumeDbLabel.setText(juce::String(db, 1) + " dB", juce::dontSendNotification);

    bool wasClipping = isClipping;
    isClipping = (levelPeak >= 0.99f);

    if (wasClipping != isClipping) {
        repaint();
    }

    if (track) {
        bool isSolo = track->isSolo();
        bool isMuted = track->isMuted();
        bool isArmed = track->isArmed();

        if (soloButton.getToggleState() != isSolo) soloButton.setToggleState(isSolo, juce::dontSendNotification);
        if (muteButton.getToggleState() != isMuted) muteButton.setToggleState(isMuted, juce::dontSendNotification);
        if (armButton.getToggleState() != isArmed) armButton.setToggleState(isArmed, juce::dontSendNotification);

        // Sync MIDI input selector from backend (fixes save/load persistence)
        int backendMidiInput = track->getMidiInput();
        int expectedSelectedId = backendMidiInput + 1;  // ComboBox ID is 1-based (1 = "Any" = index 0)
        if (midiInputSelector.getSelectedId() != expectedSelectedId) {
            midiInputSelector.setSelectedId(expectedSelectedId, juce::dontSendNotification);
        }

        // ON AIR: Show when instrument is loaded (not just when armed)
        bool wasHot = isHot;
        isHot = (track->getInstrument() != nullptr);

        if (wasHot != isHot) {
            repaint();
        }
    }
}

void TrackMixerView::onVolumeChanged() {
    if (!audioEngine) return;
    float value = static_cast<float>(volumeSlider.getValue());
    audioEngine->setTrackVolume(trackIdx, value);
    float db = linearToDb(value);
    volumeDbLabel.setText(juce::String(db, 1) + " dB", juce::dontSendNotification);
}

void TrackMixerView::onMidiInputChanged() {
    if (!audioEngine) return;
    int selectedId = midiInputSelector.getSelectedId();
    int midiInputIndex = selectedId - 1;
    audioEngine->setTrackMidiInput(trackIdx, midiInputIndex);
}

float TrackMixerView::linearToDb(float linear) const {
    if (linear <= 0.0f) return -60.0f;
    return 20.0f * std::log10(linear);
}

void TrackMixerView::onSoloClicked() {
    if (!audioEngine) return;
    bool solo = soloButton.getToggleState();
    audioEngine->setTrackSoloSafe(trackIdx, solo);
}

void TrackMixerView::onMuteClicked() {
    if (!audioEngine) return;
    bool mute = muteButton.getToggleState();
    audioEngine->setTrackMute(trackIdx, mute);
}

void TrackMixerView::onArmClicked() {
    if (!audioEngine) return;
    bool armed = armButton.getToggleState();
    audioEngine->setTrackRecord(trackIdx, armed);
}

void TrackMixerView::mouseDown(const juce::MouseEvent& event) {
    if (!audioEngine) return;

    // Check if click is in any FX slot
    for (int i = 0; i < NUM_FX_SLOTS; ++i) {
        if (fxSlotBounds[i].contains(event.position.toInt())) {
            // SPRINT 44 FIX: 4 Dedicated FX Slots (Indices 0..3 map directly to Backend FX 0..3)
            bool isOccupied = audioEngine->isFXSlotOccupied(trackIdx, i);
            bool isBypassed = audioEngine->getFXBypass(trackIdx, i);

            // Right Click: Menu
            if (event.mods.isPopupMenu()) {
                juce::PopupMenu menu;
                if (isOccupied) {
                    menu.addItem(2, isBypassed ? "Un-Bypass" : "Bypass");
                    menu.addSeparator();
                    menu.addItem(3, "Remove FX", true, false, nullptr);
                } else {
                    menu.addItem(10, "Load FX...");
                }

                menu.showMenuAsync(juce::PopupMenu::Options(),
                    [this, i, isBypassed](int result) {
                        if (result == 2) audioEngine->setFXBypass(trackIdx, i, !isBypassed);
                        else if (result == 3) {
                            audioEngine->removeFX(trackIdx, i);
                            if (pluginWindows[i]) pluginWindows[i].reset(); 
                        }
                    });
                return;
            }

            // Left Click: Toggle Window (Occupied) or Load (Empty)
            if (isOccupied) {
                auto* plugin = audioEngine->getFXPlugin(trackIdx, i);
                if (plugin) {
                    if (!pluginWindows[i]) {
                        pluginWindows[i] = std::make_unique<PluginWindow>(plugin, plugin->getName());
                        pluginWindows[i]->onWindowClosed = [this, i]() {
                            juce::MessageManager::callAsync([this, i]() { pluginWindows[i].reset(); });
                        };
                    } else {
                        pluginWindows[i]->setVisible(!pluginWindows[i]->isVisible());
                        if (pluginWindows[i]->isVisible()) pluginWindows[i]->toFront(true);
                    }
                }
            } else {
                // Quick Load Menu (FX Only)
                juce::PopupMenu menu;
                menu.addSectionHeader("Effects");
                menu.addItem(4, "LA-2 Compressor");
                menu.addItem(5, "ValhallaRoom");
                menu.addItem(6, "LA-2A Silver");
                menu.addItem(7, "S1 Stereo Imager");

                menu.showMenuAsync(juce::PopupMenu::Options(), [this, i](int result) {
                    if (result == 0) return;

                    juce::String path;
                    juce::String pluginNameToFind;  // For WaveShell plugins

                    if (result == 4) path = "/Library/Audio/Plug-Ins/VST3/uaudio_teletronix_la-2.vst3";
                    else if (result == 5) path = "/Library/Audio/Plug-Ins/VST3/ValhallaRoom.vst3";
                    else if (result == 6) path = "/Library/Audio/Plug-Ins/VST3/uaudio_teletronix_la-2a_silver.vst3";
                    else if (result == 7) {
                        // Waves S1 is inside WaveShell - need to scan shell and find by name
                        path = "/Library/Audio/Plug-Ins/VST3/WaveShell1-VST3 15.5.vst3";
                        pluginNameToFind = "S1 Stereo Imager";
                    }

                    if (path.isEmpty()) return;

                    juce::File file(path);
                    if (!file.exists()) {
                        DBG("FX Load: File not found: " + path);
                        return;
                    }

                    auto formatManager = std::make_unique<juce::AudioPluginFormatManager>();
                    formatManager->addDefaultFormats();

                    juce::OwnedArray<juce::PluginDescription> descriptions;
                    for (int k = 0; k < formatManager->getNumFormats(); ++k) {
                        formatManager->getFormat(k)->findAllTypesForFile(descriptions, file.getFullPathName());
                        if (descriptions.size() > 0) break;
                    }

                    if (descriptions.isEmpty()) {
                        DBG("FX Load: No plugins found in: " + path);
                        return;
                    }

                    // Find the right plugin description
                    juce::PluginDescription* descToUse = nullptr;

                    if (pluginNameToFind.isNotEmpty()) {
                        // WaveShell: Search for specific plugin by name
                        DBG("FX Load: Searching WaveShell for '" + pluginNameToFind + "' among " + juce::String(descriptions.size()) + " plugins...");
                        for (auto* desc : descriptions) {
                            DBG("  - Found: " + desc->name);
                            if (desc->name.containsIgnoreCase(pluginNameToFind) ||
                                desc->name.containsIgnoreCase("S1 Imager") ||
                                desc->name.containsIgnoreCase("S1Imager")) {
                                descToUse = desc;
                                DBG("FX Load: Matched '" + desc->name + "'");
                                break;
                            }
                        }
                        if (!descToUse) {
                            DBG("FX Load: Plugin '" + pluginNameToFind + "' not found in WaveShell");
                            return;
                        }
                    } else {
                        // Regular plugin: use first description
                        descToUse = descriptions.getFirst();
                    }

                    juce::String error;
                    auto instance = formatManager->createPluginInstance(*descToUse, 48000.0, 512, error);

                    if (instance) {
                        DBG("FX Load: Successfully loaded: " + instance->getName());
                        audioEngine->getMixer().getTrack(trackIdx)->setFX(i, std::move(instance));
                        audioEngine->getMixer().rebuildGraph();
                    } else {
                        DBG("FX Load: Failed to create instance: " + error);
                    }
                });
            }
            return;
        }
    }

    Component::mouseDown(event);
}

void TrackMixerView::drawFXSlot(juce::Graphics& g, const juce::Rectangle<int>& bounds, int slotIndex) {
    if (!audioEngine) return;

    // SPRINT 44 FIX: 4 Dedicated FX Slots (Indices 0..3 map directly to Backend FX 0..3)
    bool isOccupied = audioEngine->isFXSlotOccupied(trackIdx, slotIndex);
    bool isBypassed = audioEngine->getFXBypass(trackIdx, slotIndex);
    juce::String name;

    if (isOccupied) {
        if (auto* plugin = audioEngine->getFXPlugin(trackIdx, slotIndex)) {
            name = plugin->getName();
        }
    }
    // Empty slot: NO TEXT (just empty box)

    // Option B: Bordure uniquement pour les slots occupés (jaune), pas de bordure pour les vides
    auto slotRect = bounds.toFloat();

    // Background
    g.setColour(ThemeManager::getColor(ColorToken::FaderTrack));
    g.fillRoundedRectangle(slotRect, 3.0f);

    if (isBypassed) {
        g.setColour(juce::Colour(0xFF00AAFF).withAlpha(0.35f));
        g.fillRoundedRectangle(slotRect, 3.0f);
    }

    // Bordure uniquement pour les slots occupés
    if (isOccupied) {
        juce::Colour borderColor = ThemeManager::getColor(ColorToken::AccentPrimary);

        // Glow subtil pour les slots actifs (pas bypass)
        if (!isBypassed) {
            g.setColour(borderColor.withAlpha(0.15f));
            g.drawRoundedRectangle(slotRect.expanded(2.0f), 3.0f, 1.5f);
        }

        // Bordure jaune fine
        g.setColour(borderColor);
        g.drawRoundedRectangle(slotRect.reduced(1.0f), 3.0f, 1.5f);
    }
    // Slots vides: pas de bordure (Option B subtil)

    // Only draw text if occupied
    if (isOccupied) {
        if (isBypassed) {
            g.setColour(ThemeManager::getColor(ColorToken::TextPrimary).withAlpha(0.6f));
        } else {
            g.setColour(ThemeManager::getColor(ColorToken::TextPrimary));
        }
        g.setFont(juce::FontOptions(14.0f, juce::Font::bold));
        g.drawText(name, bounds.reduced(2, 0), juce::Justification::centred, true);
    }
}

void TrackMixerView::onMuteChanged(int trackId, bool muted) {
    if (trackId != trackIdx) return;
    muteButton.setToggleState(muted, juce::dontSendNotification);
}

void TrackMixerView::onSoloChanged(int trackId, bool solo) {
    if (trackId != trackIdx) return;
    soloButton.setToggleState(solo, juce::dontSendNotification);
}

void TrackMixerView::onArmChanged(int trackId, bool armed) {
    if (trackId != trackIdx) return;
    armButton.setToggleState(armed, juce::dontSendNotification);
    repaint();
}

void TrackMixerView::onFXSlotChanged(int trackId, int fxSlot) {
    if (trackId != trackIdx) return;
    repaint();
    
    // SPRINT 44 FIX: Update Parent Title
    if (parentPanel) parentPanel->updatePluginName();
}

void TrackMixerView::onMidiInputChanged(int trackId, int midiInput) {
    if (trackId != trackIdx) return;
}

} // namespace FastDAW