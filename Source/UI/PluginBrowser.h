#pragma once

#include <JuceHeader.h>
#include "Theme.h"
#include "../AudioEngine/PluginScanner.h" // S1: Real scanner

namespace FastDAW
{
    /**
     * PluginBrowser - Floating window for plugin selection
     *
     * Sprint 5:
     * - DocumentWindow (floating, independent)
     * - Search box with real-time filtering
     * - ListBox showing available plugins
     * - Double-click plugin to assign to FX slot
     * - Rescan button
     *
     * Size: 300x500px (default, resizable)
     */
    class PluginBrowser : public juce::DocumentWindow
    {
    public:
        PluginBrowser();
        ~PluginBrowser() override;

        // DocumentWindow overrides
        void closeButtonPressed() override;

        // Plugin list management
        void setAvailablePlugins(const juce::StringArray& plugins);
        void refreshPluginList();
        
        // S1: Populate from real backend scanner
        void populateFromScanner(PluginScanner& scanner);

        // Selection
        juce::String getSelectedPlugin() const;

        // Callbacks
        std::function<void(const juce::String& pluginName)> onPluginSelected;
        std::function<void(const juce::String& pluginName)> onPluginDoubleClicked;
        std::function<void()> onScanRequested;

    private:
        /**
         * BrowserContent - Content component inside the window
         */
        class BrowserContent : public juce::Component, private juce::TextEditor::Listener
        {
        public:
            BrowserContent(PluginBrowser* owner);

            void paint(juce::Graphics& g) override;
            void resized() override;

            // Plugin list management
            void setPlugins(const juce::StringArray& plugins);
            juce::String getSelectedPlugin() const;

            // Search
            void filterPlugins(const juce::String& searchTerm);

            // Callbacks
            std::function<void(const juce::String& pluginName)> onPluginSelected;
            std::function<void(const juce::String& pluginName)> onPluginDoubleClicked;
            std::function<void()> onRescanRequested;

        private:
            PluginBrowser* owner;

            juce::TextEditor searchBox;
            juce::ListBox pluginList;
            juce::TextButton rescanButton;

            juce::StringArray allPlugins;
            juce::StringArray filteredPlugins;

            // TextEditor::Listener
            void textEditorTextChanged(juce::TextEditor& editor) override;

            /**
             * PluginListModel - Custom ListBoxModel for plugin display
             */
            class PluginListModel : public juce::ListBoxModel
            {
            public:
                PluginListModel(BrowserContent* owner);

                void setPlugins(const juce::StringArray& plugins);

                // ListBoxModel overrides
                int getNumRows() override;
                void paintListBoxItem(int rowNumber, juce::Graphics& g,
                                     int width, int height, bool rowIsSelected) override;
                void listBoxItemDoubleClicked(int row, const juce::MouseEvent& e) override;
                void selectedRowsChanged(int lastRowSelected) override;

            private:
                BrowserContent* owner;
                juce::StringArray plugins;
            };

            std::unique_ptr<PluginListModel> listModel;
        };

        std::unique_ptr<BrowserContent> browserContent;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PluginBrowser)
    };
}
