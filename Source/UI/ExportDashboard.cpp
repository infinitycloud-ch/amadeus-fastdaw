#include "ExportDashboard.h"
#include "Theme.h"

namespace FastDAW {

// Cyberpunk 2077 Colors
namespace CyberpunkColors {
    static const juce::Colour neonYellow     { 0xFFFCEE0A };  // Main accent - jaune fluo
    static const juce::Colour neonCyan       { 0xFF00F0FF };  // Secondary accent
    static const juce::Colour neonMagenta    { 0xFFFF2D6A };  // Tertiary accent
    static const juce::Colour darkBg         { 0xFF0A0A0F };  // Very dark background
    static const juce::Colour panelBg        { 0xFF12121A };  // Panel background
    static const juce::Colour cardBg         { 0xFF1A1A24 };  // Card background
    static const juce::Colour textPrimary    { 0xFFE8E8E8 };  // Primary text
    static const juce::Colour textDim        { 0xFF808090 };  // Dim text
    static const juce::Colour borderGlow     { 0x40FCEE0A };  // Glow border
}

//==============================================================================
// ExportDashboard
//==============================================================================

ExportDashboard::ExportDashboard()
{
    setupComponents();
}

ExportDashboard::~ExportDashboard()
{
    stopTimer();
}

void ExportDashboard::setupComponents()
{
    // Title section - Cyberpunk style
    titleLabel.setText("TITLE", juce::dontSendNotification);
    titleLabel.setFont(juce::FontOptions(16.0f).withStyle("Bold"));  // +2pt
    titleLabel.setColour(juce::Label::textColourId, CyberpunkColors::neonYellow);
    addAndMakeVisible(titleLabel);

    titleEditor.setMultiLine(false);
    titleEditor.setFont(juce::FontOptions(24.0f).withStyle("Bold"));  // +2pt
    titleEditor.setColour(juce::TextEditor::backgroundColourId, CyberpunkColors::cardBg);
    titleEditor.setColour(juce::TextEditor::textColourId, CyberpunkColors::textPrimary);
    titleEditor.setColour(juce::TextEditor::outlineColourId, CyberpunkColors::neonYellow.withAlpha(0.5f));
    titleEditor.setColour(juce::TextEditor::focusedOutlineColourId, CyberpunkColors::neonYellow);
    addAndMakeVisible(titleEditor);

    // Description section
    descriptionLabel.setText("DESCRIPTION", juce::dontSendNotification);
    descriptionLabel.setFont(juce::FontOptions(16.0f).withStyle("Bold"));  // +2pt
    descriptionLabel.setColour(juce::Label::textColourId, CyberpunkColors::neonYellow);
    addAndMakeVisible(descriptionLabel);

    descriptionEditor.setMultiLine(true);
    descriptionEditor.setReturnKeyStartsNewLine(true);
    descriptionEditor.setFont(juce::FontOptions(17.0f));  // +2pt
    descriptionEditor.setColour(juce::TextEditor::backgroundColourId, CyberpunkColors::cardBg);
    descriptionEditor.setColour(juce::TextEditor::textColourId, CyberpunkColors::textPrimary);
    descriptionEditor.setColour(juce::TextEditor::outlineColourId, CyberpunkColors::neonYellow.withAlpha(0.5f));
    descriptionEditor.setColour(juce::TextEditor::focusedOutlineColourId, CyberpunkColors::neonYellow);
    addAndMakeVisible(descriptionEditor);

    // Tags section
    tagsLabel.setText("TAGS // SOUNDCLOUD", juce::dontSendNotification);
    tagsLabel.setFont(juce::FontOptions(16.0f).withStyle("Bold"));  // +2pt
    tagsLabel.setColour(juce::Label::textColourId, CyberpunkColors::neonCyan);
    addAndMakeVisible(tagsLabel);

    tagsEditor.setMultiLine(false);
    tagsEditor.setFont(juce::FontOptions(18.0f));  // +2pt
    tagsEditor.setColour(juce::TextEditor::backgroundColourId, CyberpunkColors::cardBg);
    tagsEditor.setColour(juce::TextEditor::textColourId, CyberpunkColors::neonCyan);
    tagsEditor.setColour(juce::TextEditor::outlineColourId, CyberpunkColors::neonCyan.withAlpha(0.5f));
    tagsEditor.setColour(juce::TextEditor::focusedOutlineColourId, CyberpunkColors::neonCyan);
    addAndMakeVisible(tagsEditor);

    // Cover art section
    coverArtLabel.setText("COVER ART // 3000x3000", juce::dontSendNotification);
    coverArtLabel.setFont(juce::FontOptions(16.0f).withStyle("Bold"));  // +2pt
    coverArtLabel.setColour(juce::Label::textColourId, CyberpunkColors::neonMagenta);
    addAndMakeVisible(coverArtLabel);

    addAndMakeVisible(coverArtView);

    // Audio file info
    audioFileLabel.setText("AUDIO FILE", juce::dontSendNotification);
    audioFileLabel.setFont(juce::FontOptions(14.0f).withStyle("Bold"));  // +2pt
    audioFileLabel.setColour(juce::Label::textColourId, CyberpunkColors::textDim);
    addAndMakeVisible(audioFileLabel);

    audioFileInfo.setText("No audio file", juce::dontSendNotification);
    audioFileInfo.setFont(juce::FontOptions(15.0f));  // +2pt
    audioFileInfo.setColour(juce::Label::textColourId, CyberpunkColors::textPrimary);
    addAndMakeVisible(audioFileInfo);

    // Status / Progress - Cyberpunk style
    statusLabel.setText("// READY", juce::dontSendNotification);
    statusLabel.setFont(juce::FontOptions(18.0f).withStyle("Bold"));  // +2pt
    statusLabel.setColour(juce::Label::textColourId, CyberpunkColors::neonYellow);
    addAndMakeVisible(statusLabel);

    progressBar.setColour(juce::ProgressBar::foregroundColourId, CyberpunkColors::neonYellow);
    progressBar.setColour(juce::ProgressBar::backgroundColourId, CyberpunkColors::cardBg);
    addAndMakeVisible(progressBar);

    // Action buttons - Cyberpunk angular style
    auto setupButton = [](juce::TextButton& btn, const juce::String& text,
                         juce::Colour bgColor, juce::Colour textColor) {
        btn.setButtonText(text);
        btn.setColour(juce::TextButton::buttonColourId, bgColor);
        btn.setColour(juce::TextButton::buttonOnColourId, bgColor.brighter(0.2f));
        btn.setColour(juce::TextButton::textColourOnId, textColor);
        btn.setColour(juce::TextButton::textColourOffId, textColor);
    };

    setupButton(openFolderButton, "OPEN FOLDER", CyberpunkColors::cardBg, CyberpunkColors::textPrimary);
    openFolderButton.onClick = [this]() { openExportFolder(); };
    addAndMakeVisible(openFolderButton);

    setupButton(copyTitleButton, "COPY", CyberpunkColors::cardBg, CyberpunkColors::neonYellow);
    copyTitleButton.onClick = [this]() { copyTitle(); };
    addAndMakeVisible(copyTitleButton);

    setupButton(copyDescButton, "COPY", CyberpunkColors::cardBg, CyberpunkColors::neonYellow);
    copyDescButton.onClick = [this]() { copyDescription(); };
    addAndMakeVisible(copyDescButton);

    setupButton(copyTagsButton, "COPY", CyberpunkColors::cardBg, CyberpunkColors::neonCyan);
    copyTagsButton.onClick = [this]() { copyTags(); };
    addAndMakeVisible(copyTagsButton);

    setupButton(regenerateButton, "REGENERATE", CyberpunkColors::neonYellow, juce::Colours::black);
    regenerateButton.onClick = [this]() { regenerate(); };
    addAndMakeVisible(regenerateButton);

    setupButton(closeButton, "CLOSE", CyberpunkColors::neonMagenta, juce::Colours::white);
    closeButton.onClick = [this]() {
        if (auto* window = findParentComponentOfClass<juce::DocumentWindow>())
            window->closeButtonPressed();
    };
    addAndMakeVisible(closeButton);
}

void ExportDashboard::paint(juce::Graphics& g)
{
    // Dark gradient background
    auto bounds = getLocalBounds().toFloat();
    juce::ColourGradient bgGrad(CyberpunkColors::darkBg, 0.0f, 0.0f,
                                 CyberpunkColors::panelBg, 0.0f, bounds.getHeight(),
                                 false);
    g.setGradientFill(bgGrad);
    g.fillAll();

    // Header area with glowing effect
    auto headerBounds = bounds.removeFromTop(70.0f);

    // Glowing line under header
    g.setColour(CyberpunkColors::neonYellow);
    g.fillRect(20.0f, 65.0f, bounds.getWidth() - 40.0f, 2.0f);

    // Glow effect
    for (int i = 1; i <= 4; ++i) {
        g.setColour(CyberpunkColors::neonYellow.withAlpha(0.15f / static_cast<float>(i)));
        g.fillRect(20.0f, 65.0f - i * 2, bounds.getWidth() - 40.0f, 2.0f + i * 4);
    }

    // Draw header text with glow
    g.setFont(juce::FontOptions(32.0f).withStyle("Bold"));
    juce::String headerText = "SMART EXPORT // DASHBOARD";

    // Glow layers
    for (int i = 3; i >= 1; --i) {
        g.setColour(CyberpunkColors::neonYellow.withAlpha(0.2f / static_cast<float>(i)));
        g.drawText(headerText, 20 + i, 15 + i, getWidth() - 40, 40,
                   juce::Justification::centred);
    }

    // Main text
    g.setColour(CyberpunkColors::neonYellow);
    g.drawText(headerText, 20, 15, getWidth() - 40, 40,
               juce::Justification::centred);

    // Draw cover art frame with neon border
    if (!currentMetadata.coverArt.isValid()) {
        auto coverBounds = coverArtView.getBounds().toFloat();

        // Dark placeholder
        g.setColour(CyberpunkColors::cardBg);
        g.fillRect(coverBounds);

        // Animated scan line effect
        float scanY = coverBounds.getY() + (std::fmod(static_cast<float>(juce::Time::getMillisecondCounter()) / 20.0f, coverBounds.getHeight()));
        g.setColour(CyberpunkColors::neonMagenta.withAlpha(0.3f));
        g.fillRect(coverBounds.getX(), scanY, coverBounds.getWidth(), 2.0f);

        // Text placeholder
        g.setColour(CyberpunkColors::neonMagenta.withAlpha(0.7f));
        g.setFont(juce::FontOptions(18.0f).withStyle("Bold"));
        g.drawText("// GENERATING", coverBounds, juce::Justification::centred);

        // Neon border
        g.setColour(CyberpunkColors::neonMagenta);
        g.drawRect(coverBounds, 2.0f);
    } else {
        // Draw neon frame around cover art
        auto coverBounds = coverArtView.getBounds().toFloat().expanded(3.0f);

        // Glow
        for (int i = 1; i <= 3; ++i) {
            g.setColour(CyberpunkColors::neonMagenta.withAlpha(0.3f / static_cast<float>(i)));
            g.drawRect(coverBounds.expanded(i * 2.0f), 2.0f);
        }

        g.setColour(CyberpunkColors::neonMagenta);
        g.drawRect(coverBounds, 2.0f);
    }

    // Corner decorations (Cyberpunk 2077 style)
    auto drawCorner = [&g](float x, float y, bool flipX, bool flipY) {
        juce::Path corner;
        float dx = flipX ? -1.0f : 1.0f;
        float dy = flipY ? -1.0f : 1.0f;

        corner.startNewSubPath(x, y + 20.0f * dy);
        corner.lineTo(x, y);
        corner.lineTo(x + 20.0f * dx, y);

        g.setColour(CyberpunkColors::neonYellow.withAlpha(0.8f));
        g.strokePath(corner, juce::PathStrokeType(2.0f));
    };

    drawCorner(10.0f, 10.0f, false, false);
    drawCorner(static_cast<float>(getWidth()) - 10.0f, 10.0f, true, false);
    drawCorner(10.0f, static_cast<float>(getHeight()) - 10.0f, false, true);
    drawCorner(static_cast<float>(getWidth()) - 10.0f, static_cast<float>(getHeight()) - 10.0f, true, true);

    // Progress section background when generating
    if (generationInProgress) {
        auto progressBounds = progressBar.getBounds().toFloat().expanded(5.0f, 10.0f);
        g.setColour(CyberpunkColors::cardBg);
        g.fillRoundedRectangle(progressBounds, 4.0f);

        // Pulsing glow
        float pulse = 0.5f + 0.5f * std::sin(static_cast<float>(juce::Time::getMillisecondCounter()) / 200.0f);
        g.setColour(CyberpunkColors::neonYellow.withAlpha(0.3f * pulse));
        g.drawRoundedRectangle(progressBounds, 4.0f, 2.0f);
    }
}

void ExportDashboard::resized()
{
    auto bounds = getLocalBounds().reduced(25);
    bounds.removeFromTop(75);  // Header space

    const int labelHeight = 22;
    const int editorHeight = 40;
    const int spacing = 12;
    const int buttonHeight = 36;

    // Layout: Cover art on right (big!), text fields on left
    int coverSize = juce::jmin(350, bounds.getHeight() - 100);
    auto rightColumn = bounds.removeFromRight(coverSize + 20);
    bounds.removeFromRight(25);  // spacing
    auto leftColumn = bounds;

    // Right column: Cover art (big and prominent)
    rightColumn.removeFromTop(spacing);
    coverArtLabel.setBounds(rightColumn.removeFromTop(labelHeight));
    rightColumn.removeFromTop(6);
    coverArtView.setBounds(rightColumn.removeFromTop(coverSize).withWidth(coverSize));

    // Action buttons under cover art
    rightColumn.removeFromTop(spacing * 2);

    auto buttonRow1 = rightColumn.removeFromTop(buttonHeight);
    int halfWidth = (buttonRow1.getWidth() - spacing) / 2;
    regenerateButton.setBounds(buttonRow1.removeFromLeft(halfWidth));
    buttonRow1.removeFromLeft(spacing);
    closeButton.setBounds(buttonRow1);

    rightColumn.removeFromTop(spacing);
    auto buttonRow2 = rightColumn.removeFromTop(buttonHeight);
    openFolderButton.setBounds(buttonRow2);

    // Left column: Text fields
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
    descriptionEditor.setBounds(leftColumn.removeFromTop(140));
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
    progressBar.setBounds(leftColumn.removeFromTop(24));
}

void ExportDashboard::setExportService(SmartExportService* service)
{
    exportService = service;
}

void ExportDashboard::startGeneration(const juce::StringArray& instruments,
                                       double tempo,
                                       double durationSeconds,
                                       const juce::File& audioFile)
{
    if (!exportService) {
        statusLabel.setText("// ERROR: No export service", juce::dontSendNotification);
        return;
    }

    if (exportService->isGenerating()) {
        statusLabel.setText("// GENERATION IN PROGRESS", juce::dontSendNotification);
        return;
    }

    // Clear previous data
    titleEditor.clear();
    descriptionEditor.clear();
    tagsEditor.clear();
    coverArtView.setImage(juce::Image());
    currentMetadata = ExportMetadata();

    // Set up service
    exportService->collectTrackContext(instruments, tempo, durationSeconds);
    exportService->setAudioFile(audioFile);

    // Update audio file info
    if (audioFile.existsAsFile()) {
        int64_t sizeBytes = audioFile.getSize();
        juce::String sizeStr;
        if (sizeBytes > 1024 * 1024)
            sizeStr = juce::String(sizeBytes / (1024.0 * 1024.0), 1) + " MB";
        else
            sizeStr = juce::String(sizeBytes / 1024.0, 1) + " KB";

        audioFileInfo.setText(audioFile.getFileName() + " // " + sizeStr,
                              juce::dontSendNotification);
    }

    generationInProgress = true;
    progressValue = 0.0;
    statusLabel.setText("// INITIALIZING AI...", juce::dontSendNotification);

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

    // Start timer to update progress and animations
    startTimerHz(30);  // 30 FPS for smooth animations
}

void ExportDashboard::displayMetadata(const ExportMetadata& metadata)
{
    currentMetadata = metadata;
    updateFromMetadata();
    progressValue = 1.0;
    statusLabel.setText("// GENERATION COMPLETE", juce::dontSendNotification);
    stopTimer();
}

bool ExportDashboard::isGenerating() const
{
    return generationInProgress;
}

void ExportDashboard::timerCallback()
{
    if (exportService && exportService->isGenerating()) {
        juce::String status = exportService->getProgressStatus();
        statusLabel.setText("// " + status.toUpperCase(), juce::dontSendNotification);

        // Smooth progress animation
        progressValue = std::fmod(progressValue + 0.015, 1.0);
    } else if (generationInProgress) {
        progressValue = std::fmod(progressValue + 0.01, 1.0);
    }

    repaint();
}

void ExportDashboard::updateFromMetadata()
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

    // Update audio file info
    if (currentMetadata.audioFile.existsAsFile()) {
        audioFileInfo.setText(currentMetadata.audioFile.getFileName(),
                              juce::dontSendNotification);
    }

    repaint();
}

void ExportDashboard::openExportFolder()
{
    if (currentMetadata.exportFolder.exists()) {
        currentMetadata.exportFolder.revealToUser();
    } else {
        juce::File musicDir = juce::File::getSpecialLocation(juce::File::userMusicDirectory);
        juce::File exportBase = musicDir.getChildFile("FastDAW Exports");
        if (exportBase.exists())
            exportBase.revealToUser();
    }
}

void ExportDashboard::copyTitle()
{
    juce::SystemClipboard::copyTextToClipboard(titleEditor.getText());
    statusLabel.setText("// TITLE COPIED", juce::dontSendNotification);
}

void ExportDashboard::copyDescription()
{
    juce::SystemClipboard::copyTextToClipboard(descriptionEditor.getText());
    statusLabel.setText("// DESCRIPTION COPIED", juce::dontSendNotification);
}

void ExportDashboard::copyTags()
{
    juce::SystemClipboard::copyTextToClipboard(tagsEditor.getText());
    statusLabel.setText("// TAGS COPIED", juce::dontSendNotification);
}

void ExportDashboard::regenerate()
{
    if (!exportService || generationInProgress) return;

    startGeneration(currentMetadata.activeInstruments,
                    currentMetadata.tempo,
                    currentMetadata.durationSeconds,
                    currentMetadata.audioFile);
}

//==============================================================================
// ExportDashboardWindow
//==============================================================================

ExportDashboardWindow::ExportDashboardWindow()
    : DocumentWindow("SMART EXPORT",
                     CyberpunkColors::darkBg,
                     DocumentWindow::closeButton)
{
    setContentNonOwned(&dashboard, true);
    setSize(950, 650);  // Bigger window
    setResizable(true, true);
    setResizeLimits(800, 550, 1400, 900);
    centreWithSize(getWidth(), getHeight());
    setVisible(true);
    setAlwaysOnTop(true);

    // Remove title bar for cleaner look, but keep close button functional
    setUsingNativeTitleBar(false);
}

ExportDashboardWindow::~ExportDashboardWindow()
{
}

void ExportDashboardWindow::closeButtonPressed()
{
    setVisible(false);
}

} // namespace FastDAW
