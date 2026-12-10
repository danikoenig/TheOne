// Pegel- und Plausibilitaetspruefung aller Werks-Presets (lokal): rendert je Preset eine Probe und misst RMS/Peak.
#include "../Source/PluginProcessor.h"
#include "../Source/FactoryPresets.h"
#include <cstdio>
#include <cmath>
using namespace juce;

struct PH : AudioPlayHead
{
    Optional<PositionInfo> getPosition() const override
    { PositionInfo p; p.setBpm (120.0); p.setTimeSignature (TimeSignature { 4, 4 }); p.setIsPlaying (true); return p; }
};

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI init;
    const double sr = 48000.0; const int blk = 512;
    if (argc > 1 && String (argv[1]) == "mw")
    {   // Mod-Wheel-Ziele: jedes Ziel mit Rad-Fahrt, Ende-RMS und Peak vergleichen
        auto run = [&] (int prg, int dest, bool wheel, const char* wav)
        {
            TheOneProcessor p; PH ph; p.setPlayHead (&ph);
            p.setPlayConfigDetails (0, 2, sr, blk); p.prepareToPlay (sr, blk); p.setCurrentProgram (prg);
            if (dest >= 0) { auto* d = p.apvts.getParameter ("c_mwdest"); d->setValueNotifyingHost (d->convertTo0to1 ((float) dest)); }
            std::printf ("  [%s mwdest %.0f amt %.2f fx1 %.0f mix %.2f]\n", p.getProgramName (prg).toRawUTF8(), p.apvts.getRawParameterValue ("c_mwdest")->load(), p.apvts.getRawParameterValue ("c_mwamt")->load(), p.apvts.getRawParameterValue ("fx1_type")->load(), p.apvts.getRawParameterValue ("fx1_mix")->load());
            const int total = (int) (sr * 4.0); AudioBuffer<float> out (2, total); out.clear();
            double tail = 0, body = 0; float peak = 0; bool bad = false;
            for (int pos = 0; pos < total; pos += blk)
            {
                const int n = std::min (blk, total - pos); AudioBuffer<float> b (2, n); b.clear(); MidiBuffer m;
                if (pos == 0) for (int k : { 57, 60, 64 }) m.addEvent (MidiMessage::noteOn (1, k, (uint8) 100), 0);
                const double t = pos / sr;
                const int cc = wheel ? (t > 0.02 && t < 0.4 ? 127 : 0) : 0;
                m.addEvent (MidiMessage::controllerEvent (1, 1, cc), 0);
                if (t >= 1.0 && t < 1.0 + blk / sr) for (int k : { 57, 60, 64 }) m.addEvent (MidiMessage::noteOff (1, k), 0);
                p.processBlock (b, m);
                for (int c = 0; c < 2; ++c) { out.copyFrom (c, pos, b, c, 0, n);
                    for (int i = 0; i < n; ++i) { const float v = b.getSample (c, i); if (! std::isfinite (v)) bad = true;
                        peak = std::max (peak, std::abs (v)); if (t > 1.6) tail += v * v; else if (t > 0.02) body += v * v; } }
            }
            if (wav != nullptr) { File f (String ("/tmp/") + wav); f.deleteFile(); WavAudioFormat w;
                std::unique_ptr<AudioFormatWriter> wr (w.createWriterFor (new FileOutputStream (f), sr, 2, 24, {}, 0)); wr->writeFromAudioSampleBuffer (out, 0, total); }
            std::printf ("prg %2d dest %d wheel %d  body %.4f tail %.5f peak %.3f%s\n", prg, dest, (int) wheel, std::sqrt (body / sr), std::sqrt (tail / sr), peak, bad ? " NAN!" : "");
        };
        TheOneProcessor q; int dub = 0, init = 0;
        for (int i = 0; i < q.getNumPrograms(); ++i) if (q.getProgramName (i) == "Pluck - Dub Echo") dub = i;
        std::printf ("Init default target: %.0f\n", q.apvts.getRawParameterValue ("c_mwdest")->load());
        for (int d = 0; d <= 5; ++d) run (init, d, true, nullptr);
        return 0;
    }
    const File wavDir = argc > 1 ? File (String (argv[1])) : File();
    {   // alle Parameter-IDs der Werks-Presets pruefen
        TheOneProcessor chk; int bad = 0;
        for (auto& pr : TO::factoryPrograms())
            for (auto& kv : pr.v)
                if (chk.apvts.getParameter (kv.first) == nullptr) { std::printf ("UNKNOWN ID %s in %s\n", kv.first, pr.name); ++bad; }
        std::printf ("id check: %d unknown\n", bad);
        int oor = 0;
        for (auto& pr : TO::factoryPrograms())
            for (auto& kv : pr.v)
                if (auto* rp = dynamic_cast<RangedAudioParameter*> (chk.apvts.getParameter (kv.first)))
                {
                    const auto& rg = rp->getNormalisableRange();
                    if (kv.second < rg.start - 1e-4f || kv.second > rg.end + 1e-4f)
                    { std::printf ("OUT OF RANGE %s = %g (%g..%g) in %s\n", kv.first, kv.second, rg.start, rg.end, pr.name); ++oor; }
                }
        std::printf ("range check: %d out of range\n", oor);
        int dup = 0;
        for (auto& pr : TO::factoryPrograms())
            for (size_t a = 0; a < pr.v.size(); ++a) for (size_t b = a + 1; b < pr.v.size(); ++b)
                if (String (pr.v[a].first) == pr.v[b].first) { std::printf ("DUPLICATE %s in %s\n", pr.v[a].first, pr.name); ++dup; }
        std::printf ("duplicate check: %d\n", dup);
        int au = 0; for (auto* pp : chk.getParameters()) if (pp->isAutomatable()) ++au;
        std::printf ("param count: %d (automatable %d)\n", (int) chk.getParameters().size(), au);
        for (int i = 0; i < chk.getParameters().size(); ++i) { auto* pp = dynamic_cast<AudioProcessorParameterWithID*> (chk.getParameters()[i]); std::printf ("  #%d %s %s\n", i, pp ? pp->paramID.toRawUTF8() : "", chk.getParameters()[i]->getName (40).toRawUTF8()); }
    }
    for (int prg = 0;; ++prg)
    {
        TheOneProcessor p; PH ph; p.setPlayHead (&ph);
        if (prg >= p.getNumPrograms()) break;
        p.setPlayConfigDetails (0, 2, sr, blk); p.prepareToPlay (sr, blk);
        p.setCurrentProgram (prg);
        const String name = p.getProgramName (prg);
        const bool mono = name.startsWith ("Bass") || name.startsWith ("Lead") || name.startsWith ("Seq") || name.startsWith ("Chord");
        const int total = (int) (sr * 4.0), noteOff = (int) (sr * 3.0);
        AudioBuffer<float> out (2, total); out.clear();
        double sum = 0; float peak = 0; bool bad = false;
        for (int pos = 0; pos < total; pos += blk)
        {
            const int n = std::min (blk, total - pos);
            AudioBuffer<float> b (2, n); b.clear();
            MidiBuffer m;
            auto notes = mono ? std::vector<int> { 45 } : std::vector<int> { 57, 60, 64, 67 };
            if (mono && ! name.startsWith ("Seq") && ! name.startsWith ("Chord"))
            {   // kleine Linie fuer Bass/Lead: Achtel
                for (int k = 0; k < 6; ++k)
                {
                    const int on = (int) (k * 0.5 * sr), off = (int) ((k * 0.5 + 0.4) * sr);
                    const int key = (name.startsWith ("Lead") ? 60 : 36) + (k % 3 == 2 ? 7 : (k % 3) * 3);
                    if (on >= pos && on < pos + n) m.addEvent (MidiMessage::noteOn (1, key, (uint8) 100), on - pos);
                    if (off >= pos && off < pos + n) m.addEvent (MidiMessage::noteOff (1, key), off - pos);
                }
            }
            else
            {
                if (pos == 0) for (int k : notes) m.addEvent (MidiMessage::noteOn (1, k, (uint8) 100), 0);
                if (noteOff >= pos && noteOff < pos + n) for (int k : notes) m.addEvent (MidiMessage::noteOff (1, k), noteOff - pos);
            }
            p.processBlock (b, m);
            for (int c = 0; c < 2; ++c)
            {
                out.copyFrom (c, pos, b, c, 0, n);
                for (int i = 0; i < n; ++i)
                {
                    const float v = b.getSample (c, i);
                    if (! std::isfinite (v)) bad = true;
                    if (pos < noteOff) sum += v * v;
                    peak = std::max (peak, std::abs (v));
                }
            }
        }
        const double rms = std::sqrt (sum / (2.0 * noteOff));
        std::printf ("%2d  %-28s rms %6.1f dB  peak %5.2f %s\n", prg, name.toRawUTF8(), 20 * std::log10 (rms + 1e-9), peak, bad ? "NaN!" : "");
        if (wavDir != File())
        {
            wavDir.createDirectory();
            auto f = wavDir.getChildFile (String (prg).paddedLeft ('0', 2) + " " + File::createLegalFileName (name) + ".wav");
            f.deleteFile();
            WavAudioFormat wf;
            if (auto w = std::unique_ptr<AudioFormatWriter> (wf.createWriterFor (new FileOutputStream (f), sr, 2, 24, {}, 0)))
                w->writeFromAudioSampleBuffer (out, 0, total);
        }
    }
    return 0;
}
