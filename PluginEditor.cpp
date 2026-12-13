#include "PluginEditor.h"

using namespace deepamp;
using namespace deepamp::ui;

namespace
{
const char* sectionTitle (Section s)
{
    switch (s)
    {
        case Section::input:  return "INPUT & GATE";
        case Section::preamp: return "PREAMP";
        case Section::tone:   return "TONE";
        case Section::power:  return "POWER & OUTPUT";
        case Section::cab:    return "CABINET";
    }
    return "";
}
}

//==============================================================================
DeepAmpAudioProcessorEditor::DeepAmpAudioProcessorEditor (DeepAmpAudioProcessor& p)
    : AudioProcessorEditor (&p), ampProcessor (p)
{
    setLookAndFeel (&laf);
    auto& apvts = ampProcessor.apvts;

    // Reihenfolge hier = Reihenfolge im Raster
    addKnob ("inputGain");
    addToggle (ids::gateOn, "Gate", Tier::easy, Section::input, "Noise gate: silences hiss and string noise between notes.");
    addKnob ("gateThresh");
    addKnob ("gateRelease");

    cells.push_back (std::make_unique<ChannelCell> (apvts));
    addAndMakeVisible (*cells.back());
    addToggle (ids::boost, "Boost", Tier::easy, Section::preamp, "Tube-screamer style mid boost in front of the amp. Tightens and focuses high-gain tones.");
    addKnob ("gain");
    addKnob ("tight");
    addKnob ("bias");
    addKnob ("hardness");
    addKnob ("fizz");
    addKnob ("interLow");

    addKnob ("bass");
    addKnob ("mid");
    addKnob ("treble");
    addKnob ("presence");
    addKnob ("bassFreq");
    addKnob ("midFreq");
    addKnob ("trebleFreq");
    addKnob ("presFreq");

    addKnob ("powerDrive");
    addKnob ("output");

    addToggle (ids::cabOn, "Cabinet", Tier::pro, Section::cab, "Speaker cabinet simulation. Switch off only if you use a separate cab/IR plugin.");
    cells.push_back (std::make_unique<IRCell> (ampProcessor));
    addAndMakeVisible (*cells.back());
    addKnob ("cabLow");
    addKnob ("cabTop");

    // Kopfzeile: Ansichten
    const char* modeNames[] = { "EASY", "PRO", "EXPERT" };
    const char* modeTips[]  = { "Just the essentials.", "Adds gate, tight, presence, cabinet and IR loader.", "Every internal voicing control." };
    for (int i = 0; i < 3; ++i)
    {
        modeButtons[i].setButtonText (modeNames[i]);
        modeButtons[i].setTooltip (modeTips[i]);
        modeButtons[i].setClickingTogglesState (true);
        modeButtons[i].setRadioGroupId (4242);
        modeButtons[i].onClick = [this, i] { setMode (i); };
        addAndMakeVisible (modeButtons[i]);
    }

    // Presets
    for (int i = 0; i < ampProcessor.getNumPresets(); ++i)
        presetBox.addItem (ampProcessor.getPresetName (i), i + 1);
    presetBox.setTooltip ("Factory presets. A great place to start.");
    presetBox.setSelectedItemIndex (juce::jlimit (0, ampProcessor.getNumPresets() - 1,
                                                  (int) apvts.state.getProperty ("preset", 0)),
                                    juce::dontSendNotification);
    presetBox.onChange = [this] { ampProcessor.applyPreset (presetBox.getSelectedItemIndex()); };
    addAndMakeVisible (presetBox);

    sendLookAndFeelChange();   // Wertefelder der Regler mit dem Metal-Look neu aufbauen
    setMode ((int) apvts.state.getProperty ("uiMode", 1));
}

DeepAmpAudioProcessorEditor::~DeepAmpAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void DeepAmpAudioProcessorEditor::addKnob (const char* id)
{
    for (const auto& p : kFloatParams)
    {
        if (std::strcmp (p.id, id) == 0)
        {
            cells.push_back (std::make_unique<KnobCell> (ampProcessor.apvts, p));
            addAndMakeVisible (*cells.back());
            return;
        }
    }
    jassertfalse;
}

void DeepAmpAudioProcessorEditor::addToggle (const char* id, const juce::String& name, Tier t, Section s, const juce::String& tip)
{
    cells.push_back (std::make_unique<ToggleCell> (ampProcessor.apvts, id, name, t, s, tip));
    addAndMakeVisible (*cells.back());
}

//==============================================================================
int DeepAmpAudioProcessorEditor::widthForMode (int m)
{
    static const int w[] = { 660, 960, 1180 };
    return w[juce::jlimit (0, 2, m)];
}

void DeepAmpAudioProcessorEditor::setMode (int newMode)
{
    mode = juce::jlimit (0, 2, newMode);
    ampProcessor.apvts.state.setProperty ("uiMode", mode, nullptr);

    for (int i = 0; i < 3; ++i)
        modeButtons[i].setToggleState (i == mode, juce::dontSendNotification);

    const int w = widthForMode (mode);
    setSize (w, doLayout (w, false));
    doLayout (getWidth(), true);   // falls sich die Groesse nicht geaendert hat
    repaint();
}

int DeepAmpAudioProcessorEditor::doLayout (int width, bool apply)
{
    const int cellW  = mode == 0 ? 124 : mode == 1 ? 104 : 90;
    const int cellH  = mode == 0 ? 170 : 142;
    const int pad = 12, gap = 10, margin = 16, headH = 100, panelHead = 32, footH = 34;
    const int panelH = panelHead + cellH + pad;

    // sichtbare Zellen je Panel zaehlen
    struct Info { Section section; int units; int w; };
    std::vector<Info> infos;
    for (int s = 0; s <= (int) Section::cab; ++s)
    {
        int units = 0;
        for (auto& c : cells)
            if (c->section == (Section) s && (int) c->tier <= mode)
                units += c->span;
        if (units > 0)
            infos.push_back ({ (Section) s, units, units * cellW + 2 * pad });
    }

    // Reihen umbrechen
    std::vector<std::vector<Info>> rows;
    int rowW = 0;
    for (auto& inf : infos)
    {
        if (rows.empty() || rowW + gap + inf.w > width - 2 * margin)
        {
            rows.push_back ({});
            rowW = 0;
        }
        rowW += (rows.back().empty() ? 0 : gap) + inf.w;
        rows.back().push_back (inf);
    }

    if (apply)
        panels.clear();

    int y = headH;
    for (auto& row : rows)
    {
        int total = 0;
        for (size_t i = 0; i < row.size(); ++i)
            total += row[i].w + (i > 0 ? gap : 0);

        int x = (width - total) / 2;
        for (auto& inf : row)
        {
            if (apply)
            {
                panels.push_back ({ inf.section, { x, y, inf.w, panelH } });

                int cx = x + pad;
                for (auto& c : cells)
                {
                    if (c->section != inf.section || (int) c->tier > mode)
                        continue;
                    c->setBounds (cx + 2, y + panelHead, c->span * cellW - 4, cellH);
                    cx += c->span * cellW;
                }
            }
            x += inf.w + gap;
        }
        y += panelH + gap;
    }

    if (apply)
        for (auto& c : cells)
            c->setVisible ((int) c->tier <= mode);

    return y + footH;
}

void DeepAmpAudioProcessorEditor::resized()
{
    doLayout (getWidth(), true);

    auto r = getLocalBounds().reduced (16, 0);
    auto right = r.removeFromRight (3 * 88 + 6);
    auto top = right.removeFromTop (14);   // Abstand
    (void) top;
    auto btnRow = right.removeFromTop (30);
    for (int i = 0; i < 3; ++i)
    {
        modeButtons[i].setBounds (btnRow.removeFromLeft (88));
        btnRow.removeFromLeft (3);
    }
    right.removeFromTop (10);
    auto presetRow = right.removeFromTop (30);
    presetRow.removeFromLeft (70);
    presetBox.setBounds (presetRow);
}

//==============================================================================
void DeepAmpAudioProcessorEditor::paint (juce::Graphics& g)
{
    const float w = (float) getWidth(), h = (float) getHeight();

    g.fillAll (col::black);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff240808), w * 0.5f, h * 0.15f,
                                             juce::Colour (0xff040404), w * 0.5f, h * 1.05f, true));
    g.fillRect (getLocalBounds());

    // Titel (Death-Metal-Schrift)
    const juce::Rectangle<int> titleArea (18, 4, 520, 62);
    g.setFont (laf.titleFont (54.0f));
    for (int i = 4; i >= 1; --i)
    {
        g.setColour (col::red.withAlpha (0.10f));
        g.drawText ("DEEPAMP", titleArea.expanded (i, i), juce::Justification::centredLeft);
    }
    g.setColour (juce::Colours::black);
    g.drawText ("DEEPAMP", titleArea.translated (3, 3), juce::Justification::centredLeft);
    g.setColour (col::brightRed);
    g.drawText ("DEEPAMP", titleArea, juce::Justification::centredLeft);

    g.setColour (col::dim);
    g.setFont (laf.labelFont (18.0f));
    g.drawText ("DIGITAL GUITAR AMP  -  BUILT FOR LOW TUNINGS AND EXTENDED RANGE", 22, 66, 600, 20,
                juce::Justification::centredLeft);

    // "PRESET"-Beschriftung
    g.setColour (col::text);
    g.setFont (laf.labelFont (19.0f));
    g.drawText ("PRESET", getWidth() - 16 - (3 * 88 + 6), 14 + 30 + 10, 64, 30, juce::Justification::centredLeft);

    // gezackte Trennlinie
    juce::Path teeth;
    const float ty = 90.0f;
    for (float x = 0.0f; x < w; x += 16.0f)
        teeth.addTriangle (x, ty, x + 8.0f, ty + 9.0f, x + 16.0f, ty);
    g.setColour (col::darkRed);
    g.fillPath (teeth);
    g.setColour (col::red.withAlpha (0.8f));
    g.fillRect (0.0f, ty - 2.0f, w, 2.0f);

    // Panels
    for (auto& p : panels)
    {
        auto b = p.bounds.toFloat();
        g.setColour (col::panel.withAlpha (0.92f));
        g.fillRoundedRectangle (b, 7.0f);
        g.setColour (col::red.withAlpha (0.55f));
        g.drawRoundedRectangle (b.reduced (0.5f), 7.0f, 1.3f);

        g.setColour (col::brightRed);
        g.setFont (laf.labelFont (21.0f));
        g.drawText (sectionTitle (p.section), (int) b.getX() + 14, (int) b.getY() + 4, 250, 26, juce::Justification::centredLeft);

        g.setColour (col::darkRed);
        g.fillRect (b.getX() + 14.0f, b.getY() + 29.0f, b.getWidth() - 28.0f, 1.5f);
    }

    // Hinweis zur Ansicht
    static const char* hints[] =
    {
        "EASY  -  The essentials. Pick a preset, set the gain, shape the tone. Hover over any control for help.",
        "PRO  -  Adds noise gate settings, tight filter, presence and cabinet / IR loader.",
        "EXPERT  -  Every internal voicing control: tube bias, clipping, filter frequencies, power stage, cabinet."
    };
    g.setColour (col::dim);
    g.setFont (laf.labelFont (17.0f));
    g.drawText (hints[mode], 18, getHeight() - 30, getWidth() - 36, 22, juce::Justification::centredLeft);
}
