#include "TrackPanel.h"
#include "../AudioEngine/AudioEngine.h"
#include "../AudioEngine/TrackEngine.h"
#include "../AudioEngine/Mixer.h"
#include "Theme.h"
#include "ThemeManager.h"

namespace FastDAW {

TrackPanel::TrackPanel(AudioEngine* engine, int trackIndex)
    : audioEngine(engine)
    , trackIdx(trackIndex)
{
    // === INSTRUMENT BANNER ===

    // Instrument name (text color updated dynamically in updatePluginName())
    pluginNameLabel.setText("Track " + juce::String(trackIdx + 1), juce::dontSendNotification);  // Updated by backend
    pluginNameLabel.setJustificationType(juce::Justification::centredLeft);
    pluginNameLabel.setFont(juce::FontOptions(22.0f, juce::Font::bold));
    pluginNameLabel.setColour(juce::Label::textColourId, juce::Colours::white);  // Default white
    pluginNameLabel.setInterceptsMouseClicks(false, false); // SPRINT 44: Pass clicks to parent for Menu
    addAndMakeVisible(pluginNameLabel);

    // === LOOP CELLS ===

    loopCellsPanel = std::make_unique<LoopCellsPanel>(trackIdx, audioEngine);
    addAndMakeVisible(loopCellsPanel.get());

    // === MIDI Placeholder ===

    midiPlaceholder.setText("MIDI (Sprint futur)", juce::dontSendNotification);
    midiPlaceholder.setJustificationType(juce::Justification::centred);
    midiPlaceholder.setFont(juce::FontOptions(12.0f));  // +2pt
    midiPlaceholder.setColour(juce::Label::textColourId, Theme::getTextColor().withAlpha(0.5f));
    addAndMakeVisible(midiPlaceholder);

    // === MIXER ===
    mixerView = std::make_unique<TrackMixerView>(engine, trackIndex);
    mixerView->setParentPanel(this); // SPRINT 44 FIX: Link for UI updates
    addAndMakeVisible(mixerView.get());

    // === Timer 60 FPS ===

    startTimer(16); // ~60 FPS

    // CRITICAL FIX: Reduced minimum size for screen fit
    // Banner: 30px, Loop Cells: 120px (2 cells visible), Mixer: 300px = 450px total
    setSize(200, 450);  // Width will be adjusted by parent, height minimum for visibility

    // Initial update
    updatePluginName();
}

void TrackPanel::paint(juce::Graphics& g) {
    // Background
    g.fillAll(Theme::getBackgroundDark());

    // INSTRUMENT BANNER: Color depends on equipment status
    auto bannerBounds = getLocalBounds().reduced(6).removeFromTop(30);

    // Check if track has instrument loaded (Robust check)
    bool hasInstrument = false;
    if (audioEngine && audioEngine->getCurrentVSTName(trackIdx).isNotEmpty()) {
        hasInstrument = true;
    }

    if (hasInstrument) {
        // YELLOW for equipped tracks
        g.setColour(juce::Colour(0xFFFFDD00));  // YELLOW
        g.fillRoundedRectangle(bannerBounds.toFloat(), 3.0f);

        // Border around banner (darker yellow)
        g.setColour(juce::Colour(0xFFCCAA00));
        g.drawRoundedRectangle(bannerBounds.toFloat(), 3.0f, 1.5f);
    } else {
        // SPRINT UI: Use theme color for empty tracks (not hardcoded grey)
        g.setColour(Theme::getFXEmptyColor());  // Parchemin foncé for Paper, grey for Cyberpunk
        g.fillRoundedRectangle(bannerBounds.toFloat(), 3.0f);

        // Border around banner
        g.setColour(Theme::getBorderColor());
        g.drawRoundedRectangle(bannerBounds.toFloat(), 3.0f, 1.5f);
    }

    // Bordure track panel - subtile, gris foncé (pas de couleur vive)
    g.setColour(juce::Colour(0xFF2A2A2A));  // Gris foncé subtil
    g.drawRect(getLocalBounds(), 1);
}

void TrackPanel::resized() {
    auto bounds = getLocalBounds().reduced(6);

    // === INSTRUMENT BANNER (30px fixed) ===
    auto bannerArea = bounds.removeFromTop(30);
    pluginNameLabel.setBounds(bannerArea.withTrimmedLeft(8));  // 8px left padding
    bounds.removeFromTop(4);

    int totalHeight = bounds.getHeight();

    // === FLEXIBLE LAYOUT: Loop Cells (30%) + Mixer (70%) ===
    int loopHeight = juce::jmax(120, totalHeight * 30 / 100);  // Min 120px (2 cells), ideally 30%
    int mixerHeight = totalHeight - loopHeight - 4;  // Rest for mixer

    // Ensure mixer gets at least 300px
    if (mixerHeight < 300) {
        mixerHeight = 300;
        loopHeight = totalHeight - mixerHeight - 4;
        if (loopHeight < 60) loopHeight = 60;  // Min 1 cell visible
    }

    loopCellsPanel->setBounds(bounds.removeFromTop(loopHeight));
    bounds.removeFromTop(4);

    mixerView->setBounds(bounds);  // Rest of space
}

void TrackPanel::mouseDown(const juce::MouseEvent& event) {
    if (!audioEngine) return;

    // SPRINT 44: Click on Header
    if (event.y < 34) { // Header area
        bool isOccupied = audioEngine->getCurrentVSTName(trackIdx).isNotEmpty();

        // Helper to show Load/Remove Menu
        auto showMenu = [this, isOccupied]() {
            juce::PopupMenu menu;
            menu.addSectionHeader("Instrument");
            
            if (isOccupied) {
                menu.addItem(10, "Remove Instrument");
                menu.addSeparator();
                menu.addSectionHeader("Replace with...");
            }
            
            menu.addItem(1, "Pianoteq 8");
            menu.addItem(2, "Opus");
            menu.addItem(3, "Kontakt 8");
            menu.addItem(4, "EZBass");
            menu.addItem(5, "EZKeys");
            menu.addItem(6, "Addictive Drums 2");
            menu.addItem(7, "Roli Studio Player");
            menu.addItem(8, "Omnisphere");

            menu.showMenuAsync(juce::PopupMenu::Options(), [this](int result) {
                if (result == 0) return;
                
                // Remove
                if (result == 10) {
                    audioEngine->getMixer().getTrack(trackIdx)->removeInstrument();
                    audioEngine->getMixer().rebuildGraph();
                    if (instrumentWindow) instrumentWindow.reset();
                    updatePluginName();
                    return;
                }
                
                // Load Logic
                juce::String path;
                if (result == 1) path = "/Library/Audio/Plug-Ins/Components/Pianoteq 8.component";
                else if (result == 2) path = "/Library/Audio/Plug-Ins/VST3/Opus.vst3";
                else if (result == 3) path = "/Library/Audio/Plug-Ins/VST3/Kontakt 8.vst3";
                else if (result == 4) path = "/Library/Audio/Plug-Ins/VST3/EZbass.vst3";
                else if (result == 5) path = "/Library/Audio/Plug-Ins/VST3/EZkeys.vst3";
                else if (result == 6) path = "/Library/Audio/Plug-Ins/VST3/Addictive Drums 2.vst3";
                else if (result == 7) path = "/Library/Audio/Plug-Ins/VST3/ROLI Studio Player.vst3";
                else if (result == 8) path = "/Library/Audio/Plug-Ins/VST3/Omnisphere.vst3";
                
                if (path.isEmpty()) return;
                
                juce::File file(path);
                if (!file.exists()) return;
                
                auto formatManager = std::make_unique<juce::AudioPluginFormatManager>();
                formatManager->addDefaultFormats();
                
                juce::OwnedArray<juce::PluginDescription> descriptions;
                for (int k = 0; k < formatManager->getNumFormats(); ++k) {
                    formatManager->getFormat(k)->findAllTypesForFile(descriptions, file.getFullPathName());
                    if (descriptions.size() > 0) break;
                }
                
                if (descriptions.isEmpty()) return;
                
                juce::String error;
                auto instance = formatManager->createPluginInstance(*descriptions.getFirst(), 48000.0, 512, error);
                
                if (instance) {
                    audioEngine->getMixer().getTrack(trackIdx)->setInstrument(std::move(instance));
                    audioEngine->getMixer().rebuildGraph();
                    updatePluginName();
                }
            });
        };

        // Right Click: Always Menu
        if (event.mods.isPopupMenu()) {
            showMenu();
            return;
        }

        // Left Click
        if (isOccupied) {
            // Toggle Window
            auto* track = audioEngine->getMixer().getTrack(trackIdx);
            if (track && track->getInstrument()) {
                if (!instrumentWindow) {
                    instrumentWindow = std::make_unique<PluginWindow>(track->getInstrument(), track->getInstrument()->getName());
                    instrumentWindow->onWindowClosed = [this]() {
                        juce::MessageManager::callAsync([this]() { instrumentWindow.reset(); });
                    };
                } else {
                    instrumentWindow->setVisible(!instrumentWindow->isVisible());
                    if (instrumentWindow->isVisible()) instrumentWindow->toFront(true);
                }
            }
        } else {
            // Empty: Show Load Menu
            showMenu();
        }
        return;
    }
    
    Component::mouseDown(event);
}

void TrackPanel::timerCallback() {
    // Update plugin name from backend
    updatePluginName();

    // Update mixer levels
    if (mixerView) {
        mixerView->updateFromBackend();
    }

    // LoopCellsPanel has own timer
}

void TrackPanel::updatePluginName() {
    if (!audioEngine) return;

    // SPRINT 44 FIX: Robust Name Fetching via AudioEngine API
    // This handles the Standard Mixer logic correctly.
    juce::String pluginName = "Track " + juce::String(trackIdx + 1);  // Default name
    bool hasInstrument = false;

    juce::String loadedName = audioEngine->getCurrentVSTName(trackIdx);
    if (loadedName.isNotEmpty()) {
        pluginName = loadedName;
        hasInstrument = true;
    }

    pluginNameLabel.setText(pluginName, juce::dontSendNotification);

    // Update text color based on instrument presence
    if (hasInstrument) {
        pluginNameLabel.setColour(juce::Label::textColourId, juce::Colours::black);  // BLACK on yellow
    } else {
        // SPRINT UI: Use theme text color for empty tracks
        pluginNameLabel.setColour(juce::Label::textColourId, Theme::getTextColor());
    }

    // Trigger repaint to update banner color
    repaint();
}

// Sprint 15: Solo exclusivity (used by MainWindow for solo exclusive logic)
void TrackPanel::setSoloed(bool soloed) {
    if (!audioEngine) return;

    // Set backend state - solo control now in TrackMixerView
    audioEngine->setTrackSoloSafe(trackIdx, soloed);
}

} // namespace FastDAW
