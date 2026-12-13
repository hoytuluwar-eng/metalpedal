#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include "PluginProcessor.h"
#include "MetalLookAndFeel.h"

namespace deepamp::ui
{
//==============================================================================
// Eine Zelle im Raster: Beschriftung oben, Bedienelement darunter.
class Cell : public juce::Component
{
public:
    Cell (const juce::String& text, Tier t, Section s, int cellSpan = 1)
        : tier (t), section (s), span (cellSpan)
    {
        title.setText (text.toUpperCase(), juce::dontSendNotification);
        title.setFont (juce::Font (juce::FontOptions (15.0f)));
        title.setJustificationType (juce::Justification::centred);
        title.setInterceptsMouseClicks (false, false);
        addAndMakeVisible (title);
    }

    Tier tier;
    Section section;
    int span;

protected:
    juce::Label title;
};

//==============================================================================
class KnobCell : public Cell
{
public:
    KnobCell (juce::AudioProcessorValueTreeState& apvts, const FloatParam& p)
        : Cell (p.name, p.tier, p.section)
    {
        slider.setSliderStyle (juce::Slider::RotaryVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 90, 20);
        slider.setTooltip (p.tip);
        slider.setMouseDragSensitivity (180);
        addAndMakeVisible (slider);
        attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, p.id, slider);
    }

    void resized() override
    {
        auto r = getLocalBounds();
        title.setBounds (r.removeFromTop (22));
        slider.setBounds (r);
    }

private:
    juce::Slider slider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

//==============================================================================
class ToggleCell : public Cell
{
public:
    ToggleCell (juce::AudioProcessorValueTreeState& apvts, const char* paramId, const juce::String& name,
                Tier t, Section s, const juce::String& tip)
        : Cell (name, t, s)
    {
        button.setTooltip (tip);
        addAndMakeVisible (button);
        attachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, paramId, button);
    }

    void resized() override
    {
        auto r = getLocalBounds();
        title.setBounds (r.removeFromTop (22));
        button.setBounds (r.withSizeKeepingCentre (juce::jmin (r.getWidth() - 12, 78), 40));
    }

private:
    juce::ToggleButton button;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachment;
};

//==============================================================================
class ChannelCell : public Cell
{
public:
    ChannelCell (juce::AudioProcessorValueTreeState& apvts)
        : Cell ("Channel", Tier::easy, Section::preamp)
    {
        box.addItemList (juce::StringArray { "Clean", "Lead" }, 1);
        box.setTooltip ("Clean = low-gain, clear tone. Lead = high-gain metal channel.");
        addAndMakeVisible (box);
        attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, ids::channel, box);
    }

    void resized() override
    {
        auto r = getLocalBounds();
        title.setBounds (r.removeFromTop (22));
        box.setBounds (r.withSizeKeepingCentre (r.getWidth() - 10, 36));
    }

private:
    juce::ComboBox box;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attachment;
};

//==============================================================================
class IRCell : public Cell
{
public:
    IRCell (DeepAmpAudioProcessor& p)
        : Cell ("Impulse Response", Tier::pro, Section::cab, 2), processor (p)
    {
        loadButton.setButtonText ("LOAD IR");
        clearButton.setButtonText ("CLEAR");
        loadButton.setTooltip ("Load your own cabinet impulse response (WAV). Replaces the built-in cabinet.");
        clearButton.setTooltip ("Go back to the built-in cabinet.");
        loadButton.onClick  = [this] { chooseFile(); };
        clearButton.onClick = [this] { processor.clearIR(); refreshName(); };

        nameLabel.setJustificationType (juce::Justification::centred);
        nameLabel.setFont (juce::Font (juce::FontOptions (14.0f)));
        nameLabel.setColour (juce::Label::textColourId, col::dim);

        addAndMakeVisible (loadButton);
        addAndMakeVisible (clearButton);
        addAndMakeVisible (nameLabel);
        refreshName();
    }

    void resized() override
    {
        auto r = getLocalBounds();
        title.setBounds (r.removeFromTop (22));
        r.removeFromTop (8);
        auto row = r.removeFromTop (36).reduced (6, 0);
        loadButton.setBounds (row.removeFromLeft (row.getWidth() / 2 - 3));
        row.removeFromLeft (6);
        clearButton.setBounds (row);
        r.removeFromTop (6);
        nameLabel.setBounds (r.removeFromTop (24));
    }

    void refreshName()
    {
        const auto n = processor.getIRName();
        nameLabel.setText (n.isEmpty() ? "BUILT-IN CABINET" : n, juce::dontSendNotification);
    }

private:
    void chooseFile()
    {
        chooser = std::make_unique<juce::FileChooser> ("Choose a cabinet impulse response", juce::File(), "*.wav;*.aif;*.aiff;*.flac");
        juce::Component::SafePointer<IRCell> safeThis (this);
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [safeThis] (const juce::FileChooser& fc)
                              {
                                  if (safeThis == nullptr) return;
                                  const auto f = fc.getResult();
                                  if (f.existsAsFile())
                                      safeThis->processor.loadIR (f);
                                  safeThis->refreshName();
                              });
    }

    DeepAmpAudioProcessor& processor;
    juce::TextButton loadButton, clearButton;
    juce::Label nameLabel;
    std::unique_ptr<juce::FileChooser> chooser;
};
} // namespace deepamp::ui

//==============================================================================
class DeepAmpAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit DeepAmpAudioProcessorEditor (DeepAmpAudioProcessor&);
    ~DeepAmpAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    void setMode (int newMode);          // 0 = Easy, 1 = Pro, 2 = Expert
    int  getMode() const { return mode; }

private:
    struct Panel { deepamp::Section section; juce::Rectangle<int> bounds; };

    void addKnob (const char* id);
    void addToggle (const char* id, const juce::String& name, deepamp::Tier t, deepamp::Section s, const juce::String& tip);
    int  doLayout (int width, bool apply);
    static int widthForMode (int m);

    DeepAmpAudioProcessor& ampProcessor;
    deepamp::ui::MetalLookAndFeel laf;
    juce::TooltipWindow tooltipWindow { this, 450 };

    std::vector<std::unique_ptr<deepamp::ui::Cell>> cells;
    std::vector<Panel> panels;

    juce::TextButton modeButtons[3];
    juce::ComboBox presetBox;

    int mode = 1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DeepAmpAudioProcessorEditor)
};
