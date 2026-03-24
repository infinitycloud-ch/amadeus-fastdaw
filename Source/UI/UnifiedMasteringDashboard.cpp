#include "UnifiedMasteringDashboard.h"
#include "Theme.h"
#include "../AudioEngine/AudioEngine.h"

namespace FastDAW {

// Cyberpunk 2077 Colors
namespace UnifiedColors {
    static const juce::Colour neonYellow     { 0xFFFCEE0A };  // Main accent
    static const juce::Colour neonCyan       { 0xFF00F0FF };  // Secondary accent
    static const juce::Colour neonMagenta    { 0xFFFF2D6A };  // Tertiary accent
    static const juce::Colour neonOrange     { 0xFFFF6B00 };  // Ozone accent
    static const juce::Colour neonGreen      { 0xFF00FF66 };  // Success/play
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
// WaveformDisplayUnified
//==============================================================================

WaveformDisplayUnified::WaveformDisplayUnified()
{
    formatManager.registerBasicFormats();
    thumbnail = std::make_unique<juce::AudioThumbnail>(512, formatManager, thumbnailCache);
}

void WaveformDisplayUnified::setAudioFile(const juce::File& file)
{
    if (file.existsAsFile())
    {
        thumbnail->setSource(new juce::FileInputSource(file));
        repaint();
    }
}

void WaveformDisplayUnified::clear()
{
    thumbnail->clear();
    repaint();
}

void WaveformDisplayUnified::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    // Angular path with cut corner (top-right)
    float cutSize = 12.0f;
    juce::Path angularPath;
    angularPath.startNewSubPath(bounds.getX(), bounds.getY());
    angularPath.lineTo(bounds.getRight() - cutSize, bounds.getY());
    angularPath.lineTo(bounds.getRight(), bounds.getY() + cutSize);
    angularPath.lineTo(bounds.getRight(), bounds.getBottom());
    angularPath.lineTo(bounds.getX(), bounds.getBottom());
    angularPath.closeSubPath();

    // Background gradient
    juce::ColourGradient bgGrad(UnifiedColors::cardBg, 0.0f, 0.0f,
                                 UnifiedColors::darkBg, 0.0f, bounds.getHeight(),
                                 false);
    g.setGradientFill(bgGrad);
    g.fillPath(angularPath);

    // Border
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
        // Glow effect
        for (int i = 3; i >= 0; --i)
        {
            g.setColour(waveformColor.withAlpha(0.15f / static_cast<float>(i + 1)));
            thumbnail->drawChannels(g, waveformBounds.toNearestInt().expanded(i * 2),
                                    0.0, thumbnail->getTotalLength(), 1.0f);
        }

        g.setColour(waveformColor);
        thumbnail->drawChannels(g, waveformBounds.toNearestInt(),
                                0.0, thumbnail->getTotalLength(), 1.0f);

        // Draw playhead
        if (playheadPos > 0.0 && playheadPos <= 1.0)
        {
            float playheadX = waveformBounds.getX() + static_cast<float>(playheadPos) * waveformBounds.getWidth();

            // Playhead glow
            g.setColour(UnifiedColors::neonYellow.withAlpha(0.3f));
            g.fillRect(playheadX - 3.0f, waveformBounds.getY(), 6.0f, waveformBounds.getHeight());

            // Playhead line
            g.setColour(UnifiedColors::neonYellow);
            g.fillRect(playheadX - 1.0f, waveformBounds.getY(), 2.0f, waveformBounds.getHeight());
        }

        // Time display
        if (durationSeconds > 0.0)
        {
            double currentTime = playheadPos * durationSeconds;
            int curMin = static_cast<int>(currentTime / 60.0);
            int curSec = static_cast<int>(currentTime) % 60;
            int totMin = static_cast<int>(durationSeconds / 60.0);
            int totSec = static_cast<int>(durationSeconds) % 60;
            juce::String timeStr = juce::String::formatted("%d:%02d / %d:%02d", curMin, curSec, totMin, totSec);

            g.setColour(UnifiedColors::neonYellow);
            g.setFont(juce::FontOptions(12.0f).withStyle("Bold"));
            g.drawText(timeStr, bounds.reduced(10.0f, 5.0f), juce::Justification::topRight);
        }
    }
    else
    {
        g.setColour(UnifiedColors::textDim);
        g.setFont(juce::FontOptions(16.0f));
        g.drawText("// CLICK TO SEEK", waveformBounds, juce::Justification::centred);
    }
}

void WaveformDisplayUnified::mouseDown(const juce::MouseEvent& e)
{
    handleSeek(e);
}

void WaveformDisplayUnified::mouseDrag(const juce::MouseEvent& e)
{
    handleSeek(e);
}

void WaveformDisplayUnified::handleSeek(const juce::MouseEvent& e)
{
    if (thumbnail->getTotalLength() <= 0) return;

    auto bounds = getLocalBounds().toFloat();
    auto waveformBounds = bounds.reduced(10.0f, 25.0f);

    float relX = static_cast<float>(e.x) - waveformBounds.getX();
    double seekPos = juce::jlimit(0.0, 1.0, static_cast<double>(relX / waveformBounds.getWidth()));

    playheadPos = seekPos;
    repaint();

    if (onSeek)
        onSeek(seekPos);
}

//==============================================================================
// ExportListItem
//==============================================================================

ExportListItem::ExportListItem()
{
    setInterceptsMouseClicks(true, false);
}

void ExportListItem::loadFromFile(const juce::File& file)
{
    valid = false;

    if (file.isDirectory())
    {
        exportFolder = file;
        // Find audio file in folder
        for (const auto& entry : juce::RangedDirectoryIterator(file, false, "*.wav", juce::File::findFiles))
        {
            audioFile = entry.getFile();
            break;
        }
        if (!audioFile.existsAsFile())
        {
            for (const auto& entry : juce::RangedDirectoryIterator(file, false, "*.aiff", juce::File::findFiles))
            {
                audioFile = entry.getFile();
                break;
            }
        }

        // Load metadata
        juce::File metadataFile = file.getChildFile("metadata.json");
        if (metadataFile.existsAsFile())
        {
            juce::var json = juce::JSON::parse(metadataFile);
            if (json.isObject())
            {
                title = json["title"].toString();
                juce::String exportDate = json["export_date"].toString();
                if (exportDate.isNotEmpty())
                    dateStr = exportDate.substring(0, 10);

                auto tagsArray = json["tags"];
                if (tagsArray.isArray())
                {
                    for (int i = 0; i < tagsArray.size(); ++i)
                        tags.add(tagsArray[i].toString());
                }
            }
        }

        // Load cover art
        juce::File coverFile = file.getChildFile("cover.png");
        if (!coverFile.existsAsFile())
            coverFile = file.getChildFile("cover.jpg");
        if (coverFile.existsAsFile())
            coverArt = juce::ImageFileFormat::loadFrom(coverFile);
    }
    else
    {
        // Direct audio file
        audioFile = file;
        exportFolder = file.getParentDirectory();
    }

    // Fallbacks
    if (title.isEmpty())
        title = audioFile.existsAsFile() ? audioFile.getFileNameWithoutExtension() : exportFolder.getFileName();

    if (dateStr.isEmpty())
    {
        juce::Time modTime = audioFile.existsAsFile() ? audioFile.getLastModificationTime() : exportFolder.getLastModificationTime();
        dateStr = modTime.formatted("%Y-%m-%d");
    }

    valid = audioFile.existsAsFile() || exportFolder.exists();
}

void ExportListItem::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    bool isHovered = isMouseOver();

    // Background
    juce::Colour bgColor = selected ? UnifiedColors::cardBgSelected :
                           (isHovered ? UnifiedColors::cardBgHover : UnifiedColors::cardBg);
    g.setColour(bgColor);
    g.fillRoundedRectangle(bounds, 4.0f);

    // Border
    juce::Colour borderColor = selected ? UnifiedColors::neonYellow :
                               (isHovered ? UnifiedColors::neonCyan.withAlpha(0.5f) : UnifiedColors::borderDim);
    g.setColour(borderColor);
    g.drawRoundedRectangle(bounds.reduced(1.0f), 4.0f, selected ? 2.0f : 1.0f);

    // Glow for selected
    if (selected)
    {
        for (int i = 0; i < 3; ++i)
        {
            g.setColour(UnifiedColors::neonYellow.withAlpha(0.12f - i * 0.04f));
            g.drawRoundedRectangle(bounds.expanded(static_cast<float>(i + 1)), 4.0f, 1.0f);
        }
    }

    // Cover art thumbnail (left)
    int thumbSize = getHeight() - 12;
    auto thumbBounds = juce::Rectangle<int>(6, 6, thumbSize, thumbSize);

    if (coverArt.isValid())
    {
        g.drawImage(coverArt, thumbBounds.toFloat(),
                    juce::RectanglePlacement::centred | juce::RectanglePlacement::onlyReduceInSize);
        g.setColour(UnifiedColors::neonCyan.withAlpha(0.3f));
        g.drawRect(thumbBounds.toFloat(), 1.0f);
    }
    else
    {
        g.setColour(UnifiedColors::panelBg);
        g.fillRect(thumbBounds);
        g.setColour(UnifiedColors::borderDim);
        g.drawRect(thumbBounds.toFloat(), 1.0f);
    }

    // Text
    int textX = thumbSize + 16;
    int textWidth = getWidth() - textX - 10;

    // Title
    g.setColour(UnifiedColors::neonYellow);
    g.setFont(juce::FontOptions(15.0f).withStyle("Bold"));
    juce::String displayTitle = title.length() > 25 ? title.substring(0, 25) + "..." : title;
    g.drawText(displayTitle.toUpperCase(), textX, 8, textWidth, 18, juce::Justification::topLeft);

    // Date
    g.setColour(UnifiedColors::textDim);
    g.setFont(juce::FontOptions(12.0f));
    g.drawText(dateStr, textX, 26, textWidth, 14, juce::Justification::topLeft);

    // Tags (if space)
    if (tags.size() > 0 && getHeight() > 55)
    {
        g.setColour(UnifiedColors::neonCyan.withAlpha(0.7f));
        g.setFont(juce::FontOptions(11.0f));
        juce::String tagsStr;
        for (int i = 0; i < juce::jmin(3, tags.size()); ++i)
        {
            if (i > 0) tagsStr += " ";
            tagsStr += "#" + tags[i];
        }
        g.drawText(tagsStr, textX, getHeight() - 20, textWidth, 14, juce::Justification::topLeft);
    }
}

void ExportListItem::mouseUp(const juce::MouseEvent&)
{
    if (onItemClicked && audioFile.existsAsFile())
        onItemClicked(audioFile);
}

//==============================================================================
// UnifiedMasteringDashboard
//==============================================================================

UnifiedMasteringDashboard::UnifiedMasteringDashboard()
{
    pluginFormatManager.addDefaultFormats();
    playbackFormatManager.registerBasicFormats();

    // Create owned SmartExportService for AI metadata generation
    ownedExportService = std::make_unique<SmartExportService>();
    exportService = ownedExportService.get();

    // Create transport source (audio device will be set up when audioEngine is connected)
    transportSource = std::make_unique<juce::AudioTransportSource>();

    setupComponents();

    // Set up exports folder
    juce::File musicDir = juce::File::getSpecialLocation(juce::File::userMusicDirectory);
    exportsBaseFolder = musicDir.getChildFile("FastDAW Exports");

    // Initial scan
    refreshLibrary();

    startTimerHz(30);
}

UnifiedMasteringDashboard::~UnifiedMasteringDashboard()
{
    stopTimer();
    stopAudio();

    // Clean up audio playback
    if (audioEngine)
        audioEngine->getDeviceManager().removeAudioCallback(&audioSourcePlayer);
    audioSourcePlayer.setSource(nullptr);

    if (transportSource)
        transportSource->setSource(nullptr);
    readerSource.reset();

    ozoneWindow.reset();
    ozoneInstance.reset();
}

void UnifiedMasteringDashboard::setupComponents()
{
    // === LEFT COLUMN: Library ===

    libraryHeaderLabel.setText("EXPORTS LIBRARY", juce::dontSendNotification);
    libraryHeaderLabel.setFont(juce::FontOptions(24.0f).withStyle("Bold"));  // +2pt
    libraryHeaderLabel.setColour(juce::Label::textColourId, UnifiedColors::neonCyan);
    addAndMakeVisible(libraryHeaderLabel);

    refreshButton.setButtonText("REFRESH");
    refreshButton.setColour(juce::TextButton::buttonColourId, UnifiedColors::cardBg);
    refreshButton.setColour(juce::TextButton::textColourOffId, UnifiedColors::neonCyan);
    refreshButton.onClick = [this]() { refreshLibrary(); };
    addAndMakeVisible(refreshButton);

    libraryStatusLabel.setFont(juce::FontOptions(15.0f));  // +2pt
    libraryStatusLabel.setColour(juce::Label::textColourId, UnifiedColors::textDim);
    addAndMakeVisible(libraryStatusLabel);

    libraryViewport.setViewedComponent(&libraryContainer, false);
    libraryViewport.setScrollBarsShown(true, false);
    libraryViewport.setScrollBarThickness(8);
    addAndMakeVisible(libraryViewport);

    // === RIGHT COLUMN: Mastering ===

    originalWaveform.setWaveformColor(UnifiedColors::neonCyan);
    originalWaveform.setLabel("ORIGINAL // CLICK TO SEEK");
    originalWaveform.onSeek = [this](double position) {
        if (transportSource && transportSource->getLengthInSeconds() > 0)
        {
            transportSource->setPosition(position * transportSource->getLengthInSeconds());
        }
    };
    addAndMakeVisible(originalWaveform);

    masteredWaveform.setWaveformColor(UnifiedColors::neonOrange);
    masteredWaveform.setLabel("MASTERED // OZONE 11");
    masteredWaveform.onSeek = [this](double position) {
        if (transportSource && transportSource->getLengthInSeconds() > 0)
        {
            transportSource->setPosition(position * transportSource->getLengthInSeconds());
        }
    };
    addAndMakeVisible(masteredWaveform);

    // Cover art
    coverArtLabel.setText("COVER ART", juce::dontSendNotification);
    coverArtLabel.setFont(juce::FontOptions(16.0f).withStyle("Bold"));  // +2pt
    coverArtLabel.setColour(juce::Label::textColourId, UnifiedColors::neonMagenta);
    addAndMakeVisible(coverArtLabel);
    addAndMakeVisible(coverArtView);

    // Metadata sections
    titleLabel.setText("TITLE", juce::dontSendNotification);
    titleLabel.setFont(juce::FontOptions(16.0f).withStyle("Bold"));  // +2pt
    titleLabel.setColour(juce::Label::textColourId, UnifiedColors::neonYellow);
    addAndMakeVisible(titleLabel);

    titleEditor.setMultiLine(false);
    titleEditor.setFont(juce::FontOptions(20.0f).withStyle("Bold"));  // +2pt
    titleEditor.setColour(juce::TextEditor::backgroundColourId, UnifiedColors::cardBg);
    titleEditor.setColour(juce::TextEditor::textColourId, UnifiedColors::textPrimary);
    titleEditor.setColour(juce::TextEditor::outlineColourId, UnifiedColors::neonYellow.withAlpha(0.4f));
    addAndMakeVisible(titleEditor);

    descriptionLabel.setText("DESCRIPTION", juce::dontSendNotification);
    descriptionLabel.setFont(juce::FontOptions(16.0f).withStyle("Bold"));  // +2pt
    descriptionLabel.setColour(juce::Label::textColourId, UnifiedColors::neonYellow);
    addAndMakeVisible(descriptionLabel);

    descriptionEditor.setMultiLine(true);
    descriptionEditor.setReturnKeyStartsNewLine(true);
    descriptionEditor.setFont(juce::FontOptions(16.0f));  // +2pt
    descriptionEditor.setColour(juce::TextEditor::backgroundColourId, UnifiedColors::cardBg);
    descriptionEditor.setColour(juce::TextEditor::textColourId, UnifiedColors::textPrimary);
    descriptionEditor.setColour(juce::TextEditor::outlineColourId, UnifiedColors::neonYellow.withAlpha(0.4f));
    addAndMakeVisible(descriptionEditor);

    tagsLabel.setText("TAGS // SOUNDCLOUD", juce::dontSendNotification);
    tagsLabel.setFont(juce::FontOptions(16.0f).withStyle("Bold"));  // +2pt
    tagsLabel.setColour(juce::Label::textColourId, UnifiedColors::neonCyan);
    addAndMakeVisible(tagsLabel);

    tagsEditor.setMultiLine(false);
    tagsEditor.setFont(juce::FontOptions(16.0f));  // +2pt
    tagsEditor.setColour(juce::TextEditor::backgroundColourId, UnifiedColors::cardBg);
    tagsEditor.setColour(juce::TextEditor::textColourId, UnifiedColors::neonCyan);
    tagsEditor.setColour(juce::TextEditor::outlineColourId, UnifiedColors::neonCyan.withAlpha(0.4f));
    addAndMakeVisible(tagsEditor);

    // Status
    statusLabel.setText("// SELECT AN EXPORT TO BEGIN", juce::dontSendNotification);
    statusLabel.setFont(juce::FontOptions(18.0f).withStyle("Bold"));  // +2pt
    statusLabel.setColour(juce::Label::textColourId, UnifiedColors::neonYellow);
    addAndMakeVisible(statusLabel);

    progressBar.setColour(juce::ProgressBar::foregroundColourId, UnifiedColors::neonYellow);
    progressBar.setColour(juce::ProgressBar::backgroundColourId, UnifiedColors::cardBg);
    addAndMakeVisible(progressBar);

    // Button helper
    auto setupButton = [](juce::TextButton& btn, const juce::String& text,
                         juce::Colour bgColor, juce::Colour textColor) {
        btn.setButtonText(text);
        btn.setColour(juce::TextButton::buttonColourId, bgColor);
        btn.setColour(juce::TextButton::buttonOnColourId, bgColor.brighter(0.2f));
        btn.setColour(juce::TextButton::textColourOnId, textColor);
        btn.setColour(juce::TextButton::textColourOffId, textColor);
    };

    // Action buttons
    setupButton(loadAudioButton, "BROWSE AUDIO", UnifiedColors::cardBg, UnifiedColors::textPrimary);
    loadAudioButton.onClick = [this]() { browseAudioFile(); };
    addAndMakeVisible(loadAudioButton);

    setupButton(loadOzoneButton, "LOAD OZONE 11", UnifiedColors::neonOrange, juce::Colours::black);
    loadOzoneButton.onClick = [this]() { loadOzone11(); };
    addAndMakeVisible(loadOzoneButton);

    setupButton(playButton, "PLAY", UnifiedColors::neonGreen, juce::Colours::black);
    playButton.onClick = [this]() {
        if (isPlaying())
            stopAudio();
        else
            playAudio();
    };
    addAndMakeVisible(playButton);

    setupButton(stopButton, "STOP", UnifiedColors::neonMagenta.darker(0.3f), UnifiedColors::textPrimary);
    stopButton.onClick = [this]() { stopAudio(); };
    addAndMakeVisible(stopButton);

    // Ozone preview toggle
    ozonePreviewToggle.setButtonText("OZONE");
    ozonePreviewToggle.setToggleState(false, juce::dontSendNotification);
    ozonePreviewToggle.setColour(juce::ToggleButton::textColourId, UnifiedColors::textPrimary);
    ozonePreviewToggle.setColour(juce::ToggleButton::tickColourId, UnifiedColors::neonOrange);
    ozonePreviewToggle.setColour(juce::ToggleButton::tickDisabledColourId, UnifiedColors::textDim);
    ozonePreviewToggle.onClick = [this]() {
        ozoneProcessingEnabled.store(ozonePreviewToggle.getToggleState(), std::memory_order_release);
    };
    addAndMakeVisible(ozonePreviewToggle);

    // Volume slider for playback (in dB: -60 to +6)
    volumeLabel.setText("VOL", juce::dontSendNotification);
    volumeLabel.setColour(juce::Label::textColourId, UnifiedColors::textDim);
    volumeLabel.setFont(juce::Font(12.0f));
    addAndMakeVisible(volumeLabel);

    volumeSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    volumeSlider.setRange(-60.0, 6.0, 0.1);  // dB range
    volumeSlider.setValue(0.0);  // 0 dB = unity gain
    volumeSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 50, 20);
    volumeSlider.setTextValueSuffix(" dB");
    volumeSlider.setColour(juce::Slider::backgroundColourId, UnifiedColors::cardBg);
    volumeSlider.setColour(juce::Slider::trackColourId, UnifiedColors::neonCyan);
    volumeSlider.setColour(juce::Slider::thumbColourId, UnifiedColors::neonYellow);
    volumeSlider.setColour(juce::Slider::textBoxTextColourId, UnifiedColors::neonYellow);
    volumeSlider.setColour(juce::Slider::textBoxBackgroundColourId, UnifiedColors::darkBg);
    volumeSlider.setColour(juce::Slider::textBoxOutlineColourId, UnifiedColors::cardBg);
    volumeSlider.onValueChange = [this]() {
        // Convert dB to linear gain
        double dB = volumeSlider.getValue();
        float gain = (dB <= -60.0) ? 0.0f : std::pow(10.0f, static_cast<float>(dB) / 20.0f);
        playbackVolume.store(gain, std::memory_order_relaxed);
    };
    addAndMakeVisible(volumeSlider);

    setupButton(masterButton, "MASTER", UnifiedColors::neonOrange.darker(0.2f), UnifiedColors::textPrimary);
    masterButton.onClick = [this]() { startMastering(); };
    addAndMakeVisible(masterButton);

    setupButton(exportButton, "AUTO MASTER", UnifiedColors::neonYellow, juce::Colours::black);
    exportButton.onClick = [this]() { exportMasterized(); };
    addAndMakeVisible(exportButton);

    setupButton(generateAIButton, "GENERATE AI", UnifiedColors::neonMagenta, juce::Colours::white);
    generateAIButton.onClick = [this]() { generateAIMetadata(); };
    addAndMakeVisible(generateAIButton);

    setupButton(openFolderButton, "OPEN FOLDER", UnifiedColors::cardBg, UnifiedColors::textPrimary);
    openFolderButton.onClick = [this]() { openExportFolder(); };
    addAndMakeVisible(openFolderButton);

    setupButton(deleteButton, "DELETE", UnifiedColors::neonMagenta.darker(0.5f), UnifiedColors::neonMagenta);
    deleteButton.onClick = [this]() { deleteSelectedExport(); };
    addAndMakeVisible(deleteButton);

    setupButton(copyTitleButton, "COPY", UnifiedColors::cardBg, UnifiedColors::neonYellow);
    copyTitleButton.onClick = [this]() { copyTitle(); };
    addAndMakeVisible(copyTitleButton);

    setupButton(copyDescButton, "COPY", UnifiedColors::cardBg, UnifiedColors::neonYellow);
    copyDescButton.onClick = [this]() { copyDescription(); };
    addAndMakeVisible(copyDescButton);

    setupButton(copyTagsButton, "COPY", UnifiedColors::cardBg, UnifiedColors::neonCyan);
    copyTagsButton.onClick = [this]() { copyTags(); };
    addAndMakeVisible(copyTagsButton);

    setupButton(closeButton, "CLOSE", UnifiedColors::neonMagenta, juce::Colours::white);
    closeButton.onClick = [this]() {
        if (onClose)
            onClose();
        else if (auto* window = findParentComponentOfClass<juce::DocumentWindow>())
            window->closeButtonPressed();
    };
    addAndMakeVisible(closeButton);
}

void UnifiedMasteringDashboard::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    // Background gradient
    juce::ColourGradient bgGrad(UnifiedColors::darkBg, 0.0f, 0.0f,
                                 UnifiedColors::panelBg, bounds.getWidth(), bounds.getHeight(),
                                 true);
    g.setGradientFill(bgGrad);
    g.fillAll();

    // Animated scan lines
    g.setColour(UnifiedColors::neonCyan.withAlpha(0.015f));
    for (int y = static_cast<int>(animationPhase * 4) % 4; y < getHeight(); y += 4)
        g.drawHorizontalLine(y, 0, static_cast<float>(getWidth()));

    // Header with angular style
    float cutSize = 30.0f;
    juce::Path headerPath;
    headerPath.startNewSubPath(0, 0);
    headerPath.lineTo(bounds.getWidth() - cutSize, 0);
    headerPath.lineTo(bounds.getWidth(), cutSize);
    headerPath.lineTo(bounds.getWidth(), 70);
    headerPath.lineTo(0, 70);
    headerPath.closeSubPath();

    g.setColour(UnifiedColors::panelBg.darker(0.3f));
    g.fillPath(headerPath);

    // Yellow glow border on header
    for (int i = 3; i >= 1; --i)
    {
        g.setColour(UnifiedColors::neonYellow.withAlpha(0.1f / static_cast<float>(i)));
        g.strokePath(headerPath, juce::PathStrokeType(2.0f + i));
    }
    g.setColour(UnifiedColors::neonYellow);
    g.strokePath(headerPath, juce::PathStrokeType(2.0f));

    // Header text
    g.setFont(juce::FontOptions(36.0f).withStyle("Bold"));
    g.setColour(UnifiedColors::neonYellow);
    g.drawText("MASTERING & EXPORTS DASHBOARD", 25, 15, getWidth() - 50, 40, juce::Justification::centredLeft);

    // Separator line between columns
    int leftWidth = static_cast<int>(bounds.getWidth() * 0.32f);
    float lineX = static_cast<float>(leftWidth + 20);

    juce::ColourGradient lineGrad(
        UnifiedColors::neonYellow.withAlpha(0.0f), lineX, 80.0f,
        UnifiedColors::neonYellow.withAlpha(0.6f), lineX, bounds.getHeight() * 0.5f,
        false);
    lineGrad.addColour(1.0, UnifiedColors::neonYellow.withAlpha(0.0f));
    g.setGradientFill(lineGrad);
    g.drawLine(lineX, 80.0f, lineX, bounds.getHeight() - 20.0f, 2.0f);

    // Pulsing dot on separator
    float dotY = 80.0f + (bounds.getHeight() - 100.0f) * (0.5f + 0.3f * std::sin(animationPhase * 2.0f));
    float dotAlpha = 0.6f + 0.4f * std::sin(animationPhase * 3.0f);
    g.setColour(UnifiedColors::neonYellow.withAlpha(dotAlpha));
    g.fillEllipse(lineX - 4, dotY - 4, 8, 8);

    // Cover art frame
    if (!coverArtView.getImage().isValid())
    {
        auto coverBounds = coverArtView.getBounds().toFloat();
        g.setColour(UnifiedColors::cardBg);
        g.fillRect(coverBounds);

        float scanY = coverBounds.getY() + std::fmod(static_cast<float>(juce::Time::getMillisecondCounter()) / 30.0f, coverBounds.getHeight());
        g.setColour(UnifiedColors::neonMagenta.withAlpha(0.25f));
        g.fillRect(coverBounds.getX(), scanY, coverBounds.getWidth(), 2.0f);

        g.setColour(UnifiedColors::neonMagenta.withAlpha(0.5f));
        g.setFont(juce::FontOptions(14.0f).withStyle("Bold"));
        g.drawText("// WAITING", coverBounds, juce::Justification::centred);

        g.setColour(UnifiedColors::neonMagenta);
        g.drawRect(coverBounds, 1.5f);
    }

    // Corner decorations
    g.setColour(UnifiedColors::neonCyan.withAlpha(0.4f));
    g.drawLine(0, getHeight() - 30.0f, 0, static_cast<float>(getHeight()), 2);
    g.drawLine(0, static_cast<float>(getHeight()), 30.0f, static_cast<float>(getHeight()), 2);
    g.drawLine(bounds.getWidth() - 30.0f, bounds.getHeight(), bounds.getWidth(), bounds.getHeight(), 2);
    g.drawLine(bounds.getWidth(), bounds.getHeight() - 30.0f, bounds.getWidth(), bounds.getHeight(), 2);
}

void UnifiedMasteringDashboard::resized()
{
    auto bounds = getLocalBounds();
    bounds.removeFromTop(80);  // Header space
    bounds = bounds.reduced(20);

    const int spacing = 10;
    const int labelH = 20;
    const int editorH = 32;
    const int buttonH = 36;

    // Split: Left (Library) | Right (Mastering)
    int leftWidth = static_cast<int>(bounds.getWidth() * 0.32f);
    auto leftCol = bounds.removeFromLeft(leftWidth);
    bounds.removeFromLeft(25);  // Separator space
    auto rightCol = bounds;

    // === LEFT COLUMN: Library ===
    auto libHeaderRow = leftCol.removeFromTop(30);
    libraryHeaderLabel.setBounds(libHeaderRow.removeFromLeft(180));
    refreshButton.setBounds(libHeaderRow.removeFromRight(80));
    leftCol.removeFromTop(spacing);

    libraryStatusLabel.setBounds(leftCol.removeFromTop(20));
    leftCol.removeFromTop(spacing);

    libraryViewport.setBounds(leftCol);
    layoutExportItems();

    // === RIGHT COLUMN: Mastering ===

    // Top row: Waveforms + Cover art (BIGGER)
    auto topSection = rightCol.removeFromTop(340);  // Was 220, now 340 (+55%)

    // Waveforms (left side of top) - TALLER
    int waveformWidth = topSection.getWidth() - 220 - spacing;  // More space for bigger cover
    auto waveformsArea = topSection.removeFromLeft(waveformWidth);
    originalWaveform.setBounds(waveformsArea.removeFromTop(150));  // Was 100, now 150
    waveformsArea.removeFromTop(spacing);
    masteredWaveform.setBounds(waveformsArea.removeFromTop(150));  // Was 100, now 150

    // Cover art (right side of top) - 50% BIGGER
    topSection.removeFromLeft(spacing);
    coverArtLabel.setBounds(topSection.removeFromTop(labelH));
    topSection.removeFromTop(4);
    int coverSize = juce::jmin(topSection.getWidth(), topSection.getHeight());
    coverArtView.setBounds(topSection.removeFromTop(coverSize).withWidth(coverSize));

    rightCol.removeFromTop(spacing * 2);

    // Playback & Ozone buttons row
    auto playRow = rightCol.removeFromTop(buttonH);
    int playBtnW = 70;
    loadOzoneButton.setBounds(playRow.removeFromLeft(130));
    playRow.removeFromLeft(spacing);
    playButton.setBounds(playRow.removeFromLeft(playBtnW));
    playRow.removeFromLeft(spacing);
    stopButton.setBounds(playRow.removeFromLeft(playBtnW));
    playRow.removeFromLeft(spacing);
    ozonePreviewToggle.setBounds(playRow.removeFromLeft(80));
    playRow.removeFromLeft(spacing);
    // Volume slider (larger with dB display)
    volumeLabel.setBounds(playRow.removeFromLeft(30));
    volumeSlider.setBounds(playRow.removeFromLeft(140));
    playRow.removeFromLeft(spacing);
    masterButton.setBounds(playRow.removeFromLeft(90));
    playRow.removeFromLeft(spacing);
    loadAudioButton.setBounds(playRow.removeFromLeft(100));

    rightCol.removeFromTop(spacing * 2);

    // Metadata section
    auto titleRow = rightCol.removeFromTop(labelH);
    titleLabel.setBounds(titleRow.removeFromLeft(60));
    copyTitleButton.setBounds(titleRow.removeFromRight(55));
    rightCol.removeFromTop(4);
    titleEditor.setBounds(rightCol.removeFromTop(editorH));
    rightCol.removeFromTop(spacing);

    auto descRow = rightCol.removeFromTop(labelH);
    descriptionLabel.setBounds(descRow.removeFromLeft(110));
    copyDescButton.setBounds(descRow.removeFromRight(55));
    rightCol.removeFromTop(4);
    descriptionEditor.setBounds(rightCol.removeFromTop(80));
    rightCol.removeFromTop(spacing);

    auto tagsRow = rightCol.removeFromTop(labelH);
    tagsLabel.setBounds(tagsRow.removeFromLeft(160));
    copyTagsButton.setBounds(tagsRow.removeFromRight(55));
    rightCol.removeFromTop(4);
    tagsEditor.setBounds(rightCol.removeFromTop(editorH));
    rightCol.removeFromTop(spacing);

    // Status + Progress
    statusLabel.setBounds(rightCol.removeFromTop(labelH + 4));
    progressBar.setBounds(rightCol.removeFromTop(18));
    rightCol.removeFromTop(spacing * 2);

    // Bottom action buttons
    auto actionRow = rightCol.removeFromTop(buttonH);
    generateAIButton.setBounds(actionRow.removeFromLeft(120));
    actionRow.removeFromLeft(spacing);
    exportButton.setBounds(actionRow.removeFromLeft(140));
    actionRow.removeFromLeft(spacing);
    openFolderButton.setBounds(actionRow.removeFromLeft(100));
    actionRow.removeFromLeft(spacing);
    deleteButton.setBounds(actionRow.removeFromLeft(70));
    closeButton.setBounds(actionRow.removeFromRight(70));
}

void UnifiedMasteringDashboard::setAudioEngine(AudioEngine* engine)
{
    audioEngine = engine;
    if (audioEngine)
    {
        sampleRate = audioEngine->getSampleRate();

        // Connect audio playback to the main device manager
        audioSourcePlayer.setSource(this);
        audioEngine->getDeviceManager().addAudioCallback(&audioSourcePlayer);
    }
}

void UnifiedMasteringDashboard::setExportService(SmartExportService* service)
{
    exportService = service;
}

void UnifiedMasteringDashboard::setPluginScanner(PluginScanner* scanner)
{
    pluginScanner = scanner;
}

void UnifiedMasteringDashboard::refreshLibrary()
{
    scanExportsFolder();
    layoutExportItems();
    libraryStatusLabel.setText(juce::String(exportItems.size()) + " exports", juce::dontSendNotification);
}

void UnifiedMasteringDashboard::scanExportsFolder()
{
    exportItems.clear();

    if (!exportsBaseFolder.exists())
    {
        exportsBaseFolder.createDirectory();
        return;
    }

    juce::Array<juce::File> items;

    // Subdirectories (Smart Export folders)
    for (const auto& entry : juce::RangedDirectoryIterator(exportsBaseFolder, false, "*", juce::File::findDirectories))
        items.add(entry.getFile());

    // Loose audio files
    for (const auto& entry : juce::RangedDirectoryIterator(exportsBaseFolder, false, "*.wav", juce::File::findFiles))
        items.add(entry.getFile());
    for (const auto& entry : juce::RangedDirectoryIterator(exportsBaseFolder, false, "*.aiff", juce::File::findFiles))
        items.add(entry.getFile());

    // Sort newest first
    struct FileComparator {
        int compareElements(const juce::File& a, const juce::File& b) const {
            auto timeA = a.getLastModificationTime();
            auto timeB = b.getLastModificationTime();
            if (timeA > timeB) return -1;
            if (timeA < timeB) return 1;
            return 0;
        }
    };
    FileComparator comparator;
    items.sort(comparator);

    for (const auto& item : items)
    {
        auto* listItem = new ExportListItem();
        listItem->loadFromFile(item);

        if (listItem->isValid())
        {
            listItem->onItemClicked = [this](const juce::File& f) {
                selectExport(f);
            };
            exportItems.add(listItem);
            libraryContainer.addAndMakeVisible(listItem);
        }
        else
        {
            delete listItem;
        }
    }
}

void UnifiedMasteringDashboard::layoutExportItems()
{
    int itemHeight = 70;
    int spacing = 8;
    int totalHeight = 0;

    int viewportWidth = libraryViewport.getWidth() - libraryViewport.getScrollBarThickness() - 4;
    if (viewportWidth <= 0) viewportWidth = 280;

    for (int i = 0; i < exportItems.size(); ++i)
    {
        auto* item = exportItems[i];
        item->setBounds(0, totalHeight, viewportWidth, itemHeight);
        totalHeight += itemHeight + spacing;
    }

    libraryContainer.setSize(viewportWidth, juce::jmax(totalHeight, libraryViewport.getHeight()));
}

void UnifiedMasteringDashboard::selectExport(const juce::File& audioFile)
{
    // Deselect all
    for (auto* item : exportItems)
        item->setSelected(false);

    // Select clicked
    for (auto* item : exportItems)
    {
        if (item->getFile() == audioFile)
        {
            item->setSelected(true);
            break;
        }
    }

    // Load audio file
    loadAudioFile(audioFile);

    // Load metadata from folder
    juce::File folder = audioFile.getParentDirectory();
    juce::File metadataFile = folder.getChildFile("metadata.json");

    titleEditor.clear();
    descriptionEditor.clear();
    tagsEditor.clear();
    coverArtView.setImage(juce::Image());
    currentMetadata = ExportMetadata();

    if (metadataFile.existsAsFile())
    {
        juce::var json = juce::JSON::parse(metadataFile);
        if (json.isObject())
        {
            titleEditor.setText(json["title"].toString(), false);
            descriptionEditor.setText(json["description"].toString(), false);

            juce::String tagsStr;
            auto tagsArray = json["tags"];
            if (tagsArray.isArray())
            {
                for (int i = 0; i < tagsArray.size(); ++i)
                {
                    if (i > 0) tagsStr += " ";
                    tagsStr += "#" + tagsArray[i].toString();
                }
            }
            tagsEditor.setText(tagsStr, false);
        }
    }

    // Load cover art
    juce::File coverFile = folder.getChildFile("cover.png");
    if (!coverFile.existsAsFile())
        coverFile = folder.getChildFile("cover.jpg");
    if (coverFile.existsAsFile())
        coverArtView.setImage(juce::ImageFileFormat::loadFrom(coverFile));

    // If no title loaded, use filename
    if (titleEditor.getText().isEmpty())
        titleEditor.setText(audioFile.getFileNameWithoutExtension(), false);

    repaint();
}

void UnifiedMasteringDashboard::loadAudioFile(const juce::File& file)
{
    if (!file.existsAsFile())
        return;

    originalAudioFile = file;
    originalWaveform.setAudioFile(file);
    originalWaveform.setPlayheadPosition(0.0);
    masteredWaveform.clear();
    masteredWaveform.setPlayheadPosition(0.0);
    masteredAudioFile = juce::File();

    // Get duration for time display
    juce::AudioFormatManager tempFormatManager;
    tempFormatManager.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(tempFormatManager.createReaderFor(file));
    if (reader)
    {
        double duration = reader->lengthInSamples / reader->sampleRate;
        originalWaveform.setDuration(duration);
        masteredWaveform.setDuration(duration);
    }

    int64_t sizeBytes = file.getSize();
    juce::String sizeStr;
    if (sizeBytes > 1024 * 1024)
        sizeStr = juce::String(sizeBytes / (1024.0 * 1024.0), 1) + " MB";
    else
        sizeStr = juce::String(sizeBytes / 1024.0, 1) + " KB";

    statusLabel.setText("// LOADED: " + file.getFileName() + " (" + sizeStr + ")", juce::dontSendNotification);
    repaint();
}

void UnifiedMasteringDashboard::browseAudioFile()
{
    auto fileChooser = std::make_shared<juce::FileChooser>(
        "Select Audio File",
        exportsBaseFolder,
        "*.wav;*.aiff;*.mp3;*.flac"
    );

    fileChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [this, fileChooser](const juce::FileChooser& fc)
        {
            auto file = fc.getResult();
            if (file.existsAsFile())
                selectExport(file);
        });
}

void UnifiedMasteringDashboard::loadOzone11()
{
    if (ozoneLoading)
    {
        statusLabel.setText("// OZONE ALREADY LOADING...", juce::dontSendNotification);
        return;
    }

    // If already loaded, just show/hide window
    if (ozoneInstance && ozoneWindow)
    {
        ozoneWindow->setVisible(!ozoneWindow->isVisible());
        if (ozoneWindow->isVisible())
            ozoneWindow->toFront(true);
        return;
    }

    ozoneLoading = true;
    statusLabel.setText("// SCANNING OZONE 11...", juce::dontSendNotification);
    loadOzoneButton.setEnabled(false);
    repaint();

    juce::File ozoneFile("/Library/Audio/Plug-Ins/VST3/Ozone 11.vst3");

    if (!ozoneFile.exists())
    {
        ozoneLoading = false;
        loadOzoneButton.setEnabled(true);
        statusLabel.setText("// ERROR: Ozone 11 not found", juce::dontSendNotification);
        return;
    }

    juce::VST3PluginFormat vst3Format;
    juce::OwnedArray<juce::PluginDescription> descriptions;
    vst3Format.findAllTypesForFile(descriptions, ozoneFile.getFullPathName());

    if (descriptions.isEmpty())
    {
        ozoneLoading = false;
        loadOzoneButton.setEnabled(true);
        statusLabel.setText("// ERROR: Could not scan Ozone 11", juce::dontSendNotification);
        return;
    }

    juce::PluginDescription* ozoneDesc = nullptr;
    juce::PluginDescription* ozoneAdvanced = nullptr;

    // Debug: list all found plugin names
    for (auto* desc : descriptions)
    {
        DBG("Found Ozone variant: " + desc->name);

        if (desc->name.containsIgnoreCase("Sidechain"))
            continue;

        // Prefer Advanced version
        if (desc->name.containsIgnoreCase("Advanced"))
        {
            ozoneAdvanced = desc;
        }
        else if (desc->name.containsIgnoreCase("Ozone 11"))
        {
            ozoneDesc = desc;
        }
    }

    // Use Advanced if found, otherwise standard
    if (ozoneAdvanced != nullptr)
        ozoneDesc = ozoneAdvanced;
    else if (ozoneDesc == nullptr && descriptions.size() > 0)
        ozoneDesc = descriptions[0];

    if (ozoneDesc == nullptr)
    {
        ozoneLoading = false;
        loadOzoneButton.setEnabled(true);
        statusLabel.setText("// ERROR: Ozone 11 plugin not found", juce::dontSendNotification);
        return;
    }

    statusLabel.setText("// LOADING " + ozoneDesc->name.toUpperCase() + "...", juce::dontSendNotification);
    DBG("Loading: " + ozoneDesc->name);
    createOzoneInstance(*ozoneDesc);
}

void UnifiedMasteringDashboard::createOzoneInstance(const juce::PluginDescription& desc)
{
    // Disable processing while loading new instance
    ozoneProcessingEnabled.store(false, std::memory_order_release);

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

            // Lock while swapping the instance
            {
                const juce::SpinLock::ScopedLockType lock(ozoneLock);
                ozoneInstance = std::move(plugin);
                ozoneInstance->prepareToPlay(sampleRate, 512);
            }

            auto* editor = ozoneInstance->createEditorIfNeeded();
            if (editor)
            {
                ozoneWindow = std::make_unique<OzonePluginWindow>(
                    "OZONE 11 // MASTERING",
                    UnifiedColors::darkBg
                );

                ozoneWindow->setContentOwned(editor, true);
                ozoneWindow->centreWithSize(editor->getWidth(), editor->getHeight());
                ozoneWindow->setVisible(true);
            }

            // Re-enable processing now that Ozone is ready
            ozoneProcessingEnabled.store(true, std::memory_order_release);

            statusLabel.setText("// OZONE 11 LOADED", juce::dontSendNotification);
            loadOzoneButton.setButtonText("SHOW OZONE");
            repaint();

            // AUTO MASTER: Start mastering if triggered by AUTO MASTER button
            if (autoMasterAfterOzoneLoad)
            {
                autoMasterAfterOzoneLoad = false;
                startMastering();
            }
        }
    );
}

void UnifiedMasteringDashboard::unloadOzone11()
{
    // Disable processing and lock before unloading
    ozoneProcessingEnabled.store(false, std::memory_order_release);
    {
        const juce::SpinLock::ScopedLockType lock(ozoneLock);
        ozoneWindow.reset();
        ozoneInstance.reset();
    }
    loadOzoneButton.setButtonText("LOAD OZONE 11");
    statusLabel.setText("// OZONE 11 UNLOADED", juce::dontSendNotification);
    repaint();
}

void UnifiedMasteringDashboard::playAudio()
{
    if (!transportSource)
    {
        statusLabel.setText("// ERROR: Transport not initialized", juce::dontSendNotification);
        return;
    }

    juce::File fileToPlay = originalAudioFile;

    if (!fileToPlay.existsAsFile())
    {
        statusLabel.setText("// NO AUDIO FILE TO PLAY", juce::dontSendNotification);
        return;
    }

    // CRITICAL: Stop audio callback first to prevent race condition
    audioSourcePlayer.setSource(nullptr);

    // Stop any existing playback
    if (transportSource->isPlaying())
        transportSource->stop();

    // Release transport source properly
    transportSource->releaseResources();
    transportSource->setSource(nullptr);
    readerSource.reset();

    // Load the audio file
    auto* reader = playbackFormatManager.createReaderFor(fileToPlay);
    if (reader == nullptr)
    {
        statusLabel.setText("// ERROR: Cannot read audio file", juce::dontSendNotification);
        return;
    }

    // Create new reader source and set it
    readerSource = std::make_unique<juce::AudioFormatReaderSource>(reader, true);
    transportSource->setSource(readerSource.get(), 0, nullptr, reader->sampleRate, 2);

    // Reconnect to audio device
    audioSourcePlayer.setSource(this);

    // Prepare Ozone if loaded
    if (ozoneInstance)
    {
        ozoneInstance->prepareToPlay(reader->sampleRate, 512);
    }

    // Start playback
    transportSource->setPosition(0.0);
    transportSource->start();
    isPlaybackActive = true;

    juce::String ozoneStatus = ozoneInstance ? " (through Ozone 11)" : " (no Ozone)";
    statusLabel.setText("// PLAYING: " + fileToPlay.getFileName() + ozoneStatus, juce::dontSendNotification);

    playButton.setButtonText("PAUSE");
    repaint();
}

void UnifiedMasteringDashboard::stopAudio()
{
    // Disconnect from audio device first
    audioSourcePlayer.setSource(nullptr);

    if (transportSource)
    {
        transportSource->stop();
        transportSource->setPosition(0.0);
    }
    isPlaybackActive = false;

    // Reconnect for next play
    audioSourcePlayer.setSource(this);

    playButton.setButtonText("PLAY");
    statusLabel.setText("// PLAYBACK STOPPED", juce::dontSendNotification);
    repaint();
}

bool UnifiedMasteringDashboard::isPlaying() const
{
    return transportSource && transportSource->isPlaying();
}

//==============================================================================
// AudioSource Interface
//==============================================================================

void UnifiedMasteringDashboard::prepareToPlay(int samplesPerBlockExpected, double newSampleRate)
{
    playbackBlockSize = samplesPerBlockExpected;
    playbackSampleRate = newSampleRate;

    if (transportSource)
        transportSource->prepareToPlay(samplesPerBlockExpected, newSampleRate);

    if (ozoneInstance)
        ozoneInstance->prepareToPlay(newSampleRate, samplesPerBlockExpected);
}

void UnifiedMasteringDashboard::releaseResources()
{
    if (transportSource)
        transportSource->releaseResources();

    if (ozoneInstance)
        ozoneInstance->releaseResources();
}

void UnifiedMasteringDashboard::getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill)
{
    if (!transportSource || !transportSource->isPlaying())
    {
        bufferToFill.clearActiveBufferRegion();
        return;
    }

    // Get audio from transport (file reader)
    transportSource->getNextAudioBlock(bufferToFill);

    // Process through Ozone if toggle is ON
    // User can disable this if they experience issues while adjusting parameters
    if (ozoneProcessingEnabled.load(std::memory_order_acquire) &&
        ozoneInstance && bufferToFill.buffer)
    {
        const juce::SpinLock::ScopedTryLockType tryLock(ozoneLock);
        if (tryLock.isLocked() && ozoneInstance)
        {
            juce::AudioBuffer<float> processBuffer(bufferToFill.buffer->getArrayOfWritePointers(),
                                                    bufferToFill.buffer->getNumChannels(),
                                                    bufferToFill.startSample,
                                                    bufferToFill.numSamples);
            ozoneInstance->processBlock(processBuffer, emptyMidiBuffer);
        }
    }

    // Apply volume control
    float volume = playbackVolume.load(std::memory_order_relaxed);
    if (bufferToFill.buffer && volume < 1.0f)
    {
        bufferToFill.buffer->applyGain(bufferToFill.startSample, bufferToFill.numSamples, volume);
    }
}

void UnifiedMasteringDashboard::startMastering()
{
    if (!originalAudioFile.existsAsFile())
    {
        statusLabel.setText("// ERROR: No audio file loaded", juce::dontSendNotification);
        return;
    }

    if (!isOzoneLoaded())
    {
        statusLabel.setText("// ERROR: Load Ozone 11 first", juce::dontSendNotification);
        return;
    }

    masteringInProgress = true;
    progressValue = 0.0;
    statusLabel.setText("// MASTERING IN PROGRESS...", juce::dontSendNotification);

    std::thread([this]() {
        processAudioThroughOzone();
    }).detach();
}

void UnifiedMasteringDashboard::processAudioThroughOzone()
{
    juce::AudioFormatManager formatManager;
    formatManager.registerBasicFormats();

    std::unique_ptr<juce::AudioFormatReader> reader(
        formatManager.createReaderFor(originalAudioFile)
    );

    if (reader == nullptr)
    {
        juce::MessageManager::callAsync([this]() {
            masteringInProgress = false;
            statusLabel.setText("// ERROR: Could not read audio", juce::dontSendNotification);
        });
        return;
    }

    int numSamples = static_cast<int>(reader->lengthInSamples);
    int numChannels = static_cast<int>(reader->numChannels);

    originalBuffer.setSize(numChannels, numSamples);
    reader->read(&originalBuffer, 0, numSamples, 0, true, true);

    masteredBuffer.setSize(numChannels, numSamples);
    masteredBuffer.copyFrom(0, 0, originalBuffer, 0, 0, numSamples);
    if (numChannels > 1)
        masteredBuffer.copyFrom(1, 0, originalBuffer, 1, 0, numSamples);

    int blockSize = 512;
    juce::MidiBuffer midiBuffer;

    for (int pos = 0; pos < numSamples; pos += blockSize)
    {
        int thisBlock = juce::jmin(blockSize, numSamples - pos);
        juce::AudioBuffer<float> block(masteredBuffer.getArrayOfWritePointers(),
                                        numChannels, pos, thisBlock);

        if (ozoneInstance)
            ozoneInstance->processBlock(block, midiBuffer);

        juce::MessageManager::callAsync([this, pos, numSamples]() {
            progressValue = static_cast<double>(pos) / static_cast<double>(numSamples);
        });
    }

    // Save mastered file in the SAME folder as original (not in base exports folder)
    juce::File targetFolder = originalAudioFile.getParentDirectory();
    juce::String originalName = originalAudioFile.getFileNameWithoutExtension();
    juce::String fileName;

    if (currentMetadata.title.isNotEmpty())
    {
        // Use AI title - sanitize for filesystem
        juce::String safeTitle = currentMetadata.title
            .replaceCharacters(" /\\:*?\"<>|", "__________")
            .substring(0, 50);
        fileName = safeTitle + "_Mastered.wav";
    }
    else
    {
        // Use original filename + _Mastered
        fileName = originalName + "_Mastered.wav";
    }

    masteredAudioFile = targetFolder.getChildFile(fileName);

    std::unique_ptr<juce::FileOutputStream> outputStream(masteredAudioFile.createOutputStream());

    if (outputStream)
    {
        juce::WavAudioFormat wavFormat;
        // Use original file's sample rate, and 32-bit float for max quality
        std::unique_ptr<juce::AudioFormatWriter> writer(
            wavFormat.createWriterFor(outputStream.release(),
                                      reader->sampleRate,  // Use original sample rate (could be 96kHz)
                                      numChannels,
                                      32,                  // 32-bit float (was 24-bit - quality loss!)
                                      {}, 0)
        );

        if (writer)
            writer->writeFromAudioSampleBuffer(masteredBuffer, 0, numSamples);
    }

    juce::MessageManager::callAsync([this]() {
        masteringInProgress = false;
        progressValue = 1.0;
        masteredWaveform.setAudioFile(masteredAudioFile);
        statusLabel.setText("// MASTERING COMPLETE!", juce::dontSendNotification);
        refreshLibrary();  // Refresh list to show new file
        repaint();
    });
}

void UnifiedMasteringDashboard::stopMastering()
{
    masteringInProgress = false;
    statusLabel.setText("// MASTERING STOPPED", juce::dontSendNotification);
}

void UnifiedMasteringDashboard::exportMasterized()
{
    // AUTO MASTER: Load Ozone if needed, then master automatically
    if (!originalAudioFile.existsAsFile())
    {
        statusLabel.setText("// ERROR: No audio file selected", juce::dontSendNotification);
        return;
    }

    if (isOzoneLoaded())
    {
        // Ozone already loaded - start mastering directly
        startMastering();
    }
    else
    {
        // Need to load Ozone first, then auto-start mastering
        autoMasterAfterOzoneLoad = true;
        statusLabel.setText("// AUTO MASTER: Loading Ozone 11...", juce::dontSendNotification);
        loadOzone11();
    }
}

void UnifiedMasteringDashboard::generateAIMetadata()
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

    juce::File audioFile = masteredAudioFile.existsAsFile() ? masteredAudioFile : originalAudioFile;

    if (!audioFile.existsAsFile())
    {
        statusLabel.setText("// ERROR: No audio file to analyze", juce::dontSendNotification);
        return;
    }

    titleEditor.clear();
    descriptionEditor.clear();
    tagsEditor.clear();
    coverArtView.setImage(juce::Image());
    currentMetadata = ExportMetadata();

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
    double durationSeconds = 180.0;

    exportService->collectTrackContext(instruments, tempo, durationSeconds);
    exportService->setAudioFile(audioFile);

    generationInProgress = true;
    progressValue = 0.0;
    statusLabel.setText("// GENERATING AI METADATA...", juce::dontSendNotification);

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

void UnifiedMasteringDashboard::displayMetadata(const ExportMetadata& metadata)
{
    currentMetadata = metadata;
    updateFromMetadata();
    progressValue = 1.0;
    statusLabel.setText("// AI GENERATION COMPLETE", juce::dontSendNotification);
    repaint();
}

void UnifiedMasteringDashboard::updateFromMetadata()
{
    titleEditor.setText(currentMetadata.title, false);
    descriptionEditor.setText(currentMetadata.description, false);

    juce::String tagsText;
    for (int i = 0; i < currentMetadata.tags.size(); ++i)
    {
        if (i > 0) tagsText += " ";
        tagsText += "#" + currentMetadata.tags[i];
    }
    tagsEditor.setText(tagsText, false);

    if (currentMetadata.coverArt.isValid())
        coverArtView.setImage(currentMetadata.coverArt);

    repaint();
}

void UnifiedMasteringDashboard::timerCallback()
{
    animationPhase += 0.05f;
    if (animationPhase > juce::MathConstants<float>::twoPi)
        animationPhase -= juce::MathConstants<float>::twoPi;

    // Update playhead position during playback
    if (transportSource && transportSource->isPlaying())
    {
        double length = transportSource->getLengthInSeconds();
        if (length > 0)
        {
            double pos = transportSource->getCurrentPosition() / length;
            originalWaveform.setPlayheadPosition(pos);
            masteredWaveform.setPlayheadPosition(pos);
        }
    }

    if (exportService && exportService->isGenerating())
    {
        juce::String status = exportService->getProgressStatus();
        statusLabel.setText("// " + status.toUpperCase(), juce::dontSendNotification);
        progressValue = std::fmod(progressValue + 0.015, 1.0);
    }
    else if (generationInProgress)
    {
        progressValue = std::fmod(progressValue + 0.01, 1.0);
    }

    repaint();
}

void UnifiedMasteringDashboard::openExportFolder()
{
    if (exportsBaseFolder.exists())
        exportsBaseFolder.revealToUser();
}

void UnifiedMasteringDashboard::deleteSelectedExport()
{
    if (!originalAudioFile.existsAsFile())
    {
        statusLabel.setText("// NO FILE SELECTED", juce::dontSendNotification);
        return;
    }

    // Stop playback if playing this file
    stopAudio();

    juce::File parentFolder = originalAudioFile.getParentDirectory();
    juce::String deletedName;
    bool success = false;

    // If file is in a subfolder (not directly in exports base), delete the whole folder
    if (parentFolder != exportsBaseFolder && parentFolder.exists())
    {
        deletedName = parentFolder.getFileName();
        success = parentFolder.deleteRecursively();
        DBG("Deleting folder: " + parentFolder.getFullPathName());
    }
    else
    {
        // File is directly in exports folder - just delete the file
        deletedName = originalAudioFile.getFileName();
        success = originalAudioFile.deleteFile();
        DBG("Deleting file: " + originalAudioFile.getFullPathName());
    }

    if (success)
    {
        statusLabel.setText("// DELETED: " + deletedName, juce::dontSendNotification);

        // Clear current selection
        originalAudioFile = juce::File();
        masteredAudioFile = juce::File();
        originalWaveform.clear();
        masteredWaveform.clear();
        titleEditor.clear();
        descriptionEditor.clear();
        tagsEditor.clear();
        coverArtView.setImage(juce::Image());
        currentMetadata = ExportMetadata();

        // Refresh the list
        refreshLibrary();
    }
    else
    {
        statusLabel.setText("// ERROR: Could not delete", juce::dontSendNotification);
    }
}

void UnifiedMasteringDashboard::copyTitle()
{
    juce::SystemClipboard::copyTextToClipboard(titleEditor.getText());
    statusLabel.setText("// TITLE COPIED", juce::dontSendNotification);
}

void UnifiedMasteringDashboard::copyDescription()
{
    juce::SystemClipboard::copyTextToClipboard(descriptionEditor.getText());
    statusLabel.setText("// DESCRIPTION COPIED", juce::dontSendNotification);
}

void UnifiedMasteringDashboard::copyTags()
{
    juce::SystemClipboard::copyTextToClipboard(tagsEditor.getText());
    statusLabel.setText("// TAGS COPIED", juce::dontSendNotification);
}

//==============================================================================
// UnifiedMasteringWindow
//==============================================================================

UnifiedMasteringWindow::UnifiedMasteringWindow()
    : DocumentWindow("MASTERING & EXPORTS DASHBOARD",
                     UnifiedColors::darkBg,
                     DocumentWindow::closeButton)
{
    setContentNonOwned(&dashboard, true);
    setSize(1600, 1050);  // Even larger for better visuals
    setResizable(true, true);
    setResizeLimits(1400, 900, 2560, 1600);
    centreWithSize(getWidth(), getHeight());
    setVisible(true);
    setAlwaysOnTop(true);
    setUsingNativeTitleBar(false);
}

UnifiedMasteringWindow::~UnifiedMasteringWindow()
{
}

void UnifiedMasteringWindow::closeButtonPressed()
{
    setVisible(false);
}

} // namespace FastDAW
