#include "MasteringDashboard.h"
#include "Theme.h"
#include "../AudioEngine/AudioEngine.h"

namespace FastDAW {

// Cyberpunk 2077 Colors (same as ExportDashboard for consistency)
namespace MasteringColors {
    static const juce::Colour neonYellow     { 0xFFFCEE0A };  // Main accent - jaune fluo
    static const juce::Colour neonCyan       { 0xFF00F0FF };  // Secondary accent
    static const juce::Colour neonMagenta    { 0xFFFF2D6A };  // Tertiary accent
    static const juce::Colour neonOrange     { 0xFFFF6B00 };  // Ozone accent
    static const juce::Colour neonGreen      { 0xFF00FF66 };  // Success
    static const juce::Colour darkBg         { 0xFF0A0A0F };  // Very dark background
    static const juce::Colour panelBg        { 0xFF12121A };  // Panel background
    static const juce::Colour cardBg         { 0xFF1A1A24 };  // Card background
    static const juce::Colour textPrimary    { 0xFFE8E8E8 };  // Primary text
    static const juce::Colour textDim        { 0xFF808090 };  // Dim text
    static const juce::Colour borderGlow     { 0x40FCEE0A };  // Glow border
}

//==============================================================================
// WaveformDisplay
//==============================================================================

WaveformDisplay::WaveformDisplay()
{
    formatManager.registerBasicFormats();
    thumbnail = std::make_unique<juce::AudioThumbnail>(512, formatManager, thumbnailCache);
}

void WaveformDisplay::setAudioFile(const juce::File& file)
{
    if (file.existsAsFile())
    {
        thumbnail->setSource(new juce::FileInputSource(file));
        repaint();
    }
}

void WaveformDisplay::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    // CYBERPUNK 2077: Angular path with cut corner (top-right)
    float cutSize = 12.0f;
    juce::Path angularPath;
    angularPath.startNewSubPath(bounds.getX(), bounds.getY());
    angularPath.lineTo(bounds.getRight() - cutSize, bounds.getY());
    angularPath.lineTo(bounds.getRight(), bounds.getY() + cutSize);
    angularPath.lineTo(bounds.getRight(), bounds.getBottom());
    angularPath.lineTo(bounds.getX(), bounds.getBottom());
    angularPath.closeSubPath();

    // Background gradient
    juce::ColourGradient bgGrad(MasteringColors::cardBg, 0.0f, 0.0f,
                                 MasteringColors::darkBg, 0.0f, bounds.getHeight(),
                                 false);
    g.setGradientFill(bgGrad);
    g.fillPath(angularPath);

    // Border - Angular style
    g.setColour(waveformColor.withAlpha(0.5f));
    g.strokePath(angularPath, juce::PathStrokeType(1.5f));

    // Label
    if (label.isNotEmpty())
    {
        g.setColour(waveformColor);
        g.setFont(juce::FontOptions(14.0f).withStyle("Bold"));
        g.drawText(label, bounds.reduced(10.0f, 5.0f), juce::Justification::topLeft);
    }

    // Waveform
    auto waveformBounds = bounds.reduced(10.0f, 25.0f);

    if (thumbnail->getTotalLength() > 0)
    {
        // Draw waveform with glow effect
        for (int i = 3; i >= 0; --i)
        {
            g.setColour(waveformColor.withAlpha(0.15f / static_cast<float>(i + 1)));
            thumbnail->drawChannels(g, waveformBounds.toNearestInt().expanded(i * 2),
                                    0.0, thumbnail->getTotalLength(), 1.0f);
        }

        g.setColour(waveformColor);
        thumbnail->drawChannels(g, waveformBounds.toNearestInt(),
                                0.0, thumbnail->getTotalLength(), 1.0f);
    }
    else
    {
        // Placeholder
        g.setColour(MasteringColors::textDim);
        g.setFont(juce::FontOptions(16.0f));
        g.drawText("// NO AUDIO LOADED", waveformBounds, juce::Justification::centred);
    }
}

void WaveformDisplay::resized()
{
}

//==============================================================================
// MasteringDashboard
//==============================================================================

MasteringDashboard::MasteringDashboard()
{
    // Register VST3 format for manual plugin loading (NO SCAN)
    pluginFormatManager.addDefaultFormats();

    setupComponents();
}

MasteringDashboard::~MasteringDashboard()
{
    stopTimer();

    // Clean up Ozone window before instance
    ozoneWindow.reset();
    ozoneInstance.reset();
}

void MasteringDashboard::setupComponents()
{
    // Waveform displays
    originalWaveform.setWaveformColor(MasteringColors::neonCyan);
    originalWaveform.setLabel("ORIGINAL");
    addAndMakeVisible(originalWaveform);

    masteredWaveform.setWaveformColor(MasteringColors::neonOrange);
    masteredWaveform.setLabel("MASTERED // OZONE 11");
    addAndMakeVisible(masteredWaveform);

    // Ozone is now in a floating window - no container needed

    // Title section
    titleLabel.setText("TITLE", juce::dontSendNotification);
    titleLabel.setFont(juce::FontOptions(16.0f).withStyle("Bold"));
    titleLabel.setColour(juce::Label::textColourId, MasteringColors::neonYellow);
    addAndMakeVisible(titleLabel);

    titleEditor.setMultiLine(false);
    titleEditor.setFont(juce::FontOptions(22.0f).withStyle("Bold"));
    titleEditor.setColour(juce::TextEditor::backgroundColourId, MasteringColors::cardBg);
    titleEditor.setColour(juce::TextEditor::textColourId, MasteringColors::textPrimary);
    titleEditor.setColour(juce::TextEditor::outlineColourId, MasteringColors::neonYellow.withAlpha(0.5f));
    titleEditor.setColour(juce::TextEditor::focusedOutlineColourId, MasteringColors::neonYellow);
    addAndMakeVisible(titleEditor);

    // Description section
    descriptionLabel.setText("DESCRIPTION", juce::dontSendNotification);
    descriptionLabel.setFont(juce::FontOptions(16.0f).withStyle("Bold"));
    descriptionLabel.setColour(juce::Label::textColourId, MasteringColors::neonYellow);
    addAndMakeVisible(descriptionLabel);

    descriptionEditor.setMultiLine(true);
    descriptionEditor.setReturnKeyStartsNewLine(true);
    descriptionEditor.setFont(juce::FontOptions(16.0f));
    descriptionEditor.setColour(juce::TextEditor::backgroundColourId, MasteringColors::cardBg);
    descriptionEditor.setColour(juce::TextEditor::textColourId, MasteringColors::textPrimary);
    descriptionEditor.setColour(juce::TextEditor::outlineColourId, MasteringColors::neonYellow.withAlpha(0.5f));
    descriptionEditor.setColour(juce::TextEditor::focusedOutlineColourId, MasteringColors::neonYellow);
    addAndMakeVisible(descriptionEditor);

    // Tags section
    tagsLabel.setText("TAGS // SOUNDCLOUD", juce::dontSendNotification);
    tagsLabel.setFont(juce::FontOptions(16.0f).withStyle("Bold"));
    tagsLabel.setColour(juce::Label::textColourId, MasteringColors::neonCyan);
    addAndMakeVisible(tagsLabel);

    tagsEditor.setMultiLine(false);
    tagsEditor.setFont(juce::FontOptions(16.0f));
    tagsEditor.setColour(juce::TextEditor::backgroundColourId, MasteringColors::cardBg);
    tagsEditor.setColour(juce::TextEditor::textColourId, MasteringColors::neonCyan);
    tagsEditor.setColour(juce::TextEditor::outlineColourId, MasteringColors::neonCyan.withAlpha(0.5f));
    tagsEditor.setColour(juce::TextEditor::focusedOutlineColourId, MasteringColors::neonCyan);
    addAndMakeVisible(tagsEditor);

    // Cover art section
    coverArtLabel.setText("COVER ART // 3000x3000", juce::dontSendNotification);
    coverArtLabel.setFont(juce::FontOptions(16.0f).withStyle("Bold"));
    coverArtLabel.setColour(juce::Label::textColourId, MasteringColors::neonMagenta);
    addAndMakeVisible(coverArtLabel);

    addAndMakeVisible(coverArtView);

    // Audio file info
    audioFileLabel.setText("AUDIO FILE", juce::dontSendNotification);
    audioFileLabel.setFont(juce::FontOptions(14.0f).withStyle("Bold"));
    audioFileLabel.setColour(juce::Label::textColourId, MasteringColors::textDim);
    addAndMakeVisible(audioFileLabel);

    audioFileInfo.setText("No audio file loaded", juce::dontSendNotification);
    audioFileInfo.setFont(juce::FontOptions(14.0f));
    audioFileInfo.setColour(juce::Label::textColourId, MasteringColors::textPrimary);
    addAndMakeVisible(audioFileInfo);

    // Status / Progress
    statusLabel.setText("// READY FOR MASTERING", juce::dontSendNotification);
    statusLabel.setFont(juce::FontOptions(18.0f).withStyle("Bold"));
    statusLabel.setColour(juce::Label::textColourId, MasteringColors::neonYellow);
    addAndMakeVisible(statusLabel);

    progressBar.setColour(juce::ProgressBar::foregroundColourId, MasteringColors::neonYellow);
    progressBar.setColour(juce::ProgressBar::backgroundColourId, MasteringColors::cardBg);
    addAndMakeVisible(progressBar);

    // Setup button helper
    auto setupButton = [](juce::TextButton& btn, const juce::String& text,
                         juce::Colour bgColor, juce::Colour textColor) {
        btn.setButtonText(text);
        btn.setColour(juce::TextButton::buttonColourId, bgColor);
        btn.setColour(juce::TextButton::buttonOnColourId, bgColor.brighter(0.2f));
        btn.setColour(juce::TextButton::textColourOnId, textColor);
        btn.setColour(juce::TextButton::textColourOffId, textColor);
    };

    // Main action buttons
    setupButton(loadAudioButton, "LOAD AUDIO", MasteringColors::cardBg, MasteringColors::neonCyan);
    loadAudioButton.onClick = [this]() { browseAudioFile(); };
    addAndMakeVisible(loadAudioButton);

    setupButton(loadOzoneButton, "LOAD OZONE 11", MasteringColors::neonOrange, juce::Colours::black);
    loadOzoneButton.onClick = [this]() { loadOzone11(); };
    addAndMakeVisible(loadOzoneButton);

    setupButton(masterButton, "MASTER", MasteringColors::neonGreen, juce::Colours::black);
    masterButton.onClick = [this]() { startMastering(); };
    addAndMakeVisible(masterButton);

    setupButton(exportButton, "EXPORT MASTERIZED", MasteringColors::neonYellow, juce::Colours::black);
    exportButton.onClick = [this]() { exportMasterized(); };
    addAndMakeVisible(exportButton);

    setupButton(generateAIButton, "GENERATE AI METADATA", MasteringColors::neonMagenta, juce::Colours::white);
    generateAIButton.onClick = [this]() { generateAIMetadata(); };
    addAndMakeVisible(generateAIButton);

    // Utility buttons
    setupButton(openFolderButton, "OPEN FOLDER", MasteringColors::cardBg, MasteringColors::textPrimary);
    openFolderButton.onClick = [this]() { openExportFolder(); };
    addAndMakeVisible(openFolderButton);

    setupButton(copyTitleButton, "COPY", MasteringColors::cardBg, MasteringColors::neonYellow);
    copyTitleButton.onClick = [this]() { copyTitle(); };
    addAndMakeVisible(copyTitleButton);

    setupButton(copyDescButton, "COPY", MasteringColors::cardBg, MasteringColors::neonYellow);
    copyDescButton.onClick = [this]() { copyDescription(); };
    addAndMakeVisible(copyDescButton);

    setupButton(copyTagsButton, "COPY", MasteringColors::cardBg, MasteringColors::neonCyan);
    copyTagsButton.onClick = [this]() { copyTags(); };
    addAndMakeVisible(copyTagsButton);

    setupButton(regenerateButton, "REGENERATE", MasteringColors::cardBg, MasteringColors::neonMagenta);
    regenerateButton.onClick = [this]() { regenerateMetadata(); };
    addAndMakeVisible(regenerateButton);

    setupButton(closeButton, "CLOSE", MasteringColors::neonMagenta, juce::Colours::white);
    closeButton.onClick = [this]() {
        if (onClose)
            onClose();
        else if (auto* window = findParentComponentOfClass<juce::DocumentWindow>())
            window->closeButtonPressed();
    };
    addAndMakeVisible(closeButton);
}

void MasteringDashboard::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    // CYBERPUNK 2077: Angular background with ONE cut corner (top-right)
    float cutSize = 35.0f;  // Big cut corner for Cyberpunk style
    juce::Path mainPath;
    mainPath.startNewSubPath(bounds.getX(), bounds.getY());
    mainPath.lineTo(bounds.getRight() - cutSize, bounds.getY());
    mainPath.lineTo(bounds.getRight(), bounds.getY() + cutSize);  // CUT CORNER
    mainPath.lineTo(bounds.getRight(), bounds.getBottom());
    mainPath.lineTo(bounds.getX(), bounds.getBottom());
    mainPath.closeSubPath();

    // Dark gradient background with YELLOW accent
    juce::ColourGradient bgGrad(MasteringColors::darkBg, 0.0f, 0.0f,
                                 MasteringColors::panelBg, 0.0f, bounds.getHeight(),
                                 false);
    g.setGradientFill(bgGrad);
    g.fillPath(mainPath);

    // YELLOW neon border (predominant color)
    auto yellow = MasteringColors::neonYellow;

    // 4-layer glow effect (JAUNE predominant)
    for (int i = 4; i >= 1; --i) {
        g.setColour(yellow.withAlpha(0.15f / static_cast<float>(i)));
        g.strokePath(mainPath, juce::PathStrokeType(2.0f + i * 2.0f));
    }

    // Main YELLOW border
    g.setColour(yellow);
    g.strokePath(mainPath, juce::PathStrokeType(2.5f));

    // Header area
    bounds.removeFromTop(80.0f);

    // Glowing line under header - YELLOW
    g.setColour(yellow);
    g.fillRect(20.0f, 75.0f, static_cast<float>(getWidth()) - 40.0f, 3.0f);

    // Glow effect - YELLOW
    for (int i = 1; i <= 5; ++i) {
        g.setColour(yellow.withAlpha(0.12f / static_cast<float>(i)));
        g.fillRect(20.0f, 75.0f - i * 2, static_cast<float>(getWidth()) - 40.0f, 3.0f + i * 4);
    }

    // Draw header text with glow - GIANT CYBERPUNK STYLE - YELLOW
    g.setFont(juce::FontOptions(40.0f).withStyle("Bold"));
    juce::String headerText = "MASTERING DASHBOARD // OZONE 11";

    // Glow layers - YELLOW
    for (int i = 4; i >= 1; --i) {
        g.setColour(yellow.withAlpha(0.15f / static_cast<float>(i)));
        g.drawText(headerText, 20 + i, 18 + i, getWidth() - 40, 50,
                   juce::Justification::centred);
    }

    // Main text - YELLOW
    g.setColour(yellow);
    g.drawText(headerText, 20, 18, getWidth() - 40, 50,
               juce::Justification::centred);

    // Corner decorations (Cyberpunk 2077 style) - YELLOW - Skip top-right (cut)
    auto drawCorner = [&g, &yellow](float x, float y, bool flipX, bool flipY) {
        juce::Path corner;
        float dx = flipX ? -1.0f : 1.0f;
        float dy = flipY ? -1.0f : 1.0f;

        corner.startNewSubPath(x, y + 25.0f * dy);
        corner.lineTo(x, y);
        corner.lineTo(x + 25.0f * dx, y);

        g.setColour(yellow.withAlpha(0.8f));
        g.strokePath(corner, juce::PathStrokeType(2.5f));
    };

    drawCorner(10.0f, 10.0f, false, false);  // Top-left
    // Top-right: draw the cut corner decoration instead
    g.setColour(yellow.withAlpha(0.8f));
    g.drawLine(static_cast<float>(getWidth()) - cutSize - 5.0f, 10.0f,
               static_cast<float>(getWidth()) - 10.0f, cutSize + 5.0f, 2.5f);
    drawCorner(10.0f, static_cast<float>(getHeight()) - 10.0f, false, true);  // Bottom-left
    drawCorner(static_cast<float>(getWidth()) - 10.0f, static_cast<float>(getHeight()) - 10.0f, true, true);  // Bottom-right

    // Draw cover art frame with neon border
    if (!currentMetadata.coverArt.isValid()) {
        auto coverBounds = coverArtView.getBounds().toFloat();

        // Dark placeholder
        g.setColour(MasteringColors::cardBg);
        g.fillRect(coverBounds);

        // Animated scan line effect
        float scanY = coverBounds.getY() + (std::fmod(static_cast<float>(juce::Time::getMillisecondCounter()) / 25.0f, coverBounds.getHeight()));
        g.setColour(MasteringColors::neonMagenta.withAlpha(0.3f));
        g.fillRect(coverBounds.getX(), scanY, coverBounds.getWidth(), 2.0f);

        // Text placeholder
        g.setColour(MasteringColors::neonMagenta.withAlpha(0.7f));
        g.setFont(juce::FontOptions(16.0f).withStyle("Bold"));
        g.drawText("// WAITING FOR AI", coverBounds, juce::Justification::centred);

        // Neon border
        g.setColour(MasteringColors::neonMagenta);
        g.drawRect(coverBounds, 2.0f);
    } else {
        // Draw neon frame around cover art
        auto coverBounds = coverArtView.getBounds().toFloat().expanded(3.0f);

        // Glow
        for (int i = 1; i <= 3; ++i) {
            g.setColour(MasteringColors::neonMagenta.withAlpha(0.3f / static_cast<float>(i)));
            g.drawRect(coverBounds.expanded(i * 2.0f), 2.0f);
        }

        g.setColour(MasteringColors::neonMagenta);
        g.drawRect(coverBounds, 2.0f);
    }

    // Ozone status indicator (floating window)
    if (ozoneLoading) {
        // Show loading text in the center column area
        g.setColour(MasteringColors::neonOrange.withAlpha(0.8f));
        g.setFont(juce::FontOptions(18.0f).withStyle("Bold"));
        g.drawText("// LOADING OZONE 11...", getLocalBounds().reduced(25).withTrimmedTop(150), juce::Justification::centred);
    }

    // Progress section background when processing
    if (masteringInProgress || generationInProgress) {
        auto progressBounds = progressBar.getBounds().toFloat().expanded(5.0f, 10.0f);
        g.setColour(MasteringColors::cardBg);
        g.fillRoundedRectangle(progressBounds, 4.0f);

        // Pulsing glow
        float pulse = 0.5f + 0.5f * std::sin(static_cast<float>(juce::Time::getMillisecondCounter()) / 200.0f);
        g.setColour(MasteringColors::neonOrange.withAlpha(0.3f * pulse));
        g.drawRoundedRectangle(progressBounds, 4.0f, 2.0f);
    }
}

void MasteringDashboard::resized()
{
    auto bounds = getLocalBounds().reduced(25);
    bounds.removeFromTop(90);  // Header space

    const int labelHeight = 22;
    const int editorHeight = 36;
    const int spacing = 10;
    const int buttonHeight = 40;

    // Layout: 3 columns
    // Left: Waveforms + Metadata
    // Center: Ozone plugin (big!)
    // Right: Cover art + Actions

    int ozoneWidth = 600;  // Ozone plugin typical width
    int rightColumnWidth = 280;
    int leftColumnWidth = bounds.getWidth() - ozoneWidth - rightColumnWidth - spacing * 2;

    auto leftColumn = bounds.removeFromLeft(leftColumnWidth);
    bounds.removeFromLeft(spacing);
    auto centerColumn = bounds.removeFromLeft(ozoneWidth);
    bounds.removeFromLeft(spacing);
    auto rightColumn = bounds;

    // === Left Column: Waveforms + Metadata ===

    // Original waveform
    originalWaveform.setBounds(leftColumn.removeFromTop(100));
    leftColumn.removeFromTop(spacing);

    // Mastered waveform
    masteredWaveform.setBounds(leftColumn.removeFromTop(100));
    leftColumn.removeFromTop(spacing * 2);

    // Load audio + Master buttons row
    auto loadMasterRow = leftColumn.removeFromTop(buttonHeight);
    int halfWidth = (loadMasterRow.getWidth() - spacing) / 2;
    loadAudioButton.setBounds(loadMasterRow.removeFromLeft(halfWidth));
    loadMasterRow.removeFromLeft(spacing);
    masterButton.setBounds(loadMasterRow);
    leftColumn.removeFromTop(spacing);

    // Title
    auto titleRow = leftColumn.removeFromTop(labelHeight);
    titleLabel.setBounds(titleRow.removeFromLeft(60));
    copyTitleButton.setBounds(titleRow.removeFromRight(60));
    titleEditor.setBounds(leftColumn.removeFromTop(editorHeight));
    leftColumn.removeFromTop(spacing);

    // Description
    auto descRow = leftColumn.removeFromTop(labelHeight);
    descriptionLabel.setBounds(descRow.removeFromLeft(120));
    copyDescButton.setBounds(descRow.removeFromRight(60));
    descriptionEditor.setBounds(leftColumn.removeFromTop(100));
    leftColumn.removeFromTop(spacing);

    // Tags
    auto tagsRow = leftColumn.removeFromTop(labelHeight);
    tagsLabel.setBounds(tagsRow.removeFromLeft(180));
    copyTagsButton.setBounds(tagsRow.removeFromRight(60));
    tagsEditor.setBounds(leftColumn.removeFromTop(editorHeight));
    leftColumn.removeFromTop(spacing);

    // Audio file info
    audioFileLabel.setBounds(leftColumn.removeFromTop(labelHeight));
    audioFileInfo.setBounds(leftColumn.removeFromTop(labelHeight));
    leftColumn.removeFromTop(spacing);

    // Status and progress
    statusLabel.setBounds(leftColumn.removeFromTop(labelHeight + 4));
    progressBar.setBounds(leftColumn.removeFromTop(20));

    // === Center Column: Ozone Button (plugin opens in floating window) ===
    loadOzoneButton.setBounds(centerColumn.removeFromTop(buttonHeight));
    // centerColumn is now free space - Ozone opens in a separate floating window

    // === Right Column: Cover Art + Actions ===
    coverArtLabel.setBounds(rightColumn.removeFromTop(labelHeight));
    rightColumn.removeFromTop(6);

    int coverSize = juce::jmin(rightColumnWidth - 20, 250);
    coverArtView.setBounds(rightColumn.removeFromTop(coverSize).withWidth(coverSize).withX(rightColumn.getX() + (rightColumnWidth - coverSize) / 2));
    rightColumn.removeFromTop(spacing * 2);

    // Action buttons
    generateAIButton.setBounds(rightColumn.removeFromTop(buttonHeight));
    rightColumn.removeFromTop(spacing);

    exportButton.setBounds(rightColumn.removeFromTop(buttonHeight));
    rightColumn.removeFromTop(spacing);

    auto bottomRow1 = rightColumn.removeFromTop(buttonHeight);
    int btn3Width = (bottomRow1.getWidth() - spacing) / 2;
    regenerateButton.setBounds(bottomRow1.removeFromLeft(btn3Width));
    bottomRow1.removeFromLeft(spacing);
    openFolderButton.setBounds(bottomRow1);
    rightColumn.removeFromTop(spacing);

    closeButton.setBounds(rightColumn.removeFromTop(buttonHeight));
}

void MasteringDashboard::setAudioEngine(AudioEngine* engine)
{
    audioEngine = engine;
    if (audioEngine)
        sampleRate = audioEngine->getSampleRate();
}

void MasteringDashboard::setExportService(SmartExportService* service)
{
    exportService = service;
}

void MasteringDashboard::setPluginScanner(PluginScanner* scanner)
{
    pluginScanner = scanner;
}

void MasteringDashboard::loadAudioFile(const juce::File& file)
{
    if (!file.existsAsFile())
        return;

    originalAudioFile = file;
    originalWaveform.setAudioFile(file);

    // Update file info
    int64_t sizeBytes = file.getSize();
    juce::String sizeStr;
    if (sizeBytes > 1024 * 1024)
        sizeStr = juce::String(sizeBytes / (1024.0 * 1024.0), 1) + " MB";
    else
        sizeStr = juce::String(sizeBytes / 1024.0, 1) + " KB";

    audioFileInfo.setText(file.getFileName() + " // " + sizeStr, juce::dontSendNotification);

    statusLabel.setText("// AUDIO LOADED - READY", juce::dontSendNotification);
    repaint();
}

void MasteringDashboard::browseAudioFile()
{
    auto fileChooser = std::make_shared<juce::FileChooser>(
        "Select Audio File",
        juce::File::getSpecialLocation(juce::File::userMusicDirectory),
        "*.wav;*.aiff;*.mp3;*.flac"
    );

    fileChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [this, fileChooser](const juce::FileChooser& fc)
        {
            auto file = fc.getResult();
            if (file.existsAsFile())
            {
                loadAudioFile(file);
            }
        });
}

void MasteringDashboard::loadOzone11()
{
    if (ozoneLoading)
    {
        statusLabel.setText("// OZONE ALREADY LOADING...", juce::dontSendNotification);
        return;
    }

    ozoneLoading = true;
    statusLabel.setText("// SCANNING OZONE 11...", juce::dontSendNotification);
    loadOzoneButton.setEnabled(false);
    repaint();

    // Ozone 11 VST3 path
    juce::File ozoneFile("/Library/Audio/Plug-Ins/VST3/Ozone 11.vst3");

    if (!ozoneFile.exists())
    {
        ozoneLoading = false;
        loadOzoneButton.setEnabled(true);
        statusLabel.setText("// ERROR: Ozone 11 not found at /Library/Audio/Plug-Ins/VST3/", juce::dontSendNotification);
        return;
    }

    // Use VST3PluginFormat to properly scan and get the PluginDescription
    // This is necessary because VST3 plugins need their proper UID
    juce::VST3PluginFormat vst3Format;
    juce::OwnedArray<juce::PluginDescription> descriptions;

    // Scan the VST3 file to find all plugins inside
    vst3Format.findAllTypesForFile(descriptions, ozoneFile.getFullPathName());

    if (descriptions.isEmpty())
    {
        ozoneLoading = false;
        loadOzoneButton.setEnabled(true);
        statusLabel.setText("// ERROR: Could not scan Ozone 11 VST3", juce::dontSendNotification);
        return;
    }

    // Find the main Ozone 11 plugin (not the sidechain version)
    juce::PluginDescription* ozoneDesc = nullptr;
    for (auto* desc : descriptions)
    {
        // Look for the main Ozone 11 (stereo version, not MS or sidechain)
        if (desc->name.containsIgnoreCase("Ozone 11") &&
            !desc->name.containsIgnoreCase("Sidechain"))
        {
            ozoneDesc = desc;
            break;
        }
    }

    // Fallback to first description if specific one not found
    if (ozoneDesc == nullptr && descriptions.size() > 0)
    {
        ozoneDesc = descriptions[0];
    }

    if (ozoneDesc == nullptr)
    {
        ozoneLoading = false;
        loadOzoneButton.setEnabled(true);
        statusLabel.setText("// ERROR: Ozone 11 plugin not found in bundle", juce::dontSendNotification);
        return;
    }

    DBG("MasteringDashboard: Found Ozone 11 plugin: " + ozoneDesc->name);
    DBG("MasteringDashboard: UID: " + ozoneDesc->uniqueId);
    DBG("MasteringDashboard: fileOrIdentifier: " + ozoneDesc->fileOrIdentifier);

    statusLabel.setText("// LOADING OZONE 11...", juce::dontSendNotification);

    // Create instance with the properly scanned description
    createOzoneInstance(*ozoneDesc);
}

void MasteringDashboard::createOzoneInstance(const juce::PluginDescription& desc)
{
    // MANUAL plugin loading - NO SCAN, direct instantiation
    // Using internal pluginFormatManager instead of pluginScanner

    juce::String errorMessage;

    // Create plugin instance directly
    // Note: createPluginInstanceAsync already calls back on the message thread,
    // so no need for nested callAsync (which also doesn't work with unique_ptr)
    pluginFormatManager.createPluginInstanceAsync(
        desc,
        sampleRate,
        512,
        [this](std::unique_ptr<juce::AudioPluginInstance> plugin, const juce::String& error)
        {
            ozoneLoading = false;
            loadOzoneButton.setEnabled(true);

            if (plugin == nullptr)
            {
                statusLabel.setText("// ERROR: " + error, juce::dontSendNotification);
                repaint();
                return;
            }

            ozoneInstance = std::move(plugin);

            // Prepare for processing
            ozoneInstance->prepareToPlay(sampleRate, 512);

            // Create editor in a FLOATING WINDOW (not embedded)
            auto* editor = ozoneInstance->createEditorIfNeeded();

            if (editor)
            {
                // Create floating window for Ozone
                ozoneWindow = std::make_unique<juce::DocumentWindow>(
                    "OZONE 11 // MASTERING",
                    MasteringColors::darkBg,
                    juce::DocumentWindow::closeButton
                );

                ozoneWindow->setContentOwned(editor, true);
                ozoneWindow->setUsingNativeTitleBar(false);
                ozoneWindow->setResizable(true, true);
                ozoneWindow->centreWithSize(editor->getWidth(), editor->getHeight());
                ozoneWindow->setVisible(true);
                ozoneWindow->setAlwaysOnTop(true);

                DBG("MasteringDashboard: Ozone 11 window opened at size " +
                    juce::String(editor->getWidth()) + "x" + juce::String(editor->getHeight()));
            }

            statusLabel.setText("// OZONE 11 LOADED - FLOATING WINDOW", juce::dontSendNotification);
            loadOzoneButton.setButtonText("SHOW OZONE 11");
            repaint();
        }
    );
}

void MasteringDashboard::unloadOzone11()
{
    ozoneWindow.reset();
    ozoneInstance.reset();
    statusLabel.setText("// OZONE 11 UNLOADED", juce::dontSendNotification);
    loadOzoneButton.setButtonText("LOAD OZONE 11");
    repaint();
}

void MasteringDashboard::startMastering()
{
    if (!originalAudioFile.existsAsFile())
    {
        statusLabel.setText("// ERROR: No audio file loaded", juce::dontSendNotification);
        return;
    }

    if (!isOzoneLoaded())
    {
        statusLabel.setText("// ERROR: Ozone 11 not loaded", juce::dontSendNotification);
        return;
    }

    masteringInProgress = true;
    progressValue = 0.0;
    statusLabel.setText("// MASTERING IN PROGRESS...", juce::dontSendNotification);

    startTimerHz(30);

    // Process audio in background thread
    std::thread([this]()
    {
        processAudioThroughOzone();
    }).detach();
}

void MasteringDashboard::processAudioThroughOzone()
{
    // Read original audio file
    juce::AudioFormatManager formatManager;
    formatManager.registerBasicFormats();

    std::unique_ptr<juce::AudioFormatReader> reader(
        formatManager.createReaderFor(originalAudioFile)
    );

    if (reader == nullptr)
    {
        juce::MessageManager::callAsync([this]()
        {
            masteringInProgress = false;
            statusLabel.setText("// ERROR: Could not read audio file", juce::dontSendNotification);
        });
        return;
    }

    // Allocate buffers
    int numSamples = static_cast<int>(reader->lengthInSamples);
    int numChannels = static_cast<int>(reader->numChannels);

    originalBuffer.setSize(numChannels, numSamples);
    reader->read(&originalBuffer, 0, numSamples, 0, true, true);

    masteredBuffer.setSize(numChannels, numSamples);
    masteredBuffer.copyFrom(0, 0, originalBuffer, 0, 0, numSamples);
    if (numChannels > 1)
        masteredBuffer.copyFrom(1, 0, originalBuffer, 1, 0, numSamples);

    // Process through Ozone in chunks
    int blockSize = 512;
    juce::MidiBuffer midiBuffer;

    for (int pos = 0; pos < numSamples; pos += blockSize)
    {
        int thisBlock = juce::jmin(blockSize, numSamples - pos);

        juce::AudioBuffer<float> block(masteredBuffer.getArrayOfWritePointers(),
                                        numChannels, pos, thisBlock);

        if (ozoneInstance)
            ozoneInstance->processBlock(block, midiBuffer);

        // Update progress
        juce::MessageManager::callAsync([this, pos, numSamples]()
        {
            progressValue = static_cast<double>(pos) / static_cast<double>(numSamples);
        });
    }

    // Save mastered file
    juce::File exportDir = juce::File::getSpecialLocation(juce::File::userMusicDirectory)
                               .getChildFile("FastDAW Exports");
    exportDir.createDirectory();

    juce::String timestamp = juce::Time::getCurrentTime().formatted("%Y%m%d_%H%M%S");
    masteredAudioFile = exportDir.getChildFile("Mastered_" + timestamp + ".wav");

    std::unique_ptr<juce::FileOutputStream> outputStream(masteredAudioFile.createOutputStream());

    if (outputStream)
    {
        juce::WavAudioFormat wavFormat;
        std::unique_ptr<juce::AudioFormatWriter> writer(
            wavFormat.createWriterFor(outputStream.release(), sampleRate, numChannels, 24, {}, 0)
        );

        if (writer)
        {
            writer->writeFromAudioSampleBuffer(masteredBuffer, 0, numSamples);
        }
    }

    // Update UI on main thread
    juce::MessageManager::callAsync([this]()
    {
        masteringInProgress = false;
        progressValue = 1.0;

        masteredWaveform.setAudioFile(masteredAudioFile);

        statusLabel.setText("// MASTERING COMPLETE!", juce::dontSendNotification);
        repaint();
    });
}

void MasteringDashboard::stopMastering()
{
    masteringInProgress = false;
    statusLabel.setText("// MASTERING STOPPED", juce::dontSendNotification);
}

void MasteringDashboard::exportMasterized()
{
    if (!masteredAudioFile.existsAsFile())
    {
        statusLabel.setText("// ERROR: No mastered file available", juce::dontSendNotification);
        return;
    }

    masteredAudioFile.revealToUser();
    statusLabel.setText("// EXPORT FOLDER OPENED", juce::dontSendNotification);

    if (onExportComplete)
        onExportComplete();
}

void MasteringDashboard::generateAIMetadata()
{
    if (!exportService)
    {
        statusLabel.setText("// ERROR: Export service not available", juce::dontSendNotification);
        return;
    }

    if (exportService->isGenerating())
    {
        statusLabel.setText("// AI GENERATION IN PROGRESS", juce::dontSendNotification);
        return;
    }

    // Use mastered file if available, otherwise original
    juce::File audioFile = masteredAudioFile.existsAsFile() ? masteredAudioFile : originalAudioFile;

    if (!audioFile.existsAsFile())
    {
        statusLabel.setText("// ERROR: No audio file to analyze", juce::dontSendNotification);
        return;
    }

    // Clear previous data
    titleEditor.clear();
    descriptionEditor.clear();
    tagsEditor.clear();
    coverArtView.setImage(juce::Image());
    currentMetadata = ExportMetadata();

    // Collect context
    juce::StringArray instruments;
    if (audioEngine)
    {
        for (int i = 0; i < 3; ++i)
        {
            juce::String vstName = audioEngine->getCurrentVSTName(i);
            if (vstName.isNotEmpty())
                instruments.add(vstName);
        }
    }

    double tempo = audioEngine ? audioEngine->getTempo() : 120.0;
    double durationSeconds = 180.0;  // Estimate

    exportService->collectTrackContext(instruments, tempo, durationSeconds);
    exportService->setAudioFile(audioFile);

    generationInProgress = true;
    progressValue = 0.0;
    statusLabel.setText("// GENERATING AI METADATA...", juce::dontSendNotification);

    startTimerHz(30);

    // Start async generation
    exportService->startGeneration(
        [this](const ExportMetadata& metadata) {
            juce::MessageManager::callAsync([this, metadata]() {
                generationInProgress = false;
                displayMetadata(metadata);
            });
        },
        [this](const juce::String& error) {
            juce::MessageManager::callAsync([this, error]() {
                generationInProgress = false;
                statusLabel.setText("// ERROR: " + error, juce::dontSendNotification);
                progressValue = 0.0;
            });
        }
    );
}

void MasteringDashboard::displayMetadata(const ExportMetadata& metadata)
{
    currentMetadata = metadata;
    updateFromMetadata();
    progressValue = 1.0;
    statusLabel.setText("// AI GENERATION COMPLETE", juce::dontSendNotification);
    stopTimer();
    repaint();
}

void MasteringDashboard::updateFromMetadata()
{
    titleEditor.setText(currentMetadata.title, false);
    descriptionEditor.setText(currentMetadata.description, false);

    // Format tags with hashtags
    juce::String tagsText;
    for (int i = 0; i < currentMetadata.tags.size(); ++i) {
        if (i > 0) tagsText += " ";
        tagsText += "#" + currentMetadata.tags[i];
    }
    tagsEditor.setText(tagsText, false);

    // Set cover art
    if (currentMetadata.coverArt.isValid()) {
        coverArtView.setImage(currentMetadata.coverArt);
    }

    repaint();
}

void MasteringDashboard::timerCallback()
{
    if (exportService && exportService->isGenerating()) {
        juce::String status = exportService->getProgressStatus();
        statusLabel.setText("// " + status.toUpperCase(), juce::dontSendNotification);
        progressValue = std::fmod(progressValue + 0.015, 1.0);
    } else if (masteringInProgress) {
        // Progress is updated in processAudioThroughOzone
    } else if (generationInProgress) {
        progressValue = std::fmod(progressValue + 0.01, 1.0);
    }

    repaint();
}

void MasteringDashboard::openExportFolder()
{
    if (masteredAudioFile.existsAsFile()) {
        masteredAudioFile.getParentDirectory().revealToUser();
    } else {
        juce::File musicDir = juce::File::getSpecialLocation(juce::File::userMusicDirectory);
        juce::File exportBase = musicDir.getChildFile("FastDAW Exports");
        if (exportBase.exists())
            exportBase.revealToUser();
    }
}

void MasteringDashboard::copyTitle()
{
    juce::SystemClipboard::copyTextToClipboard(titleEditor.getText());
    statusLabel.setText("// TITLE COPIED", juce::dontSendNotification);
}

void MasteringDashboard::copyDescription()
{
    juce::SystemClipboard::copyTextToClipboard(descriptionEditor.getText());
    statusLabel.setText("// DESCRIPTION COPIED", juce::dontSendNotification);
}

void MasteringDashboard::copyTags()
{
    juce::SystemClipboard::copyTextToClipboard(tagsEditor.getText());
    statusLabel.setText("// TAGS COPIED", juce::dontSendNotification);
}

void MasteringDashboard::regenerateMetadata()
{
    if (!exportService || generationInProgress) return;
    generateAIMetadata();
}

//==============================================================================
// MasteringDashboardWindow
//==============================================================================

MasteringDashboardWindow::MasteringDashboardWindow()
    : DocumentWindow("MASTERING DASHBOARD",
                     MasteringColors::darkBg,
                     DocumentWindow::closeButton)
{
    setContentNonOwned(&dashboard, true);
    setSize(1400, 850);  // Giant window!
    setResizable(true, true);
    setResizeLimits(1200, 700, 1920, 1080);
    centreWithSize(getWidth(), getHeight());
    setVisible(true);
    setAlwaysOnTop(true);

    // Remove title bar for cleaner look, but keep close button functional
    setUsingNativeTitleBar(false);
}

MasteringDashboardWindow::~MasteringDashboardWindow()
{
}

void MasteringDashboardWindow::closeButtonPressed()
{
    setVisible(false);
}

} // namespace FastDAW
