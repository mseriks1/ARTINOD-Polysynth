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

void PolysynthEditor::valueChanged (juce::Value&) { bindLayer(); }

void PolysynthEditor::timerCallback()
{
    const bool upperShown = (int) panelLayer.getValue() == 0;
    lfoSection->setLed ((upperShown ? proc.lfoLedUpper : proc.lfoLedLower).load());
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
    auto header = area.removeFromTop (34);
    juce::ignoreUnused (header);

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
