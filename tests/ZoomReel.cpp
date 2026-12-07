// Zoom-Reel (v2.6) fuer The One, Variante von ReelRender.cpp: spielt ein festes Drehbuch im Plugin ab,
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
static constexpr double TOTAL_BEATS = 110.0;           // 55 s
static constexpr double GUI_UNTIL_BEATS = 100.0;       // danach Endkarte (50 s)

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

    // ================= Zoom-Reel v2.6 (55 s, 120 BPM) =================
    TheOneEditor* edp = nullptr;
    std::vector<std::pair<double,int>> zooms;
    auto Z = [&] (double b, int g) { zooms.push_back ({ b, g }); at (b, [&edp, g] { if (edp) edp->setZoom (g, true); }); };

    // 0-16: ALL, grosses Pad
    prog (0, 1);
    S (0, "out_vol", 0.72f);
    chord (0.1, { 45, 52, 55, 59, 60 }, 7.6, 0.75f);
    chord (8.1, { 41, 48, 52, 57 }, 7.6, 0.75f);
    // 16-28: OSC, Dub-House-Stab, Wave Angle / Beat bewegen
    prog (16, 32);
    S (16, "out_vol", 0.8f);
    Z (16, 2);
    const int roots[4] = { 57, 53, 55, 52 };
    for (int bar = 4; bar < 23; ++bar)
        for (double off : { 0.5, 1.5, 2.5, 3.5 })
            N (bar * 4.0 + off, roots[(bar - 4) % 4], 0.3, 0.85f);
    R (18, 26, "osc1_angle", 0.0f, 0.8f);
    R (20, 27, "osc2_beat", 0.3f, 1.5f);
    // 28-40: VOICE / CHORD
    Z (28, 3);
    S (30, "v_ctype", 10); S (33, "v_ctype", 3); S (35, "v_cvoice", 3); S (37, "v_cbass", 1);
    // 40-52: MIXER / FILTER
    Z (40, 6);
    R (41, 46, "lad_cut", 0.42f, 0.75f);
    R (46, 51, "lad_cut", 0.75f, 0.38f);
    S (44, "lad_res", 0.45f);
    // 52-60: ENVELOPES
    Z (52, 7);
    R (53, 59, "aeg_dec", 0.64f, 0.75f);
    R (53, 59, "feg_dec", 0.52f, 0.66f);
    // 60-72: FX, Dub Delay
    Z (60, 5);
    R (61, 66, "fx1_mix", 0.4f, 0.55f);
    R (64, 70, "fx1_p2", 0.5f, 0.6f);
    S (68, "fx2_type", 11); S (68, "fx2_mix", 0.3f);
    R (70, 71.8, "fx1_mix", 0.55f, 0.0f);
    // 72-92: OUT / SEQ, Acid Line
    prog (72, 36);
    S (72, "out_vol", 0.82f);
    Z (72, 8);
    N (72.1, 45, 19.5, 0.8f);
    R (72, 84, "lad_cut", 0.3f, 0.55f);
    S (80, "seq_p4", 7); S (81, "seq_o10", 1); S (82, "seq_sl8", 1); S (83, "seq_ac3", 1);
    R (84, 91.5, "out_clip", 0.0f, 0.22f);
    // 92-100: zurueck zu ALL, Pad zum Schluss
    S (92.2, "out_clip", 0.0f);
    prog (92, 1);
    S (92.05, "out_vol", 0.68f);
    Z (92, 0);
    chord (92.2, { 45, 52, 55, 59, 60 }, 14.0, 0.75f);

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
