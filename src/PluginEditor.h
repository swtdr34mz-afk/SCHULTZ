/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SCHULTZ) */
/* SCHULTZ's front: a 1990s car radio's faceplate, wide. Left the big DATA knob, in the middle the backlit LCD (the row's
 * name as a band, the program as a big number, the sound's name in dot matrix, the row's six parameters with their
 * values and bars), under it the six preset keys; right the brand, SEEK, DISP, MEMO, BAND and F.
 *
 * Playing it: BAND (or a click on the band in the LCD) picks the row - OSC, LFO/MIX, ENV 1/2, MOD, ARP/GLB, VCF/VCA;
 * the preset keys 1-6 (or a click on a column in the LCD) pick one of its six parameters; the DATA knob turns it. F
 * gives each column its second parameter (in the ENV row: ENV 2). A drag on a column in the LCD changes it too, a
 * double-click sets it back, a right-click opens the DAW's menu (MIDI Learn). SEEK steps through the programs, MEMO
 * saves, DISP (or a click on the name) lists them. Drawn at 2000 x 362 and scaled to the window. */
#pragma once
#include "TipsText.h"
#include "PluginProcessor.h"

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
    Encoder(Panel &p, int column) : panel(p), col(column) {}   /* column -1: the DATA knob (the chosen column) */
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
    int column() const;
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

/* the LCD: everything on it is drawn here; a click on the band steps the row, on the name lists the programs, on a
   column picks it (a drag changes it, a double-click resets it, a right-click opens the DAW's menu) */
class Display : public juce::Component, public juce::TooltipClient
{
public:
    explicit Display(Panel &p) : panel(p) {}
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    juce::String getTooltip() override;
    static constexpr float CW = 1060.0f / 6.0f;          /* a column's width */
    int columnAt(juce::Point<float> p) const;            /* -1: not on the columns */
private:
    Panel &panel;
    int dragParam = -1;
    float acc = 0, lastY = 0;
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

class Panel : public juce::Component, public juce::TooltipClient, private juce::Timer
{
public:
    std::unique_ptr<juce::Component> phone;   /* PHONE: the phone remote's QR code */
    explicit Panel(SzProcessor &p);
    ~Panel() override;
    void paint(juce::Graphics &) override;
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
    static juce::Colour orange() { return juce::Colour(0xff5ce8d4); }   /* (the accent: the LCD's backlight) */
    static juce::Colour lcd() { return juce::Colour(0xffffb347); }
    int col = 0;                           /* the column the DATA knob edits (the preset keys 1-6) */
    juce::String lcdName(int r, int c, bool alt) const;   /* a column's name on the LCD */
    float spec[16] = {};                   /* the LCD's spectrum bars (the sound's output) */
    float ringShown = -1e9f;
    int ringParam = -99;
    /* the panel's clock (ms): the system's; a film sets its own, so the display and the LEDs run in its time */
    std::function<juce::uint32()> clock;
    juce::uint32 now() const { return clock ? clock() : juce::Time::getMillisecondCounter(); }
    void turn(int col, int steps);               /* an encoder turned (as by a hand): its row's parameter, the dot moves */
    void tick() { timerCallback(); }
    /* where a control sits (for a film's camera and its hand): the palette's control for a parameter, an encoder */
    juce::Component *paletteControl(int param) const;
    juce::Component *encoder(int) const { return knob.get(); }
    juce::Component *displayComponent() { return &display; }
private:
    void timerCallback() override;
    void buildPalette();
    std::vector<std::unique_ptr<juce::Component>> pal;
    std::vector<Section> sections;
    juce::Image palCoat, palGrime;
    std::unique_ptr<Encoder> knob;
    Key store, compare, mode, shiftKey, memo, disp;   /* (SEEK down, SEEK up, BAND, F, MEMO, DISP) */
    Key preset[6];
    Display display{ *this };
    juce::Image front, grimeImg, tag;
    int dragParam = -1;
    float dragAcc = 0, dragLast = 0;
    int lastMidi = 0, lastArrived = 0;
};

/* the bar above the front: the sound (its number and name, a click lists them, the arrows step), STORE, the hardware's
   SysEx (.syx / .mid in, .syx out), the size (A- A+) and the view (the whole front, only the rack, only the faders) */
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
    enum { B_PREV, B_NEXT, B_PROG, B_STORE, B_IMPORT, B_EXPORT, B_SMALLER, B_BIGGER, B_FULL, B_RACK, B_FADERS, NB };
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
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SzEditor)
};
