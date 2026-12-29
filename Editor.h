#pragma once

struct Look : juce::LookAndFeel_V4
{
    Look()
    {
        setColour (juce::Slider::thumbColourId, juce::Colour (0xffd3a6ff));
        setColour (juce::Slider::trackColourId, juce::Colour (0xffa45cf0));
        setColour (juce::Slider::backgroundColourId, juce::Colour (0xff3a1d66));
    }
    // glass look using gradients only, so it costs next to nothing
    void drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float,
                           const juce::Slider::SliderStyle, juce::Slider& sl) override
    {
        const bool v = sl.isVertical(), held = sl.isMouseButtonDown();
        auto track = v ? juce::Rectangle<float> (x + w * .5f - 3, (float) y, 6, (float) h)
                       : juce::Rectangle<float> ((float) x, y + h * .5f - 3, (float) w, 6);
        g.setColour (juce::Colour (0x30ffffff));
        g.fillRoundedRectangle (track, 3);
        g.setColour (juce::Colour (0xffb56cff));
        g.fillRoundedRectangle (v ? track.withTop (pos) : track.withRight (pos), 3);

        const juce::Point<float> c (v ? track.getCentreX() : pos, v ? pos : track.getCentreY());
        const float scale = held ? 1.25f : 1.0f;
        auto lens = juce::Rectangle<float> ((v ? 24.0f : 38.0f) * scale, (v ? 38.0f : 24.0f) * scale).withCentre (c);
        const float round = juce::jmin (lens.getWidth(), lens.getHeight()) * .5f;
        g.setColour (juce::Colours::black.withAlpha (.3f));
        g.fillRoundedRectangle (lens.translated (0, 3), round);
        g.setGradientFill ({ juce::Colours::white.withAlpha (held ? .35f : .97f), c.x, lens.getY(),
                             juce::Colour (0xffd9bcff).withAlpha (held ? .12f : .85f), c.x, lens.getBottom(), false });
        g.fillRoundedRectangle (lens, round);
        if (held)   // magnified track seen through the glass
        {
            auto big = v ? lens.withSizeKeepingCentre (11, lens.getHeight() - 8) : lens.withSizeKeepingCentre (lens.getWidth() - 8, 11);
            g.setColour (juce::Colour (0xaab56cff));
            g.fillRoundedRectangle (big, 5);
        }
        g.setColour (juce::Colours::white.withAlpha (.85f));
        g.drawRoundedRectangle (lens.reduced (.5f), round, 1);
    }
    int getSliderThumbRadius (juce::Slider&) override { return 24; }   // keeps the glass handle inside at both ends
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

// Chord name pressed into the knob: the old one heals while the new one is etched
struct Etch : juce::Component
{
    juce::String text, old;
    float progress = 1;
    void set (const juce::String& t) { if (t != text) { old = text; text = t; progress = 0; } }
    void advance (float seconds) { progress = juce::jmin (1.0f, progress + 1.0f / (30.0f * seconds)); repaint(); }
    void emboss (juce::Graphics& g, const juce::String& t, juce::Colour fill, float alpha)
    {
        g.setFont (juce::FontOptions ("Georgia", 78.0f, juce::Font::plain));
        g.setColour (juce::Colour (0xff0d0320).withAlpha (alpha));
        g.drawText (t, getLocalBounds().translated (0, -2), juce::Justification::centred);
        g.setColour (juce::Colour (0xffc9a2f0).withAlpha (.65f * alpha));
        g.drawText (t, getLocalBounds().translated (0, 2), juce::Justification::centred);
        g.setColour (fill.withAlpha (alpha));
        g.drawText (t, getLocalBounds(), juce::Justification::centred);
    }
    void paint (juce::Graphics& g) override
    {
        const juce::Colour pressed (0xff3b1568);
        if (progress < 1 && old.isNotEmpty()) emboss (g, old, pressed, 1 - progress);
        if (text.isEmpty()) return;
        g.reduceClipRegion (0, 0, juce::roundToInt (getWidth() * juce::jmin (1.0f, progress / .9f)), getHeight());
        emboss (g, text, juce::Colour (0xfff0dcff).interpolatedWith (pressed, progress * progress), 1);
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
    juce::Slider tone, mix[6], fade;
    juce::TextButton tap { "Tap" }, down { "-" }, up { "+" };
    juce::Label bpmText;
    juce::ComboBox style;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> styleLink;
    int lastBeat = 0;
    float flash = 0;
    double lastTap = 0;
    void setBpm (float v)
    {
        auto* b = p.params.getParameter ("bpm");
        b->setValueNotifyingHost (b->convertTo0to1 (juce::jlimit (40.0f, 200.0f, v)));
    }
    juce::ToggleButton sync { "DAW sync" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> syncLink;
    juce::Label hint;
    Etch chord;
    juce::Typeface::Ptr royal = juce::Typeface::createSystemTypefaceFor (BinaryData::Cinzel_ttf, BinaryData::Cinzel_ttfSize);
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
                { juce::roundToInt (260 + 175 * std::sin (a)), juce::roundToInt (305 - 175 * std::cos (a)) }));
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
        add (tone, "tone", juce::Slider::RotaryHorizontalVerticalDrag, { 133, 178, 254, 254 });
        const char* ids[6] = { "arp", "space", "water", "birds", "spark", "vol" };
        for (int i = 0; i < 6; ++i)
            add (mix[i], ids[i], juce::Slider::LinearVertical, { 26 + i * 78, 535, 78, 135 });
        add (fade, "fade", juce::Slider::LinearHorizontal, { 130, 696, 205, 34 });

        for (auto* b : { &tap, &down, &up }) addAndMakeVisible (b);
        tap.setBounds (94, 55, 50, 26); down.setBounds (150, 55, 30, 26); up.setBounds (290, 55, 30, 26);
        down.onClick = [this] { setBpm (p.val ("bpm") - 1); };
        up.onClick = [this] { setBpm (p.val ("bpm") + 1); };
        tap.onClick = [this]
        {
            const double now = juce::Time::getMillisecondCounterHiRes(), gap = now - lastTap;
            if (gap > 300 && gap < 1500) setBpm ((float) (60000.0 / gap));
            lastTap = now;
        };
        bpmText.setEditable (true);
        bpmText.setJustificationType (juce::Justification::centred);
        bpmText.setBounds (182, 55, 106, 26);
        bpmText.onTextChange = [this] { setBpm (bpmText.getText().getFloatValue()); };
        addAndMakeVisible (bpmText);
        sync.setBounds (330, 55, 96, 26);
        addAndMakeVisible (sync);
        syncLink = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.params, "sync", sync);
        style.addItemList ({ "Pluck", "Simple Arp" }, 1);
        style.setBounds (350, 699, 130, 28);
        addAndMakeVisible (style);
        styleLink = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.params, "style", style);
        for (auto* l : { &hint })
        {
            l->setJustificationType (juce::Justification::centred);
            l->setInterceptsMouseClicks (false, false);
            addAndMakeVisible (l);
        }
        chord.setInterceptsMouseClicks (false, false);
        addAndMakeVisible (chord);
        hint.setFont (juce::FontOptions (13.0f));
        chord.setBounds (170, 255, 180, 100);
        hint.setBounds (180, 294, 160, 22);
        setSize (520, 800);
    }
    ~Panel() override { setLookAndFeel (nullptr); }

    void refresh()
    {
        const int now = p.active;
        if (now >= 0) lastKey = now;
        for (int i = 0; i < 12; ++i) { keys[i].glow = p.glow[i]; keys[i].repaint(); }
        chord.set (now < 0 ? juce::String() : keys[now].name);
        chord.advance (p.val ("fade"));
        hint.setText (now < 0 ? "Tap a key" : "", juce::dontSendNotification);
        hue += (252.0f + ((lastKey * 7) % 12) * 4.0f - hue) * 0.03f;
        time += 1.0f / 30.0f;
        if (p.beat.load() != lastBeat) { lastBeat = p.beat; flash = 1; } else flash *= .88f;
        if (! bpmText.isBeingEdited())
            bpmText.setText (juce::String (juce::roundToInt (p.shownBpm.load())) + " BPM", juce::dontSendNotification);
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

        for (int i = 5; i > 0; --i)   // soft glow that swells on the beat and fades
        {
            g.setColour (juce::Colour (0xffc78bff).withAlpha (.07f * flash));
            g.fillRoundedRectangle (juce::Rectangle<float> (86, 52, 348, 32).expanded (i * 2.0f), 16.0f + i * 2);
        }
        g.setColour (juce::Colour (0xcc1d0a39));
        g.fillRoundedRectangle (86, 52, 348, 32, 16);
        g.setColour (juce::Colour (0x66d9b8ff));
        g.drawRoundedRectangle (86, 52, 348, 32, 16, 1);
        g.setColour (juce::Colour (0xb02a1150));
        g.fillRoundedRectangle (20, 522, 480, 214, 24);
        g.setColour (juce::Colours::white);
        g.setFont (juce::FontOptions ("Georgia", 30.0f, juce::Font::plain));
        {
            juce::GlyphArrangement k, rest;
            k.addLineOfText (juce::Font (juce::FontOptions (royal).withHeight (58.0f)), "K", 0, 0);
            rest.addLineOfText (juce::Font (juce::FontOptions ("Georgia", 30.0f, juce::Font::plain)), "INGLY AMBIENCE", 0, 0);
            const float kw = k.getBoundingBox (0, -1, true).getWidth(), rw = rest.getBoundingBox (0, -1, true).getWidth();
            const float x = (520 - kw - rw) * .5f;
            rest.draw (g, juce::AffineTransform::translation (x + kw, 44));
            g.setColour (juce::Colour (0xfff1ddb0));
            k.draw (g, juce::AffineTransform::translation (x, 46));
            g.setColour (juce::Colours::white);
        }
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
