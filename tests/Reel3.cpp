// Reel v3.0 fuer The One, Variante von ReelRender.cpp: spielt ein festes Drehbuch im Plugin ab,
// schreibt Audio (WAV, 48 kHz) und GUI-Frames (JPG, 30 fps, 2200x850).
// Build: cmake -DTHEONE_TEST_SRC=tests/ReelRender.cpp ...   Aufruf: TheOneTest <out-dir>
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include <cstdio>
#include <functional>
#include <vector>
#include <algorithm>

using namespace juce;

static constexpr double FPS = 30.0, SR = 48000.0, BPM = 120.0;
static constexpr double BEAT = 60.0 / BPM;             // 0.5 s
static constexpr double TOTAL_BEATS = 220.0;           // 110 s
static constexpr double GUI_UNTIL_BEATS = 208.0;       // danach Endkarte (104 s)

struct FixedPlayHead : AudioPlayHead
{
    Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p;
        p.setBpm (BPM);
        p.setTimeSignature (TimeSignature { 4, 4 });
        p.setIsPlaying (true);
        return p;
    }
};

struct Note { double b; int key; double len; float vel; };
struct Act  { double b; std::function<void()> fn; };
struct Ramp { double b0, b1; String id; float v0, v1; };

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI init;
    if (argc < 2) { std::printf ("usage: TheOneTest <out-dir>\n"); return 1; }
    const File outDir { String (argv[1]) };
    outDir.getChildFile ("frames").createDirectory();

    {   // Startfenster aus
        PropertiesFile::Options o; o.applicationName = "The One"; o.folderName = "Dani Koenig"; o.filenameSuffix = ".settings"; o.osxLibrarySubFolder = "Application Support";
        PropertiesFile pf (o); pf.setValue ("showAtStartup", false); pf.saveIfNeeded();
    }

    TheOneProcessor p;
    FixedPlayHead ph;
    p.setPlayHead (&ph);
    const int blk = (int) (SR / FPS);   // 1600 Samples pro Frame
    p.setPlayConfigDetails (0, 2, SR, blk);
    p.prepareToPlay (SR, blk);

    std::vector<Note> notes;
    std::vector<Act> acts;
    std::vector<Ramp> ramps;
    auto set = [&] (const char* id, float v)
    {
        if (auto* q = p.apvts.getParameter (id)) q->setValueNotifyingHost (q->convertTo0to1 (v));
        else std::printf ("unknown %s\n", id);
    };
    auto at = [&] (double b, std::function<void()> fn) { acts.push_back ({ b, std::move (fn) }); };
    auto S  = [&] (double b, const char* id, float v) { String s (id); at (b, [&set, s, v] { set (s.toRawUTF8(), v); }); };
    auto R  = [&] (double b0, double b1, const char* id, float v0, float v1) { ramps.push_back ({ b0, b1, id, v0, v1 }); };
    auto N  = [&] (double b, int key, double len, float vel = 0.85f) { notes.push_back ({ b, key, len, vel }); };
    auto chord = [&] (double b, std::vector<int> ks, double len, float vel = 0.8f) { for (int k : ks) N (b, k, len, vel); };
    auto prog = [&] (double b, int i) { at (b, [&p, i] { p.setCurrentProgram (i); }); };
    const float DIV8D = 6.0f / 14.0f;     // Effekt-Sync 1/8 D
    const float LFO8 = 7.0f / 12.0f;      // LFO-Sync 1/8

    // ================= Reel v3.0 (110 s, 120 BPM, Beat = 0.5 s) =================
    TheOneEditor* edp = nullptr;
    std::vector<std::pair<double,int>> zooms;
    auto Z = [&] (double b, int g) { zooms.push_back ({ b, g }); at (b, [&edp, g] { if (edp) edp->setZoom (g, true); }); };
    const int riff[8] = { 45, 45, 57, 45, 43, 45, 48, 45 };

    // 0-12: Hook, Pad mit Analog-Charakter (ALL)
    prog (0, 44);
    S (0, "out_vol", 0.75f);
    chord (0.1, { 45, 52, 55, 59, 60 }, 11.6, 0.75f);
    // 12-32: ANALOG (VOICE · CHORD): erst sauber digital, dann Drift aufdrehen
    Z (12, 3);
    S (12, "c_analog", 0.0f);
    chord (12.1, { 41, 48, 52, 57, 60 }, 9.6, 0.75f);
    R (14, 22, "c_analog", 0.0f, 0.9f);
    chord (22.1, { 45, 52, 55, 59, 64 }, 9.6, 0.75f);
    // 32-52: MIXER DRIVE (MIXER · FILTER), Fat Moog
    prog (32, 51);
    S (32, "out_vol", 0.78f);
    Z (32, 6);
    S (32.05, "mix_drive", 0.0f);
    for (int bar = 8; bar < 13; ++bar)
        for (int k = 0; k < 8; ++k) N (bar * 4.0 + k * 0.5, riff[k], 0.4, k % 4 == 0 ? 0.95f : 0.7f);
    R (34, 46, "mix_drive", 0.0f, 0.75f);
    // 52-76: neuer Ladder-Filter, Resonanz hoch, Bass bleibt
    prog (52, 9);
    S (52, "out_vol", 0.78f);
    for (int bar = 13; bar < 19; ++bar)
        for (int k = 0; k < 8; ++k) N (bar * 4.0 + k * 0.5, riff[k], 0.35, k % 4 == 0 ? 1.0f : 0.7f);
    R (52, 64, "lad_res", 0.2f, 0.62f);
    R (52, 66, "lad_cut", 0.3f, 0.62f);
    R (66, 75.5, "lad_cut", 0.62f, 0.36f);
    // 76-120: 83 PRESETS (DISPLAY) - drei Presets, von Hand gespielt, alles in a-Moll
    Z (76, 4);
    prog (76, 72);                                   // Chord - Detroit Strings (Min9)
    S (76.02, "out_vol", 0.72f);
    N (76.1, 57, 6.6, 0.8f);                         // Am9
    N (83.1, 50, 6.6, 0.8f);                         // Dm9
    prog (90, 21);                                   // Keys - Poly Synth
    S (90.02, "out_vol", 0.72f);
    chord (90.1, { 57, 60, 64, 67 }, 1.5, 0.8f); chord (92.1, { 57, 60, 64, 67 }, 1.5, 0.75f);   // Am7
    chord (94.1, { 53, 57, 60, 64 }, 1.5, 0.8f); chord (96.1, { 53, 57, 60, 64 }, 1.5, 0.75f);   // Fmaj7
    chord (98.1, { 55, 59, 62, 67 }, 1.5, 0.8f);                                                  // G
    chord (100.1, { 57, 60, 64, 67 }, 3.4, 0.8f);                                                 // Am7
    prog (104, 16);                                  // Lead - Fat Three
    S (104.02, "out_vol", 0.7f);
    N (104.1, 64, 1.4); N (106.1, 67, 0.4); N (106.6, 69, 1.4); N (108.6, 72, 2.4);
    N (111.1, 71, 0.9); N (112.1, 69, 0.9); N (113.1, 67, 0.9); N (114.1, 64, 3.6);

    // 120-144: Akkorde (VOICE · CHORD)
    prog (120, 32);
    S (120, "out_vol", 0.8f);
    Z (120, 3);
    const int roots[4] = { 57, 50, 52, 57 };   // Am7 - Dm7 - Em7 - Am7 (alles in a-Moll)
    for (int bar = 30; bar < 36; ++bar)
        for (double off : { 0.5, 1.5, 2.5, 3.5 })
            N (bar * 4.0 + off, roots[(bar - 30) % 4], 0.3, 0.85f);
    S (124, "v_ctype", 4); S (128, "v_cvoice", 1); S (132, "v_cinv", 1); S (136, "v_cvoice", 3); S (140, "v_cbass", 1);
    // 144-172: Sequencer (OUT · SEQ)
    prog (144, 79);
    S (144, "out_vol", 0.78f);
    Z (144, 8);
    N (144.1, 45, 27.5, 0.8f);
    S (150, "seq_p6", 7); S (152, "seq_o10", 1); S (154, "seq_sl8", 1); S (156, "seq_rnda", 1); S (156, "seq_rnd", 0.4f);
    R (146, 170, "lad_cut", 0.3f, 0.52f);
    // 172-188: Dub Delay (FX)
    prog (172, 70);
    S (172, "out_vol", 0.72f);
    Z (172, 5);
    for (int bar = 43; bar < 47; ++bar) { N (bar * 4.0 + 0.5, 57, 0.3, 0.85f); N (bar * 4.0 + 2.5, bar % 2 ? 50 : 52, 0.3, 0.8f); }   // Am7 / Dm7 / Em7
    R (176, 184, "fx1_p2", 0.55f, 0.66f);
    R (185, 187.8, "fx1_mix", 0.5f, 0.0f);
    // 188-208: zurueck zu ALL, Pad zum Schluss
    prog (188, 44);
    S (188.05, "out_vol", 0.72f);
    Z (188, 0);
    chord (188.2, { 45, 52, 55, 59, 60, 64 }, 18.0, 0.75f);

    std::stable_sort (acts.begin(), acts.end(), [] (auto& a, auto& b) { return a.b < b.b; });   // gleiche Zeit: Reihenfolge wie notiert (Programm zuerst)

    // ---------------- Editor
    std::unique_ptr<TheOneEditor> ed (dynamic_cast<TheOneEditor*> (p.createEditor()));
    ed->setSize (TheOneEditor::kW, TheOneEditor::kTotalH);
    edp = ed.get();
    {   // Zoom-Zeitpunkte fuer den Mauszeiger im Video
        String z; for (auto& [zb, zg] : zooms) z << String (zb) << " " << zg << "\n";
        outDir.getChildFile ("zooms.txt").replaceWithText (z);
    }

    AudioBuffer<float> buf (2, blk);
    AudioBuffer<float> all (2, (int) (TOTAL_BEATS * BEAT * SR) + blk);
    all.clear();
    const int nFrames = (int) std::lround (TOTAL_BEATS * BEAT * FPS);
    const int guiFrames = (int) std::lround (GUI_UNTIL_BEATS * BEAT * FPS);
    size_t ai = 0;
    JPEGImageFormat jpg; jpg.setQuality (0.9f);

    for (int f = 0; f < nFrames; ++f)
    {
        const double t0 = (double) f / FPS, t1 = (double) (f + 1) / FPS;
        const double b0 = t0 / BEAT, b1 = t1 / BEAT;
        while (ai < acts.size() && acts[ai].b < b1) acts[ai++].fn();
        for (auto& r : ramps)
            if (b0 >= r.b0 - 1e-9 && b0 <= r.b1 + 0.1)
            {
                const double u = jlimit (0.0, 1.0, (b0 - r.b0) / (r.b1 - r.b0));
                set (r.id.toRawUTF8(), (float) (r.v0 + (r.v1 - r.v0) * u));
            }
        MidiBuffer midi;
        for (auto& n : notes)
        {
            const double on = n.b * BEAT, off = (n.b + n.len) * BEAT;
            if (on >= t0 && on < t1) midi.addEvent (MidiMessage::noteOn (1, n.key, n.vel), (int) ((on - t0) * SR));
            if (off >= t0 && off < t1) midi.addEvent (MidiMessage::noteOff (1, n.key), (int) ((off - t0) * SR));
        }
        buf.clear();
        p.processBlock (buf, midi);
        for (int c = 0; c < 2; ++c) all.copyFrom (c, f * blk, buf, c, 0, blk);

        if (f < guiFrames)
        {
            ed->stepZoomForTest ((float) (1.0 / FPS));
            ed->tickForTest();
            auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
            File fo = outDir.getChildFile ("frames").getChildFile (String (f).paddedLeft ('0', 4) + ".jpg");
            fo.deleteFile();
            FileOutputStream os (fo);
            jpg.writeImageToStream (img, os);
        }
        if (f % 300 == 0) std::printf ("frame %d / %d\n", f, nFrames), std::fflush (stdout);
    }

    File wav = outDir.getChildFile ("audio.wav");
    wav.deleteFile();
    WavAudioFormat fmt;
    std::unique_ptr<AudioFormatWriter> w (fmt.createWriterFor (new FileOutputStream (wav), SR, 2, 24, {}, 0));
    w->writeFromAudioSampleBuffer (all, 0, nFrames * blk);
    w.reset();
    std::printf ("done: %d frames, audio peak %.3f\n", nFrames, all.getMagnitude (0, nFrames * blk));
    ed.reset();
    return 0;
}
