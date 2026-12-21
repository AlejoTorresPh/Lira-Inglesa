// Test de render: genera audio de prueba (WAV), comprueba que es valido y
// guarda una captura de la interfaz. Uso:  LiraRenderTest <carpeta_salida>

#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include <cstdio>

using namespace juce;

static bool renderScenario (LiraProcessor& proc, const File& out, const char* label)
{
    const int block = 512;
    const double sr = 44100.0;
    AudioBuffer<float> buf (2, block), all (2, (int) (sr * 4.0));
    MidiBuffer midi;
    int written = 0;

    auto run = [&] (int blocks)
    {
        for (int b = 0; b < blocks && written + block <= all.getNumSamples(); ++b)
        {
            proc.processBlock (buf, midi);
            midi.clear();
            for (int c = 0; c < 2; ++c)
                all.copyFrom (c, written, buf, c, 0, block);
            written += block;
        }
    };

    proc.prepareToPlay (sr, block);

    // arpegio C6-E6-G6-C7 y despues un acorde, con las 3 primeras soltadas tarde
    const int notes[] = { 72, 76, 79, 84 };
    for (int n : notes)
    {
        midi.addEvent (MidiMessage::noteOn (1, n, (uint8) 100), 0);
        run (14);
        midi.addEvent (MidiMessage::noteOff (1, n), 0);
    }
    run (20);
    for (int n : { 70, 74, 79, 95 })
        midi.addEvent (MidiMessage::noteOn (1, n, (uint8) 90), 0);
    run (40);
    for (int n : { 70, 74, 79, 95 })
        midi.addEvent (MidiMessage::noteOff (1, n), 0);
    run (80);

    float peak = 0.0f; double sum = 0.0; bool bad = false;
    for (int c = 0; c < 2; ++c)
        for (int i = 0; i < written; ++i)
        {
            const float v = all.getSample (c, i);
            if (! std::isfinite (v)) bad = true;
            peak = jmax (peak, std::abs (v));
            sum += (double) v * v;
        }
    const double rms = std::sqrt (sum / (2.0 * written));

    // la cola debe haber decaido casi a cero
    float tailPeak = 0.0f;
    for (int i = written - 2048; i < written; ++i)
        tailPeak = jmax (tailPeak, std::abs (all.getSample (0, i)));

    std::printf ("[%s] muestras=%d  pico=%.3f  rms=%.4f  cola_final=%.6f  NaN/inf=%s\n",
                 label, written, peak, rms, tailPeak, bad ? "SI" : "no");

    WavAudioFormat wav;
    out.deleteFile();
    std::unique_ptr<AudioFormatWriter> w (wav.createWriterFor (new FileOutputStream (out), sr, 2, 16, {}, 0));
    if (w != nullptr)
        w->writeFromAudioSampleBuffer (all, 0, written);

    return ! bad && peak > 0.05f && peak <= 1.0f && tailPeak < 0.01f;
}

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI init;
    const File dir (argc > 1 ? String (argv[1]) : String ("/tmp"));
    dir.createDirectory();

    LiraProcessor proc;
    bool ok = true;

    ok &= renderScenario (proc, dir.getChildFile ("lira_metal.wav"), "LIRA");
    proc.apvts.getParameter ("timbre")->setValueNotifyingHost (1.0f);
    ok &= renderScenario (proc, dir.getChildFile ("lira_madera.wav"), "XILOFONO");
    proc.apvts.getParameter ("timbre")->setValueNotifyingHost (0.0f);

    // captura de la GUI con algunas barras iluminadas
    for (int pass = 0; pass < 2; ++pass)
    {
        std::unique_ptr<AudioProcessorEditor> ed (proc.createEditor());
        ed->setBounds (0, 0, ed->getWidth(), ed->getHeight());
        proc.keyboardState.noteOn (1, 72, 0.9f);
        proc.keyboardState.noteOn (1, 79, 0.7f);
        proc.keyboardState.noteOn (1, 85, 0.8f);
        proc.keyboardState.noteOn (1, 71, 0.8f);
        proc.keyboardState.noteOn (1, 93, 0.8f);

        AudioBuffer<float> b (2, 512);
        MidiBuffer m;
        proc.processBlock (b, m);
        MessageManager::getInstance()->runDispatchLoopUntil (150);
        proc.keyboardState.allNotesOff (1);

        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        const File png = dir.getChildFile (pass == 0 ? "gui_lira.png" : "gui_xilofono.png");
        png.deleteFile();
        PNGImageFormat fmt;
        FileOutputStream os (png);
        fmt.writeImageToStream (img, os);
        std::printf ("GUI %dx%d -> %s\n", img.getWidth(), img.getHeight(), png.getFullPathName().toRawUTF8());

        ed.reset();
        proc.apvts.getParameter ("timbre")->setValueNotifyingHost (1.0f);
        MessageManager::getInstance()->runDispatchLoopUntil (60);
    }

    std::printf ("%s\n", ok ? "TEST OK" : "TEST FALLO");
    return ok ? 0 : 1;
}
