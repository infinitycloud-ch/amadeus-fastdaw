#include "PluginBrowser.h"

namespace FastDAW
{
    // ========== PluginListModel Implementation ==========

    PluginBrowser::BrowserContent::PluginListModel::PluginListModel(BrowserContent* contentOwner)
        : owner(contentOwner)
    {
    }

    void PluginBrowser::BrowserContent::PluginListModel::setPlugins(const juce::StringArray& pluginList)
    {
        plugins = pluginList;
    }

    int PluginBrowser::BrowserContent::PluginListModel::getNumRows()
    {
        return plugins.size();
    }

    void PluginBrowser::BrowserContent::PluginListModel::paintListBoxItem(int rowNumber, juce::Graphics& g,
                                                                           int width, int height, bool rowIsSelected)
    {
        if (rowNumber < 0 || rowNumber >= plugins.size())
            return;

        // Background
        if (rowIsSelected)
            g.fillAll(Theme::getAccentPrimary().withAlpha(0.3f));
        else
            g.fillAll(Theme::getBackgroundMedium());

        // Plugin name
        g.setColour(Theme::getTextColor());
        g.setFont(juce::FontOptions(Theme::fontSizeMedium));

        auto textBounds = juce::Rectangle<int>(0, 0, width, height).reduced(8, 2);
        g.drawText(plugins[rowNumber], textBounds, juce::Justification::centredLeft, true);

        // Type badge (VST3/AU) - placeholder
        g.setColour(Theme::getTextColorDim());
        g.setFont(juce::FontOptions(Theme::fontSizeSmall));
        auto badgeBounds = juce::Rectangle<int>(width - 50, 0, 45, height);
        g.drawText("[VST]", badgeBounds, juce::Justification::centredRight, false);
    }

    void PluginBrowser::BrowserContent::PluginListModel::listBoxItemDoubleClicked(int row, const juce::MouseEvent&)
    {
        if (row >= 0 && row < plugins.size())
        {
            if (owner && owner->onPluginDoubleClicked)
                owner->onPluginDoubleClicked(plugins[row]);
        }
    }

    void PluginBrowser::BrowserContent::PluginListModel::selectedRowsChanged(int lastRowSelected)
    {
        if (lastRowSelected >= 0 && lastRowSelected < plugins.size())
        {
            if (owner && owner->onPluginSelected)
                owner->onPluginSelected(plugins[lastRowSelected]);
        }
    }

    // ========== BrowserContent Implementation ==========

    PluginBrowser::BrowserContent::BrowserContent(PluginBrowser* browserOwner)
        : owner(browserOwner)
    {
        // Search box
        searchBox.setTextToShowWhenEmpty("Search plugins...", Theme::getTextColorDim());
        searchBox.setFont(juce::FontOptions(Theme::fontSizeMedium));
        searchBox.setColour(juce::TextEditor::backgroundColourId, Theme::getBackgroundMedium());
        searchBox.setColour(juce::TextEditor::textColourId, Theme::getTextColor());
        searchBox.setColour(juce::TextEditor::outlineColourId, Theme::getBorderColor());
        searchBox.addListener(this);
        addAndMakeVisible(searchBox);

        // Plugin list
        listModel = std::make_unique<PluginListModel>(this);
        pluginList.setModel(listModel.get());
        pluginList.setColour(juce::ListBox::backgroundColourId, Theme::getBackgroundDark());
        pluginList.setRowHeight(24);
        addAndMakeVisible(pluginList);

        // Rescan button
        rescanButton.setButtonText("Rescan Plugins");
        rescanButton.setColour(juce::TextButton::buttonColourId, Theme::getBackgroundMedium());
        rescanButton.setColour(juce::TextButton::textColourOffId, Theme::getTextColor());
        rescanButton.onClick = [this]() {
            if (onRescanRequested)
                onRescanRequested();
        };
        addAndMakeVisible(rescanButton);

        setSize(300, 500);
    }

    void PluginBrowser::BrowserContent::paint(juce::Graphics& g)
    {
        g.fillAll(Theme::getBackgroundDark());
    }

    void PluginBrowser::BrowserContent::resized()
    {
        auto bounds = getLocalBounds().reduced(10);

        // Search box at top
        searchBox.setBounds(bounds.removeFromTop(30));

        bounds.removeFromTop(10);  // Spacing

        // Rescan button at bottom
        rescanButton.setBounds(bounds.removeFromBottom(30));

        bounds.removeFromBottom(10);  // Spacing

        // Plugin list takes remaining space
        pluginList.setBounds(bounds);
    }

    void PluginBrowser::BrowserContent::setPlugins(const juce::StringArray& plugins)
    {
        allPlugins = plugins;
        filteredPlugins = allPlugins;
        listModel->setPlugins(filteredPlugins);
        pluginList.updateContent();
    }

    juce::String PluginBrowser::BrowserContent::getSelectedPlugin() const
    {
        int selectedRow = pluginList.getSelectedRow();
        if (selectedRow >= 0 && selectedRow < filteredPlugins.size())
            return filteredPlugins[selectedRow];
        return juce::String();
    }

    void PluginBrowser::BrowserContent::filterPlugins(const juce::String& searchTerm)
    {
        if (searchTerm.isEmpty())
        {
            filteredPlugins = allPlugins;
        }
        else
        {
            filteredPlugins.clear();
            for (const auto& plugin : allPlugins)
            {
                if (plugin.containsIgnoreCase(searchTerm))
                    filteredPlugins.add(plugin);
            }
        }

        listModel->setPlugins(filteredPlugins);
        pluginList.updateContent();
        pluginList.repaint();
    }

    void PluginBrowser::BrowserContent::textEditorTextChanged(juce::TextEditor& editor)
    {
        if (&editor == &searchBox)
        {
            filterPlugins(searchBox.getText());
        }
    }

    // ========== PluginBrowser Implementation ==========

    PluginBrowser::PluginBrowser()
        : DocumentWindow("Plugin Browser",
                        Theme::getBackgroundDark(),
                        DocumentWindow::closeButton | DocumentWindow::minimiseButton)
    {
        // Create browser content
        browserContent = std::make_unique<BrowserContent>(this);

        // Forward callbacks
        browserContent->onPluginSelected = [this](const juce::String& pluginName) {
            if (onPluginSelected)
                onPluginSelected(pluginName);
        };

        browserContent->onPluginDoubleClicked = [this](const juce::String& pluginName) {
            if (onPluginDoubleClicked)
                onPluginDoubleClicked(pluginName);
        };

        browserContent->onRescanRequested = [this]() {
            if (onScanRequested)
                onScanRequested();
        };

        setContentOwned(browserContent.get(), false);  // false = we manage lifetime

        

                // Window settings

                setResizable(true, false);

                setUsingNativeTitleBar(true);

                centreWithSize(300, 500);

        

                setVisible(true);

        

                DBG("PluginBrowser opened");

            }

    PluginBrowser::~PluginBrowser()
    {
        DBG("PluginBrowser closed");
    }

    void PluginBrowser::closeButtonPressed()
    {
        setVisible(false);
    }

    void PluginBrowser::setAvailablePlugins(const juce::StringArray& plugins)
    {
        if (browserContent)
        {
            browserContent->setPlugins(plugins);
            DBG("PluginBrowser: Loaded " + juce::String(plugins.size()) + " plugins");
        }
    }

    void PluginBrowser::refreshPluginList()
    {
        // Manual refresh trigger
    }

    void PluginBrowser::populateFromScanner(PluginScanner& scanner)
    {
        const auto& knownList = scanner.getKnownPlugins();
        juce::StringArray names;

        // Use getTypes() to iterate (modern JUCE)
        for (const auto& desc : knownList.getTypes())
        {
            names.add(desc.name);
        }
        
        names.sort(true);
        setAvailablePlugins(names);
    }
}
