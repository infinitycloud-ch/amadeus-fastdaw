#include "ExportsLibraryDashboard.h"
#include "Theme.h"

namespace FastDAW {

//==============================================================================
// Cyberpunk 2077 Color Palette (consistent with ExportDashboard)
//==============================================================================
namespace CyberpunkColors {
    static const juce::Colour neonYellow     { 0xFFFCEE0A };  // Main accent - jaune fluo
    static const juce::Colour neonCyan       { 0xFF00F0FF };  // Secondary accent
    static const juce::Colour neonMagenta    { 0xFFFF2D6A };  // Tertiary accent
    static const juce::Colour neonOrange     { 0xFFFF6B2C };  // Warm accent
    static const juce::Colour neonGreen      { 0xFF39FF14 };  // Success/play
    static const juce::Colour darkBg         { 0xFF0A0A0F };  // Very dark background
    static const juce::Colour panelBg        { 0xFF12121A };  // Panel background
    static const juce::Colour cardBg         { 0xFF1A1A24 };  // Card background
    static const juce::Colour cardBgHover    { 0xFF252530 };  // Card hover
    static const juce::Colour cardBgSelected { 0xFF2A2A38 };  // Card selected
    static const juce::Colour textPrimary    { 0xFFE8E8E8 };  // Primary text
    static const juce::Colour textDim        { 0xFF808090 };  // Dim text
    static const juce::Colour borderDim      { 0xFF303040 };  // Subtle border
}

//==============================================================================
// ExportItemView - Cyberpunk styled export card
//==============================================================================

ExportItemView::ExportItemView()
{
    setInterceptsMouseClicks(true, false);
}

void ExportItemView::loadFromFolder(const juce::File& folder)
{
    exportFolder = folder;
    valid = false;

    // Try to load metadata.json
    juce::File metadataFile = folder.getChildFile("metadata.json");
    if (metadataFile.existsAsFile()) {
        juce::var json = juce::JSON::parse(metadataFile);
        if (json.isObject()) {
            title = json["title"].toString();
            description = json["description"].toString();

            tags.clear();
            auto tagsArray = json["tags"];
            if (tagsArray.isArray()) {
                for (int i = 0; i < tagsArray.size(); ++i) {
                    tags.add(tagsArray[i].toString());
                }
            }

            // Get export date from JSON or folder name
            juce::String exportDate = json["export_date"].toString();
            if (exportDate.isEmpty()) {
                // Extract date from folder name (format: YYYY-MM-DD_HHMMSS_title)
                juce::String folderName = folder.getFileName();
                if (folderName.length() >= 10) {
                    dateStr = folderName.substring(0, 10);  // YYYY-MM-DD
                }
            } else {
                // Parse ISO8601 date
                dateStr = exportDate.substring(0, 10);
            }

            valid = true;
        }
    }

    // Fallback to folder name as title if no metadata
    if (title.isEmpty()) {
        title = folder.getFileName();
        valid = true;  // Still valid, just no metadata
    }

    // Try to load cover art
    juce::File coverFile = folder.getChildFile("cover.png");
    if (coverFile.existsAsFile()) {
        coverArt = juce::ImageFileFormat::loadFrom(coverFile);
    } else {
        // Try JPEG
        coverFile = folder.getChildFile("cover.jpg");
        if (coverFile.existsAsFile()) {
            coverArt = juce::ImageFileFormat::loadFrom(coverFile);
        }
    }
}

void ExportItemView::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    bool isHovered = isMouseOver();
    bool isSelected = selected;

    // === Card Background with gradient ===
    juce::Colour bgColor = isSelected ? CyberpunkColors::cardBgSelected :
                           (isHovered ? CyberpunkColors::cardBgHover : CyberpunkColors::cardBg);

    juce::ColourGradient cardGradient(
        bgColor.brighter(0.1f), bounds.getX(), bounds.getY(),
        bgColor.darker(0.1f), bounds.getRight(), bounds.getBottom(),
        false
    );
    g.setGradientFill(cardGradient);
    g.fillRoundedRectangle(bounds, 4.0f);

    // === Neon border ===
    juce::Colour borderColor = isSelected ? CyberpunkColors::neonYellow :
                               (isHovered ? CyberpunkColors::neonCyan.withAlpha(0.7f) :
                                           CyberpunkColors::borderDim);
    g.setColour(borderColor);
    g.drawRoundedRectangle(bounds.reduced(1.0f), 4.0f, isSelected ? 2.0f : 1.0f);

    // === Glow effect for selected card ===
    if (isSelected) {
        for (int i = 0; i < 3; ++i) {
            float alpha = 0.15f - (i * 0.05f);
            g.setColour(CyberpunkColors::neonYellow.withAlpha(alpha));
            g.drawRoundedRectangle(bounds.expanded(static_cast<float>(i + 1)), 4.0f, 1.0f);
        }
    }

    // === Cover art area (left side, square) ===
    int coverSize = getHeight() - 16;
    auto coverBounds = juce::Rectangle<int>(8, 8, coverSize, coverSize);

    if (coverArt.isValid()) {
        // Draw cover art with subtle border
        g.drawImage(coverArt, coverBounds.toFloat(),
                    juce::RectanglePlacement::centred | juce::RectanglePlacement::onlyReduceInSize);

        // Cyan frame around cover art
        g.setColour(CyberpunkColors::neonCyan.withAlpha(0.5f));
        g.drawRect(coverBounds.toFloat(), 1.0f);
    } else {
        // Placeholder with cyberpunk style
        juce::ColourGradient placeholderGradient(
            CyberpunkColors::darkBg, coverBounds.toFloat().getTopLeft(),
            CyberpunkColors::panelBg, coverBounds.toFloat().getBottomRight(),
            true
        );
        g.setGradientFill(placeholderGradient);
        g.fillRect(coverBounds);

        g.setColour(CyberpunkColors::borderDim);
        g.drawRect(coverBounds.toFloat(), 1.0f);

        // "NO ART" text
        g.setColour(CyberpunkColors::textDim);
        g.setFont(juce::FontOptions(10.0f).withStyle("Bold"));
        g.drawText("NO ART", coverBounds, juce::Justification::centred);
    }

    // === Text area (right of cover) ===
    int textX = coverSize + 20;
    int textWidth = getWidth() - textX - 15;

    // Title with neon yellow
    g.setColour(CyberpunkColors::neonYellow);
    g.setFont(juce::FontOptions(18.0f).withStyle("Bold"));
    g.drawText(title.toUpperCase(), textX, 10, textWidth, 22, juce::Justification::topLeft, true);

    // Date with dim text
    g.setColour(CyberpunkColors::textDim);
    g.setFont(juce::FontOptions(13.0f));
    g.drawText(dateStr, textX, 32, textWidth, 16, juce::Justification::topLeft);

    // Description with primary text (truncated)
    g.setColour(CyberpunkColors::textPrimary.withAlpha(0.8f));
    g.setFont(juce::FontOptions(14.0f));
    juce::String descPreview = description.substring(0, 100);
    if (description.length() > 100) descPreview += "...";
    g.drawText(descPreview, textX, 50, textWidth, 40, juce::Justification::topLeft, true);

    // Tags with neon cyan
    if (tags.size() > 0) {
        g.setColour(CyberpunkColors::neonCyan);
        g.setFont(juce::FontOptions(13.0f).withStyle("Bold"));
        juce::String tagsStr;
        for (int i = 0; i < juce::jmin(4, tags.size()); ++i) {
            if (i > 0) tagsStr += "  ";
            tagsStr += "#" + tags[i];
        }
        g.drawText(tagsStr, textX, getHeight() - 26, textWidth, 18, juce::Justification::topLeft);
    }

    // === Corner accent (cyberpunk style) ===
    juce::Path cornerPath;
    float cornerSize = 12.0f;
    cornerPath.startNewSubPath(bounds.getRight() - cornerSize - 2, bounds.getY() + 2);
    cornerPath.lineTo(bounds.getRight() - 2, bounds.getY() + 2);
    cornerPath.lineTo(bounds.getRight() - 2, bounds.getY() + cornerSize + 2);
    g.setColour(isSelected ? CyberpunkColors::neonYellow : CyberpunkColors::neonCyan.withAlpha(0.5f));
    g.strokePath(cornerPath, juce::PathStrokeType(2.0f));
}

void ExportItemView::resized()
{
    // Nothing to layout - all painting is manual
}

void ExportItemView::mouseUp(const juce::MouseEvent& e)
{
    if (e.mods.isRightButtonDown()) {
        if (onOpenFolder) onOpenFolder(exportFolder);
    } else {
        if (onItemClicked) onItemClicked(exportFolder);
    }
}

void ExportItemView::mouseEnter(const juce::MouseEvent&)
{
    repaint();
}

void ExportItemView::mouseExit(const juce::MouseEvent&)
{
    repaint();
}

//==============================================================================
// ExportsLibraryDashboard - Cyberpunk 2077 styled dashboard
//==============================================================================

ExportsLibraryDashboard::ExportsLibraryDashboard()
{
    // Start animation timer
    startTimerHz(30);

    // Header - Cyberpunk style
    headerLabel.setText("EXPORTS LIBRARY", juce::dontSendNotification);
    headerLabel.setFont(juce::FontOptions(30.0f).withStyle("Bold"));
    headerLabel.setColour(juce::Label::textColourId, CyberpunkColors::neonYellow);
    headerLabel.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(headerLabel);

    // Refresh button - Cyberpunk style
    refreshButton.setButtonText("REFRESH");
    refreshButton.setColour(juce::TextButton::buttonColourId, CyberpunkColors::panelBg);
    refreshButton.setColour(juce::TextButton::buttonOnColourId, CyberpunkColors::neonCyan.withAlpha(0.3f));
    refreshButton.setColour(juce::TextButton::textColourOnId, CyberpunkColors::neonCyan);
    refreshButton.setColour(juce::TextButton::textColourOffId, CyberpunkColors::neonCyan);
    refreshButton.onClick = [this]() { refreshLibrary(); };
    addAndMakeVisible(refreshButton);

    // Open folder button
    openFolderButton.setButtonText("OPEN FOLDER");
    openFolderButton.setColour(juce::TextButton::buttonColourId, CyberpunkColors::panelBg);
    openFolderButton.setColour(juce::TextButton::textColourOnId, CyberpunkColors::textPrimary);
    openFolderButton.setColour(juce::TextButton::textColourOffId, CyberpunkColors::textPrimary);
    openFolderButton.onClick = [this]() {
        if (exportsBaseFolder.exists())
            exportsBaseFolder.revealToUser();
    };
    addAndMakeVisible(openFolderButton);

    // Close button - Red accent
    closeButton.setButtonText("CLOSE");
    closeButton.setColour(juce::TextButton::buttonColourId, CyberpunkColors::neonMagenta.withAlpha(0.3f));
    closeButton.setColour(juce::TextButton::textColourOnId, CyberpunkColors::neonMagenta);
    closeButton.setColour(juce::TextButton::textColourOffId, CyberpunkColors::neonMagenta);
    closeButton.onClick = [this]() {
        if (auto* window = findParentComponentOfClass<juce::DocumentWindow>())
            window->closeButtonPressed();
    };
    addAndMakeVisible(closeButton);

    // Status label
    statusLabel.setText("", juce::dontSendNotification);
    statusLabel.setFont(juce::FontOptions(15.0f).withStyle("Bold"));
    statusLabel.setColour(juce::Label::textColourId, CyberpunkColors::neonCyan);
    addAndMakeVisible(statusLabel);

    // Viewport for scrollable items
    viewport.setViewedComponent(&itemsContainer, false);
    viewport.setScrollBarsShown(true, false);
    viewport.setScrollBarThickness(8);
    addAndMakeVisible(viewport);

    // Detail view components - Cyberpunk styled
    detailTitleLabel.setFont(juce::FontOptions(24.0f).withStyle("Bold"));
    detailTitleLabel.setColour(juce::Label::textColourId, CyberpunkColors::neonYellow);
    addAndMakeVisible(detailTitleLabel);

    detailDescriptionEditor.setMultiLine(true);
    detailDescriptionEditor.setReadOnly(true);
    detailDescriptionEditor.setFont(juce::FontOptions(16.0f));
    detailDescriptionEditor.setColour(juce::TextEditor::backgroundColourId, CyberpunkColors::cardBg);
    detailDescriptionEditor.setColour(juce::TextEditor::textColourId, CyberpunkColors::textPrimary);
    detailDescriptionEditor.setColour(juce::TextEditor::outlineColourId, CyberpunkColors::borderDim);
    detailDescriptionEditor.setColour(juce::TextEditor::focusedOutlineColourId, CyberpunkColors::neonCyan);
    addAndMakeVisible(detailDescriptionEditor);

    detailTagsLabel.setFont(juce::FontOptions(16.0f).withStyle("Bold"));
    detailTagsLabel.setColour(juce::Label::textColourId, CyberpunkColors::neonCyan);
    addAndMakeVisible(detailTagsLabel);

    addAndMakeVisible(detailCoverArt);

    // Copy buttons - Cyberpunk styled
    auto setupCopyButton = [](juce::TextButton& btn, const juce::String& text, juce::Colour accentColor) {
        btn.setButtonText(text);
        btn.setColour(juce::TextButton::buttonColourId, CyberpunkColors::panelBg);
        btn.setColour(juce::TextButton::buttonOnColourId, accentColor.withAlpha(0.3f));
        btn.setColour(juce::TextButton::textColourOnId, accentColor);
        btn.setColour(juce::TextButton::textColourOffId, accentColor);
    };

    setupCopyButton(copyTitleButton, "COPY TITLE", CyberpunkColors::neonYellow);
    copyTitleButton.onClick = [this]() { copyTitle(); };
    addAndMakeVisible(copyTitleButton);

    setupCopyButton(copyDescButton, "COPY DESC", CyberpunkColors::neonCyan);
    copyDescButton.onClick = [this]() { copyDescription(); };
    addAndMakeVisible(copyDescButton);

    setupCopyButton(copyTagsButton, "COPY TAGS", CyberpunkColors::neonMagenta);
    copyTagsButton.onClick = [this]() { copyTags(); };
    addAndMakeVisible(copyTagsButton);

    playAudioButton.setButtonText("PLAY AUDIO");
    playAudioButton.setColour(juce::TextButton::buttonColourId, CyberpunkColors::neonGreen.withAlpha(0.3f));
    playAudioButton.setColour(juce::TextButton::textColourOnId, CyberpunkColors::neonGreen);
    playAudioButton.setColour(juce::TextButton::textColourOffId, CyberpunkColors::neonGreen);
    playAudioButton.onClick = [this]() { playAudio(); };
    addAndMakeVisible(playAudioButton);

    // Set up exports folder
    juce::File musicDir = juce::File::getSpecialLocation(juce::File::userMusicDirectory);
    exportsBaseFolder = musicDir.getChildFile("FastDAW Exports");

    // Initial scan
    refreshLibrary();
}

ExportsLibraryDashboard::~ExportsLibraryDashboard()
{
    stopTimer();
}

void ExportsLibraryDashboard::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    // === Dark gradient background ===
    juce::ColourGradient bgGradient(
        CyberpunkColors::darkBg, 0, 0,
        CyberpunkColors::panelBg, bounds.getWidth(), bounds.getHeight(),
        true
    );
    g.setGradientFill(bgGradient);
    g.fillAll();

    // === Animated scan lines ===
    g.setColour(CyberpunkColors::neonCyan.withAlpha(0.02f));
    for (int y = static_cast<int>(animationPhase * 4) % 4; y < getHeight(); y += 4) {
        g.drawHorizontalLine(y, 0, static_cast<float>(getWidth()));
    }

    // === Header glow effect ===
    juce::Rectangle<float> headerArea(15, 10, 280, 45);
    for (int i = 0; i < 3; ++i) {
        float alpha = 0.08f - (i * 0.02f);
        g.setColour(CyberpunkColors::neonYellow.withAlpha(alpha));
        g.fillRoundedRectangle(headerArea.expanded(static_cast<float>(i * 3)), 4.0f);
    }

    // === Separator line between list and detail (animated) ===
    int listWidth = static_cast<int>(bounds.getWidth() * 0.42f);
    float lineX = static_cast<float>(listWidth + 15);

    // Gradient line
    juce::ColourGradient lineGradient(
        CyberpunkColors::neonYellow.withAlpha(0.0f), lineX, 60.0f,
        CyberpunkColors::neonYellow.withAlpha(0.6f), lineX, bounds.getHeight() * 0.5f,
        false
    );
    lineGradient.addColour(1.0, CyberpunkColors::neonYellow.withAlpha(0.0f));
    g.setGradientFill(lineGradient);
    g.drawLine(lineX, 60.0f, lineX, bounds.getHeight() - 20.0f, 2.0f);

    // Pulsing dot on separator
    float dotY = 60.0f + (bounds.getHeight() - 80.0f) * (0.5f + 0.3f * std::sin(animationPhase * 2.0f));
    float dotAlpha = 0.6f + 0.4f * std::sin(animationPhase * 3.0f);
    g.setColour(CyberpunkColors::neonYellow.withAlpha(dotAlpha));
    g.fillEllipse(lineX - 4, dotY - 4, 8, 8);

    // === Corner decorations ===
    g.setColour(CyberpunkColors::neonCyan.withAlpha(0.4f));
    // Top-left
    g.drawLine(0, 0, 40, 0, 2);
    g.drawLine(0, 0, 0, 40, 2);
    // Top-right
    g.drawLine(bounds.getWidth() - 40, 0, bounds.getWidth(), 0, 2);
    g.drawLine(bounds.getWidth(), 0, bounds.getWidth(), 40, 2);
    // Bottom-left
    g.drawLine(0, bounds.getHeight(), 40, bounds.getHeight(), 2);
    g.drawLine(0, bounds.getHeight() - 40, 0, bounds.getHeight(), 2);
    // Bottom-right
    g.drawLine(bounds.getWidth() - 40, bounds.getHeight(), bounds.getWidth(), bounds.getHeight(), 2);
    g.drawLine(bounds.getWidth(), bounds.getHeight() - 40, bounds.getWidth(), bounds.getHeight(), 2);

    // === Detail panel header ===
    if (selectedExportFolder.exists()) {
        float detailX = static_cast<float>(listWidth + 30);
        g.setColour(CyberpunkColors::neonMagenta.withAlpha(0.15f));
        g.fillRoundedRectangle(detailX, 60, bounds.getWidth() - detailX - 15, 30, 4);

        g.setColour(CyberpunkColors::neonMagenta.withAlpha(0.5f));
        g.setFont(juce::FontOptions(12.0f).withStyle("Bold"));
        g.drawText("SELECTED EXPORT", static_cast<int>(detailX) + 10, 60, 200, 30, juce::Justification::centredLeft);
    }

    // === "NO SELECTION" placeholder ===
    if (!selectedExportFolder.exists() && exportItems.size() > 0) {
        float detailX = static_cast<float>(listWidth + 30);
        float centerX = detailX + (bounds.getWidth() - detailX - 15) / 2;
        float centerY = bounds.getHeight() / 2;

        g.setColour(CyberpunkColors::textDim.withAlpha(0.3f));
        g.setFont(juce::FontOptions(18.0f).withStyle("Bold"));
        g.drawText("SELECT AN EXPORT", static_cast<int>(centerX) - 100, static_cast<int>(centerY) - 20, 200, 40,
                   juce::Justification::centred);
    }
}

void ExportsLibraryDashboard::resized()
{
    auto bounds = getLocalBounds().reduced(15);

    // Header row
    auto headerRow = bounds.removeFromTop(45);
    headerLabel.setBounds(headerRow.removeFromLeft(280));
    headerRow.removeFromLeft(20);

    closeButton.setBounds(headerRow.removeFromRight(80));
    headerRow.removeFromRight(8);
    openFolderButton.setBounds(headerRow.removeFromRight(110));
    headerRow.removeFromRight(8);
    refreshButton.setBounds(headerRow.removeFromRight(90));

    bounds.removeFromTop(15);

    // Split into list (left) and detail (right)
    int listWidth = static_cast<int>(bounds.getWidth() * 0.42f);
    auto listArea = bounds.removeFromLeft(listWidth);
    bounds.removeFromLeft(20);  // spacing for separator
    auto detailArea = bounds;

    // Status label
    statusLabel.setBounds(listArea.removeFromTop(24));
    listArea.removeFromTop(8);

    // Viewport for items list
    viewport.setBounds(listArea);
    layoutItems();

    // Detail area
    detailArea.removeFromTop(40);  // Space for "SELECTED EXPORT" header

    // Cover art (top, larger)
    int coverSize = 220;
    auto topRow = detailArea.removeFromTop(coverSize + 10);
    auto coverArea = topRow.removeFromLeft(coverSize);
    detailCoverArt.setBounds(coverArea);

    // Title and tags (right of cover)
    topRow.removeFromLeft(15);
    detailTitleLabel.setBounds(topRow.removeFromTop(35));
    topRow.removeFromTop(8);
    detailTagsLabel.setBounds(topRow.removeFromTop(25));

    detailArea.removeFromTop(15);

    // Description (full width)
    detailDescriptionEditor.setBounds(detailArea.removeFromTop(140));
    detailArea.removeFromTop(15);

    // Buttons row
    auto buttonRow = detailArea.removeFromTop(36);
    int btnWidth = 95;
    int btnSpacing = 10;

    copyTitleButton.setBounds(buttonRow.removeFromLeft(btnWidth));
    buttonRow.removeFromLeft(btnSpacing);
    copyDescButton.setBounds(buttonRow.removeFromLeft(btnWidth));
    buttonRow.removeFromLeft(btnSpacing);
    copyTagsButton.setBounds(buttonRow.removeFromLeft(btnWidth));
    buttonRow.removeFromLeft(btnSpacing + 10);
    playAudioButton.setBounds(buttonRow.removeFromLeft(110));
}

void ExportsLibraryDashboard::refreshLibrary()
{
    // Deselect current selection
    for (auto* item : exportItems) {
        item->setSelected(false);
    }

    scanExportsFolder();
    layoutItems();
    statusLabel.setText(juce::String(exportItems.size()) + " EXPORTS FOUND", juce::dontSendNotification);
}

void ExportsLibraryDashboard::scanExportsFolder()
{
    exportItems.clear();

    if (!exportsBaseFolder.exists()) {
        exportsBaseFolder.createDirectory();
        return;
    }

    // Get all subdirectories AND audio files, sorted by modification time (newest first)
    juce::Array<juce::File> items;

    // 1. Get subdirectories (Smart Export folders with metadata)
    for (const auto& entry : juce::RangedDirectoryIterator(exportsBaseFolder,
                                                            false,
                                                            "*",
                                                            juce::File::findDirectories)) {
        items.add(entry.getFile());
    }

    // 2. Also get loose audio files directly in exports folder (WAV, AIFF, etc.)
    for (const auto& entry : juce::RangedDirectoryIterator(exportsBaseFolder,
                                                            false,
                                                            "*.wav",
                                                            juce::File::findFiles)) {
        items.add(entry.getFile());
    }
    for (const auto& entry : juce::RangedDirectoryIterator(exportsBaseFolder,
                                                            false,
                                                            "*.aiff",
                                                            juce::File::findFiles)) {
        items.add(entry.getFile());
    }
    for (const auto& entry : juce::RangedDirectoryIterator(exportsBaseFolder,
                                                            false,
                                                            "*.mp3",
                                                            juce::File::findFiles)) {
        items.add(entry.getFile());
    }

    // Sort by modification time (newest first)
    // JUCE Array::sort requires lvalue comparator
    struct FileComparator {
        int compareElements(const juce::File& a, const juce::File& b) const {
            auto timeA = a.getLastModificationTime();
            auto timeB = b.getLastModificationTime();
            if (timeA > timeB) return -1;  // Newest first
            if (timeA < timeB) return 1;
            return 0;
        }
    };
    FileComparator comparator;
    items.sort(comparator);

    // Create item views
    for (const auto& item : items) {
        auto* itemView = new ExportItemView();
        itemView->loadFromFolder(item);  // Works for both folders and files

        if (itemView->isValid()) {
            itemView->onItemClicked = [this](const juce::File& f) {
                // Deselect all others
                for (auto* i : exportItems) {
                    i->setSelected(false);
                }
                // Find and select clicked item
                for (auto* i : exportItems) {
                    if (i->getExportFolder() == f) {
                        i->setSelected(true);
                        break;
                    }
                }
                showExportDetails(f);
            };
            itemView->onOpenFolder = [](const juce::File& f) {
                if (f.isDirectory())
                    f.revealToUser();
                else
                    f.getParentDirectory().revealToUser();
            };
            exportItems.add(itemView);
            itemsContainer.addAndMakeVisible(itemView);
        } else {
            delete itemView;
        }
    }
}

void ExportsLibraryDashboard::layoutItems()
{
    int itemHeight = 120;  // Taller cards for better cover art display
    int spacing = 10;
    int totalHeight = 0;

    int viewportWidth = viewport.getWidth() - viewport.getScrollBarThickness() - 4;
    if (viewportWidth <= 0) viewportWidth = 350;

    for (int i = 0; i < exportItems.size(); ++i) {
        auto* item = exportItems[i];
        item->setBounds(0, totalHeight, viewportWidth, itemHeight);
        totalHeight += itemHeight + spacing;
    }

    itemsContainer.setSize(viewportWidth, juce::jmax(totalHeight, viewport.getHeight()));
}

void ExportsLibraryDashboard::showExportDetails(const juce::File& exportFolder)
{
    selectedExportFolder = exportFolder;

    // Load metadata
    juce::File metadataFile = exportFolder.getChildFile("metadata.json");
    juce::String title, description;
    juce::StringArray tags;

    if (metadataFile.existsAsFile()) {
        juce::var json = juce::JSON::parse(metadataFile);
        if (json.isObject()) {
            title = json["title"].toString();
            description = json["description"].toString();

            auto tagsArray = json["tags"];
            if (tagsArray.isArray()) {
                for (int i = 0; i < tagsArray.size(); ++i) {
                    tags.add(tagsArray[i].toString());
                }
            }
        }
    }

    if (title.isEmpty()) title = exportFolder.getFileName();

    detailTitleLabel.setText(title.toUpperCase(), juce::dontSendNotification);
    detailDescriptionEditor.setText(description, false);

    juce::String tagsStr;
    for (const auto& tag : tags) {
        if (tagsStr.isNotEmpty()) tagsStr += "  ";
        tagsStr += "#" + tag;
    }
    detailTagsLabel.setText(tagsStr, juce::dontSendNotification);

    // Load cover art
    juce::File coverFile = exportFolder.getChildFile("cover.png");
    if (!coverFile.existsAsFile())
        coverFile = exportFolder.getChildFile("cover.jpg");

    if (coverFile.existsAsFile()) {
        juce::Image img = juce::ImageFileFormat::loadFrom(coverFile);
        detailCoverArt.setImage(img);
    } else {
        detailCoverArt.setImage(juce::Image());
    }

    // Find audio file
    selectedAudioFile = juce::File();
    for (const auto& entry : juce::RangedDirectoryIterator(exportFolder,
                                                            false,
                                                            "*.wav",
                                                            juce::File::findFiles)) {
        selectedAudioFile = entry.getFile();
        break;
    }

    repaint();
}

void ExportsLibraryDashboard::copyTitle()
{
    juce::SystemClipboard::copyTextToClipboard(detailTitleLabel.getText());
    statusLabel.setText("TITLE COPIED!", juce::dontSendNotification);
}

void ExportsLibraryDashboard::copyDescription()
{
    juce::SystemClipboard::copyTextToClipboard(detailDescriptionEditor.getText());
    statusLabel.setText("DESCRIPTION COPIED!", juce::dontSendNotification);
}

void ExportsLibraryDashboard::copyTags()
{
    juce::SystemClipboard::copyTextToClipboard(detailTagsLabel.getText());
    statusLabel.setText("TAGS COPIED!", juce::dontSendNotification);
}

void ExportsLibraryDashboard::playAudio()
{
    if (selectedAudioFile.existsAsFile()) {
        // Open with default audio player
        selectedAudioFile.startAsProcess();
        statusLabel.setText("PLAYING: " + selectedAudioFile.getFileName().toUpperCase(), juce::dontSendNotification);
    } else {
        statusLabel.setText("NO AUDIO FILE FOUND", juce::dontSendNotification);
    }
}

void ExportsLibraryDashboard::timerCallback()
{
    // Update animation phase for visual effects
    animationPhase += 0.05f;
    if (animationPhase > juce::MathConstants<float>::twoPi) {
        animationPhase -= juce::MathConstants<float>::twoPi;
    }
    repaint();
}

//==============================================================================
// ExportsLibraryWindow - Cyberpunk 2077 styled window
//==============================================================================

ExportsLibraryWindow::ExportsLibraryWindow()
    : DocumentWindow("EXPORTS LIBRARY",
                     CyberpunkColors::darkBg,
                     DocumentWindow::closeButton)
{
    setContentNonOwned(&dashboard, true);
    setSize(1100, 700);  // Larger window
    setResizable(true, true);
    setResizeLimits(900, 550, 1600, 1000);
    centreWithSize(getWidth(), getHeight());
    setVisible(true);
    setAlwaysOnTop(true);

    // Custom title bar color
    setColour(juce::DocumentWindow::backgroundColourId, CyberpunkColors::darkBg);
}

ExportsLibraryWindow::~ExportsLibraryWindow()
{
}

void ExportsLibraryWindow::closeButtonPressed()
{
    setVisible(false);
}

} // namespace FastDAW
