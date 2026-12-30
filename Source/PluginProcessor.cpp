#include "PluginProcessor.h"
#include "PluginEditor.h"

using APVTS = juce::AudioProcessorValueTreeState;
static juce::String eqId (int i, const char* s) { return "eq" + juce::String (i) + s; }
static juce::String cId (int i, const char* s)  { return "c" + juce::String (i) + s; }

APVTS::ParameterLayout MultiMasterProcessor::layout()
{
    APVTS::ParameterLayout l;
    auto f = [&l] (const juce::String& id, const juce::String& name, float lo, float hi, float def, float centre = 0)
    {
        juce::NormalisableRange<float> r (lo, hi, 0.01f);
        if (centre > 0) r.setSkewForCentre (centre);
        l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name, r, def));
    };
    auto b = [&l] (const juce::String& id, const juce::String& name, bool def)
    { l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id, 1 }, name, def)); };

    const float freqs[] = { 30, 90, 250, 600, 1500, 3500, 8000, 18000 };
    const int types[] = { 3, 1, 0, 0, 0, 0, 2, 4 };
    for (int i = 0; i < numEq; ++i)
    {
        const auto n = "EQ " + juce::String (i + 1) + " ";
        b (eqId (i, "on"), n + "On", i != 0 && i != 7);
        l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { eqId (i, "type"), 1 }, n + "Tipo",
               juce::StringArray { "Bell", "Low Shelf", "High Shelf", "High Pass", "Low Pass" }, types[i]));
        f (eqId (i, "f"), n + "Frecuencia", 20, 20000, freqs[i], 1000);
        f (eqId (i, "g"), n + "Ganancia", -15, 15, 0);
        f (eqId (i, "q"), n + "Q", 0.1f, 10, 0.71f, 1);
    }
    const char* bands[] = { "Low ", "Low-Mid ", "High-Mid ", "High " };
    for (int i = 0; i < numComp; ++i)
    {
        const juce::String n = bands[i];
        f (cId (i, "thr"), n + "Threshold", -60, 0, -18);
        f (cId (i, "ratio"), n + "Ratio", 1, 20, 1.5f, 4);
        f (cId (i, "att"), n + "Attack", 0.1f, 200, 25, 20);
        f (cId (i, "rel"), n + "Release", 10, 1000, 150, 150);
        f (cId (i, "knee"), n + "Knee", 0, 24, 6);
        f (cId (i, "makeup"), n + "Makeup", -6, 12, 0);
        b (cId (i, "byp"), n + "Bypass", false);
        b (cId (i, "solo"), n + "Solo", false);
        b (cId (i, "mute"), n + "Mute", false);
    }
    f ("width", "Width", 0, 2, 1);
    f ("mono", "Mono Bass Hz", 20, 300, 20);
    f ("exciter", "Exciter", 0, 1, 0);
    f ("thr", "Limiter Threshold", -18, 0, 0);
    f ("ceiling", "Ceiling", -12, -0.1f, -1);
    f ("release", "Limiter Release", 10, 500, 80, 80);
    f ("input", "Input", -18, 18, 0);
    f ("output", "Output", -18, 0, 0);
    b ("match", "Gain Match", false);
    b ("bypass", "Bypass", false);
    return l;
}

MultiMasterProcessor::MultiMasterProcessor()
    : AudioProcessor (BusesProperties().withInput ("In", juce::AudioChannelSet::stereo())
                                       .withOutput ("Out", juce::AudioChannelSet::stereo())),
      apvts (*this, nullptr, "STATE", layout())
{
    auto p = [this] (const juce::String& id) { return apvts.getRawParameterValue (id); };
    for (int i = 0; i < numEq; ++i)
        eqp[i] = { p (eqId (i, "on")), p (eqId (i, "type")), p (eqId (i, "f")), p (eqId (i, "g")), p (eqId (i, "q")) };
    for (int i = 0; i < numComp; ++i)
        cp[i] = { p (cId (i, "thr")), p (cId (i, "ratio")), p (cId (i, "att")), p (cId (i, "rel")), p (cId (i, "knee")),
                  p (cId (i, "makeup")), p (cId (i, "byp")), p (cId (i, "solo")), p (cId (i, "mute")) };
}

std::array<float, 6> MultiMasterProcessor::design (double s, int type, float f, float q, float gainDb)
{
    using C = juce::dsp::IIR::ArrayCoefficients<float>;
    f = juce::jmin (f, (float) s * 0.45f);
    const float g = juce::Decibels::decibelsToGain (gainDb);
    switch (type)
    {
        case 1:  return C::makeLowShelf (s, f, q, g);
        case 2:  return C::makeHighShelf (s, f, q, g);
        case 3:  return C::makeHighPass (s, f, q);
        case 4:  return C::makeLowPass (s, f, q);
        default: return C::makePeakFilter (s, f, q, g);
    }
}

void MultiMasterProcessor::updateEq()
{
    for (int i = 0; i < numEq; ++i)
        *eq[(size_t) i].state = design (sr, (int) eqp[i].type->load(), eqp[i].f->load(), eqp[i].q->load(), eqp[i].g->load());
}

void MultiMasterProcessor::prepareToPlay (double rate, int block)
{
    sr = rate; maxBlock = juce::jmax (1, block);
    const juce::dsp::ProcessSpec spec { rate, (juce::uint32) maxBlock, 2 };
    updateEq();
    for (auto& e : eq) { e.prepare (spec); e.reset(); }
    for (auto* x : { &x1, &x2, &x3, &apLow, &apHigh }) { x->prepare (spec); x->reset(); }
    x1.setCutoffFrequency (120); x2.setCutoffFrequency (1000); x3.setCutoffFrequency (6000);
    apLow.setType (juce::dsp::LinkwitzRileyFilterType::allpass);  apLow.setCutoffFrequency (6000);
    apHigh.setType (juce::dsp::LinkwitzRileyFilterType::allpass); apHigh.setCutoffFrequency (120);
    comp = {};

    os.initProcessing ((size_t) maxBlock); os.reset();
    tpOs.initProcessing ((size_t) maxBlock); tpOs.reset();
    const int look = (int) (rate * 0.005);          // lookahead fijo de 5 ms
    limiter.prepare (look * 4 + 1);
    const int latency = juce::roundToInt (os.getLatencyInSamples()) + look;
    setLatencySamples (latency);
    dryDelay.prepare (spec); dryDelay.setDelay ((float) latency); dryDelay.reset();
    dry.setSize (2, maxBlock); tpBuf.setSize (2, maxBlock);

    loudness.prepare (rate);
    for (auto* s : { &inG, &outG, &widthS, &excS, &bypS, &thrS }) s->reset (rate, 0.03);
    inG.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (get ("input")));
    outG.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (get ("output")));
    widthS.setCurrentAndTargetValue (get ("width")); excS.setCurrentAndTargetValue (get ("exciter"));
    bypS.setCurrentAndTargetValue (get ("bypass"));  thrS.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (-get ("thr")));
    for (int ch = 0; ch < 2; ++ch) { *excHp[ch].coefficients = juce::dsp::IIR::ArrayCoefficients<float>::makeHighPass (rate, 3000.0f); excHp[ch].reset(); }
    *sideHp.coefficients = juce::dsp::IIR::ArrayCoefficients<float>::makeHighPass (rate, 20.0f); sideHp.reset();
    dryPow = wetPow = 0; matchG = 1;
}

bool MultiMasterProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainInputChannelSet() == juce::AudioChannelSet::stereo()
        && l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void MultiMasterProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    juce::dsp::AudioBlock<float> block (buffer);
    for (size_t start = 0; start < block.getNumSamples(); start += (size_t) maxBlock)
        process (block.getSubBlock (start, juce::jmin ((size_t) maxBlock, block.getNumSamples() - start)));
}

void MultiMasterProcessor::process (juce::dsp::AudioBlock<float> block)
{
    const int n = (int) block.getNumSamples();
    float* L = block.getChannelPointer (0);
    float* R = block.getChannelPointer (1);
    if (resetMeters.exchange (false)) { loudness.reset(); truePeak = 0; }

    inG.setTargetValue (juce::Decibels::decibelsToGain (get ("input")));
    outG.setTargetValue (juce::Decibels::decibelsToGain (get ("output")));
    widthS.setTargetValue (get ("width")); excS.setTargetValue (get ("exciter"));
    bypS.setTargetValue (get ("bypass"));  thrS.setTargetValue (juce::Decibels::decibelsToGain (-get ("thr")));
    *sideHp.coefficients = juce::dsp::IIR::ArrayCoefficients<float>::makeHighPass (sr, get ("mono"));

    float ip = 0;
    for (int i = 0; i < n; ++i)
    {
        if (! std::isfinite (L[i])) L[i] = 0;
        if (! std::isfinite (R[i])) R[i] = 0;
        dryDelay.pushSample (0, L[i]); dryDelay.pushSample (1, R[i]);
        dry.setSample (0, i, dryDelay.popSample (0)); dry.setSample (1, i, dryDelay.popSample (1));
        const float g = inG.getNextValue();
        L[i] *= g; R[i] *= g;
        ip = juce::jmax (ip, std::abs (L[i]), std::abs (R[i]));
    }

    updateEq();
    juce::dsp::ProcessContextReplacing<float> ctx (block);
    for (int i = 0; i < numEq; ++i)
        if (eqp[i].on->load() > 0.5f) eq[(size_t) i].process (ctx);

    bool anySolo = false;
    float a[numComp], r[numComp], mk[numComp], gr[numComp] {};
    for (int b = 0; b < numComp; ++b)
    {
        anySolo = anySolo || cp[b].solo->load() > 0.5f;
        a[b] = 1.0f - std::exp (-1000.0f / (cp[b].att->load() * (float) sr));
        r[b] = 1.0f - std::exp (-1000.0f / (cp[b].rel->load() * (float) sr));
        mk[b] = juce::Decibels::decibelsToGain (cp[b].makeup->load());
    }

    for (int i = 0; i < n; ++i)
    {
        float band[numComp][2], out[2] {};
        for (int ch = 0; ch < 2; ++ch)
        {
            float lo, hi;
            x2.processSample (ch, block.getSample (ch, i), lo, hi);
            lo = apLow.processSample (ch, lo);
            hi = apHigh.processSample (ch, hi);
            x1.processSample (ch, lo, band[0][ch], band[1][ch]);
            x3.processSample (ch, hi, band[2][ch], band[3][ch]);
        }
        for (int b = 0; b < numComp; ++b)
        {
            float g = 1.0f;
            if (cp[b].byp->load() < 0.5f)
            {
                g = comp[(size_t) b].process (juce::jmax (std::abs (band[b][0]), std::abs (band[b][1])),
                        cp[b].thr->load(), cp[b].ratio->load(), cp[b].knee->load(), a[b], r[b]) * mk[b];
                gr[b] = juce::jmax (gr[b], comp[(size_t) b].env);
            }
            if (cp[b].mute->load() > 0.5f || (anySolo && cp[b].solo->load() < 0.5f)) g = 0;
            out[0] += band[b][0] * g; out[1] += band[b][1] * g;
        }

        // Excitador armónico (solo agudos)
        const float ex = excS.getNextValue();
        for (int ch = 0; ch < 2; ++ch)
        {
            const float h = excHp[ch].processSample (out[ch]);
            out[ch] += ex * 0.35f * std::tanh (3.0f * h);
        }
        // Mid/Side: anchura y graves en mono
        const float mid = 0.5f * (out[0] + out[1]);
        const float side = sideHp.processSample (0.5f * (out[0] - out[1])) * widthS.getNextValue();
        const float drive = thrS.getNextValue();
        L[i] = (mid + side) * drive;
        R[i] = (mid - side) * drive;
    }

    // Limitador con 4x oversampling
    const float ceiling = juce::Decibels::decibelsToGain (get ("ceiling"));
    const float relC = 1.0f - std::exp (-1000.0f / (get ("release") * (float) sr * 4.0f));
    auto up = os.processSamplesUp (block);
    float minG = 1.0f;
    for (size_t i = 0; i < up.getNumSamples(); ++i)
        minG = juce::jmin (minG, limiter.process (up.getChannelPointer (0)[i], up.getChannelPointer (1)[i], ceiling, relC));
    os.processSamplesDown (block);

    const bool match = get ("match") > 0.5f;
    float op = 0, lr = 0, ll = 0, rr = 0;
    int pos = scopePos.load();
    for (int i = 0; i < n; ++i)
    {
        // protección final: el filtro de bajada puede sobrepasar ligeramente el ceiling
        float wl = juce::jlimit (-ceiling, ceiling, L[i]), wr = juce::jlimit (-ceiling, ceiling, R[i]);
        const float dl = dry.getSample (0, i), dr = dry.getSample (1, i);
        dryPow += 0.00002f * (dl * dl + dr * dr - dryPow);
        wetPow += 0.00002f * (wl * wl + wr * wr - wetPow);
        const float target = match && wetPow > 1.0e-8f ? juce::jlimit (0.1f, 1.0f, std::sqrt (dryPow / wetPow)) : 1.0f;
        matchG += 0.0005f * (target - matchG);
        const float g = outG.getNextValue() * matchG, by = bypS.getNextValue();
        L[i] = wl * g * (1.0f - by) + dl * by;
        R[i] = wr * g * (1.0f - by) + dr * by;

        op = juce::jmax (op, std::abs (L[i]), std::abs (R[i]));
        lr += L[i] * R[i]; ll += L[i] * L[i]; rr += R[i] * R[i];
        loudness.push (L[i], R[i]);
        scope[(size_t) pos].store (0.5f * (L[i] + R[i]), std::memory_order_relaxed);
        scopeSide[(size_t) pos].store (0.5f * (L[i] - R[i]), std::memory_order_relaxed);
        pos = (pos + 1) & 2047;
        tpBuf.setSample (0, i, L[i]); tpBuf.setSample (1, i, R[i]);
    }
    scopePos = pos;

    auto tp = tpOs.processSamplesUp (juce::dsp::AudioBlock<float> (tpBuf).getSubBlock (0, (size_t) n));
    float t = truePeak.load();
    for (size_t ch = 0; ch < 2; ++ch)
        for (size_t i = 0; i < tp.getNumSamples(); ++i) t = juce::jmax (t, std::abs (tp.getChannelPointer (ch)[i]));
    truePeak = t;

    inPeak = ip; outPeak = op;
    lufsS = loudness.shortTerm; lufsI = loudness.integrated;
    corr = ll * rr > 1.0e-12f ? lr / std::sqrt (ll * rr) : 0.0f;
    limGr = -juce::Decibels::gainToDecibels (minG);
    for (int b = 0; b < numComp; ++b) compGr[(size_t) b] = gr[b];
}

const juce::String MultiMasterProcessor::getProgramName (int i)
{
    i = juce::jlimit (0, numPresets - 1, i);
    return juce::String (genres[i / numCategories].name) + " - " + categories[i % numCategories].name;
}

void MultiMasterProcessor::setCurrentProgram (int i)
{
    i = juce::jlimit (0, numPresets - 1, i);
    if (i != program) applyPreset (i);   // evita que el host borre ajustes al recargar
}

void MultiMasterProcessor::applyPreset (int i)
{
    program = juce::jlimit (0, numPresets - 1, i);
    const auto& g = genres[program / numCategories];
    const auto& c = categories[program % numCategories];
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (rp->paramID != "bypass" && rp->paramID != "match")
                rp->setValueNotifyingHost (rp->getDefaultValue());

    auto set = [this] (const juce::String& id, float v)
    { auto* p = apvts.getParameter (id); p->setValueNotifyingHost (p->convertTo0to1 (v)); };

    set ("eq0on", 1); set ("eq0f", 25);
    set ("eq1g", g.low + c.low); set ("eq2g", g.lowMid);
    set ("eq5g", g.presence + c.presence); set ("eq6g", g.air + c.air);
    const float att[] = { 1.4f, 1.0f, 0.7f, 0.4f }, thr[] = { 0, -1, -4, -7 };
    for (int b = 0; b < numComp; ++b)
    {
        set (cId (b, "thr"), c.thr + g.thr + thr[b]);
        set (cId (b, "ratio"), b == 0 ? c.ratio : 1.0f + (c.ratio - 1.0f) * 0.75f);
        set (cId (b, "att"), g.att * att[b]);
        set (cId (b, "rel"), g.rel * (b == 0 ? 1.3f : 1.0f));
        set (cId (b, "makeup"), c.makeup);
    }
    set ("width", g.width); set ("mono", 90); set ("exciter", c.exciter);
    set ("thr", -juce::jlimit (0.0f, 9.0f, c.drive + g.drive)); set ("ceiling", c.ceiling);
}

void MultiMasterProcessor::getStateInformation (juce::MemoryBlock& d)
{
    auto s = apvts.copyState();
    s.setProperty ("program", program, nullptr);
    if (auto xml = s.createXml()) copyXmlToBinary (*xml, d);
}

void MultiMasterProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            program = xml->getIntAttribute ("program", 0);
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
        }
}

juce::AudioProcessorEditor* MultiMasterProcessor::createEditor() { return new MultiMasterEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MultiMasterProcessor(); }
