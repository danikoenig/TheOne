#pragma once
#include "PluginProcessor.h"
#include "Look.h"

class TheOneEditor : public juce::AudioProcessorEditor, public ReadoutSink
{

public:
    explicit TheOneEditor (TheOneProcessor&);
    ~TheOneEditor() override;
    void resized() override;
    void paint (juce::Graphics&) override {}
    bool keyPressed (const juce::KeyPress&) override;
    void tickForTest();   // nur fuer den Reel-Renderer: Anzeigen ohne Timer aktualisieren

    static constexpr int kW = 2200, kH = 850;
    static constexpr int kBarH = 30;            // Zoom-Leiste oben (Design-Einheiten)
    static constexpr int kTotalH = kH + kBarH;
    static constexpr int kKeysH = 106;          // Tastatur-Streifen unten (744..850)
    class Content;
    class ZoomBar;
    class ValueBubble;

    // Sektions-Zoom: 0 = ALL, 1.. = Gruppen. animate = false springt sofort (Tests/Reel)
    void setZoom (int group, bool animate = true);
    int getZoom() const { return zoomGroup; }
    void stepZoomForTest (float seconds);       // Animation ohne Timer weiterlaufen lassen
    static int numZoomGroups();
    static juce::String zoomGroupName (int g);

    // Wertanzeige in der Zoom-Ansicht: Streifen in der Leiste oben + Bubble am Regler
    void knobTouched (juce::Component& src, const juce::String& name, const juce::String& value, bool dragging) override;
    void knobReleased() override;
    void showReadout (const juce::String& name, const juce::String& value);   // Streifen oben
private:
    TheOneProcessor& proc;
    std::unique_ptr<Content> content;
    std::unique_ptr<ZoomBar> zoomBar;
    std::unique_ptr<ValueBubble> bubble;
    juce::Component holder;                     // beschneidet den sichtbaren Ausschnitt
    std::unique_ptr<KeyboardView> zoomKeys;
    struct Dim : juce::Component
    {
        juce::Rectangle<float> keep; float amount = 0.0f; std::function<void()> onClickOutside;
        void paint (juce::Graphics& g) override
        {
            if (amount <= 0.0f) return;
            juce::Path p; p.addRectangle (getLocalBounds().toFloat()); p.addRoundedRectangle (keep, 6.0f); p.setUsingNonZeroWinding (false);
            g.setColour (juce::Colour (0xff0b0c0f).withAlpha (0.82f * amount)); g.fillPath (p);
        }
        bool hitTest (int x, int y) override { return amount > 0.5f && ! keep.contains ((float) x, (float) y); }
        void mouseDown (const juce::MouseEvent&) override { if (onClickOutside) onClickOutside(); }
    } dim;     // Tastatur bleibt im Zoom sichtbar
    int zoomGroup = 0;
    juce::Rectangle<float> viewCur, viewFrom, viewTo;
    float zoomT = 1.0f;
    struct Anim : juce::Timer { std::function<void()> f; void timerCallback() override { f(); } } anim;
    void applyView();
    juce::Rectangle<float> groupRect (int g) const;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TheOneEditor)
};
