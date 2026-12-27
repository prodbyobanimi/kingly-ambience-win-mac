#include <juce_audio_utils/juce_audio_utils.h>

// C1 in Ableton/Logic numbering. Use 24 if your DAW calls middle C "C4".
constexpr int firstNote = 36;

struct DronePad : juce::AudioProcessor
{
    juce::AudioProcessorValueTreeState params { *this, nullptr, "p", {
        std::make_unique<juce::AudioParameterFloat>("fade",  "Crossfade", 0.5f, 12.0f, 4.0f),
        std::make_unique<juce::AudioParameterFloat>("tone",  "Tone",  200.0f, 5000.0f, 1200.0f),
        std::make_unique<juce::AudioParameterFloat>("spark", "Sparkles", 0.0f, 1.0f, 0.0f),
        std::make_unique<juce::AudioParameterFloat>("water", "Water", 0.0f, 1.0f, 0.0f),
        std::make_unique<juce::AudioParameterFloat>("birds", "Birds", 0.0f, 1.0f, 0.0f),
        std::make_unique<juce::AudioParameterFloat>("space", "Space", 0.0f, 1.0f, 0.5f),
        std::make_unique<juce::AudioParameterFloat>("vol",   "Volume", 0.0f, 1.0f, 0.7f) } };

    std::atomic<int> active { -1 }, clicked { -1 };
    std::atomic<float> glow[12] {};
    float level[12] {}, phase[12][10] {}, low[2][2] {};
    double rate = 44100.0;
    juce::Reverb reverb;

    struct Grain { float phase = 0, inc = 0, slide = 1, gain = 0, pan = 0.5f; int age = 0, len = 0; };
    Grain grains[48];
    juce::Random rnd;
    float cutoff = 1200.0f, presence = 0, wl[2] {}, wb[2] {}, swell = 0.5f, swellTarget = 0.5f;
    int lastKey = 0, sparkWait = 0, birdWait = 0, chirps = 0, swellWait = 0;
    float birdFreq = 3000.0f, birdPan = 0.5f;

    void addGrain (float hz, float slide, float seconds, float gain, float pan)
    {
        for (auto& g : grains)
            if (g.age >= g.len)
            {
                g = { 0.0f, (float) (hz / rate), slide, gain, pan, 0, (int) (seconds * rate) };
                return;
            }
    }

    void textures (juce::AudioBuffer<float>& buf, int start, int end)
    {
        const float spark = *params.getRawParameterValue ("spark");
        const float water = *params.getRawParameterValue ("water");
        const float birds = *params.getRawParameterValue ("birds");
        const int now = active;
        if (now >= 0) lastKey = now;

        float power = 0;
        for (float l : level) power += std::pow (std::sin (l * juce::MathConstants<float>::halfPi), 2.0f);
        const float target = juce::jmin (1.0f, std::sqrt (power));
        const float wa = (float) (6000.0 / rate), wh = (float) (1200.0 / rate);

        for (int n = start; n < end; ++n)
        {
            presence += (target - presence) * 0.001f;

            if (spark > 0 && --sparkWait <= 0)
            {
                const int notes[3] = { 0, 2, 7 };   // stays inside the sus2 chord
                const float hz = 523.25f * std::pow (2.0f, (lastKey + notes[rnd.nextInt (3)]) / 12.0f)
                                 * (rnd.nextBool() ? 1.0f : 2.0f);
                addGrain (hz, 1.0f, 0.08f + 0.2f * rnd.nextFloat(), 0.07f * spark, rnd.nextFloat());
                sparkWait = (int) (rate * (0.02 + 0.12 * rnd.nextFloat()));
            }
            if (birds > 0 && --birdWait <= 0)
            {
                if (chirps == 0)
                {
                    chirps = 2 + rnd.nextInt (4);
                    birdFreq = 2500.0f + 2000.0f * rnd.nextFloat();
                    birdPan = rnd.nextFloat();
                }
                addGrain (birdFreq, (float) std::pow (1.35, 1.0 / (0.07 * rate)), 0.07f, 0.05f * birds, birdPan);
                birdWait = (int) (rate * (--chirps > 0 ? 0.13 : 1.5 + 4.0 * rnd.nextFloat()));
            }

            float s[2] = { 0.0f, 0.0f };
            for (auto& g : grains)
            {
                if (g.age >= g.len) continue;
                const float e = std::sin (juce::MathConstants<float>::pi * g.age / g.len);
                const float v = std::sin (juce::MathConstants<float>::twoPi * g.phase) * e * e * g.gain;
                s[0] += v * (1.0f - g.pan);
                s[1] += v * g.pan;
                g.phase += g.inc;
                g.phase -= std::floor (g.phase);
                g.inc *= g.slide;
                ++g.age;
            }

            if (--swellWait <= 0) { swellTarget = rnd.nextFloat(); swellWait = (int) (rate * 0.4); }
            swell += (swellTarget - swell) * (float) (4.0 / rate);

            for (int c = 0; c < 2; ++c)   // water: moving band of noise
            {
                wl[c] += wa * (0.5f + swell) * (rnd.nextFloat() * 2.0f - 1.0f - wl[c]);
                wb[c] += wh * (wl[c] - wb[c]);
                s[c] += (wl[c] - wb[c]) * water * (0.15f + 0.1f * swell);
                buf.addSample (c, n, s[c] * presence);
            }
        }
    }

    DronePad() : AudioProcessor (BusesProperties().withOutput ("Out", juce::AudioChannelSet::stereo())) {}

    void trigger (int key) { active = (active == key ? -1 : key); }

    void prepareToPlay (double sr, int) override { rate = sr; reverb.setSampleRate (sr); reverb.reset(); }
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override
    { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }

    static float saw (float p, float dt)   // anti-aliased (polyBLEP)
    {
        float v = 2.0f * p - 1.0f;
        if (p < dt)              { float t = p / dt;          v -= t + t - t * t - 1.0f; }
        else if (p > 1.0f - dt)  { float t = (p - 1.0f) / dt; v -= t * t + t + t + 1.0f; }
        return v;
    }

    void render (juce::AudioBuffer<float>& buf, int start, int end)
    {
        const float step = 1.0f / (float) (*params.getRawParameterValue ("fade") * rate);
        const float toneTarget = *params.getRawParameterValue ("tone");
        const int semis[5] = { -12, 0, 2, 7, 12 };   // sus2 + octaves
        const int now = active;

        for (int k = 0; k < 12; ++k)
        {
            if (k != now && level[k] <= 0.0f) continue;

            float dt[10];
            for (int i = 0; i < 10; ++i)
                dt[i] = (float) (130.81 * std::pow (2.0, (k + semis[i / 2]) / 12.0
                                 + (i % 2 ? 6.0 : -6.0) / 1200.0) / rate);

            for (int n = start; n < end; ++n)
            {
                level[k] = k == now ? juce::jmin (1.0f, level[k] + step)
                                    : juce::jmax (0.0f, level[k] - step);
                const float gain = 0.05f * std::sin (level[k] * juce::MathConstants<float>::halfPi);
                float s[2] = { 0.0f, 0.0f };

                for (int i = 0; i < 10; ++i)
                {
                    const float v = saw (phase[k][i], dt[i]);
                    s[i % 2]     += v * 0.8f;
                    s[1 - i % 2] += v * 0.2f;
                    phase[k][i] += dt[i];
                    if (phase[k][i] >= 1.0f) phase[k][i] -= 1.0f;
                }
                for (int c = 0; c < 2; ++c) buf.addSample (c, n, s[c] * gain);
            }
        }

        for (int c = 0; c < 2; ++c)
        {
            auto* d = buf.getWritePointer (c);
            for (int n = start; n < end; ++n)
            {
                cutoff += (toneTarget - cutoff) * 0.001f;
                const float a = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * cutoff / (float) rate);
                low[c][0] += a * (d[n] - low[c][0]);
                low[c][1] += a * (low[c][0] - low[c][1]);
                d[n] = low[c][1];
            }
        }
        textures (buf, start, end);
    }

    void processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi) override
    {
        juce::ScopedNoDenormals noDenormals;
        buf.clear();
        if (int c = clicked.exchange (-1); c >= 0) trigger (c);

        int pos = 0;
        for (const auto m : midi)
        {
            const auto msg = m.getMessage();
            const int key = msg.getNoteNumber() - firstNote;
            if (msg.isControllerOfType (1))   // mod wheel -> tone
            {
                render (buf, pos, m.samplePosition);
                pos = m.samplePosition;
                auto* tone = params.getParameter ("tone");
                tone->setValueNotifyingHost (msg.getControllerValue() / 127.0f);
            }
            if (msg.isNoteOn() && key >= 0 && key < 12)
            {
                render (buf, pos, m.samplePosition);
                pos = m.samplePosition;
                trigger (key);
            }
        }
        render (buf, pos, buf.getNumSamples());
        for (int k = 0; k < 12; ++k) glow[k] = level[k];

        juce::Reverb::Parameters r;
        r.roomSize = 0.9f;
        r.wetLevel = *params.getRawParameterValue ("space") * 0.6f;
        r.dryLevel = 0.5f;
        reverb.setParameters (r);
        reverb.processStereo (buf.getWritePointer (0), buf.getWritePointer (1), buf.getNumSamples());
        buf.applyGain (params.getRawParameterValue ("vol")->load());
    }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Kingly Ambience"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 12.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock& d) override
    { if (auto xml = params.copyState().createXml()) copyXmlToBinary (*xml, d); }
    void setStateInformation (const void* d, int size) override
    { if (auto xml = getXmlFromBinary (d, size)) params.replaceState (juce::ValueTree::fromXml (*xml)); }
};

#include "Editor.h"

juce::AudioProcessorEditor* DronePad::createEditor() { return new Editor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DronePad(); }
