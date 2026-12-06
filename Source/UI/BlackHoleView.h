#pragma once
#include "GalaxyTheme.h"
#include "../PluginProcessor.h"
#include "../Parameters/ParameterIDs.h"
#include <algorithm>
#include <array>
#include <memory>
#include <vector>
#include <cmath>

// =====================================================================================
//  TON 618  -  the whole interface is one living black hole.
//
//  Idle:      the hole breathes, the disk swirls, stars bend around it, orbiting waveforms drift.
//  Audio:     bass deforms the horizon and sends ripples, mids spin energy rings,
//             highs throw sparks and aurora arcs.
//  Hover:     the matching part of the accretion disk glows in that section's colour.
//  Click:     the hole rotates that section toward you, zooms, and the controls grow out of it.
//  Memory:    sections you touched stay energised and fade slowly (about a minute).
// =====================================================================================

namespace Cosmos
{
    // ---- Quality settings: lower these first if the window uses too much CPU ----
    constexpr int diskParticleCount = 900;
    constexpr int starCount         = 240;
    constexpr int maxSparks         = 420;

    constexpr int numSectors = 6;
    enum Sector { Osc = 0, Fx, Filter, Unison, Env, Lfo };

    constexpr float pi    = juce::MathConstants<float>::pi;
    constexpr float twoPi = juce::MathConstants<float>::twoPi;

    inline const char* sectorName (int s)
    {
        static const char* names[] = { "OSCILLATORS", "EFFECTS", "FILTER", "UNISON", "ENVELOPE", "LFO" };
        return names[juce::jlimit (0, numSectors - 1, s)];
    }

    // Where each section sits around the hole, in screen angles (0 = right, 90 = down)
    inline float sectorAngle (int s)
    {
        static const float deg[] = { -150.0f, -30.0f, 30.0f, 90.0f, 150.0f, -90.0f };
        return deg[juce::jlimit (0, numSectors - 1, s)] * pi / 180.0f;
    }

    inline juce::Colour sectorColour (int s)
    {
        switch (s)
        {
            case Osc:    return juce::Colour (0xff2ee6d6);   // turquoise
            case Fx:     return juce::Colour (0xffff2bd6);   // magenta
            case Filter: return juce::Colour (0xff9b6bff);   // purple
            case Unison: return juce::Colour (0xff4aa8ff);   // blue
            case Env:    return juce::Colour (0xffffc766);   // gold
            default:     return juce::Colour (0xffff5fb8);   // pink
        }
    }

    inline float wrapAngle (float a)
    {
        while (a > pi)     a -= twoPi;
        while (a <= -pi)   a += twoPi;
        return a;
    }

    inline float smooth (float x)
    {
        x = juce::jlimit (0.0f, 1.0f, x);
        return x * x * (3.0f - 2.0f * x);
    }

    inline float lerp (float a, float b, float t) { return a + (b - a) * t; }

    // Same order as the Oscillator class: 0 saw, 1 square, 2 triangle, 3 sine
    inline float waveShape (int wave, float phase)
    {
        switch (wave)
        {
            case 0:  return 2.0f * phase - 1.0f;
            case 1:  return phase < 0.5f ? 1.0f : -1.0f;
            case 2:  return 1.0f - 4.0f * std::abs (phase - 0.5f);
            default: return std::sin (twoPi * phase);
        }
    }

    inline juce::String spaced (const juce::String& s)
    {
        juce::String out;
        for (int i = 0; i < s.length(); ++i)
        {
            out << s.substring (i, i + 1);
            if (i < s.length() - 1)
                out << " ";
        }
        return out;
    }
}

class BlackHoleView : public juce::Component,
                      private juce::Timer
{
public:
    explicit BlackHoleView (NeonSynthAudioProcessor& p)
        : processor (p)
    {
        setOpaque (true);

        wave1 = param (ParamIDs::osc1Wave);   level1 = param (ParamIDs::osc1Level);
        wave2 = param (ParamIDs::osc2Wave);   level2 = param (ParamIDs::osc2Level);
        cutoffP = param (ParamIDs::filterCutoff);
        resoP   = param (ParamIDs::filterResonance);
        lfoWaveP = param (ParamIDs::lfoWave);
        lfoRateP = param (ParamIDs::lfoRate);
        lfoDepthP = param (ParamIDs::lfoDepth);
        attackP = param (ParamIDs::attack);   decayP = param (ParamIDs::decay);
        sustainP = param (ParamIDs::sustain); releaseP = param (ParamIDs::release);

        buildScene();
        buildControls();

        randomiseButton.setColour (juce::TextButton::buttonColourId, Galaxy::gold());
        randomiseButton.setColour (juce::TextButton::textColourOffId, juce::Colours::white);
        randomiseButton.onClick = [this] { randomiseSound(); };
        addAndMakeVisible (randomiseButton);

        lastTime = juce::Time::getMillisecondCounterHiRes() * 0.001;
        startTimerHz (120);
    }

    ~BlackHoleView() override { stopTimer(); }

    // ---------------------------------------------------------------------------------
    void resized() override
    {
        rebuildBackdrop();
        computeControlLayout();
        randomiseButton.setBounds (getWidth() - 160, 16, 130, 32);
        updateGeometry();
    }

    // ---------------------------------------------------------------------------------
    //  Mouse: hover a section to light it, click to fly into it, click the singularity to return
    // ---------------------------------------------------------------------------------
    void mouseMove (const juce::MouseEvent& e) override { updateHover (e.position); }

    void mouseExit (const juce::MouseEvent&) override
    {
        hoverSector = -1;
        setMouseCursor (juce::MouseCursor::NormalCursor);
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        const auto p = e.position;

        if (openTarget > 0.5f)
        {
            if (p.getDistanceFrom (centre) < horizon * 1.8f)
                closeSector();
            return;
        }

        const int s = sectorAt (p);
        if (s >= 0)
            openSector (s);
    }

    // ---------------------------------------------------------------------------------
    void paint (juce::Graphics& g) override
    {
        if (backdrop.isValid())
            g.drawImageAt (backdrop, 0, 0);
        else
            g.fillAll (Galaxy::ink());

        drawGeometry (g);
        drawStars (g);
        drawOscOrbits (g);
        drawEnvArms (g);
        drawHalo (g);
        drawDisk (g, false);
        drawMidRings (g);
        drawAurora (g);
        drawRipples (g);
        drawHorizon (g);
        drawDisk (g, true);
        drawFilterRing (g);
        drawLfo (g);
        drawSparks (g);
        drawLabels (g);
    }

private:
    // =================================================================================
    //  Controls (real parameters). They grow out of the hole when a section opens.
    // =================================================================================
    struct Ctl
    {
        int sector = 0, row = 0, order = 0;
        bool isSelector = false;

        juce::Slider slider;
        juce::ComboBox box;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sliderAtt;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> boxAtt;

        juce::Rectangle<int> finalMain, finalLabel;

        juce::Component& main()
        {
            return isSelector ? static_cast<juce::Component&> (box) : static_cast<juce::Component&> (slider);
        }
    };

    struct Watch { std::atomic<float>* p; float last; };

    std::atomic<float>* param (const char* id) { return processor.apvts.getRawParameterValue (id); }

    void watch (int sector, const char* id)
    {
        auto* p = param (id);
        watches[sector].push_back ({ p, p->load() });
    }

    void styleLabel (juce::Label& l, const juce::String& text, juce::Justification j)
    {
        l.setText (text, juce::dontSendNotification);
        l.setJustificationType (j);
        l.setColour (juce::Label::textColourId, Galaxy::gold().withAlpha (0.9f));
        l.setInterceptsMouseClicks (false, false);
    }

    void addKnob (int sector, int row, const juce::String& text, const char* id)
    {
        auto c = std::make_unique<Ctl>();
        c->sector = sector;
        c->row = row;

        c->slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        c->slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 16);
        styleLabel (c->label, text, juce::Justification::centred);

        addChildComponent (c->slider);
        addChildComponent (c->label);

        c->sliderAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
            processor.apvts, id, c->slider);

        watch (sector, id);
        ctls.push_back (std::move (c));
    }

    void addSelector (int sector, int row, const juce::String& text, const char* id,
                      const juce::StringArray& items)
    {
        auto c = std::make_unique<Ctl>();
        c->sector = sector;
        c->row = row;
        c->isSelector = true;

        c->box.addItemList (items, 1);   // items first, THEN the attachment
        styleLabel (c->label, text, juce::Justification::centred);

        addChildComponent (c->box);
        addChildComponent (c->label);

        c->boxAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
            processor.apvts, id, c->box);

        watch (sector, id);
        ctls.push_back (std::move (c));
    }

    void buildControls()
    {
        using namespace Cosmos;
        const juce::StringArray waves { "Saw", "Square", "Triangle", "Sine" };

        addSelector (Osc, 0, "OSC A  WAVE", ParamIDs::osc1Wave, waves);
        addKnob (Osc, 0, "OCTAVE", ParamIDs::osc1Octave);
        addKnob (Osc, 0, "DETUNE", ParamIDs::osc1Fine);
        addKnob (Osc, 0, "LEVEL",  ParamIDs::osc1Level);

        addSelector (Osc, 1, "OSC B  WAVE", ParamIDs::osc2Wave, waves);
        addKnob (Osc, 1, "OCTAVE", ParamIDs::osc2Octave);
        addKnob (Osc, 1, "DETUNE", ParamIDs::osc2Fine);
        addKnob (Osc, 1, "LEVEL",  ParamIDs::osc2Level);

        addKnob (Filter, 0, "CUTOFF",    ParamIDs::filterCutoff);
        addKnob (Filter, 0, "RESONANCE", ParamIDs::filterResonance);
        addKnob (Filter, 1, "ENV ATTACK",  ParamIDs::fenvAttack);
        addKnob (Filter, 1, "ENV DECAY",   ParamIDs::fenvDecay);
        addKnob (Filter, 1, "ENV SUSTAIN", ParamIDs::fenvSustain);
        addKnob (Filter, 1, "ENV RELEASE", ParamIDs::fenvRelease);
        addKnob (Filter, 1, "ENV AMOUNT",  ParamIDs::fenvAmount);

        addKnob (Unison, 0, "VOICES", ParamIDs::unisonVoices);
        addKnob (Unison, 0, "DETUNE", ParamIDs::unisonDetune);
        addKnob (Unison, 0, "WIDTH",  ParamIDs::unisonSpread);

        addKnob (Env, 0, "ATTACK",  ParamIDs::attack);
        addKnob (Env, 0, "DECAY",   ParamIDs::decay);
        addKnob (Env, 0, "SUSTAIN", ParamIDs::sustain);
        addKnob (Env, 0, "RELEASE", ParamIDs::release);
        addKnob (Env, 0, "OUTPUT",  ParamIDs::gain);

        addSelector (Lfo, 0, "WAVE", ParamIDs::lfoWave, waves);
        addKnob (Lfo, 0, "RATE",  ParamIDs::lfoRate);
        addKnob (Lfo, 0, "DEPTH", ParamIDs::lfoDepth);

        int counters[numSectors] {};
        for (auto& c : ctls)
            c->order = counters[c->sector]++;
    }

    // Where every control ends up once its section is fully open
    void computeControlLayout()
    {
        const int W = getWidth(), H = getHeight();
        const int cellW = 130, cellH = 150;
        const int areaTop = (int) ((float) H * 0.53f);
        const int areaH = H - areaTop - 30;

        for (int s = 0; s < Cosmos::numSectors; ++s)
        {
            std::vector<std::vector<Ctl*>> rows;
            for (auto& c : ctls)
            {
                if (c->sector != s)
                    continue;

                while ((int) rows.size() <= c->row)
                    rows.emplace_back();

                rows[(size_t) c->row].push_back (c.get());
            }

            const int totalH = (int) rows.size() * cellH;
            const int y0 = areaTop + (areaH - totalH) / 2;

            for (size_t r = 0; r < rows.size(); ++r)
            {
                const int n = (int) rows[r].size();
                const int x0 = (W - n * cellW) / 2;

                for (int i = 0; i < n; ++i)
                {
                    auto* c = rows[r][(size_t) i];
                    const int x = x0 + i * cellW;
                    const int y = y0 + (int) r * cellH;

                    c->finalLabel = { x, y, cellW, 16 };
                    c->finalMain = c->isSelector ? juce::Rectangle<int> (x + 10, y + 16 + 50, cellW - 20, 30)
                                                 : juce::Rectangle<int> (x + 5, y + 16, cellW - 10, cellH - 18);
                }
            }
        }
    }

    // Controls grow out of the singularity (and are reabsorbed on the way back)
    void updateControls()
    {
        const float reveal = Cosmos::smooth ((openAmount - 0.40f) / 0.60f);
        const float labelFade = Cosmos::smooth ((openAmount - 0.75f) / 0.25f);

        for (auto& c : ctls)
        {
            float local = 0.0f;
            if (c->sector == activeSector)
                local = Cosmos::smooth (reveal * 1.6f - (float) c->order * 0.10f);

            const bool show = local > 0.02f;
            auto& main = c->main();

            main.setVisible (show);
            c->label.setVisible (show && labelFade * local > 0.02f);

            if (! show)
                continue;

            auto grow = [&] (juce::Rectangle<int> target)
            {
                const auto t = target.toFloat();
                const float cx = Cosmos::lerp (centre.x, t.getCentreX(), local);
                const float cy = Cosmos::lerp (centre.y, t.getCentreY(), local);
                const float w = juce::jmax (6.0f, t.getWidth() * (0.12f + 0.88f * local));
                const float h = juce::jmax (6.0f, t.getHeight() * (0.12f + 0.88f * local));
                return juce::Rectangle<float> (cx - w * 0.5f, cy - h * 0.5f, w, h).toNearestInt();
            };

            main.setBounds (grow (c->finalMain));
            main.setAlpha (local);
            c->label.setBounds (grow (c->finalLabel));
            c->label.setAlpha (labelFade * local);
        }
    }

    // =================================================================================
    //  Opening and closing a section
    // =================================================================================
    void openSector (int s)
    {
        if (openTarget > 0.5f || openAmount > 0.15f)
            return;

        activeSector = s;
        openTarget = 1.0f;
        memory[s] = juce::jmax (memory[s], 0.6f);

        viewRot = Cosmos::wrapAngle (viewRot);
        targetRot = viewRot + Cosmos::wrapAngle (Cosmos::pi * 0.5f - Cosmos::sectorAngle (s) - viewRot);

        for (auto& c : ctls)
            if (c->sector == s)
                spawnBurst (centre, c->finalMain.getCentre().toFloat(), Cosmos::sectorColour (s), 8, 0.8f);
    }

    void closeSector()
    {
        if (openTarget < 0.5f)
            return;

        openTarget = 0.0f;
        viewRot = Cosmos::wrapAngle (viewRot);
        targetRot = 0.0f;

        for (auto& c : ctls)
            if (c->sector == activeSector)
                spawnBurst (c->finalMain.getCentre().toFloat(), centre, Cosmos::sectorColour (activeSector), 8, 0.7f);
    }

    int sectorAt (juce::Point<float> p) const
    {
        const float nx = (p.x - centre.x) / 380.0f;
        const float ny = (p.y - centre.y) / 270.0f;
        const float d = std::sqrt (nx * nx + ny * ny);
        if (d < 0.22f || d > 1.2f)
            return -1;

        const float ang = std::atan2 (ny, nx);
        int best = -1;
        float bestDiff = 10.0f;

        for (int s = 0; s < Cosmos::numSectors; ++s)
        {
            const float diff = std::abs (Cosmos::wrapAngle (ang - (Cosmos::sectorAngle (s) + viewRot)));
            if (diff < bestDiff) { bestDiff = diff; best = s; }
        }

        return best;
    }

    void updateHover (juce::Point<float> p)
    {
        if (openTarget > 0.5f)
        {
            hoverSector = -1;
            setMouseCursor (p.getDistanceFrom (centre) < horizon * 1.8f ? juce::MouseCursor::PointingHandCursor
                                                                        : juce::MouseCursor::NormalCursor);
            return;
        }

        hoverSector = openAmount < 0.15f ? sectorAt (p) : -1;
        setMouseCursor (hoverSector >= 0 ? juce::MouseCursor::PointingHandCursor
                                         : juce::MouseCursor::NormalCursor);
    }

    // =================================================================================
    //  Scene data
    // =================================================================================
    struct DiskDot { float r, theta, omega, size, bright, jitter; juce::Colour base; };
    struct DotDraw { float x, y, size, alpha; juce::Colour colour; bool front; };
    struct Star    { float ox, oy, size, phase, bright; };
    struct Spark   { float x, y, vx, vy, life, maxLife, size; juce::Colour colour; };
    struct Ripple  { float born; };

    void buildScene()
    {
        juce::Random r (618);

        disk.reserve ((size_t) Cosmos::diskParticleCount);
        for (int i = 0; i < Cosmos::diskParticleCount; ++i)
        {
            const float u = r.nextFloat();
            DiskDot d;
            d.r = 1.5f + 3.1f * std::pow (u, 1.4f);                 // in horizon radii
            d.theta = r.nextFloat() * Cosmos::twoPi;
            d.omega = 0.55f / std::pow (d.r / 1.5f, 1.5f);          // inner dust orbits faster
            d.size = 1.0f + 1.8f * (1.0f - u) * r.nextFloat() + 0.4f;
            d.bright = 0.4f + 0.6f * (1.0f - u);
            d.jitter = (r.nextFloat() - 0.5f) * 0.12f;
            d.base = Galaxy::gold().interpolatedWith (Galaxy::pink(), juce::jlimit (0.0f, 1.0f, (d.r - 1.5f) / 1.8f))
                                   .interpolatedWith (Galaxy::violet(), juce::jlimit (0.0f, 1.0f, (d.r - 3.0f) / 1.6f));
            disk.push_back (d);
        }

        diskDraw.reserve (disk.size() + disk.size() / 3 + 8);

        stars.reserve ((size_t) Cosmos::starCount);
        for (int i = 0; i < Cosmos::starCount; ++i)
            stars.push_back ({ r.nextFloat() * 2.0f - 1.0f, r.nextFloat() * 2.0f - 1.0f,
                               0.7f + 1.5f * r.nextFloat(), r.nextFloat() * 6.28f,
                               0.3f + 0.7f * r.nextFloat() });

        sparks.reserve ((size_t) Cosmos::maxSparks);
    }

    void rebuildBackdrop()
    {
        const int w = getWidth(), h = getHeight();
        if (w < 50 || h < 50)
        {
            backdrop = {};
            return;
        }

        backdrop = juce::Image (juce::Image::RGB, w, h, true);
        juce::Graphics g (backdrop);
        const float fw = (float) w, fh = (float) h;

        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff020108), 0.0f, 0.0f,
                                                 juce::Colour (0xff0a0620), 0.0f, fh, false));
        g.fillAll();

        auto cloud = [&] (float fx, float fy, float fr, juce::Colour c, float alpha)
        {
            const float cx = fx * fw, cy = fy * fh, r = fr * juce::jmax (fw, fh);
            g.setGradientFill (juce::ColourGradient (c.withAlpha (alpha), cx, cy, c.withAlpha (0.0f), cx + r, cy, true));
            g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
        };

        cloud (0.12f, 0.20f, 0.45f, Galaxy::violet(), 0.20f);
        cloud (0.90f, 0.80f, 0.45f, Galaxy::blue(),   0.16f);
        cloud (0.85f, 0.15f, 0.35f, Galaxy::pink(),   0.10f);
        cloud (0.20f, 0.90f, 0.35f, juce::Colour (0xff22d3c5), 0.07f);

        g.setGradientFill (juce::ColourGradient (juce::Colours::transparentBlack, fw * 0.5f, fh * 0.5f,
                                                 juce::Colours::black.withAlpha (0.6f), 0.0f, 0.0f, true));
        g.fillAll();
    }

    // =================================================================================
    //  Per-frame update
    // =================================================================================
    void timerCallback() override
    {
        const double now = juce::Time::getMillisecondCounterHiRes() * 0.001;
        const float dt = (float) juce::jlimit (0.0, 0.1, now - lastTime);
        lastTime = now;
        time += dt;

        analyseAudio();
        updateMemory (dt);

        openAmount += (openTarget - openAmount) * (1.0f - std::exp (-dt * 3.2f));
        if (openTarget < 0.5f && openAmount < 0.02f)
        {
            openAmount = 0.0f;
            activeSector = -1;
        }

        viewRot += (targetRot - viewRot) * (1.0f - std::exp (-dt * 3.4f));

        for (int s = 0; s < Cosmos::numSectors; ++s)
        {
            const float target = (hoverSector == s && openAmount < 0.2f) ? 1.0f : 0.0f;
            hover[s] += (target - hover[s]) * (1.0f - std::exp (-dt * 8.0f));
        }

        updateGeometry();
        updateEnergySimulations (dt);

        for (auto& d : disk)
            d.theta = std::fmod (d.theta + d.omega * dt * (1.0f + 0.6f * bass), Cosmos::twoPi);

        updateSparks (dt);
        buildDiskDraw();
        updateControls();

        repaint();
    }

    void updateGeometry()
    {
        easeOpen = Cosmos::smooth (openAmount);
        scale = Cosmos::lerp (1.0f, 0.55f, easeOpen);

        const float W = (float) getWidth(), H = (float) getHeight();
        centre = { W * 0.5f, Cosmos::lerp (H * 0.46f, H * 0.25f, easeOpen) };

        const float breath = 1.0f + 0.03f * std::sin (time * 0.55f) + 0.02f * std::sin (time * 0.93f + 1.3f);
        horizon = 56.0f * scale * breath * (1.0f + 0.07f * bass);

        const float reso = juce::jlimit (0.0f, 1.0f, resoP->load());
        const float instab = reso * reso;
        shake = { (rng.nextFloat() - 0.5f) * 2.0f * instab * 2.5f * scale,
                  (rng.nextFloat() - 0.5f) * 2.0f * instab * 2.5f * scale };
    }

    float glowLevel (int s) const
    {
        return juce::jmax (hover[s] * 0.95f, memory[s] * 0.55f, activeSector == s ? easeOpen : 0.0f);
    }

    // Splits the recent output into bass / mid / high energy with cheap one-pole filters
    void analyseAudio()
    {
        constexpr int n = 1024;
        processor.getScopeData (bufL.data(), bufR.data(), n);
        Galaxy::scrub (bufL.data(), n);
        Galaxy::scrub (bufR.data(), n);

        double sr = processor.getSampleRate();
        if (sr <= 0.0)
            sr = 44100.0;

        const float a1 = 1.0f - std::exp ((float) (-Cosmos::twoPi * 150.0 / sr));
        const float a2 = 1.0f - std::exp ((float) (-Cosmos::twoPi * 2000.0 / sr));

        float y1 = 0.0f, y2 = 0.0f, sb = 0.0f, sm = 0.0f, sh = 0.0f;
        int count = 0;

        for (int i = 0; i < n; ++i)
        {
            const float x = 0.5f * (bufL[(size_t) i] + bufR[(size_t) i]);
            y1 += a1 * (x - y1);
            y2 += a2 * (x - y2);

            if (i >= 128)   // skip the filters' start-up
            {
                const float b = y1, m = y2 - y1, h = x - y2;
                sb += b * b;  sm += m * m;  sh += h * h;
                ++count;
            }
        }

        auto level = [count] (float sumSq, float gain)
        {
            return juce::jlimit (0.0f, 1.0f, std::sqrt (sumSq / (float) juce::jmax (1, count)) * gain);
        };

        const float tb = level (sb, 6.0f), tm = level (sm, 8.0f), th = level (sh, 14.0f);
        const float prevBass = bass;

        bass += (tb - bass) * (tb > bass ? 0.5f : 0.12f);
        mid  += (tm - mid)  * (tm > mid  ? 0.4f : 0.10f);
        high += (th - high) * (th > high ? 0.5f : 0.15f);

        // A kick sends a ripple through spacetime
        if (bass > 0.10f && bass > prevBass * 1.12f && time - lastRippleTime > 0.2f)
        {
            lastRippleTime = time;
            if (ripples.size() < 8)
                ripples.push_back ({ time });
        }

        ripples.erase (std::remove_if (ripples.begin(), ripples.end(),
                                       [this] (const Ripple& r) { return time - r.born > 1.8f; }),
                       ripples.end());
    }

    // Touched sections stay energised and fade slowly (time constant about 45 s)
    void updateMemory (float dt)
    {
        for (int s = 0; s < Cosmos::numSectors; ++s)
        {
            bool touched = false;
            for (auto& w : watches[s])
            {
                const float v = w.p->load();
                if (std::abs (v - w.last) > 1.0e-5f)
                {
                    touched = true;
                    w.last = v;
                }
            }

            if (touched)
                memory[s] = 1.0f;
            else
            {
                memory[s] *= std::exp (-dt / 45.0f);
                if (memory[s] < 0.003f)
                    memory[s] = 0.0f;
            }
        }
    }

    // Phases for the orbiting objects, plus a looping ADSR driven by the real envelope knobs
    void updateEnergySimulations (float dt)
    {
        oscPhase[0] = std::fmod (oscPhase[0] + dt * 0.04f, 1.0f);
        oscPhase[1] = std::fmod (oscPhase[1] + dt * 0.03f, 1.0f);

        const float rate = juce::jlimit (0.05f, 20.0f, lfoRateP->load());
        lfoPhase = std::fmod (lfoPhase + dt * rate * 0.12f, 1.0f);

        auto vis = [] (float s) { return 0.12f + 1.1f * (s / (s + 0.8f)); };
        const float A = vis (attackP->load()), D = vis (decayP->load()), R = vis (releaseP->load());
        const float H = 0.9f, rest = 0.5f;
        const float S = juce::jlimit (0.0f, 1.0f, sustainP->load());
        const float T = A + D + H + R + rest;

        envClock = std::fmod (envClock + dt, T);
        const float t = envClock;

        if (t < A)              { envSeg = 0; envU = t / A;                 envValue = envU; }
        else if (t < A + D)     { envSeg = 1; envU = (t - A) / D;           envValue = 1.0f - (1.0f - S) * envU; }
        else if (t < A + D + H) { envSeg = 2; envU = (t - A - D) / H;       envValue = S; }
        else if (t < A + D + H + R) { envSeg = 3; envU = (t - A - D - H) / R; envValue = S * (1.0f - envU); }
        else                    { envSeg = -1; envU = 0.0f;                  envValue = 0.0f; }
    }

    void spawnBurst (juce::Point<float> from, juce::Point<float> to, juce::Colour c, int n, float life)
    {
        for (int i = 0; i < n; ++i)
        {
            if ((int) sparks.size() >= Cosmos::maxSparks)
                return;

            const float jx = (rng.nextFloat() - 0.5f) * 14.0f, jy = (rng.nextFloat() - 0.5f) * 14.0f;
            Spark s;
            s.x = from.x + jx;
            s.y = from.y + jy;
            s.vx = (to.x - from.x) / life + (rng.nextFloat() - 0.5f) * 40.0f;
            s.vy = (to.y - from.y) / life + (rng.nextFloat() - 0.5f) * 40.0f;
            s.life = s.maxLife = life * (0.8f + 0.4f * rng.nextFloat());
            s.size = 1.5f + 2.0f * rng.nextFloat();
            s.colour = c;
            sparks.push_back (s);
        }
    }

    void updateSparks (float dt)
    {
        // Highs throw neon dust
        sparkAcc += high * 220.0f * dt;
        int spawned = 0;
        while (sparkAcc >= 1.0f && spawned < 6 && (int) sparks.size() < Cosmos::maxSparks)
        {
            sparkAcc -= 1.0f;
            ++spawned;

            const float a = rng.nextFloat() * Cosmos::twoPi;
            const float rr = horizon * (2.6f + rng.nextFloat() * 1.2f);
            const float speed = 40.0f + 80.0f * rng.nextFloat();

            Spark s;
            s.x = centre.x + std::cos (a) * rr;
            s.y = centre.y + std::sin (a) * rr * 0.7f;
            s.vx = std::cos (a) * speed * 0.6f - std::sin (a) * speed * 0.5f;
            s.vy = std::sin (a) * speed * 0.6f + std::cos (a) * speed * 0.5f;
            s.life = s.maxLife = 0.9f + 0.7f * rng.nextFloat();
            s.size = 1.2f + 1.8f * rng.nextFloat();

            const int pick = rng.nextInt (3);
            s.colour = pick == 0 ? Cosmos::sectorColour (Cosmos::Osc)
                     : pick == 1 ? Cosmos::sectorColour (Cosmos::Fx)
                                 : juce::Colours::white;
            sparks.push_back (s);
        }
        if (sparkAcc > 8.0f)
            sparkAcc = 0.0f;

        for (auto& s : sparks)
        {
            s.x += s.vx * dt;
            s.y += s.vy * dt;
            s.life -= dt;
        }

        sparks.erase (std::remove_if (sparks.begin(), sparks.end(),
                                      [] (const Spark& s) { return s.life <= 0.0f; }),
                      sparks.end());
    }

    // Positions, colours and glow for every disk particle, worked out once per frame
    void buildDiskDraw()
    {
        diskDraw.clear();

        float ca[Cosmos::numSectors], sa[Cosmos::numSectors], lvl[Cosmos::numSectors];
        for (int s = 0; s < Cosmos::numSectors; ++s)
        {
            const float a = Cosmos::sectorAngle (s) + viewRot;
            ca[s] = std::cos (a);
            sa[s] = std::sin (a);
            lvl[s] = glowLevel (s);
        }

        for (size_t i = 0; i < disk.size(); ++i)
        {
            const auto& d = disk[i];
            const float cth = std::cos (d.theta), sth = std::sin (d.theta);
            const float rr = d.r * horizon;

            const float x = centre.x + rr * cth;
            const float y = centre.y + rr * sth * diskSquash + d.jitter * horizon;

            // Which lit section is this dust passing through?
            int best = -1;
            float bestV = 0.0f;
            for (int s = 0; s < Cosmos::numSectors; ++s)
            {
                if (lvl[s] <= 0.01f)
                    continue;

                const float c = cth * ca[s] + sth * sa[s];
                const float w = Cosmos::smooth ((c - 0.80f) / 0.20f) * lvl[s];
                if (w > bestV) { bestV = w; best = s; }
            }

            float alpha = juce::jlimit (0.0f, 1.0f, 0.22f + 0.55f * d.bright + 0.55f * bestV);
            auto colour = d.base;
            if (best >= 0)
                colour = colour.interpolatedWith (Cosmos::sectorColour (best), juce::jlimit (0.0f, 1.0f, bestV * 1.3f));

            const float size = d.size * scale * (1.0f + 0.9f * bestV);
            diskDraw.push_back ({ x, y, size, alpha, colour, sth > 0.0f });

            // Gravitational lensing: light from behind the hole bends into a halo around it
            if (i % 3 == 0 && sth < 0.0f)
            {
                const float rl = horizon * (1.28f + (d.r - 1.5f) * 0.10f);
                diskDraw.push_back ({ centre.x + rl * cth * 0.95f, centre.y + rl * sth * 0.95f,
                                      size * 0.9f, alpha * 0.8f, colour, false });
            }
        }
    }

    // =================================================================================
    //  Drawing
    // =================================================================================
    // Faint sacred geometry that comes and goes, like the synth revealing secrets
    void drawGeometry (juce::Graphics& g) const
    {
        float avgMemory = 0.0f;
        for (int s = 0; s < Cosmos::numSectors; ++s)
            avgMemory += memory[s] / (float) Cosmos::numSectors;

        const float slow = (0.5f + 0.5f * std::sin (time * 0.08f)) * (0.5f + 0.5f * std::sin (time * 0.031f + 1.0f));
        const float vis = juce::jlimit (0.0f, 0.22f, 0.03f + 0.12f * slow + 0.12f * mid + 0.08f * avgMemory);
        if (vis < 0.01f)
            return;

        juce::Path p1, p2;

        for (int k = 0; k < 2; ++k)
        {
            const float rad = horizon * (2.6f + 1.3f * (float) k);
            const float rot = time * 0.02f * (k == 0 ? 1.0f : -1.0f) + viewRot * 0.5f;

            for (int tri = 0; tri < 2; ++tri)
            {
                for (int v = 0; v < 3; ++v)
                {
                    const float a = rot + (float) tri * Cosmos::pi / 3.0f + (float) v * Cosmos::twoPi / 3.0f;
                    const float px = rad * std::cos (a), py = rad * std::sin (a);
                    if (v == 0) p1.startNewSubPath (px, py); else p1.lineTo (px, py);
                }
                p1.closeSubPath();
            }
        }

        // Flower-of-life circles
        const float cr = horizon * 1.3f;
        p2.addEllipse (-cr, -cr, cr * 2.0f, cr * 2.0f);
        for (int k = 0; k < 6; ++k)
        {
            const float a = (float) k * Cosmos::pi / 3.0f + time * 0.015f;
            p2.addEllipse (cr * std::cos (a) - cr, cr * std::sin (a) - cr, cr * 2.0f, cr * 2.0f);
        }
        p2.addEllipse (-cr * 3.0f, -cr * 3.0f, cr * 6.0f, cr * 6.0f);

        const auto move = juce::AffineTransform::translation (centre.x, centre.y);
        g.setColour (Galaxy::violet().withAlpha (vis));
        g.strokePath (p1, juce::PathStrokeType (1.0f), move);
        g.setColour (Cosmos::sectorColour (Cosmos::Osc).withAlpha (vis * 0.8f));
        g.strokePath (p2, juce::PathStrokeType (1.0f), move);
    }

    // Stars bend around the hole; bass stretches the ones nearby
    void drawStars (juce::Graphics& g) const
    {
        const float W = (float) getWidth(), H = (float) getHeight();
        const float psi = viewRot * 0.35f + time * 0.004f;
        const float cp = std::cos (psi), sp = std::sin (psi);
        const float warp = 4.0f * openAmount * (1.0f - openAmount);   // peaks mid-transition: space warps
        const float re = (70.0f + 130.0f * warp + 70.0f * bass) * scale;

        for (const auto& s : stars)
        {
            const float ox = s.ox * cp - s.oy * sp;
            const float oy = s.ox * sp + s.oy * cp;
            const float dx = ox * W * 0.62f, dy = oy * H * 0.62f;
            const float r = std::sqrt (dx * dx + dy * dy) + 0.001f;
            const float rApp = r + (re * re) / (r + 2.0f * re) * 0.75f;
            if (rApp < horizon * 1.15f)
                continue;

            const float ux = dx / r, uy = dy / r;
            const float ax = centre.x + ux * rApp, ay = centre.y + uy * rApp;
            const float twinkle = 0.6f + 0.4f * std::sin (time * (0.8f + s.phase * 0.3f) + s.phase * 10.0f);
            const float alpha = juce::jlimit (0.0f, 1.0f, s.bright * twinkle);

            const float nearness = re / (r + re);
            const float stretch = nearness * (2.0f + bass * 14.0f) * scale;

            g.setColour (juce::Colours::white.withAlpha (alpha));
            if (stretch > 1.4f)
                g.drawLine (ax - ux * stretch * 0.5f, ay - uy * stretch * 0.5f,
                            ax + ux * stretch * 0.5f, ay + uy * stretch * 0.5f, s.size * 0.9f);
            else
                g.fillRect (ax, ay, s.size, s.size);
        }
    }

    // Each oscillator is a waveform in orbit, with a moon whose shape follows the wave type
    void drawOscOrbits (juce::Graphics& g) const
    {
        const float emph = glowLevel (Cosmos::Osc);

        auto orbit = [&] (float baseRadius, int waveIdx, float lvl, float phase, juce::Colour c, int cycles, float spin)
        {
            const float r0 = baseRadius * scale;
            const float amp = 7.0f * scale * (0.6f + lvl);
            const float tilt = -0.25f;
            const float ct = std::cos (tilt), st = std::sin (tilt);

            auto place = [&] (float angle, float radius)
            {
                const float x = radius * std::cos (angle);
                const float y = radius * std::sin (angle) * 0.55f;
                return juce::Point<float> (centre.x + x * ct - y * st, centre.y + x * st + y * ct);
            };

            juce::Path p;
            constexpr int N = 140;
            for (int i = 0; i <= N; ++i)
            {
                const float a = (float) i * Cosmos::twoPi / (float) N;
                const float cyc = std::fmod (a / Cosmos::twoPi * (float) cycles + phase * (float) cycles, 1.0f);
                const auto pt = place (a, r0 + amp * Cosmos::waveShape (waveIdx, cyc));
                if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
            }
            p.closeSubPath();

            const float intensity = juce::jlimit (0.0f, 1.0f, 0.22f + 0.55f * lvl + 0.35f * emph);
            Galaxy::glowStroke (g, p, c.withMultipliedAlpha (intensity), 1.5f);

            // The moon
            const auto moon = place (phase * Cosmos::twoPi * spin, r0);
            const float m = 6.0f * scale;
            juce::Path shape;
            switch (waveIdx)
            {
                case 0:  shape.addTriangle (moon.x - m, moon.y + m, moon.x + m, moon.y + m, moon.x + m, moon.y - m); break;
                case 1:  shape.addRectangle (moon.x - m * 0.8f, moon.y - m * 0.8f, m * 1.6f, m * 1.6f); break;
                case 2:  shape.addTriangle (moon.x, moon.y - m, moon.x - m, moon.y + m * 0.8f, moon.x + m, moon.y + m * 0.8f); break;
                default: shape.addEllipse (moon.x - m * 0.8f, moon.y - m * 0.8f, m * 1.6f, m * 1.6f); break;
            }
            g.setColour (c.withAlpha (0.35f));
            g.fillEllipse (moon.x - m * 1.8f, moon.y - m * 1.8f, m * 3.6f, m * 3.6f);
            g.setColour (c.brighter (0.5f));
            g.fillPath (shape);
        };

        orbit (100.0f, (int) wave1->load(), juce::jlimit (0.0f, 1.0f, level1->load()), oscPhase[0],
               Cosmos::sectorColour (Cosmos::Osc), 6, 1.0f);
        orbit (130.0f, (int) wave2->load(), juce::jlimit (0.0f, 1.0f, level2->load()), oscPhase[1],
               Cosmos::sectorColour (Cosmos::Fx), 8, -1.0f);
    }

    // Four streams of energy: attack rushes out, decay collapses back, sustain holds a ring, release trails off
    void drawEnvArms (juce::Graphics& g) const
    {
        const float glow = glowLevel (Cosmos::Env);
        const auto colour = Cosmos::sectorColour (Cosmos::Env);
        const float S = juce::jlimit (0.0f, 1.0f, sustainP->load());

        auto armPoint = [&] (int arm, float u)
        {
            const float rad = horizon * (1.3f + u * 2.4f);
            const float ang = (float) arm * Cosmos::pi * 0.5f + u * 1.1f * Cosmos::pi + time * 0.05f;
            return juce::Point<float> (centre.x + rad * std::cos (ang), centre.y + rad * std::sin (ang) * 0.9f);
        };

        for (int arm = 0; arm < 4; ++arm)
        {
            juce::Path p;
            for (int i = 0; i <= 28; ++i)
            {
                const auto pt = armPoint (arm, (float) i / 28.0f);
                if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
            }

            const bool active = envSeg == arm;
            const float base = 0.08f + 0.40f * glow + (active ? 0.30f : 0.0f);
            g.setColour (colour.withAlpha (juce::jlimit (0.0f, 1.0f, base)));
            g.strokePath (p, juce::PathStrokeType (1.2f));

            if (! active || arm == 2)
                continue;

            const int trail = arm == 3 ? juce::jlimit (2, 9, 2 + (int) (releaseP->load() * 3.0f)) : 3;
            for (int k = 0; k < trail; ++k)
            {
                float u = arm == 1 ? 1.0f - envU : envU;
                u = juce::jlimit (0.0f, 1.0f, u - (arm == 1 ? -1.0f : 1.0f) * (float) k * 0.05f);
                const auto pt = armPoint (arm, u);
                const float a = 0.9f * (1.0f - (float) k / (float) trail);
                g.setColour (colour.withAlpha (0.25f * a));
                g.fillEllipse (pt.x - 6.0f, pt.y - 6.0f, 12.0f, 12.0f);
                g.setColour (juce::Colours::white.withAlpha (a));
                g.fillEllipse (pt.x - 2.0f, pt.y - 2.0f, 4.0f, 4.0f);
            }
        }

        // Sustain: the orbital ring's brightness
        const float rr = horizon * 3.9f;
        g.setColour (colour.withAlpha (juce::jlimit (0.0f, 1.0f, 0.05f + 0.35f * S * (envSeg == 2 ? 1.0f : 0.3f) + 0.25f * glow)));
        g.drawEllipse (centre.x - rr, centre.y - rr * 0.9f, rr * 2.0f, rr * 1.8f, 1.5f);
    }

    void drawHalo (juce::Graphics& g) const
    {
        const float r1 = horizon * 3.4f;
        g.setGradientFill (juce::ColourGradient (Galaxy::violet().withAlpha (0.30f + 0.2f * bass), centre.x, centre.y,
                                                 Galaxy::violet().withAlpha (0.0f), centre.x + r1, centre.y, true));
        g.fillEllipse (centre.x - r1, centre.y - r1, r1 * 2.0f, r1 * 2.0f);

        const float r2 = horizon * 2.0f;
        g.setGradientFill (juce::ColourGradient (Galaxy::gold().withAlpha (0.22f), centre.x, centre.y,
                                                 Galaxy::gold().withAlpha (0.0f), centre.x + r2, centre.y, true));
        g.fillEllipse (centre.x - r2, centre.y - r2, r2 * 2.0f, r2 * 2.0f);
    }

    void drawDisk (juce::Graphics& g, bool front) const
    {
        for (const auto& d : diskDraw)
        {
            if (d.front != front || ! std::isfinite (d.x) || ! std::isfinite (d.y))
                continue;

            g.setColour (d.colour.withAlpha (d.alpha));
            g.fillRect (d.x - d.size * 0.5f, d.y - d.size * 0.5f, d.size, d.size);
        }
    }

    // Mid frequencies: flowing rings of energy
    void drawMidRings (juce::Graphics& g) const
    {
        if (mid < 0.02f)
            return;

        const auto move = juce::AffineTransform::translation (centre.x, centre.y);

        for (int k = 0; k < 3; ++k)
        {
            const float rad = horizon * (2.0f + 0.55f * (float) k);
            const float rot = time * (0.3f + mid * 1.5f) * (k % 2 == 0 ? 1.0f : -1.0f) + (float) k;

            juce::Path p;
            for (int j = 0; j < 6; ++j)
                p.addCentredArc (0.0f, 0.0f, rad, rad, 0.0f,
                                 rot + (float) j * Cosmos::pi / 3.0f,
                                 rot + (float) j * Cosmos::pi / 3.0f + 0.55f, true);

            const auto c = k == 1 ? Galaxy::violet() : Cosmos::sectorColour (Cosmos::Osc);
            g.setColour (c.withAlpha (juce::jlimit (0.0f, 1.0f, 0.10f + 0.6f * mid)));
            g.strokePath (p, juce::PathStrokeType (1.0f + 3.0f * mid), move);
        }
    }

    // High frequencies: aurora-like arcs
    void drawAurora (juce::Graphics& g) const
    {
        if (high < 0.03f)
            return;

        const auto move = juce::AffineTransform::translation (centre.x, centre.y);

        for (int k = 0; k < 3; ++k)
        {
            const float rad = horizon * (4.9f + 0.45f * (float) k);
            const float start = time * (0.12f + 0.05f * (float) k) + (float) k * 2.1f;
            const float sweep = 1.0f + 0.6f * std::sin (time * 0.4f + (float) k);

            juce::Path p;
            p.addCentredArc (0.0f, 0.0f, rad, rad * 0.85f, 0.0f, start, start + sweep, true);

            const auto c = k % 2 == 0 ? Cosmos::sectorColour (Cosmos::Osc) : Cosmos::sectorColour (Cosmos::Fx);
            g.setColour (c.withAlpha (juce::jlimit (0.0f, 1.0f, 0.12f * high * 3.0f)));
            g.strokePath (p, juce::PathStrokeType (9.0f), move);
            g.setColour (c.withAlpha (juce::jlimit (0.0f, 1.0f, 0.55f * high * 2.0f)));
            g.strokePath (p, juce::PathStrokeType (1.6f), move);
        }
    }

    // Bass: ripples through spacetime
    void drawRipples (juce::Graphics& g) const
    {
        for (const auto& r : ripples)
        {
            const float age = time - r.born;
            const float rad = horizon * 1.5f + age * 170.0f * scale;
            const float fade = 1.0f - age / 1.8f;
            g.setColour (Galaxy::violet().withAlpha (juce::jlimit (0.0f, 1.0f, fade * fade * 0.55f)));
            g.drawEllipse (centre.x - rad, centre.y - rad * 0.9f, rad * 2.0f, rad * 1.8f, 2.0f);
        }
    }

    // The event horizon: black, breathing, deformed by bass, flickering when resonance rises
    void drawHorizon (juce::Graphics& g) const
    {
        const float reso = juce::jlimit (0.0f, 1.0f, resoP->load());
        const float instab = reso * reso;

        juce::Path p;
        constexpr int N = 96;
        for (int i = 0; i < N; ++i)
        {
            const float a = (float) i * Cosmos::twoPi / (float) N;
            const float k = 1.0f + bass * 0.12f * std::sin (3.0f * a + time * 2.3f)
                                 + bass * 0.07f * std::sin (5.0f * a - time * 3.1f)
                                 + instab * 0.06f * std::sin (11.0f * a + time * 9.0f);
            const float r = horizon * k;
            const juce::Point<float> pt (centre.x + shake.x + r * std::cos (a), centre.y + shake.y + r * std::sin (a));
            if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
        }
        p.closeSubPath();

        g.setColour (juce::Colours::black);
        g.fillPath (p);

        // The photon ring
        Galaxy::glowStroke (g, p, Galaxy::gold().interpolatedWith (juce::Colours::white, 0.35f), 2.2f);
    }

    // Cutoff sets the ring's radius, resonance grows spikes and destabilises the hole
    void drawFilterRing (juce::Graphics& g) const
    {
        const float cutoff = juce::jlimit (20.0f, 20000.0f, cutoffP->load());
        const float reso = juce::jlimit (0.0f, 1.0f, resoP->load());
        const float glow = glowLevel (Cosmos::Filter);
        const auto colour = Cosmos::sectorColour (Cosmos::Filter);

        const float norm = std::log10 (cutoff / 20.0f) / 3.0f;
        const float rad = horizon * (1.25f + norm * 3.0f);

        const float intensity = juce::jlimit (0.0f, 1.0f, 0.35f + 0.5f * glow + 0.2f * reso);
        g.setColour (colour.withAlpha (0.18f * intensity));
        g.drawEllipse (centre.x - rad, centre.y - rad, rad * 2.0f, rad * 2.0f, 8.0f);
        g.setColour (colour.withAlpha (intensity));
        g.drawEllipse (centre.x - rad, centre.y - rad, rad * 2.0f, rad * 2.0f, 2.0f);

        if (reso < 0.02f)
            return;

        constexpr int spikes = 28;
        for (int i = 0; i < spikes; ++i)
        {
            const float a = (float) i * Cosmos::twoPi / (float) spikes + time * 0.2f;
            const float len = reso * horizon * 0.9f * (0.4f + 0.6f * std::abs (std::sin ((float) i * 1.7f + time * 3.0f)));
            g.setColour (colour.brighter (0.3f).withAlpha (0.25f + 0.5f * reso));
            g.drawLine (centre.x + rad * std::cos (a), centre.y + rad * std::sin (a),
                        centre.x + (rad + len) * std::cos (a), centre.y + (rad + len) * std::sin (a), 1.4f);
        }
    }

    juce::Point<float> lfoPoint (int wave, float p, float rL) const
    {
        switch (wave)
        {
            case 0:   // saw: a spiral
            {
                const float ang = p * 6.0f * Cosmos::pi;
                const float r = rL * (0.3f + 0.7f * p);
                return { r * std::cos (ang), r * std::sin (ang) };
            }
            case 1:   // square: a squared-off orbit
            {
                const float ang = p * Cosmos::twoPi;
                const float c = std::abs (std::cos (ang)), s = std::abs (std::sin (ang));
                const float r = rL / std::pow (std::pow (c, 4.0f) + std::pow (s, 4.0f), 0.25f);
                return { r * std::cos (ang), r * std::sin (ang) };
            }
            case 2:   // triangle: a triangular orbit
            {
                const float ang = p * Cosmos::twoPi;
                const float local = std::fmod (ang, Cosmos::twoPi / 3.0f);
                const float r = rL * 0.5f / std::cos (local - Cosmos::pi / 3.0f);
                return { r * std::cos (ang), r * std::sin (ang) };
            }
            default:  // sine: a smooth circle
            {
                const float ang = p * Cosmos::twoPi;
                return { rL * std::cos (ang), rL * std::sin (ang) };
            }
        }
    }

    // You can SEE the LFO: rate is orbit speed, depth is orbit size, wave is the path
    void drawLfo (juce::Graphics& g) const
    {
        const float depth = juce::jlimit (0.0f, 1.0f, lfoDepthP->load());
        const bool open = activeSector == Cosmos::Lfo;
        if (depth < 0.001f && ! open)
            return;

        const int wave = juce::jlimit (0, 3, (int) lfoWaveP->load());
        const float rL = (45.0f + 190.0f * depth) * scale;
        const float glow = glowLevel (Cosmos::Lfo);
        const auto colour = Cosmos::sectorColour (Cosmos::Lfo);

        auto place = [&] (float p)
        {
            const auto q = lfoPoint (wave, p, rL);
            return juce::Point<float> (centre.x + q.x, centre.y + q.y * 0.8f);
        };

        juce::Path path;
        constexpr int N = 160;
        for (int i = 0; i <= N; ++i)
        {
            const auto pt = place ((float) i / (float) N * (wave == 0 ? 0.999f : 1.0f));
            if (i == 0) path.startNewSubPath (pt); else path.lineTo (pt);
        }
        if (wave != 0)
            path.closeSubPath();

        g.setColour (colour.withAlpha (juce::jlimit (0.0f, 1.0f, 0.15f + 0.5f * glow + 0.3f * juce::jmin (1.0f, depth * 4.0f))));
        g.strokePath (path, juce::PathStrokeType (1.2f));

        // The body, with a short trail
        for (int k = 5; k >= 0; --k)
        {
            const float p = std::fmod (lfoPhase - (float) k * 0.012f + 1.0f, 1.0f);
            const auto pt = place (p);
            const float a = 1.0f - (float) k / 6.0f;
            g.setColour (colour.withAlpha (0.28f * a));
            g.fillEllipse (pt.x - 9.0f * a, pt.y - 9.0f * a, 18.0f * a, 18.0f * a);
            if (k == 0)
            {
                g.setColour (juce::Colours::white);
                g.fillEllipse (pt.x - 3.5f, pt.y - 3.5f, 7.0f, 7.0f);
            }
        }
    }

    void drawSparks (juce::Graphics& g) const
    {
        for (const auto& s : sparks)
        {
            if (! std::isfinite (s.x) || ! std::isfinite (s.y))
                continue;

            const float a = juce::jlimit (0.0f, 1.0f, s.life / s.maxLife);
            g.setColour (s.colour.withAlpha (0.25f * a));
            g.fillEllipse (s.x - s.size * 2.0f, s.y - s.size * 2.0f, s.size * 4.0f, s.size * 4.0f);
            g.setColour (s.colour.brighter (0.4f).withAlpha (a));
            g.fillRect (s.x - s.size * 0.5f, s.y - s.size * 0.5f, s.size, s.size);
        }
    }

    void drawLabels (juce::Graphics& g) const
    {
        const float W = (float) getWidth();

        // Wordmark
        g.setFont (juce::FontOptions (20.0f, juce::Font::bold));
        g.setColour (juce::Colours::white.withAlpha (0.85f));
        g.drawText (Cosmos::spaced ("NEONSYNTH"), juce::Rectangle<float> (28.0f, 16.0f, 300.0f, 26.0f),
                    juce::Justification::centredLeft, false);
        g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
        g.setColour (Galaxy::gold().withAlpha (0.7f));
        g.drawText (Cosmos::spaced ("TON 618"), juce::Rectangle<float> (28.0f, 42.0f, 300.0f, 16.0f),
                    juce::Justification::centredLeft, false);

        // Section names around the hole while idle
        const float idle = 1.0f - easeOpen;
        if (idle > 0.02f)
        {
            for (int s = 0; s < Cosmos::numSectors; ++s)
            {
                const float a = Cosmos::sectorAngle (s) + viewRot;
                const float x = centre.x + 380.0f * std::cos (a);
                const float y = centre.y + 270.0f * std::sin (a);
                const float lit = juce::jmax (hover[s], memory[s] * 0.7f);
                const auto c = Cosmos::sectorColour (s);

                juce::Path star;
                star.addStar ({ x, y - 18.0f }, 4, 1.6f + 2.0f * lit, 5.0f + 3.0f * lit);
                g.setColour (c.withAlpha (idle * (0.4f + 0.6f * lit)));
                g.fillPath (star);

                g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
                g.setColour (c.brighter (0.2f).withAlpha (idle * (0.45f + 0.55f * lit)));
                juce::String text = Cosmos::spaced (Cosmos::sectorName (s));
                g.drawText (text, juce::Rectangle<float> (x - 100.0f, y - 8.0f, 200.0f, 18.0f),
                            juce::Justification::centred, false);
            }

            g.setFont (juce::FontOptions (12.0f));
            g.setColour (juce::Colours::white.withAlpha (0.28f * idle));
            g.drawText ("hover a region to wake it  -  click to fly in",
                        juce::Rectangle<float> (0.0f, (float) getHeight() - 36.0f, W, 18.0f),
                        juce::Justification::centred, false);
        }

        // Title of the open section, and the way back
        const float labelFade = Cosmos::smooth ((openAmount - 0.75f) / 0.25f);
        if (labelFade > 0.02f && activeSector >= 0)
        {
            const auto c = Cosmos::sectorColour (activeSector);

            g.setFont (juce::FontOptions (30.0f, juce::Font::bold));
            g.setColour (c.withAlpha (0.9f * labelFade));
            g.drawText (Cosmos::spaced (Cosmos::sectorName (activeSector)),
                        juce::Rectangle<float> (0.0f, centre.y + horizon * 3.3f, W, 36.0f),
                        juce::Justification::centred, false);

            g.setFont (juce::FontOptions (12.0f));
            g.setColour (juce::Colours::white.withAlpha (0.4f * labelFade));
            g.drawText ("click the singularity to return",
                        juce::Rectangle<float> (0.0f, centre.y + horizon * 3.3f + 34.0f, W, 18.0f),
                        juce::Justification::centred, false);

            if (activeSector == Cosmos::Fx)
            {
                g.setFont (juce::FontOptions (15.0f));
                g.setColour (juce::Colours::white.withAlpha (0.55f * labelFade));
                g.drawText ("Distortion, chorus, phaser, delay and reverb will form here.\nThey are not built yet.",
                            juce::Rectangle<float> (0.0f, (float) getHeight() * 0.62f, W, 60.0f),
                            juce::Justification::centred, false);
            }
        }
    }

    // =================================================================================
    //  Randomize
    // =================================================================================
    void randomiseSound()
    {
        juce::Random r;

        auto set = [this] (const char* id, float normalised)
        {
            if (auto* p = processor.apvts.getParameter (id))
                p->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, normalised));
        };

        auto between = [&r] (float lo, float hi) { return lo + (hi - lo) * r.nextFloat(); };
        auto choice  = [&r] (int count)          { return (float) r.nextInt (count) / (float) (count - 1); };

        set (ParamIDs::osc1Wave,   choice (4));
        set (ParamIDs::osc1Octave, (float) (r.nextInt (3) - 1 + 2) / 4.0f);
        set (ParamIDs::osc1Fine,   between (0.4f, 0.6f));
        set (ParamIDs::osc1Level,  between (0.7f, 1.0f));

        set (ParamIDs::osc2Wave,   choice (4));
        set (ParamIDs::osc2Octave, (float) (r.nextInt (3) - 1 + 2) / 4.0f);
        set (ParamIDs::osc2Fine,   between (0.4f, 0.6f));
        set (ParamIDs::osc2Level,  r.nextBool() ? between (0.3f, 0.8f) : 0.0f);

        set (ParamIDs::unisonVoices, (float) r.nextInt (7) / 6.0f);
        set (ParamIDs::unisonDetune, between (0.1f, 0.6f));
        set (ParamIDs::unisonSpread, between (0.2f, 1.0f));

        set (ParamIDs::filterCutoff,    between (0.35f, 0.85f));
        set (ParamIDs::filterResonance, between (0.0f, 0.55f));

        set (ParamIDs::attack,  between (0.0f, 0.35f));
        set (ParamIDs::decay,   between (0.2f, 0.7f));
        set (ParamIDs::sustain, between (0.2f, 1.0f));
        set (ParamIDs::release, between (0.2f, 0.6f));

        set (ParamIDs::fenvAttack,  between (0.0f, 0.3f));
        set (ParamIDs::fenvDecay,   between (0.2f, 0.7f));
        set (ParamIDs::fenvSustain, between (0.0f, 0.6f));
        set (ParamIDs::fenvRelease, between (0.2f, 0.6f));
        set (ParamIDs::fenvAmount,  between (0.4f, 0.9f));

        set (ParamIDs::lfoWave,  choice (4));
        set (ParamIDs::lfoRate,  between (0.1f, 0.6f));
        set (ParamIDs::lfoDepth, r.nextBool() ? between (0.05f, 0.5f) : 0.0f);
    }

    // =================================================================================
    //  Data
    // =================================================================================
    NeonSynthAudioProcessor& processor;

    std::vector<std::unique_ptr<Ctl>> ctls;
    std::vector<Watch> watches[Cosmos::numSectors];
    juce::TextButton randomiseButton { "RANDOMIZE" };

    std::atomic<float>*wave1 = nullptr, *level1 = nullptr, *wave2 = nullptr, *level2 = nullptr;
    std::atomic<float>*cutoffP = nullptr, *resoP = nullptr;
    std::atomic<float>*lfoWaveP = nullptr, *lfoRateP = nullptr, *lfoDepthP = nullptr;
    std::atomic<float>*attackP = nullptr, *decayP = nullptr, *sustainP = nullptr, *releaseP = nullptr;

    juce::Image backdrop;
    std::vector<DiskDot> disk;
    std::vector<DotDraw> diskDraw;
    std::vector<Star> stars;
    std::vector<Spark> sparks;
    std::vector<Ripple> ripples;
    float sparkAcc = 0.0f;

    // Navigation state
    int activeSector = -1, hoverSector = -1;
    float openAmount = 0.0f, openTarget = 0.0f, easeOpen = 0.0f;
    float viewRot = 0.0f, targetRot = 0.0f;
    float hover[Cosmos::numSectors] {};
    float memory[Cosmos::numSectors] {};

    // Camera / scene
    juce::Point<float> centre { 550.0f, 350.0f }, shake { 0.0f, 0.0f };
    float scale = 1.0f, horizon = 56.0f;
    static constexpr float diskSquash = 0.40f;

    // Time and simulations
    double lastTime = 0.0;
    float time = 0.0f, lastRippleTime = -10.0f;
    float oscPhase[2] { 0.0f, 0.5f };
    float lfoPhase = 0.0f, envClock = 0.0f, envU = 0.0f, envValue = 0.0f;
    int envSeg = -1;

    // Audio energy
    float bass = 0.0f, mid = 0.0f, high = 0.0f;
    std::array<float, NeonSynthAudioProcessor::scopeSize> bufL {}, bufR {};

    juce::Random rng;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BlackHoleView)
};
