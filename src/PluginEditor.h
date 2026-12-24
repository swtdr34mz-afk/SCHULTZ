/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SCHULTZ) */
/* SCHULTZ's front: a 2U rack front in dark slate, as the hardware it follows has it. Left the modulation table in its
 * orange oval around the 3-digit LED display, the SCHULTZ logo, the scroll keys (Store, Compare); in the middle the
 * Mode and Shift keys; right the parameter matrix, six rows with an LED each, and under its six columns six endless
 * encoders (the first one red, as on the photos).
 *
 * Playing it as the hardware: Mode (or a click on a row) picks the row, the encoders edit that row's six parameters,
 * Shift the orange ones (the row's LED flashes); the display shows the value, otherwise the program. A click on a
 * printed parameter picks it too, and dragging it edits it; a right-click on an encoder or a parameter opens the DAW's
 * menu for it (MIDI Learn). Store/Compare step through the programs, Shift + Store saves; a click on the display lists
 * them. Drawn at 2000 x 362 and scaled to the window. */
#pragma once
#include "TipsText.h"
#include "ManualText.h"
#include "PluginProcessor.h"
#include "SwtdWelcome.h"
#include "../common/SwtdPicture.h"
#include "KeptPanel.h"

juce::String szValueText(int i, float v);

namespace sz_ui {

struct Fonts {
    juce::Typeface::Ptr semi, bold, mono;
    static Fonts &get();
    static void release();
    juce::Font print(float h) const;     /* the panel's condensed print */
    juce::Font tag(float h) const;       /* the groups' tags: bold, italic */
};

struct UiResources {
    UiResources() = default;
    ~UiResources();
};

class Panel;

/* one of the six encoders: endless, a dot that turns with it */
class Encoder : public juce::Component, public juce::TooltipClient
{
public:
    Encoder(Panel &p, int column) : panel(p), col(column) {}
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    juce::String getTooltip() override;
    float angle = 0.0f;
private:
    Panel &panel;
    int col, dragParam = -1;
    float acc = 0.0f, lastY = 0.0f;
    bool menu = false;
};

/* a rubber key (drawn by the panel); this takes the clicks and shows it pressed */
class Key : public juce::Component
{
public:
    std::function<void()> onPress;
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override { down = true; repaint(); if (onPress) onPress(); }
    void mouseUp(const juce::MouseEvent &) override { down = false; repaint(); }
    bool round = true;
private:
    bool down = false;
};

class Display : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit Display(Panel &p) : panel(p) {}
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
private:
    Panel &panel;
};

/* ------------------------------------------------------------------- the palette (below the front, as on JD-NEIN) --- */
/* a fader for a number parameter */
class Fader : public juce::Component, public juce::TooltipClient
{
public:
    Fader(Panel &p, int param, juce::String label) : panel(p), prm(param), label(std::move(label)) {}
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    juce::String getTooltip() override;
    juce::Rectangle<float> track() const { return { (float)getWidth() * 0.5f - 2.5f, 22.0f, 5.0f, 150.0f }; }
    Panel &panel;
    int prm;
    juce::String label;
    float shown = -1000.0f;
private:
    float startV = 0;
    bool menu = false;
};

/* a choice as a column of LEDs with their names: a click picks one */
class LedList : public juce::Component, public juce::TooltipClient
{
public:
    LedList(Panel &p, int param, juce::String label, std::vector<juce::String> names) : panel(p), prm(param), label(std::move(label)), names(std::move(names)) {}
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    juce::String getTooltip() override;
    Panel &panel;
    int prm;
    juce::String label;
    std::vector<juce::String> names;
    float shown = -1000.0f;
};

/* a choice with many values (sources, destinations, clock): a small LED window; a click lists them, the wheel steps */
class Select : public juce::Component, public juce::TooltipClient
{
public:
    Select(Panel &p, int param, juce::String label) : panel(p), prm(param), label(std::move(label)) {}
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    juce::String getTooltip() override;
    Panel &panel;
    int prm;
    juce::String label;
    float shown = -1000.0f;
};

struct Section { juce::String title; juce::Rectangle<float> r; juce::Colour c; };

/* a printed parameter in the matrix: where its main and its orange part sit */
struct Hit { juce::Rectangle<float> main, alt; int row, col; };

class Panel : public juce::Component, public juce::TooltipClient, private juce::Timer
{
public:
    std::unique_ptr<juce::Component> phone;   /* PHONE: the phone remote's QR code */
    explicit Panel(SzProcessor &p);
    ~Panel() override;
    void paint(juce::Graphics &) override;
    void paintAll(juce::Graphics &);
    bool rowLit(int r) const;
    KeptPanel kept;
    juce::String shownText;
    int shownLeds = -1;
    bool shownMidi = false;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override;
    juce::String getTooltip() override;

    static constexpr int W = 2000, RACK_H = 362, H = 1140;   /* the rack's front, the palette below it */
    SzProcessor &proc;
    int row = 5;                           /* the row the encoders edit (the VCF's, as the hardware starts) */
    bool shift = false;
    int slot = 0;                          /* MOD: the unit Select points at */
    int lastTouched = -1;
    juce::uint32 touchedAt = 0, blink = 0, midiAt = 0;
    bool edited = false;
    int shownProgram = -1;

    int paramAt(int r, int c, bool alt) const;   /* the parameter at a place (-2: MOD's Select, -1: none) */
    void step(int param, int steps);             /* an encoder's or a drag's steps */
    void setParam(int param, float v);
    void touched(int param);
    swtd::ParamWatch watch;  /* (controller and automation moves show in the display too) */
    juce::String ledText() const;
    void hostMenu(int param);
    void storeDialog();
    void programMenu(juce::Component *target = nullptr);
    static juce::Colour orange() { return juce::Colour(0xfff0a22a); }
    /* the panel's clock (ms): the system's; a film sets its own, so the display and the LEDs run in its time */
    std::function<juce::uint32()> clock;
    juce::uint32 now() const { return clock ? clock() : juce::Time::getMillisecondCounter(); }
    void turn(int col, int steps);               /* an encoder turned (as by a hand): its row's parameter, the dot moves */
    void tick() { timerCallback(); }
    /* where a control sits (for a film's camera and its hand): the palette's control for a parameter, an encoder */
    juce::Component *paletteControl(int param) const;
    juce::Component *encoder(int col) const { return enc[col].get(); }
    juce::Component *displayComponent() { return &display; }
private:
    void timerCallback() override;
    void layout();
    const Hit *hitAt(juce::Point<float> p, bool &alt) const;
    std::vector<Hit> hits;
    void buildPalette();
    std::vector<std::unique_ptr<juce::Component>> pal;
    std::vector<Section> sections;
    juce::Image palCoat, palGrime;
    std::unique_ptr<Encoder> enc[6];
    Key store, compare, mode, shiftKey;
    Display display{ *this };
    juce::Image front, grimeImg, tag;
    int dragParam = -1;
    float dragAcc = 0, dragLast = 0;
    int lastMidi = 0, lastArrived = 0;
};

/* the bar above the front: the sound (its number and name, a click lists them, the arrows step), STORE, the size (A- A+) and the view (the whole front, only the rack, only the faders) */
class Bar : public juce::Component, private juce::Timer
{
public:
    Bar(SzProcessor &p, Panel &pn) : proc(p), panel(pn) { timerCallback(); startTimerHz(8); }
    static constexpr int H = 50;
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseMove(const juce::MouseEvent &) override { repaint(); }
    void mouseExit(const juce::MouseEvent &) override { repaint(); }
    std::function<void(int)> onView;            /* a view picked */
    std::function<void(float)> onSize;          /* A- / A+ */
private:
    enum { B_PREV, B_NEXT, B_PROG, B_STORE, B_SMALLER, B_BIGGER, B_FULL, B_RACK, B_FADERS, NB };
    juce::Rectangle<float> box(int b) const;
    juce::String text(int b) const;
    void timerCallback() override;
    SzProcessor &proc;
    Panel &panel;
    juce::String shown;
    std::unique_ptr<juce::FileChooser> chooser;
};

} // namespace sz_ui

class SzEditor : public juce::AudioProcessorEditor
{
public:
    explicit SzEditor(SzProcessor &);
    ~SzEditor() override;
    void resized() override;
    void paint(juce::Graphics &g) override { g.fillAll(juce::Colour(0xff0d0e10)); }
    sz_ui::Panel &getPanel() { return panel; }
    void setView(int v);
private:
    void limits();
    SzProcessor &proc;
    juce::SharedResourcePointer<sz_ui::UiResources> resources;
    sz_ui::Panel panel;
    juce::Component holder;                     /* (the part of the front the view shows) */
    sz_ui::Bar bar{ proc, panel };
    bool ready = false;
    /* tooltips (the control under the mouse: its name and the manual's line) and the ? button (SwtdHelp.h) */
    swtd::Tips tips { this, "schultz", kTips };
    swtd::ValueEntry values { this, tips };     /* Cmd/Ctrl-click a control: type its value */
    swtd::HelpButton help { "schultz" };
    std::unique_ptr<welcome::Card> welcomeCard;   /* the first start of a new player (SwtdWelcome.h) */
    swtd::SoftWindow softWindow{*this};          /* Windows: drawn in software (SwtdPicture.h) */
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SzEditor)
};
