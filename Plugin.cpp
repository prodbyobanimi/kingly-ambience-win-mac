#include <juce_audio_utils/juce_audio_utils.h>
#include "BinaryData.h"
#include "Loops.h"

constexpr int firstNote = 36;   // C1 in Ableton/Logic numbering; use 24 if middle C is "C4"
constexpr float pi = juce::MathConstants<float>::pi;

struct Sample
{
    juce::AudioBuffer<float> data; double rate = 44100.0;
    void load (const juce::String& name)
    {
        int size = 0;
        if (auto* d = BinaryData::getNamedResource ((name + "_ogg").toRawUTF8(), size))
        {
            juce::OggVorbisAudioFormat ogg;
            std::unique_ptr<juce::AudioFormatReader> r (ogg.createReaderFor (new juce::MemoryInputStream (d, (size_t) size, false), true));
            if (r == nullptr) return;
            rate = r->sampleRate;
            data.setSize (2, (int) r->lengthInSamples);
            r->read (&data, 0, data.getNumSamples(), 0, true, true);
        }
    }
    float at (int c, double pos) const
    {
        const int i = (int) pos;
        if (i < 0 || i + 1 >= data.getNumSamples()) return 0.0f;
        const float f = (float) (pos - i);
        return data.getSample (c, i) * (1 - f) + data.getSample (c, i + 1) * f;
    }
};

// One "blip": used for plucks, sparkles, birds and water bubbles
struct Grain { float phase = 0, inc = 0, slide = 1, gain = 0, pan = .5f, h2 = 0, decay = 1, env = 1, shimmer = 0; int age = 0, len = 0, key = -1; };

struct KA : juce::AudioProcessor
{
    using P = juce::AudioParameterFloat;
    juce::AudioProcessorValueTreeState params { *this, nullptr, "p", {
        std::make_unique<P> ("fade", "Crossfade", 0.5f, 12.0f, 4.0f),
        std::make_unique<P> ("tone", "Tone", 0.0f, 1.0f, 0.2f),
        std::make_unique<P> ("arp", "Arp", 0.0f, 1.0f, 0.0f),
        std::make_unique<P> ("space", "Space", 0.0f, 1.0f, 0.5f),
        std::make_unique<P> ("water", "Water", 0.0f, 1.0f, 0.0f),
        std::make_unique<P> ("birds", "Birds", 0.0f, 1.0f, 0.0f),
        std::make_unique<P> ("spark", "Sparkles", 0.0f, 1.0f, 0.0f),
        std::make_unique<P> ("vol", "Volume", 0.0f, 1.0f, 0.7f),
        std::make_unique<P> ("bpm", "Tempo", 40.0f, 200.0f, 90.0f),
        std::make_unique<juce::AudioParameterBool> ("sync", "DAW Sync", true),
        std::make_unique<juce::AudioParameterChoice> ("style", "Arp Style", juce::StringArray { "Pluck", "Simple Arp" }, 0) } };

    Sample pads[12], arps[12];
    std::atomic<int> active { -1 }, clicked { -1 }, beat { 0 };
    std::atomic<float> glow[12] {}, shownBpm { 90.0f };
    double rate = 44100, padPos[12] {}, saws[12][6] {}, stepPos = 0;
    float level[12] {}, morph = .2f, low[2][2] {}, reeseLow[2] {}, wa[2] {}, wb[2] {};
    Grain grains[96];
    juce::Random rnd;
    juce::Reverb reverb;
    juce::AudioBuffer<float> fx;
    int step = 0, lastKey = 0, sparkWait = 0, birdWait = 0, chirps = 0, bird = 0;

    KA() : AudioProcessor (BusesProperties().withOutput ("Out", juce::AudioChannelSet::stereo()))
    {
        for (int i = 0; i < 12; ++i) { pads[i].load ("pad" + juce::String (i)); arps[i].load ("arp" + juce::String (i)); }
    }
    float val (const char* id) const { return params.getRawParameterValue (id)->load(); }
    void prepareToPlay (double sr, int block) override { rate = sr; reverb.setSampleRate (sr); reverb.reset(); fx.setSize (2, block); }
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }

    void trigger (int k)
    {
        bool silent = true;
        for (float l : level) silent = silent && l <= 0;
        if (silent) { step = 0; stepPos = 0; }
        if (k != active && level[k] <= 0) padPos[k] = pads[k].rate;   // loop starts 1 s in
        active = (active == k ? -1 : k);
    }

    void add (Grain g, double hz, double seconds)
    {
        for (auto& s : grains)
            if (s.age >= s.len) { g.inc = (float) (hz / rate); g.len = (int) (seconds * rate); s = g; return; }
    }

    void newStep (double eighth)
    {
        if (val ("style") < .5f)
        {
        static const int pat[16] = { 7,14,19,26,31,38,43,50,43,48,43,36,31,24,19,12 };
        const int k = active >= 0 ? active.load() : lastKey;
        for (int j = 0; j < 2; ++j)   // two sixteenths per eighth
        {
            const int note = (k <= 6 ? 48 : 36) + k + pat[(step * 2 + j) % 16];
            Grain g; g.gain = .14f; g.h2 = .3f; g.decay = (float) std::exp (-4.5 / rate); g.key = k;
            g.age = -(int) (j * eighth * .5);
            add (g, 440.0 * std::pow (2.0, (note - 69) / 12.0), 1.2);
        }
        }
    }

    void render (juce::AudioBuffer<float>& out, int start, int end, double eighth)
    {
        const int now = active;
        if (now >= 0) lastKey = now;
        const float fadeStep = (float) (1.0 / (val ("fade") * rate)), target = val ("tone");
        const float arp = val ("arp"), water = val ("water"), birds = val ("birds"), spark = val ("spark");

        for (int n = start; n < end; ++n)
        {
            if (stepPos >= eighth) { stepPos -= eighth; ++step; }
            if (stepPos < 1.0) newStep (eighth);

            morph += (target - morph) * .0005f;
            const float edge = morph * morph * (3 - 2 * morph);
            float pad[2] {}, reese[2] {}, loop[2] {}, gains[12], power = 0;

            for (int k = 0; k < 12; ++k)
            {
                level[k] = k == now ? juce::jmin (1.0f, level[k] + fadeStep) : juce::jmax (0.0f, level[k] - fadeStep);
                gains[k] = level[k] > 0 ? std::sin (level[k] * pi * .5f) : 0.0f;
                const float g = gains[k];
                if (g <= 0) continue;
                power += g * g;

                const auto& s = pads[k];
                for (int c = 0; c < 2; ++c) pad[c] += s.at (c, padPos[k]) * g * (1 - .55f * edge);
                padPos[k] += s.rate / rate;
                if (padPos[k] >= s.rate * (1 + padLoopSeconds[k])) padPos[k] -= s.rate * padLoopSeconds[k];

                if (edge > .001f)
                    for (int i = 0; i < 6; ++i)
                    {
                        const int semi[3] = { -12, 0, 7 };
                        const double cents = (i % 2 ? 1 : -1) * (4 + 22 * morph);
                        const double dt = 130.81 * std::exp2 ((k + semi[i / 2]) / 12.0 + cents / 1200.0) / rate;
                        const float v = (float) (2 * saws[k][i] - 1) * .03f * g * edge;
                        saws[k][i] += dt; if (saws[k][i] >= 1) saws[k][i] -= 1;
                        reese[i % 2] += v * .8f; reese[1 - i % 2] += v * .2f;
                    }
                // Simple Arp: the recorded loops, sliced in eighths so the pitch holds at any tempo
                const double base = arps[k].rate / 3.0, len = juce::jmin (eighth / rate, 1.0 / 3.0), t = stepPos / rate;
                if (val ("style") > .5f && arp > 0 && t < len)
                {
                    const float env = (float) juce::jlimit (0.0, 1.0, juce::jmin (t, len - t) / .008);
                    for (int c = 0; c < 2; ++c) loop[c] += arps[k].at (c, (step % 64) * base + t * arps[k].rate) * g * env;
                }
            }
            stepPos += 1.0;

            const float presence = juce::jmin (1.0f, std::sqrt (power));
            if (spark > 0 && --sparkWait <= 0)   // random shimmering tinkles, not on the beat
            {
                const int iv[3] = { 0, 2, 7 };
                Grain g; g.gain = .09f * spark; g.pan = rnd.nextFloat(); g.h2 = .25f; g.shimmer = 5 + 4 * rnd.nextFloat();
                g.decay = (float) std::exp (-2.2 / rate);
                add (g, 2093.0 * std::exp2 (((lastKey + iv[rnd.nextInt (3)]) % 12) / 12.0), 2.0);
                const float r = rnd.nextFloat();
                sparkWait = (int) (rate * (.3 + 2.6 * r * r) * (1.4 - spark));
            }
            if (birds > 0 && --birdWait <= 0)
            {
                // from, to, length, chirps, gap
                static const float B[8][5] = { {2600,3600,.08f,4,.13f},{4200,3000,.12f,2,.25f},{3100,3150,.3f,1,.3f},{2300,2900,.18f,3,.3f},
                                               {5000,5600,.04f,7,.08f},{3500,2500,.22f,2,.35f},{2800,4300,.1f,3,.19f},{3900,3900,.06f,5,.1f} };
                if (chirps == 0) { bird = (bird + 1 + rnd.nextInt (7)) % 8; chirps = (int) B[bird][3]; }
                const auto* b = B[bird];
                Grain g; g.gain = .05f * birds; g.pan = .2f + .6f * rnd.nextFloat();
                g.slide = (float) std::pow (b[1] / b[0], 1.0 / (b[2] * rate));
                add (g, b[0] * (.96 + .08 * rnd.nextFloat()), b[2]);
                birdWait = (int) (rate * (--chirps > 0 ? b[4] : 1.2 + 4.0 * rnd.nextFloat()));
            }
            if (water > 0 && rnd.nextFloat() < 60.0f / (float) rate)   // bubbles
            {
                const float r = rnd.nextFloat(), seconds = .008f + .04f * rnd.nextFloat();
                Grain g; g.gain = water * (.01f + .05f * rnd.nextFloat()); g.pan = rnd.nextFloat();
                g.slide = (float) std::pow (1.8, 1.0 / (seconds * rate));
                add (g, 350 + 1800 * r * r, seconds);
            }

            float nature[2] {}, pluck[2] {};
            for (auto& g : grains)
            {
                if (g.age >= g.len) continue;
                if (g.age++ < 0) continue;
                float e = g.key >= 0 ? juce::jmin (1.0f, g.age / (float) (.006 * rate)) * g.env
                        : g.shimmer > 0 ? juce::jmin (1.0f, g.age / (float) (.012 * rate)) * g.env
                                            * (1 + .35f * std::sin (2 * pi * g.shimmer * g.age / (float) rate))
                        : std::sin (pi * g.age / g.len);
                e *= juce::jmin (1.0f, (g.len - g.age) / (float) (.02 * rate));
                const float w = 2 * pi * g.phase;
                float v = (std::sin (w) + g.h2 * std::sin (2 * w)) * e * g.gain;
                float* dest = nature;
                if (g.key >= 0) { v *= gains[g.key]; dest = pluck; }
                dest[0] += v * (1 - g.pan); dest[1] += v * g.pan;
                g.phase += g.inc; g.phase -= std::floor (g.phase);
                g.inc *= g.slide; g.env *= g.decay;
            }

            const float cut = 1 - std::exp (-2 * pi * (3500 + 5500 * morph) / (float) rate);
            const float rcut = 1 - std::exp (-2 * pi * 400 * std::pow (10.0f, morph) / (float) rate);
            const float drive = 1 + 12 * juce::jmax (0.0f, morph - .5f);
            for (int c = 0; c < 2; ++c)
            {
                reeseLow[c] += rcut * (reese[c] - reeseLow[c]);
                low[c][0] += cut * (pad[c] + reeseLow[c] - low[c][0]);
                low[c][1] += cut * (low[c][0] - low[c][1]);
                const float warm = std::tanh (low[c][1] * drive) / std::pow (drive, .6f);

                wa[c] += (float) (4000 / rate) * (rnd.nextFloat() * 2 - 1 - wa[c]);
                wb[c] += (float) (500 / rate) * (wa[c] - wb[c]);
                const float wet = (nature[c] + (wa[c] - wb[c]) * water * .25f) * presence;

                const float music = warm + pluck[c] * arp;
                out.setSample (c, n, music + loop[c] * arp);
                fx.setSample (c, n, warm * .5f + pluck[c] * arp * .6f + loop[c] * arp * .3f + wet);
                out.addSample (c, n, wet);
            }
        }
    }

    void processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi) override
    {
        juce::ScopedNoDenormals noDenormals;
        buf.clear();
        const int total = buf.getNumSamples();
        fx.setSize (2, total, false, false, true);
        if (int c = clicked.exchange (-1); c >= 0) trigger (c);

        double bpm = val ("bpm"), ppq = -1;
        if (val ("sync") > .5f)
            if (auto* head = getPlayHead())
                if (auto pos = head->getPosition())
                {
                    if (auto b = pos->getBpm()) bpm = *b;
                    if (auto q = pos->getPpqPosition(); q && pos->getIsPlaying()) ppq = *q;
                }
        shownBpm = (float) bpm;
        const double eighth = rate * 30.0 / bpm;
        if (ppq >= 0) { const double e = ppq * 2; step = (int) std::floor (e); stepPos = (e - std::floor (e)) * eighth; }

        int done = 0;
        for (const auto m : midi)
        {
            const auto msg = m.getMessage();
            const int key = msg.getNoteNumber() - firstNote;
            const bool wheel = msg.isControllerOfType (1), note = msg.isNoteOn() && key >= 0 && key < 12;
            if (! wheel && ! note) continue;
            render (buf, done, m.samplePosition, eighth);
            done = m.samplePosition;
            if (wheel) params.getParameter ("tone")->setValueNotifyingHost (msg.getControllerValue() / 127.0f);
            else trigger (key);
        }
        render (buf, done, total, eighth);

        juce::Reverb::Parameters r;
        r.roomSize = .9f; r.wetLevel = val ("space") * .5f; r.dryLevel = 0;
        reverb.setParameters (r);
        reverb.processStereo (fx.getWritePointer (0), fx.getWritePointer (1), total);
        for (int c = 0; c < 2; ++c) buf.addFrom (c, 0, fx, c, 0, total);
        buf.applyGain (val ("vol"));
        for (int k = 0; k < 12; ++k) glow[k] = level[k];
        beat = step / 2;
    }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return KA_NAME; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 12.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock& d) override { if (auto x = params.copyState().createXml()) copyXmlToBinary (*x, d); }
    void setStateInformation (const void* d, int n) override { if (auto x = getXmlFromBinary (d, n)) params.replaceState (juce::ValueTree::fromXml (*x)); }
};

#include "Editor.h"
juce::AudioProcessorEditor* KA::createEditor() { return new Editor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new KA(); }
