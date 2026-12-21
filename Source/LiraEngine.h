#pragma once

#include <juce_core/juce_core.h>
#include <array>
#include <cmath>
#include <cstdint>

// Motor de sintesis de LIRA INGLESA.
// Sintesis modal: cada barra golpeada es un banco de resonadores amortiguados
// (un numero complejo que rota y decae), mas un pequeno "clic" de baqueta.
// No usa muestras: todo se genera por calculo.

namespace lira
{
    // Dos grupos de barras (convencion de FL Studio: C5 = MIDI 60):
    //   izquierda: A#5..G6  (MIDI 70..79, 10 barras)
    //   derecha:   A6..B7   (MIDI 81..95, 15 barras)
    inline constexpr int kFirstNote = 70;
    inline constexpr int kLastNote  = 95;
    inline constexpr int kNumNotes  = kLastNote - kFirstNote + 1;   // 26 posiciones (la 80 no existe)

    inline bool isPlayable (int midi) noexcept { return midi >= kFirstNote && midi <= kLastNote && midi != 80; }
    inline constexpr int kMaxVoices = 32;

    inline bool isBlackKey (int midi) noexcept
    {
        switch (((midi % 12) + 12) % 12)
        {
            case 1: case 3: case 6: case 8: case 10: return true;
            default: return false;
        }
    }

    // 0..1  ->  tiempo de caida (-60 dB) de la nota base, en segundos
    inline float sustainToT60 (float s) noexcept   { return 0.25f * std::pow (32.0f, s); }

    // 0..1  ->  tiempo de apagado al soltar la tecla, en segundos
    inline float releaseToSeconds (float r) noexcept { return 0.02f * std::pow (100.0f, r); }

    inline float softClip (float x) noexcept
    {
        const float a = std::abs (x);
        if (a < 0.8f) return x;
        const float y = 0.8f + 0.2f * std::tanh ((a - 0.8f) / 0.2f);
        return x < 0.0f ? -y : y;
    }

    //==========================================================================
    class Voice
    {
    public:
        bool isActive()   const noexcept { return active; }
        bool isReleased() const noexcept { return released; }
        bool isKeyDown()  const noexcept { return keyDown; }
        int  getNote()    const noexcept { return note; }
        uint32_t getStamp() const noexcept { return stamp; }

        void start (int midiNote, float velocity, double sampleRate,
                    float sustain, float dynamic, bool wood, uint32_t newStamp) noexcept
        {
            *this = Voice();
            sr = sampleRate;  note = midiNote;  stamp = newStamp;
            active = true;    keyDown = true;

            const float freq = 440.0f * std::pow (2.0f, (float) (midiNote - 69) / 12.0f);
            const float v      = juce::jlimit (0.0f, 1.0f, velocity);
            const float vShape = 0.8f + dynamic * (v - 0.8f);   // dynamic=0: fuerza constante
            const float bright = 0.25f + 0.75f * vShape;        // mas fuerte = mas brillo
            gain = (wood ? 0.30f : 0.24f) * vShape;

            static constexpr float metalRatio[7] = { 1.0f, 1.0035f, 2.756f, 5.404f, 8.933f, 13.34f, 18.64f };
            static constexpr float metalAmp  [7] = { 1.00f, 0.28f,  0.55f,  0.42f,  0.30f,  0.18f,  0.10f  };
            static constexpr float metalT60  [7] = { 1.00f, 0.90f,  0.60f,  0.40f,  0.28f,  0.18f,  0.12f  };
            static constexpr float woodRatio [3] = { 1.0f, 3.0f, 6.0f };
            static constexpr float woodAmp   [3] = { 1.00f, 0.55f, 0.22f };
            static constexpr float woodT60   [3] = { 1.00f, 0.42f, 0.20f };

            const float* ratio = wood ? woodRatio : metalRatio;
            const float* amp   = wood ? woodAmp   : metalAmp;
            const float* t60s  = wood ? woodT60   : metalT60;
            const int    count = wood ? 3 : 7;

            const float t60 = sustainToT60 (sustain) * (wood ? 0.35f : 1.4f)
                              * juce::jlimit (0.45f, 1.6f, std::pow (440.0f / freq, 0.35f));
            const float twoPi = juce::MathConstants<float>::twoPi;

            numModes = 0;
            for (int k = 0; k < count; ++k)
            {
                const float f = freq * ratio[k];
                if (f > 0.45f * (float) sr)
                    continue;

                const float a = amp[k] * (ratio[k] > 1.5f ? bright : 1.0f);
                const float t = juce::jmax (0.03f, t60 * t60s[k]);
                const float r = std::exp (-6.9078f / (t * (float) sr));      // -60 dB en t segundos
                const float w = twoPi * f / (float) sr;

                auto& m = modes[(size_t) numModes++];
                m.re = a;  m.im = 0.0f;
                m.cr = r * std::cos (w);
                m.ci = r * std::sin (w);
            }

            // "clic" de la baqueta
            clickEnv   = (wood ? 0.35f : 0.16f) * (0.3f + 0.7f * vShape);
            clickDecay = std::exp (-1.0f / ((float) sr * (wood ? 0.004f : 0.0015f)));
            clickCoef  = wood ? 0.20f : 0.85f;
            seed       = newStamp * 2654435761u + 12345u;

            // posicion estereo: graves a la izquierda, agudos a la derecha
            const float p  = juce::jlimit (0.0f, 1.0f, (float) (midiNote - kFirstNote) / (float) (kNumNotes - 1));
            const float pr = (0.25f + 0.5f * p) * juce::MathConstants<float>::halfPi;
            gainL = gain * std::cos (pr) * 1.41421356f;
            gainR = gain * std::sin (pr) * 1.41421356f;
        }

        void keyUp() noexcept { keyDown = false; }

        void release (float seconds) noexcept
        {
            keyDown  = false;
            released = true;
            relMul   = std::exp (-6.9078f / (juce::jmax (0.002f, seconds) * (float) sr));
        }

        void render (float* L, float* R, int numSamples) noexcept
        {
            if (! active)
                return;

            for (int i = 0; i < numSamples; ++i)
            {
                float s = 0.0f;
                for (int k = 0; k < numModes; ++k)
                {
                    auto& m = modes[(size_t) k];
                    const float nr = m.re * m.cr - m.im * m.ci;
                    const float ni = m.re * m.ci + m.im * m.cr;
                    m.re = nr;  m.im = ni;
                    s += ni;
                }

                if (clickEnv > 1.0e-5f)
                {
                    seed = seed * 1664525u + 1013904223u;
                    const float nz = (float) (int32_t) seed * 4.6566129e-10f;
                    clickLP += clickCoef * (nz - clickLP);
                    s += clickLP * clickEnv;
                    clickEnv *= clickDecay;
                }

                s *= masterEnv;
                masterEnv *= relMul;
                L[i] += s * gainL;
                R[i] += s * gainR;
            }

            float mag = 0.0f;
            for (int k = 0; k < numModes; ++k)
                mag += std::abs (modes[(size_t) k].re) + std::abs (modes[(size_t) k].im);

            if ((mag * masterEnv * gain < 1.0e-5f && clickEnv < 1.0e-5f) || masterEnv < 1.0e-5f)
                active = false;
        }

    private:
        struct Mode { float re = 0, im = 0, cr = 0, ci = 0; };

        std::array<Mode, 7> modes {};
        int numModes = 0;
        float gain = 0, gainL = 0, gainR = 0;
        float masterEnv = 1.0f, relMul = 1.0f;
        float clickEnv = 0, clickDecay = 0, clickCoef = 0, clickLP = 0;
        uint32_t seed = 1, stamp = 0;
        double sr = 44100.0;
        int note = -1;
        bool active = false, keyDown = false, released = false;
    };

    //==========================================================================
    class Synth
    {
    public:
        void prepare (double sampleRate) { sr = sampleRate; reset(); }

        void reset()
        {
            for (auto& v : voices) v = Voice();
            pedal = false;
        }

        void noteOn (int note, float velocity, float sustain, float dynamic, bool wood)
        {
            // si la misma barra se vuelve a golpear, la anterior se amortigua rapido
            for (auto& v : voices)
                if (v.isActive() && v.getNote() == note && ! v.isReleased())
                    v.release (0.010f);

            Voice* slot = nullptr;
            for (auto& v : voices)
                if (! v.isActive()) { slot = &v; break; }

            if (slot == nullptr)   // sin voces libres: robar la mas antigua (mejor una ya soltada)
            {
                for (auto& v : voices)
                {
                    if (slot == nullptr
                        || (v.isReleased() && ! slot->isReleased())
                        || (v.isReleased() == slot->isReleased() && v.getStamp() < slot->getStamp()))
                        slot = &v;
                }
            }

            slot->start (note, velocity, sr, sustain, dynamic, wood, ++counter);
        }

        void noteOff (int note, float releaseSeconds)
        {
            for (auto& v : voices)
            {
                if (v.isActive() && v.getNote() == note && v.isKeyDown())
                {
                    v.keyUp();
                    if (! pedal)
                        v.release (releaseSeconds);
                }
            }
        }

        void setPedal (bool down, float releaseSeconds)
        {
            pedal = down;
            if (! down)
                for (auto& v : voices)
                    if (v.isActive() && ! v.isKeyDown() && ! v.isReleased())
                        v.release (releaseSeconds);
        }

        void allNotesOff (float releaseSeconds)
        {
            for (auto& v : voices)
                if (v.isActive() && ! v.isReleased())
                    v.release (releaseSeconds);
        }

        void render (float* L, float* R, int numSamples) noexcept
        {
            for (auto& v : voices)
                v.render (L, R, numSamples);
        }

    private:
        std::array<Voice, kMaxVoices> voices {};
        double sr = 44100.0;
        uint32_t counter = 0;
        bool pedal = false;
    };
}
