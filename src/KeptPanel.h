#pragma once
/* A panel's drawing kept as one picture at the window's size: a repaint only copies its spot, instead of drawing the whole
 * panel again behind it. key: what of the drawing can change, as a text (another text: drawn anew). While the size is still
 * changing (the window dragged, a section coming up) the last picture is stretched, and drawn sharp once it rests.
 *     void Panel::paint(juce::Graphics &g) { kept.paint(g, *this, key, [this](juce::Graphics &q) { paintAll(q); }); } */
#include <juce_gui_basics/juce_gui_basics.h>
#include "../common/SwtdPicture.h"

class KeptPanel
{
public:
    template <class F> void paint(juce::Graphics &g, juce::Component &c, const juce::String &key, F &&all)
    {
        const float sc = g.getInternalContext().getPhysicalPixelScaleFactor();
        if ((float)c.getWidth() * (float)c.getHeight() * sc * sc > 1.6e7f) { all(g); return; }   /* (a section zoomed on a dense screen: too large to keep) */
        const auto now = juce::Time::getMillisecondCounter();
        if (std::abs(sc - want) > 0.0005f || c.getWidth() != w || c.getHeight() != h) { want = sc; w = c.getWidth(); h = c.getHeight(); since = now; }
        const bool sized = !img.isNull() && std::abs(sc - scale) <= 0.0005f && madeW == w && madeH == h;
        if (!sized || key != madeKey) {
            if (!img.isNull() && !sized && key == madeKey && now - since < 200) {
                g.drawImage(img, c.getLocalBounds().toFloat());
                juce::Component::SafePointer<juce::Component> self(&c);
                juce::Timer::callAfterDelay(220, [self] { if (self != nullptr) self->repaint(); });
                return;
            }
            img = swtd::picture(juce::Image::ARGB, juce::jmax(1, (int)std::ceil((float)w * sc)), juce::jmax(1, (int)std::ceil((float)h * sc)), true);
            scale = sc; madeW = w; madeH = h; madeKey = key;
            juce::Graphics q(img);
            q.addTransform(juce::AffineTransform::scale(sc));
            all(q);
        }
        g.setOpacity(1.0f);
        g.drawImageTransformed(img, juce::AffineTransform::scale(1.0f / sc));
    }
    void clear() { img = {}; }

private:
    juce::Image img;
    juce::String madeKey;
    float scale = 0, want = 0;
    int w = 0, h = 0, madeW = 0, madeH = 0;
    juce::uint32 since = 0;
};
