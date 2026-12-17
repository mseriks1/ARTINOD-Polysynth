#include "PluginEditor.h"

using namespace artinod;
using namespace artinod::ui;

PolysynthEditor::PolysynthEditor (PolysynthProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    setLookAndFeel (&lnf);
    addAndMakeVisible (content);

    const juce::StringArray four { "1", "2", "3", "4" };

    // ---- Synth row: one patch (upper or lower), same section order as the original panel ----
    auto* s = section ("LFO", true);
    lfoSection = s;
    s->addColumn ({ layer (new Selector ("Wave", { "Sine", "Ramp", "Square", "Rand" }), "lfoWave") });
    s->addColumn ({ layer (new Fader ("Rate"), "lfoRate") });
    s->addColumn ({ layer (new Fader ("Delay"), "lfoDelay") });

    s = section ("VCO Modulator", true);
    s->addColumn ({ layer (new Fader ("LFO"), "vcoLfoMod") });
    s->addColumn ({ layer (new Fader ("ENV-1"), "vcoEnvMod") });
    s->addColumn ({ layer (new Selector ("Mod to", { "VCO-1", "Both", "VCO-2" }), "vcoModDest") });
    s->addColumn ({ layer (new Fader ("PW"), "pwAmount") });
    s->addColumn ({ layer (new Selector ("PWM", { "LFO", "Man", "ENV-1" }), "pwmSource") });

    s = section ("VCO-1", true);
    s->addColumn ({ layer (new Fader ("Cross Mod"), "crossMod") });
    s->addColumn ({ layer (new Selector ("Range", { "16'", "8'", "4'", "2'" }), "vco1Range") });
    s->addColumn ({ layer (new Selector ("Wave", { "Tri", "Saw", "Pulse", "Sqr" }), "vco1Wave") });

    s = section ("VCO-2", true);
    s->addColumn ({ layer (new Switch ("Sync", "Sync"), "vco2Sync"), layer (new Switch ("Range", "Low"), "vco2Low") });
    s->addColumn ({ layer (new Knob ("Range"), "vco2Range"), layer (new Knob ("Fine Tune"), "vco2Fine") });
    s->addColumn ({ layer (new Selector ("Wave", { "Sine", "Saw", "Pulse", "Noise" }), "vco2Wave") });

    s = section ("Mixer / HPF", true);
    s->addColumn ({ layer (new Knob ("Source Mix", 70), "sourceMix") });
    s->addColumn ({ layer (new Fader ("HPF"), "hpf") });

    s = section ("VCF", true);
    s->addColumn ({ layer (new Fader ("Cutoff"), "cutoff") });
    s->addColumn ({ layer (new Fader ("Reso"), "resonance") });
    s->addColumn ({ layer (new Selector ("Slope", { "-12", "-24" }), "slope"),
                    layer (new Selector ("Env", { "ENV-1", "ENV-2" }), "vcfEnvSel") });
    s->addColumn ({ layer (new Fader ("ENV Mod"), "vcfEnvMod") });
    s->addColumn ({ layer (new Fader ("LFO Mod"), "vcfLfoMod") });
    s->addColumn ({ layer (new Fader ("Key Flw"), "vcfKeyFollow") });

    s = section ("VCA", true);
    s->addColumn ({ layer (new Fader ("Level"), "vcaLevel") });
    s->addColumn ({ layer (new Selector ("LFO", { "0", "1", "2", "3" }, 44), "vcaLfoMod") });

    s = section ("ENV-1", true);
    s->addColumn ({ layer (new Fader ("A"), "env1A") });
    s->addColumn ({ layer (new Fader ("D"), "env1D") });
    s->addColumn ({ layer (new Fader ("S"), "env1S") });
    s->addColumn ({ layer (new Fader ("R"), "env1R") });
    s->addColumn ({ layer (new Switch ("Key Flw", "KF", 46), "env1Kf"), layer (new Switch ("Polarity", "Inv", 46), "env1Inv") });

    s = section ("ENV-2", true);
    s->addColumn ({ layer (new Fader ("A"), "env2A") });
    s->addColumn ({ layer (new Fader ("D"), "env2D") });
    s->addColumn ({ layer (new Fader ("S"), "env2S") });
    s->addColumn ({ layer (new Fader ("R"), "env2R") });
    s->addColumn ({ layer (new Switch ("Key Flw", "KF", 46), "env2Kf") });

    // ---- Performance row ----
    s = section ("Output", false);
    s->addColumn ({ global (new Fader ("Volume"), "masterVolume") });
    s->addColumn ({ global (new Knob ("Balance", 60), "balance"), global (new Knob ("Drift", 60), "drift") });

    s = section ("Arpeggio", false);
    s->addColumn ({ global (new Switch ("Arp", "On"), "arpOn"), global (new Knob ("Rate", 58), "arpRate") });
    s->addColumn ({ global (new Selector ("Mode", { "Up", "Down", "U&D", "Rand" }), "arpMode") });
    s->addColumn ({ global (new Selector ("Range", four, 44), "arpRange") });
    s->addColumn ({ global (new Selector ("Clock", { "Int", "1/4", "1/8", "1/8T", "1/16" }, 50), "arpSync") });

    s = section ("Assign", false);
    s->addColumn ({ global (new Selector ("Mode", { "Poly 1", "Poly 2", "Unison", "Solo" }, 64), "assignMode") });

    s = section ("Key Mode", false);
    s->addColumn ({ global (new Selector ("Mode", { "Whole", "Dual", "Split" }, 62), "keyMode") });
    s->addColumn ({ global (new Knob ("Split Pt", 60), "splitPoint") });

    s = section ("Panel", false);
    panelSelector = new Selector ("Edit", { "Upper", "Lower" }, 64);
    controls.add (panelSelector);
    panelSelector->onSelect = [this] (int i) { panelLayer = i; };
    s->addColumn ({ panelSelector });

    s = section ("Hold", false);
    s->addColumn ({ global (new Switch ("Lower", "Hold", 52), "holdLower") });
    s->addColumn ({ global (new Switch ("Upper", "Hold", 52), "holdUpper") });

    s = section ("Portamento", false);
    s->addColumn ({ global (new Selector ("Mode", { "Off", "Upper", "All" }, 56), "portaMode") });
    s->addColumn ({ global (new Knob ("Time", 58), "portamento") });

    s = section ("Bender", false);
    s->addColumn ({ global (new Switch ("VCO-1", "On", 48), "bendVco1"), global (new Switch ("VCO-2", "On", 48), "bendVco2") });
    s->addColumn ({ global (new Knob ("VCO Range", 64), "bendVcoRange"), global (new Knob ("VCF", 64), "bendVcf") });

    // ---- Patch memory strip ----
    content.addAndMakeVisible (patchDisplay);
    for (int i = 0; i < 8; ++i)
    {
        auto* b = bankButtons.add (new juce::TextButton (juce::String (i + 1)));
        b->onClick = [this, i] {
            selectedBank = i;
            for (int j = 0; j < bankButtons.size(); ++j)
                bankButtons[j]->setToggleState (j == i, juce::dontSendNotification);
            statusText = refButton.getToggleState() ? "REF bank " + juce::String (i + 1)
                         : i < 4 ? "Bank " + juce::String (i + 1) + ": factory" : "Bank " + juce::String (i + 1) + ": user";
            patchDisplay.repaint();
        };
        content.addAndMakeVisible (b);
        auto* n = numberButtons.add (new juce::TextButton (juce::String (i + 1)));
        n->onClick = [this, i] { patchNumberPressed (i); };
        content.addAndMakeVisible (n);
    }
    writeButton.setClickingTogglesState (true);
    writeButton.onClick = [this] {
        statusText = writeButton.getToggleState() ? "Write: pick bank 5-8, then a number" : juce::String();
        patchDisplay.repaint();
    };
    content.addAndMakeVisible (writeButton);

    // INTERNAL REFERENCE ONLY - REMOVE BEFORE RELEASE (docs/COMMERCIAL.md).
    refButton.setClickingTogglesState (true);
    refButton.setTooltip ("Comparison set: the original factory patches 11-88");
    refButton.setToggleState (proc.isReferenceLoaded (0), juce::dontSendNotification);
    refButton.onClick = [this] {
        statusText = refButton.getToggleState() ? "REF: original factory patches 11-88 (internal)" : juce::String();
        patchDisplay.repaint();
    };
    content.addAndMakeVisible (refButton);
    {
        const int slot = proc.getLoadedSlot (0);
        selectedBank = slot >= 0 ? slot / 8 : 0;
        bankButtons[selectedBank]->setToggleState (true, juce::dontSendNotification);
    }

    panelLayer.referTo (proc.panelLayer);
    panelLayer.addListener (this);
    bindLayer();

    auto rowWidth = [] (const juce::OwnedArray<Section>& row) {
        int w = 8 * (row.size() - 1);
        for (auto* sec : row)
            w += sec->getPreferredWidth();
        return w;
    };
    baseWidth = juce::jmax (rowWidth (synthSections), rowWidth (perfSections)) + 24;

    constrainer.setFixedAspectRatio ((double) baseWidth / kBaseHeight);
    constrainer.setSizeLimits (baseWidth / 2, kBaseHeight / 2, baseWidth * 2, kBaseHeight * 2);
    setConstrainer (&constrainer);
    setResizable (true, true);
    setSize (baseWidth * 3 / 4, kBaseHeight * 3 / 4);
    startTimerHz (30);
}

PolysynthEditor::~PolysynthEditor()
{
    panelLayer.removeListener (this);
    setLookAndFeel (nullptr);
}

Section* PolysynthEditor::section (const juce::String& title, bool synthRow)
{
    auto* s = (synthRow ? synthSections : perfSections).add (new Section (title));
    content.addAndMakeVisible (s);
    return s;
}

void PolysynthEditor::bindLayer()
{
    const int layerIndex = (int) panelLayer.getValue();
    const juce::String prefix = layerIndex == 0 ? params::kUpperPrefix : params::kLowerPrefix;
    for (auto& [control, suffix] : layerBindings)
        if (auto* param = proc.apvts.getParameter (prefix + suffix))
            control->bind (*param);

    const auto accent = layerIndex == 0 ? colours::upper : colours::lower;
    lnf.setAccent (accent);
    for (auto* s : synthSections)
        s->setTitleAccent (accent);
    panelSelector->setSelected (layerIndex);
    repaint();
}

void PolysynthEditor::valueChanged (juce::Value&)
{
    bindLayer();
    patchDisplay.repaint();
}

void PolysynthEditor::patchNumberPressed (int number)
{
    const int slot = selectedBank * 8 + number;
    const int layerIndex = (int) panelLayer.getValue();

    if (writeButton.getToggleState())
    {
        writeButton.setToggleState (false, juce::dontSendNotification);
        if (refButton.getToggleState() || ! presets::PatchBank::isUserSlot (slot))
        {
            statusText = "REF and banks 1-4 are read-only. Write to bank 5-8.";
            patchDisplay.repaint();
            return;
        }
        writeTo (slot);
        return;
    }

    proc.loadPatch (slot, layerIndex, refButton.getToggleState());
    statusText = {};
    patchDisplay.repaint();
}

void PolysynthEditor::writeTo (int slot)
{
    auto* w = new juce::AlertWindow ("Write patch " + juce::String (presets::PatchBank::slotToNumber (slot)),
                                     "Name for the new patch:", juce::MessageBoxIconType::NoIcon, this);
    w->addTextEditor ("name", proc.getPatchBank().getName (slot) == "Init" ? juce::String ("My Patch")
                                                                            : proc.getPatchBank().getName (slot));
    w->addButton ("Write", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    juce::Component::SafePointer<PolysynthEditor> safe (this);
    w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w, slot] (int result) {
                            if (safe == nullptr || result != 1)
                                return;
                            const auto name = w->getTextEditorContents ("name").trim();
                            const bool ok = safe->proc.writePatch (slot, (int) safe->panelLayer.getValue(),
                                                                   name.isEmpty() ? juce::String ("Untitled") : name);
                            safe->statusText = ok ? "Saved to " + juce::String (presets::PatchBank::slotToNumber (slot))
                                                  : juce::String ("Could not save the patch file");
                            safe->patchDisplay.repaint();
                        }),
                        true);
}

void PolysynthEditor::PatchDisplay::paint (juce::Graphics& g)
{
    auto a = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff0a0c0d));
    g.fillRoundedRectangle (a, 4.0f);
    g.setColour (colours::rule);
    g.drawRoundedRectangle (a.reduced (0.5f), 4.0f, 1.0f);

    auto& p = editor.proc;
    const bool whole = (int) std::lround (p.apvts.getRawParameterValue ("keyMode")->load()) == 0;
    const int edited = (int) editor.panelLayer.getValue();
    auto r = getLocalBounds().reduced (10, 6);

    auto line = [&] (int layer, juce::Rectangle<int> row) {
        const int slot = p.getLoadedSlot (layer);
        const bool active = layer == 0 || ! whole;
        const auto accent = layer == 0 ? colours::upper : colours::lower;
        g.setColour (active ? accent : colours::rule);
        g.setFont (legendFont (11.0f, true));
        g.drawText (layer == 0 ? "UPPER" : "LOWER", row.removeFromLeft (52), juce::Justification::centredLeft);
        g.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 17.0f, juce::Font::bold)));
        const bool ref = slot >= 0 && p.isReferenceLoaded (layer);
        g.drawText (slot >= 0 ? (ref ? "R" : "") + juce::String (presets::PatchBank::slotToNumber (slot))
                              : juce::String ("--"),
                    row.removeFromLeft (44), juce::Justification::centredLeft);
        g.setFont (legendFont (14.0f, layer == edited));
        g.setColour (active ? colours::legend : colours::dimLegend);
        g.drawText (p.getLoadedName (layer), row,
                    juce::Justification::centredLeft, true);
    };

    auto left = r.removeFromLeft (r.getWidth() * 2 / 3);
    line (0, left.removeFromTop (left.getHeight() / 2));
    line (1, left);

    g.setColour (colours::dimLegend);
    g.setFont (legendFont (11.0f, false));
    g.drawFittedText (editor.statusText, r, juce::Justification::centredRight, 2);
}

void PolysynthEditor::layoutPatchStrip (juce::Rectangle<int> area)
{
    patchDisplay.setBounds (area.removeFromLeft (460));
    area.removeFromLeft (24);

    auto group = [] (juce::OwnedArray<juce::TextButton>& buttons, juce::Rectangle<int> r) {
        const int w = r.getWidth() / buttons.size();
        for (auto* b : buttons)
            b->setBounds (r.removeFromLeft (w).reduced (2, 0));
    };
    auto banks = area.removeFromLeft (360);
    group (bankButtons, banks.removeFromBottom (28));
    area.removeFromLeft (24);
    auto numbers = area.removeFromLeft (360);
    group (numberButtons, numbers.removeFromBottom (28));
    area.removeFromLeft (24);
    writeButton.setBounds (area.removeFromLeft (90).removeFromBottom (28));
    area.removeFromLeft (12);
    refButton.setBounds (area.removeFromLeft (64).removeFromBottom (28));
}

void PolysynthEditor::timerCallback()
{
    const bool upperShown = (int) panelLayer.getValue() == 0;
    lfoSection->setLed ((upperShown ? proc.lfoLedUpper : proc.lfoLedLower).load());

    // Light the number of the patch loaded into the edited layer while its bank is shown.
    const int loaded = proc.getLoadedSlot (upperShown ? 0 : 1);
    for (int i = 0; i < numberButtons.size(); ++i)
        numberButtons[i]->setToggleState (loaded == selectedBank * 8 + i
                                              && proc.isReferenceLoaded (upperShown ? 0 : 1) == refButton.getToggleState(),
                                          juce::dontSendNotification);
}

void PolysynthEditor::paint (juce::Graphics& g)
{
    g.fillAll (colours::body);
    g.addTransform (juce::AffineTransform::scale ((float) getWidth() / (float) baseWidth));

    auto header = juce::Rectangle<int> (12, 12, baseWidth - 24, 34);
    g.setColour (colours::legend);
    g.setFont (legendFont (24.0f, true));
    g.drawText ("ARTINOD", header.removeFromLeft (140), juce::Justification::centredLeft);
    g.setColour (lnf.getAccent());
    g.setFont (legendFont (24.0f, false));
    g.drawText ("J8", header.removeFromLeft (50), juce::Justification::centredLeft);

    // Captions above the patch buttons.
    {
        g.setColour (colours::legend);
        g.setFont (legendFont (11.0f, true));
        const int y = 12 + 34;
        g.drawText ("BANK", 12 + 460 + 24, y, 360, 20, juce::Justification::centredLeft);
        g.drawText ("PATCH NUMBER", 12 + 460 + 24 + 360 + 24, y, 360, 20, juce::Justification::centredLeft);
    }

    g.setColour (colours::dimLegend);
    g.setFont (legendFont (12.0f, true));
    const bool upper = (int) panelLayer.getValue() == 0;
    g.drawText (juce::String ("8-VOICE POLYPHONIC SYNTHESIZER    EDITING: ") + (upper ? "UPPER" : "LOWER"), header,
                juce::Justification::centredRight);
}

void PolysynthEditor::resized()
{
    const float scale = (float) getWidth() / (float) baseWidth;
    content.setTransform (juce::AffineTransform::scale (scale));
    content.setBounds (0, 0, baseWidth, kBaseHeight);

    auto area = juce::Rectangle<int> (0, 0, baseWidth, kBaseHeight).reduced (12);
    area.removeFromTop (34); // brand line, painted by the editor
    layoutPatchStrip (area.removeFromTop (56));
    area.removeFromTop (10);

    auto layoutRow = [] (juce::OwnedArray<Section>& row, juce::Rectangle<int> r) {
        int total = 0;
        for (auto* s : row)
            total += s->getPreferredWidth();
        const int gaps = 8 * (row.size() - 1);
        const float stretch = (float) (r.getWidth() - gaps) / (float) total;
        for (auto* s : row)
        {
            s->setBounds (r.removeFromLeft ((int) std::floor (s->getPreferredWidth() * stretch)));
            r.removeFromLeft (8);
        }
    };

    auto synthRow = area.removeFromTop ((int) (area.getHeight() * 0.56f));
    area.removeFromTop (10);
    layoutRow (synthSections, synthRow);
    layoutRow (perfSections, area);
}
