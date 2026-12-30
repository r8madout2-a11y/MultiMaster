#include "PluginEditor.h"

static const juce::Colour bg (0xff1b1f26), card (0xff252a33), cyan (0xff37d6e8), blue (0xff4a8cff),
                          purple (0xffa766ff), gold (0xffe8b23a), pink (0xffe356b8), green (0xff52d98a);
static const juce::Colour bandCol[] = { cyan, gold, gold, purple, purple, pink, pink, blue };
static const juce::Colour compCol[] = { cyan, gold, purple, pink };
static const juce::Rectangle<float> graph (40, 104, 860, 150);
static float xOfFreq (float f) { return graph.getX() + graph.getWidth() * std::log (f / 20.0f) / std::log (1000.0f); }
static float yOfDb (float db) { return graph.getCentreY() - juce::jlimit (-15.0f, 15.0f, db) * graph.getHeight() / 30.0f; }

MxLook::MxLook()
{
    setColour (juce::Slider::textBoxTextColourId, juce::Colours::lightgrey);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::ComboBox::backgroundColourId, card);
    setColour (juce::TextButton::buttonColourId, card);
    setColour (juce::PopupMenu::backgroundColourId, card);
    setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff2f7f95));
    setColour (juce::Slider::trackColourId, cyan);
}

void MxLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    const auto area = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (3);
    const float rad = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f, ang = a0 + pos * (a1 - a0);
    const auto c = area.getCentre();
    juce::Path arc; arc.addCentredArc (c.x, c.y, rad, rad, 0, a0, ang, true);
    g.setColour (s.findColour (juce::Slider::rotarySliderFillColourId));
    g.strokePath (arc, juce::PathStrokeType (2.5f));
    g.setGradientFill ({ juce::Colour (0xff4a505c), c.x, c.y - rad, juce::Colour (0xff15181d), c.x, c.y + rad, false });
    g.fillEllipse (juce::Rectangle<float> (rad * 1.6f, rad * 1.6f).withCentre (c));
    g.setColour (juce::Colours::white);
    g.drawLine ({ c.getPointOnCircumference (rad * 0.3f, ang), c.getPointOnCircumference (rad * 0.75f, ang) }, 2.0f);
}

void Panel::knob (const juce::String& id, const juce::String& name, const juce::String& tip, juce::Colour col, juce::Rectangle<int> r)
{
    auto* l = labels.add (new juce::Label ({}, name));
    l->setJustificationType (juce::Justification::centred);
    l->setFont (juce::FontOptions (10.0f));
    l->setBorderSize ({});
    l->setMinimumHorizontalScale (0.75f);
    l->setBounds (r.removeFromBottom (12).expanded (4, 0)); addAndMakeVisible (l);
    if (name == "Hz") freqLabels.push_back ({ l, id });
    auto* s = sliders.add (new juce::Slider (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox));
    s->setColour (juce::Slider::rotarySliderFillColourId, col);
    s->setTooltip (tip); s->setBounds (r); addAndMakeVisible (s);
    sa.add (new A::SliderAttachment (proc.apvts, id, *s));
    s->textFromValueFunction = [] (double v) { return juce::String (v, 2); };
    s->setPopupDisplayEnabled (true, true, this);
    auto* p = proc.apvts.getParameter (id);
    s->setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
}

void Panel::fader (const juce::String& id, const juce::String& tip, juce::Rectangle<int> r, bool horizontal)
{
    auto* s = sliders.add (new juce::Slider (horizontal ? juce::Slider::LinearHorizontal : juce::Slider::LinearVertical,
                                             juce::Slider::NoTextBox));
    s->setTooltip (tip); s->setBounds (r); addAndMakeVisible (s);
    sa.add (new A::SliderAttachment (proc.apvts, id, *s));
    s->setPopupDisplayEnabled (true, true, this);
}

void Panel::toggle (const juce::String& id, const juce::String& name, const juce::String& tip, juce::Rectangle<int> r)
{
    auto* t = toggles.add (new juce::TextButton (name));
    t->setClickingTogglesState (true);
    t->setTooltip (tip); t->setBounds (r); addAndMakeVisible (t);
    ba.add (new A::ButtonAttachment (proc.apvts, id, *t));
}

void Panel::button (juce::TextButton& b, const juce::String& text, juce::Rectangle<int> r, std::function<void()> fn)
{
    b.setButtonText (text); b.setBounds (r); b.onClick = std::move (fn); addAndMakeVisible (b);
}

// ---------- Puntos arrastrables del EQ ----------
void Panel::setParam (const juce::String& id, float v)
{
    auto* p = proc.apvts.getParameter (id);
    p->setValueNotifyingHost (p->convertTo0to1 (v));
}

void Panel::gesture (int band, bool begin)
{
    for (auto* suffix : { "f", "g" })
    {
        auto* p = proc.apvts.getParameter ("eq" + juce::String (band) + suffix);
        if (begin) p->beginChangeGesture(); else p->endChangeGesture();
    }
}

juce::Point<float> Panel::node (int i) const
{
    const auto id = "eq" + juce::String (i);
    const bool cut = (int) proc.get (id + "type") >= 3;   // High Pass y Low Pass no tienen ganancia
    return { xOfFreq (proc.get (id + "f")), yOfDb (cut ? 0.0f : proc.get (id + "g")) };
}

int Panel::nodeAt (juce::Point<float> pt) const
{
    int best = -1;
    float dist = 14.0f;
    for (int i = 0; i < numEq; ++i)
        if (node (i).getDistanceFrom (pt) < dist) { dist = node (i).getDistanceFrom (pt); best = i; }
    return best;
}

void Panel::mouseDown (const juce::MouseEvent& e)
{
    dragging = nodeAt (e.position);
    if (dragging < 0) return;
    selected = dragging;
    gesture (dragging, true);
    setParam ("eq" + juce::String (dragging) + "on", 1.0f);
}

void Panel::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging < 0) return;
    const auto id = "eq" + juce::String (dragging);
    const float nx = juce::jlimit (0.0f, 1.0f, (e.position.x - graph.getX()) / graph.getWidth());
    setParam (id + "f", 20.0f * std::pow (1000.0f, nx));
    if ((int) proc.get (id + "type") < 3)
        setParam (id + "g", juce::jlimit (-15.0f, 15.0f, (graph.getCentreY() - e.position.y) * 30.0f / graph.getHeight()));
}

void Panel::mouseUp (const juce::MouseEvent&)
{
    if (dragging >= 0) gesture (dragging, false);
    dragging = -1;
}

void Panel::mouseDoubleClick (const juce::MouseEvent& e)
{
    const int i = nodeAt (e.position);
    if (i >= 0) setParam ("eq" + juce::String (i) + "g", 0.0f);
}

void Panel::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    const int i = nodeAt (e.position);
    if (i < 0 || w.deltaY == 0.0f) return;
    const auto id = "eq" + juce::String (i) + "q";
    auto* p = proc.apvts.getParameter (id);
    p->beginChangeGesture();
    setParam (id, juce::jlimit (0.1f, 10.0f, proc.get (id) * (w.deltaY > 0 ? 1.15f : 1.0f / 1.15f)));
    p->endChangeGesture();
}

Panel::Panel (MultiMasterProcessor& p) : proc (p)
{
    setSize (1135, 694);
    for (int i = 0; i < numPresets; ++i)
    {
        if (i % numCategories == 0) presets.addSectionHeading (genres[i / numCategories].name);
        presets.addItem (proc.getProgramName (i), i + 1);
    }
    shownProgram = proc.getCurrentProgram();
    presets.setSelectedId (shownProgram + 1, juce::dontSendNotification);
    presets.onChange = [this] { if (presets.getSelectedId() > 0) proc.applyPreset (presets.getSelectedId() - 1); };
    presets.setJustificationType (juce::Justification::centred);
    presets.setBounds (378, 30, 376, 26); addAndMakeVisible (presets);

    auto step = [this] (int d) { presets.setSelectedId ((proc.getCurrentProgram() + d + numPresets) % numPresets + 1); };
    button (prev, "<", { 350, 30, 26, 26 }, [step] { step (-1); });
    button (next, ">", { 756, 30, 26, 26 }, [step] { step (1); });
    button (save, "Guardar", { 800, 30, 66, 26 }, [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Guardar preset", juce::File(), "*.mxpreset");
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::warnAboutOverwriting, [this] (const juce::FileChooser& fc)
        {
            if (fc.getResult() == juce::File()) return;
            juce::MemoryBlock m; proc.getStateInformation (m);
            fc.getResult().withFileExtension ("mxpreset").replaceWithData (m.getData(), m.getSize());
        });
    });
    button (load, "Cargar", { 870, 30, 66, 26 }, [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Cargar preset", juce::File(), "*.mxpreset");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this] (const juce::FileChooser& fc)
        {
            juce::MemoryBlock m;
            if (fc.getResult().loadFileAsData (m)) proc.setStateInformation (m.getData(), (int) m.getSize());
        });
    });
    button (ab, "A", { 945, 30, 36, 26 }, [this]
    {
        auto current = proc.apvts.copyState();
        if (proc.abState.isValid()) proc.apvts.replaceState (proc.abState);
        proc.abState = current;
        showingB = ! showingB;
        ab.setButtonText (showingB ? "B" : "A");
    });
    button (sizeBtn, "Zoom", { 986, 30, 62, 26 }, [this] { if (onSize) onSize(); });
    button (reset, "Reset", { 1054, 30, 70, 26 }, [this] { proc.resetMeters = true; });

    // EQ
    for (int i = 0; i < numEq; ++i)
    {
        const int x = 13 + i * 115;
        const auto id = "eq" + juce::String (i);
        toggle (id + "on", juce::String (i + 1), "Activa o desactiva esta banda", { x + 2, 262, 22, 18 });
        auto* c = combos.add (new juce::ComboBox());
        c->addItemList (proc.apvts.getParameter (id + "type")->getAllValueStrings(), 1);
        c->setTooltip ("Tipo de filtro"); c->setBounds (x + 27, 262, 84, 18); addAndMakeVisible (c);
        ca.add (new A::ComboBoxAttachment (proc.apvts, id + "type", *c));
        knob (id + "f", "Hz", "Frecuencia", bandCol[i], { x + 1, 283, 36, 50 });
        knob (id + "g", "Gain", "Ganancia en dB", bandCol[i], { x + 39, 283, 36, 50 });
        knob (id + "q", "Q", "Ancho de banda", bandCol[i], { x + 77, 283, 36, 50 });
    }

    // Compresor
    const char* ids[] = { "thr", "ratio", "att", "rel", "knee", "makeup" };
    const char* names[] = { "Threshold", "Ratio", "Attack", "Release", "Knee", "Makeup" };
    const char* help[] = { "Nivel a partir del cual comprime (dB)", "Cantidad de compresion", "Ataque (ms)",
                           "Release (ms)", "Suavidad de la transicion (dB)", "Ganancia de compensacion (dB)" };
    for (int b = 0; b < numComp; ++b)
    {
        const int x = 11 + b * 231;
        const auto id = "c" + juce::String (b);
        fader (id + "thr", "Threshold", { x + 6, 424, 24, 132 }, false);
        for (int k = 0; k < 6; ++k)
            knob (id + ids[k], names[k], help[k], compCol[b], { x + 62 + (k % 2) * 54, 420 + (k / 2) * 48, 48, 47 });
        toggle (id + "byp", "Bypass", "Desactiva el compresor de esta banda", { x + 171, 444, 54, 22 });
        toggle (id + "solo", "Solo", "Escucha solo esta banda", { x + 171, 476, 54, 22 });
        toggle (id + "mute", "Mute", "Silencia esta banda", { x + 171, 508, 54, 22 });
    }

    // Seccion master
    fader ("width", "Anchura estereo (1 = original)", { 22, 626, 180, 24 }, true);
    knob ("mono", "Mono Bass", "Graves en mono por debajo de esta frecuencia", purple, { 214, 604, 58, 70 });
    knob ("thr", "Threshold", "Bajarlo aumenta el volumen contra el limitador", cyan, { 300, 604, 62, 70 });
    knob ("ceiling", "Ceiling", "Nivel maximo de salida", cyan, { 372, 604, 62, 70 });
    knob ("release", "Release", "Recuperacion del limitador (ms)", cyan, { 444, 604, 62, 70 });
    knob ("exciter", "Exciter", "Armonicos en agudos", gold, { 568, 604, 66, 70 });
    toggle ("bypass", "Global Bypass", "Compara con el audio original", { 676, 608, 104, 26 });
    toggle ("match", "Gain Match", "Iguala el volumen para comparar", { 676, 642, 104, 26 });
    fader ("input", "Ganancia de entrada (dB)", { 810, 600, 34, 66 }, false);
    fader ("output", "Atenuacion de salida (dB)", { 874, 600, 34, 66 }, false);
    startTimerHz (30);
}

void Panel::timerCallback()
{
    fftData.fill (0);
    const int pos = proc.scopePos.load();
    for (int i = 0; i < 2048; ++i) fftData[(size_t) i] = proc.scope[(size_t) ((pos + i) & 2047)].load (std::memory_order_relaxed);
    window.multiplyWithWindowingTable (fftData.data(), 2048);
    fft.performFrequencyOnlyForwardTransform (fftData.data());
    for (size_t i = 0; i < 1024; ++i) spectrum[i] = juce::jmax (fftData[i] / 512.0f, spectrum[i] * 0.85f);
    for (auto& fl : freqLabels)
    {
        const float f = proc.get (fl.second);
        fl.first->setText (f < 1000.0f ? juce::String (juce::roundToInt (f)) + " Hz" : juce::String (f / 1000.0f, 1) + " kHz",
                           juce::dontSendNotification);
    }
    if (proc.getCurrentProgram() != shownProgram)
    {
        shownProgram = proc.getCurrentProgram();
        presets.setSelectedId (shownProgram + 1, juce::dontSendNotification);
    }
    repaint();
}

void Panel::paint (juce::Graphics& g)
{
    g.fillAll (bg);
    auto text = [&g] (const juce::String& s, int x, int y, int w, float size, juce::Colour col,
                      juce::Justification j = juce::Justification::centredLeft)
    {
        g.setColour (col); g.setFont (juce::FontOptions (size, juce::Font::bold));
        g.drawText (s, x, y, w, (int) size + 6, j);
    };
    const auto white = juce::Colours::white, grey = juce::Colours::grey;
    const auto centre = juce::Justification::centred;

    for (auto r : { juce::Rectangle<int> (11, 79, 923, 257), { 11, 340, 923, 234 }, { 11, 578, 923, 109 }, { 945, 79, 180, 608 } })
    {
        g.setColour (card); g.fillRoundedRectangle (r.toFloat(), 5);
        g.setColour (white.withAlpha (0.12f)); g.drawRoundedRectangle (r.toFloat(), 5, 1);
    }
    text ("DJ MXIKE", 0, 2, 1135, 11, grey, centre);
    text ("MultiMaster", 20, 26, 230, 28, white);
    text ("MULTIBAND COMPRESSOR & PARAMETRIC MASTERING PROCESSOR", 20, 58, 330, 8.5f, grey);
    g.setColour (purple); g.drawRoundedRectangle (215, 34, 64, 16, 4, 1);
    text ("DJ MXIKE", 215, 34, 64, 9, purple, centre);
    text ("8-Band Parametric Equalizer & Spectrum Analyzer", 20, 83, 500, 12, white);
    text ("Arrastra los puntos  |  Rueda = Q  |  Doble clic = 0 dB", 560, 84, 366, 10, grey, juce::Justification::centredRight);
    text ("4-Band Multiband Compressor", 20, 343, 400, 12, white);

    // Grafica
    g.setColour (juce::Colour (0xff12151a)); g.fillRect (graph.expanded (25, 0));
    for (float db : { 15.0f, 10.0f, 5.0f, 0.0f, -5.0f, -10.0f, -15.0f })
    {
        g.setColour (white.withAlpha (0.08f)); g.drawHorizontalLine ((int) yOfDb (db), graph.getX(), graph.getRight());
        text (juce::String ((int) db), 16, (int) yOfDb (db) - 7, 22, 9, grey, centre);
    }
    for (float f : { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f })
    {
        g.setColour (white.withAlpha (0.08f)); g.drawVerticalLine ((int) xOfFreq (f), graph.getY(), graph.getBottom());
        text (f < 1000 ? juce::String ((int) f) : juce::String ((int) f / 1000) + "k", (int) xOfFreq (f) - 20, 242, 40, 9, grey, centre);
    }

    const double sr = proc.getSampleRate() > 0 ? proc.getSampleRate() : 44100.0;
    std::array<juce::dsp::IIR::Coefficients<float>, numEq> coefs;
    std::array<bool, numEq> on {};
    for (int i = 0; i < numEq; ++i)
    {
        const auto id = "eq" + juce::String (i);
        on[(size_t) i] = proc.get (id + "on") > 0.5f;
        coefs[(size_t) i] = MultiMasterProcessor::design (sr, (int) proc.get (id + "type"), proc.get (id + "f"), proc.get (id + "q"), proc.get (id + "g"));
    }
    juce::Path spec, curve;
    std::array<juce::Path, numEq> bandPath;
    for (int px = 0; px <= (int) graph.getWidth(); px += 3)
    {
        const float f = 20.0f * std::pow (1000.0f, px / graph.getWidth()), x = graph.getX() + px;
        const int bin = juce::jlimit (0, 1023, (int) (f * 2048.0 / sr));
        const float db = juce::jlimit (-90.0f, 0.0f, juce::Decibels::gainToDecibels (spectrum[(size_t) bin], -90.0f));
        const float ys = juce::jmap (db, -90.0f, 0.0f, graph.getBottom(), graph.getY());
        double total = 1.0;
        for (size_t i = 0; i < numEq; ++i)
        {
            if (! on[i]) continue;
            const double m = coefs[i].getMagnitudeForFrequency (f, sr);
            total *= m;
            const float y = yOfDb ((float) juce::Decibels::gainToDecibels (m));
            if (px == 0) bandPath[i].startNewSubPath (x, y); else bandPath[i].lineTo (x, y);
        }
        const float yc = yOfDb ((float) juce::Decibels::gainToDecibels (total));
        if (px == 0) { spec.startNewSubPath (x, ys); curve.startNewSubPath (x, yc); }
        else         { spec.lineTo (x, ys); curve.lineTo (x, yc); }
    }
    g.setColour (white.withAlpha (0.35f)); g.strokePath (spec, juce::PathStrokeType (1.0f));
    for (size_t i = 0; i < numEq; ++i)
    {
        if (! on[i]) continue;
        juce::Path fill (bandPath[i]);
        fill.lineTo (graph.getRight(), yOfDb (0)); fill.lineTo (graph.getX(), yOfDb (0)); fill.closeSubPath();
        g.setColour (bandCol[i].withAlpha (0.18f)); g.fillPath (fill);
        g.setColour (bandCol[i].withAlpha (0.8f)); g.strokePath (bandPath[i], juce::PathStrokeType (1.0f));
    }
    g.setColour (cyan); g.strokePath (curve, juce::PathStrokeType (2.0f));
    for (int i = 0; i < numEq; ++i)
    {
        const auto c = juce::Rectangle<float> (18, 18).withCentre (node (i));
        g.setColour (bandCol[i].withAlpha (on[(size_t) i] ? 1.0f : 0.35f)); g.fillEllipse (c);
        if (i == selected) { g.setColour (white); g.drawEllipse (c, 1.5f); }
        text (juce::String (i + 1), (int) c.getX(), (int) c.getY() + 1, 18, 11, bg, centre);
    }

    // Cruces (fijos)
    const int cross[] = { 180, 472, 765 };
    for (int b = 0; b < numComp; ++b)
    {
        const float l = b == 0 ? 20.0f : (float) cross[b - 1] - 40, r = b == 3 ? 925.0f : (float) cross[b] + 40;
        juce::Path s;
        s.startNewSubPath (l, b == 0 ? 370.0f : 398.0f);
        s.cubicTo (l + 40, b == 0 ? 370.0f : 398.0f, l + 40, 370, l + 80, 370);
        s.lineTo (r - 80, 370);
        s.cubicTo (r - 40, 370, r - 40, b == 3 ? 370.0f : 398.0f, r, b == 3 ? 370.0f : 398.0f);
        g.setColour (compCol[b]); g.strokePath (s, juce::PathStrokeType (1.5f));
    }
    const char* hz[] = { "120 Hz", "1 kHz", "6 kHz" };
    for (int i = 0; i < 3; ++i)
    {
        g.setColour (white.withAlpha (0.5f)); g.fillRect (cross[i] - 2, 372, 4, 20);
        text (hz[i], cross[i] - 30, 391, 60, 9, white, centre);
    }
    const char* bands[] = { "Low", "Low-Mid", "High-Mid", "High" };
    for (int b = 0; b < numComp; ++b)
    {
        const int x = 11 + b * 231;
        text (bands[b], x + 8, 404, 60, 11, compCol[b]);
        text ("GR", x + 36, 404, 24, 10, grey);
        const float gr = juce::jlimit (0.0f, 1.0f, proc.compGr[(size_t) b].load() / 18.0f);
        for (int ch = 0; ch < 2; ++ch)
        {
            g.setColour (juce::Colour (0xff12151a)); g.fillRect (x + 36 + ch * 9, 426, 7, 128);
            g.setColour (gold); g.fillRect (x + 36 + ch * 9, 426, 7, (int) (128 * gr));
        }
        if (b > 0) { g.setColour (white.withAlpha (0.12f)); g.drawVerticalLine (x - 1, 404, 570); }
    }

    // Seccion master
    text ("Unique Professional Master Section", 20, 581, 400, 12, white);
    text ("Stereo Widener / M-S", 20, 602, 190, 10, white);
    text ("Width", 22, 652, 180, 10, grey, centre);
    text ("Safe Ceiling / True Peak Limiter", 300, 588, 240, 10, white);
    text ("Harmonic Exciter", 550, 588, 110, 10, white, centre);
    text ("Input", 800, 668, 54, 10, grey, centre);
    text ("Output", 864, 668, 54, 10, grey, centre);
    g.setColour (white.withAlpha (0.12f));
    for (int x : { 290, 540, 662 }) g.drawVerticalLine (x, 600, 680);

    // Medidores
    text ("Master Metering", 955, 85, 160, 12, white);
    auto meter = [&] (int x, const char* name, float db, float lo)
    {
        const juce::Rectangle<float> r ((float) x, 130.0f, 24.0f, 330.0f);
        g.setColour (juce::Colour (0xff12151a)); g.fillRect (r);
        const float v = juce::jlimit (0.0f, 1.0f, (db - lo) / -lo);
        g.setGradientFill ({ gold, r.getX(), r.getY(), blue, r.getX(), r.getBottom(), false });
        g.fillRect (r.withTrimmedTop (r.getHeight() * (1.0f - v)));
        text (name, x - 8, 108, 40, 10, white, centre);
        text (juce::String (db, 1), x - 8, 464, 40, 10, white, centre);
    };
    meter (958, "Short", proc.lufsS.load(), -50);
    meter (1001, "Integ", proc.lufsI.load(), -50);
    meter (1044, "Out", juce::Decibels::gainToDecibels (proc.outPeak.load()), -60);
    meter (1087, "In", juce::Decibels::gainToDecibels (proc.inPeak.load()), -60);
    text ("True Peak max: " + juce::String (juce::Decibels::gainToDecibels (proc.truePeak.load()), 2), 945, 482, 180, 11, white, centre);
    text ("Limiter GR: " + juce::String (proc.limGr.load(), 1) + " dB", 945, 498, 180, 11, white, centre);

    text ("Phase", 945, 516, 180, 10, white, centre);
    g.setColour (grey); g.fillRect (965, 534, 140, 4);
    g.setColour (green); g.fillRect (1033.0f + 68.0f * proc.corr.load(), 529.0f, 4.0f, 14.0f);

    // Vectorscopio
    const float cx = 1035, cy = 615, rad = 62;
    g.setColour (white.withAlpha (0.15f)); g.drawEllipse (cx - rad, cy - rad, rad * 2, rad * 2, 1);
    g.drawLine (cx - 44, cy - 44, cx + 44, cy + 44); g.drawLine (cx - 44, cy + 44, cx + 44, cy - 44);
    g.setColour (cyan.withAlpha (0.6f));
    for (size_t i = 0; i < 2048; i += 4)
    {
        const float m = proc.scope[i].load (std::memory_order_relaxed), s = proc.scopeSide[i].load (std::memory_order_relaxed);
        g.fillRect (cx - juce::jlimit (-1.0f, 1.0f, s) * rad * 0.7f, cy - juce::jlimit (-1.0f, 1.0f, m) * rad * 0.7f, 1.5f, 1.5f);
    }
}

// ---------- Ventana redimensionable ----------
MultiMasterEditor::MultiMasterEditor (MultiMasterProcessor& p) : AudioProcessorEditor (p), panel (p)
{
    setLookAndFeel (&look);
    addAndMakeVisible (panel);

    float scale = p.apvts.state.getProperty ("uiScale", 0.0f);
    if (scale <= 0.0f)   // primera vez: ajustar a la pantalla
    {
        scale = 0.75f;
        if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
            scale = juce::jlimit (0.5f, 1.0f, juce::jmin (d->userArea.getWidth() * 0.75f / 1135.0f,
                                                          d->userArea.getHeight() * 0.72f / 694.0f));
    }
    setResizable (true, true);
    setResizeLimits (568, 347, 1703, 1041);
    getConstrainer()->setFixedAspectRatio (1135.0 / 694.0);
    setSize (juce::roundToInt (1135 * scale), juce::roundToInt (694 * scale));

    auto* stored = &p.apvts;
    panel.onSize = [this, stored]
    {
        const float current = getWidth() / 1135.0f;
        float next = 0.5f;
        for (float s : { 0.6f, 0.75f, 0.9f, 1.0f, 1.25f })
            if (s > current + 0.02f) { next = s; break; }
        setSize (juce::roundToInt (1135 * next), juce::roundToInt (694 * next));
        stored->state.setProperty ("uiScale", next, nullptr);
    };
}
MultiMasterEditor::~MultiMasterEditor() { setLookAndFeel (nullptr); }
void MultiMasterEditor::resized()
{
    const float s = getWidth() / 1135.0f;
    panel.setTransform (juce::AffineTransform::scale (s));
    if (isShowing()) static_cast<MultiMasterProcessor&> (processor).apvts.state.setProperty ("uiScale", s, nullptr);
}
