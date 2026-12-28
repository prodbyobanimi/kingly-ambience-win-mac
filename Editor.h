#pragma once

struct Look : juce::LookAndFeel_V4
{
    Look()
    {
        setColour (juce::Slider::thumbColourId, juce::Colour (0xffd3a6ff));
        setColour (juce::Slider::trackColourId, juce::Colour (0xffa45cf0));
        setColour (juce::Slider::backgroundColourId, juce::Colour (0xff3a1d66));
    }
    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float from, float to, juce::Slider&) override
    {
        auto b = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (10.0f);
        const auto c = b.getCentre();
        const float r = b.getWidth() * 0.5f, angle = from + pos * (to - from);
        auto arc = [&] (float end, juce::Colour col)
        {
            juce::Path p;
            p.addCentredArc (c.x, c.y, r, r, 0, from, end, true);
            g.setColour (col);
            g.strokePath (p, juce::PathStrokeType (16.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        };
        arc (to, juce::Colour (0xff3a1d66));
        arc (angle, juce::Colour (0xffc78bff));

        auto face = b.reduced (16.0f);
        g.setColour (juce::Colours::black.withAlpha (0.4f));
        g.fillEllipse (face.translated (0, 7));
        g.setGradientFill ({ juce::Colour (0xff7a3fc4), c.x - r * 0.3f, c.y - r * 0.5f,
                             juce::Colour (0xff1d0a39), c.x + r * 0.5f, c.y + r * 0.8f, true });
        g.fillEllipse (face);
        g.setColour (juce::Colours::white);
        g.drawLine ({ c.getPointOnCircumference (r - 40.0f, angle), c.getPointOnCircumference (r - 21.0f, angle) }, 6.0f);
        g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
        g.drawText ("TONE", juce::Rectangle<float> (80, 20).withCentre ({ c.x, c.y + r - 2.0f }),
                    juce::Justification::centred);
    }
};

struct KeyButton : juce::Button
{
    juce::String name;
    float glow = 0;
    KeyButton() : juce::Button ({}) {}

    bool hitTest (int x, int y) override
    { return getLocalBounds().getCentre().getDistanceFrom ({ x, y }) <= getWidth() / 2; }

    void paintButton (juce::Graphics& g, bool, bool down) override
    {
        auto b = getLocalBounds().toFloat().reduced (8.0f);
        g.setColour (juce::Colour (0xffc78bff).withAlpha (0.4f * glow));
        g.fillEllipse (b.expanded (7.0f));
        g.setColour (juce::Colour (0xff1c0838));
        g.fillEllipse (b.translated (0, 6));
        if (down) b.translate (0, 4);
        const auto dark = juce::Colour (0xff3d1673).interpolatedWith (juce::Colour (0xffe6ccff), glow);
        g.setGradientFill ({ dark.brighter (0.6f), b.getX() + 20, b.getY() + 14,
                             dark, b.getRight(), b.getBottom(), true });
        g.fillEllipse (b);
        g.setColour (glow > 0.5f ? juce::Colour (0xff2a0a52) : juce::Colours::white);
        g.setFont (juce::FontOptions ("Georgia", 27.0f, juce::Font::plain));
        g.drawText (name, b, juce::Justification::centred);
    }
};

// Everything is drawn at 520 x 800 and scaled to the window.
struct Panel : juce::Component
{
    KA& p;
    Look look;
    KeyButton keys[12];
    juce::Slider tone, mix[6], fade, tempo;
    juce::ToggleButton sync { "DAW sync" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> syncLink;
    juce::Label chord, hint;
    juce::Image logo = juce::ImageCache::getFromMemory (BinaryData::logo_png, BinaryData::logo_pngSize);
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> links;
    float hue = 252.0f, time = 0;
    int lastKey = 0;
    const char* mixNames[6] = { "Arp", "Space", "Water", "Birds", "Sparkles", "Volume" };

    Panel (KA& proc) : p (proc)
    {
        setLookAndFeel (&look);
        const char* names[12] = { "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" };
        for (int i = 0; i < 12; ++i)
        {
            keys[i].name = juce::String (names[i]).replace ("#", juce::String::charToString (0x266f));
            const float a = (float) ((i * 7) % 12) * juce::MathConstants<float>::pi / 6.0f;  // circle of fifths
            keys[i].setBounds (juce::Rectangle<int> (100, 100).withCentre (
                { juce::roundToInt (260 + 185 * std::sin (a)), juce::roundToInt (285 - 185 * std::cos (a)) }));
            keys[i].onClick = [this, i] { p.clicked = i; };
            addAndMakeVisible (keys[i]);
        }
        auto add = [this] (juce::Slider& s, const char* id, juce::Slider::SliderStyle style, juce::Rectangle<int> area)
        {
            s.setSliderStyle (style);
            s.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
            s.setBounds (area);
            addAndMakeVisible (s);
            links.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.params, id, s));
        };
        tone.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
        add (tone, "tone", juce::Slider::RotaryHorizontalVerticalDrag, { 133, 158, 254, 254 });
        const char* ids[6] = { "arp", "space", "water", "birds", "spark", "vol" };
        for (int i = 0; i < 6; ++i)
            add (mix[i], ids[i], juce::Slider::LinearVertical, { 26 + i * 78, 535, 78, 135 });
        add (fade, "fade", juce::Slider::LinearHorizontal, { 130, 700, 350, 26 });

        add (tempo, "bpm", juce::Slider::IncDecButtons, { 190, 52, 140, 28 });
        tempo.setTextBoxStyle (juce::Slider::TextBoxLeft, false, 70, 28);
        tempo.textFromValueFunction = [] (double v) { return juce::String (juce::roundToInt (v)) + " BPM"; };
        tempo.updateText();
        sync.setBounds (400, 52, 110, 28);
        addAndMakeVisible (sync);
        syncLink = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.params, "sync", sync);
        for (auto* l : { &chord, &hint })
        {
            l->setJustificationType (juce::Justification::centred);
            l->setInterceptsMouseClicks (false, false);
            addAndMakeVisible (l);
        }
        chord.setFont (juce::FontOptions ("Georgia", 44.0f, juce::Font::plain));
        hint.setFont (juce::FontOptions (13.0f));
        chord.setBounds (170, 245, 180, 60);
        hint.setBounds (180, 305, 160, 22);
        setSize (520, 800);
    }
    ~Panel() override { setLookAndFeel (nullptr); }

    void refresh()
    {
        const int now = p.active;
        if (now >= 0) lastKey = now;
        for (int i = 0; i < 12; ++i) { keys[i].glow = p.glow[i]; keys[i].repaint(); }
        chord.setText (now < 0 ? juce::String() : keys[now].name + "sus2", juce::dontSendNotification);
        hint.setText (now < 0 ? "Tap a key" : "Press again to fade out", juce::dontSendNotification);
        hue += (252.0f + ((lastKey * 7) % 12) * 4.0f - hue) * 0.03f;
        time += 1.0f / 30.0f;
        tempo.setEnabled (! (sync.getToggleState() && ! juce::JUCEApplicationBase::isStandaloneApp()));
        if (! tempo.isEnabled()) hint.setText ("DAW " + juce::String (juce::roundToInt (p.shownBpm.load())) + " BPM", juce::dontSendNotification);
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        auto value = [this] (const char* id) { return p.params.getRawParameterValue (id)->load(); };
        auto hsl = [this] (float shift, float s, float l) { return juce::Colour::fromHSL ((hue + shift) / 360.0f, s, l, 1.0f); };

        juce::ColourGradient sky (hsl (0, 0.45f, 0.13f), 0, 0, hsl (0, 0.45f, 0.12f), 0, 800, false);
        sky.addColour (0.65, hsl (18, 0.5f, 0.36f));
        g.setGradientFill (sky);
        g.fillAll();

        juce::Random r (7);
        const int stars = 17 + (int) (value ("spark") * 54);
        for (int i = 0; i < stars; ++i)
        {
            const float x = r.nextFloat() * 520, y = r.nextFloat() * 480;
            g.setColour (juce::Colour (0xfffff3d6).withAlpha (0.25f + 0.5f * std::abs (std::sin (time + i))));
            g.fillEllipse (x, y, 2.0f, 2.0f);
        }
        for (int h = 0; h < 3; ++h)
        {
            juce::Path hill;
            hill.startNewSubPath (0, 800);
            for (int x = 0; x <= 540; x += 20)
                hill.lineTo ((float) x, 560.0f + h * 70 + std::sin (x / (110.0f + h * 50) + h * 2) * (50 - h * 10));
            hill.lineTo (540, 800);
            g.setColour (hsl (10, 0.3f, 0.28f - h * 0.075f));
            g.fillPath (hill);
        }
        const float water = value ("water");
        g.setColour (juce::Colour (0xffcfe8ff).withAlpha (0.08f + water * 0.35f));
        for (int row = 0; row < 7; ++row)
        {
            juce::Path wave;
            for (int x = 0; x <= 520; x += 8)
            {
                const float y = 742 + row * 9 + std::sin (x / 40.0f + time * (0.6f + water * 3) + row * 1.7f) * (1 + water * 6);
                if (x == 0) wave.startNewSubPath (0, y); else wave.lineTo ((float) x, y);
            }
            g.strokePath (wave, juce::PathStrokeType (1.0f));
        }
        g.setColour (juce::Colour (0xffe9e6ff).withAlpha (0.8f));
        for (int i = 0; i < (int) std::ceil (value ("birds") * 7); ++i)
        {
            const float x = std::fmod (time * (14 + i * 3) + i * 173, 580.0f) - 30;
            const float y = 62.0f + (i % 4) * 30 + std::sin (time + i) * 8, f = std::sin (time * 5 + i) * 4;
            juce::Path bird;
            bird.startNewSubPath (x - 8, y - f);
            bird.quadraticTo (x - 4, y - 4, x, y);
            bird.quadraticTo (x + 4, y - 4, x + 8, y - f);
            g.strokePath (bird, juce::PathStrokeType (1.5f));
        }

        g.setColour (juce::Colour (0xb02a1150));
        g.fillRoundedRectangle (20, 522, 480, 214, 24);
        g.setColour (juce::Colours::white);
        g.setFont (juce::FontOptions ("Georgia", 30.0f, juce::Font::plain));
        g.drawText ("KINGLY AMBIENCE", 0, 12, 520, 38, juce::Justification::centred);
        g.setFont (juce::FontOptions (14.0f));
        for (int i = 0; i < 6; ++i)
            g.drawText (mixNames[i], 26 + i * 78, 672, 78, 20, juce::Justification::centred);
        g.drawText ("Crossfade", 40, 702, 90, 22, juce::Justification::centredLeft);
        g.setOpacity (0.55f);
        g.drawImageWithin (logo, 212, 742, 96, 52, juce::RectanglePlacement::centred);
    }
};

struct Editor : juce::AudioProcessorEditor, juce::Timer
{
    Panel panel;
    Editor (KA& p) : AudioProcessorEditor (p), panel (p)
    {
        addAndMakeVisible (panel);
        setResizable (true, true);
        setResizeLimits (364, 560, 780, 1200);
        getConstrainer()->setFixedAspectRatio (520.0 / 800.0);
        setSize (442, 680);
        startTimerHz (30);
    }
    void resized() override { panel.setTransform (juce::AffineTransform::scale (getWidth() / 520.0f)); }
    void timerCallback() override { panel.refresh(); }
};
