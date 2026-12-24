#include "Editor.h"
#include "BinaryData.h"
#include "Layout.h"
using namespace juce;

namespace {
Image asset(const char* data, int size) { return ImageCache::getFromMemory(data, size); }
#define ASSET(n) asset(BinaryData::n, BinaryData::n##Size)

Font face(const char* d, int n, float h) { auto t = Typeface::createSystemTypefaceFor(d, (size_t) n); return Font(FontOptions(t).withHeight(h)); }
Font bold(float h) { static Font f = face(BinaryData::BarlowCondensedBold_ttf, BinaryData::BarlowCondensedBold_ttfSize, 20); return f.withHeight(h); }
Font semi(float h) { static Font f = face(BinaryData::BarlowCondensedSemiBold_ttf, BinaryData::BarlowCondensedSemiBold_ttfSize, 20); return f.withHeight(h); }
Font script(float h) { static Font f = face(BinaryData::YellowtailRegular_ttf, BinaryData::YellowtailRegular_ttfSize, 20); return f.withHeight(h); }
Font segment(float h) { static Font f = face(BinaryData::DSEG14ClassicRegular_ttf, BinaryData::DSEG14ClassicRegular_ttfSize, 20); return f.withHeight(h); }

// Area-averaged downscale; keeps the 3D renders crisp at any window size.
Image shrink(Image src, int w, int h) {
    w = jmax(1, w); h = jmax(1, h);
    while (src.getWidth() >= w * 2 && src.getHeight() >= h * 2) {
        Image half(src.getFormat(), src.getWidth() / 2, src.getHeight() / 2, false); Image::BitmapData a(src, Image::BitmapData::readOnly), b(half, Image::BitmapData::writeOnly); const int ps = a.pixelStride;
        for (int y = 0; y < b.height; ++y) { const uint8 *p = a.getLinePointer(y * 2), *q = a.getLinePointer(y * 2 + 1); uint8* o = b.getLinePointer(y);
            for (int x = 0; x < b.width; ++x, p += ps * 2, q += ps * 2, o += b.pixelStride) for (int c = 0; c < ps; ++c) o[c] = (uint8) ((p[c] + p[c + ps] + q[c] + q[c + ps] + 2) >> 2); }
        src = half;
    }
    return src.getWidth() == w && src.getHeight() == h ? src : src.rescaled(w, h, Graphics::highResamplingQuality);
}
// Cached copy at the exact device resolution.
struct Sprite {
    Image src, cache; Sprite() = default; explicit Sprite(Image i) : src(i) {}
    void draw(Graphics& g, Rectangle<float> r, float alpha = 1) {
        const float s = g.getInternalContext().getPhysicalPixelScaleFactor(); const int w = roundToInt(r.getWidth() * s), h = roundToInt(r.getHeight() * s);
        if (cache.getWidth() != w || cache.getHeight() != h) cache = shrink(src, w, h);
        g.setOpacity(alpha); g.drawImage(cache, r); g.setOpacity(1);
    }
};
struct KnobStrip {
    enum { frames = 72, px = 256 }; Image strip; std::map<int, Image> cache;
    void draw(Graphics& g, Rectangle<float> r, float pos) {
        const float s = g.getInternalContext().getPhysicalPixelScaleFactor(); const int w = jmax(8, roundToInt(r.getWidth() * s)), f = jlimit(0, frames - 1, roundToInt(pos * (frames - 1)));
        if (cache.size() > 1200) cache.clear();
        auto& im = cache[w * 100 + f]; if (im.isNull()) im = shrink(strip.getClippedImage({ 0, f * px, px, px }).createCopy(), w, w); g.drawImage(im, r);
    }
};
void glow(Graphics& g, Point<float> c, float r, Colour col, float a) {
    ColourGradient gr(col.withAlpha(a), c, col.withAlpha(0.f), c.translated(r, 0), true); gr.addColour(.35, col.withAlpha(a * .42f)); g.setGradientFill(gr); g.fillEllipse(Rectangle<float>(r * 2, r * 2).withCentre(c));
}
void glowText(Graphics& g, const String& t, Rectangle<float> r, Justification j, Colour c, float a) {
    g.setColour(c.withAlpha(.13f * a)); for (auto o : { Point<float>(-1.5f, 0), Point<float>(1.5f, 0), Point<float>(0, -1.5f), Point<float>(0, 1.5f) }) g.drawText(t, r + o, j, false);
    g.setColour(c.withAlpha(a)); g.drawText(t, r, j, false);
}
void glassSheen(Graphics& g, Rectangle<float> r) {
    Path p; p.startNewSubPath(r.getTopLeft()); p.lineTo(r.getX() + r.getWidth() * .46f, r.getY()); p.lineTo(r.getX() + r.getWidth() * .30f, r.getBottom()); p.lineTo(r.getBottomLeft()); p.closeSubPath();
    g.setGradientFill(ColourGradient(Colours::white.withAlpha(.075f), r.getTopLeft(), Colours::white.withAlpha(.01f), r.getBottomLeft(), false)); g.fillPath(p);
    g.setGradientFill(ColourGradient(Colours::black.withAlpha(.55f), r.getTopLeft(), Colours::transparentBlack, r.getTopLeft().translated(0, 12), false)); g.fillRect(r.withHeight(12));
}
Colour ledColour(const String& n) { return n == "green" ? Colour(0xff35ff5a) : n == "red" ? Colour(0xffff3020) : n == "blue" ? Colour(0xff3c9cff) : Colour(0xffff8a1c); }
const Colour vfd(0xff56e6ff), amber(0xffffa63a), ice(0xff9cc8ff);

constexpr int faderTravel = 384, faderPad = 28; // 12 dB each way
struct Skin : LookAndFeel_V4 {
    Skin() {
        setColour(PopupMenu::backgroundColourId, Colour(0xff151517)); setColour(PopupMenu::textColourId, Colour(0xffe9e6dd)); setColour(PopupMenu::headerTextColourId, Colour(0xffd9ad5e));
        setColour(PopupMenu::highlightedBackgroundColourId, Colour(0xffd9ad5e)); setColour(PopupMenu::highlightedTextColourId, Colour(0xff17120a));
        setColour(TooltipWindow::backgroundColourId, Colour(0xff151517)); setColour(TooltipWindow::textColourId, Colour(0xffe9e6dd)); setColour(TooltipWindow::outlineColourId, Colour(0xff3a3a3e));
    }
    Font getPopupMenuFont() override { return semi(19); }
    Slider::SliderLayout getSliderLayout(Slider& s) override { // EQ faders: make the drag range match the drawn track
        if (s.getSliderStyle() != Slider::LinearVertical) return LookAndFeel_V4::getSliderLayout(s);
        Slider::SliderLayout l; l.sliderBounds = { 0, faderPad, s.getWidth(), faderTravel }; return l;
    }
};
} // namespace

struct Shared { KnobStrip strip[3]; Sprite off, on[4]; SharedResourcePointer<Skin> skin; Colour tint { 0xffd9ad5e }; std::function<void(Slider*, int)> hover; };
int stripIndex(char c) { return c == 'A' ? 0 : c == 'B' ? 1 : 2; }

// Every rotary in the plugin. Hardware pages use the rendered strips, control areas use the flat ring style.
class Knob final : public Slider {
public:
    enum Style { rendered, flat };
    Knob(RackProcessor& p, Shared& s, String id_, String label_, int d_, Style st, char strip_ = 'A') : id(std::move(id_)), label(std::move(label_)), dia((float) d_), style(st), strip(strip_), shared(s) {
        setSliderStyle(RotaryHorizontalVerticalDrag); setTextBoxStyle(NoTextBox, false, 0, 0); setMouseDragSensitivity(230);
        att = std::make_unique<AudioProcessorValueTreeState::SliderAttachment>(p.apvts, id, *this);
        auto* r = p.apvts.getParameter(id); setDoubleClickReturnValue(true, r->convertFrom0to1(r->getDefaultValue())); setTitle(r->getName(40)); bipolar = r->getNormalisableRange().start < 0 && r->getNormalisableRange().end > 0;
    }
    void place(int x, int y) { if (style == rendered) { const int s = (int) std::ceil(dia * 1.56f); setBounds(x - s / 2, y - s / 2, s, s); } else setBounds(x - 50, y - (int) (dia * .5f) - 9, 100, (int) dia + 58); }
    Point<float> centre() const { return style == rendered ? getLocalBounds().toFloat().getCentre() : Point<float>(50, dia * .5f + 9); }
    void paint(Graphics& g) override {
        const auto c = centre(); const float pos = (float) valueToProportionOfLength(getValue()); const bool hot = isMouseOverOrDragging();
        if (style == rendered) { if (hot) glow(g, c, dia * .74f, Colour(0xffffd9a0), .26f); shared.strip[stripIndex(strip)].draw(g, Rectangle<float>(dia * 1.55f, dia * 1.55f).withCentre(c), pos); return; }
        const float a = isEnabled() ? 1.f : .32f, r = dia * .5f, st = -2.356f, en = 2.356f, an = st + (en - st) * pos; Path bg, fg; bg.addCentredArc(c.x, c.y, r + 4, r + 4, 0, st, en, true); g.setColour(Colours::white.withAlpha(.13f * a)); g.strokePath(bg, PathStrokeType(2.6f, PathStrokeType::curved, PathStrokeType::rounded));
        fg.addCentredArc(c.x, c.y, r + 4, r + 4, 0, bipolar ? 0.f : st, an, true); g.setColour(shared.tint.withAlpha(a)); g.strokePath(fg, PathStrokeType(2.6f, PathStrokeType::curved, PathStrokeType::rounded));
        const auto e = Rectangle<float>(r * 2 - 5, r * 2 - 5).withCentre(c); glow(g, c.translated(0, 4), r * 1.25f, Colours::black, .5f * a); g.setGradientFill(ColourGradient(Colour(hot ? 0xff4a4d55 : 0xff3c3f46).withAlpha(a), e.getX() + r * .5f, e.getY(), Colour(0xff17181b).withAlpha(a), e.getRight() - r * .4f, e.getBottom(), false)); g.fillEllipse(e);
        g.setColour(Colours::white.withAlpha(.16f * a)); g.drawEllipse(e.reduced(.6f), 1); g.setColour(Colour(0xffece8df).withAlpha(a)); g.drawLine({ c.getPointOnCircumference(r * .34f, an), c.getPointOnCircumference(r * .74f, an) }, 2.6f);
        g.setFont(semi(14.5f)); g.setColour(Colour(0xffa9abb2).withAlpha(a)); const int off = dia < 45 ? 4 : 0; g.drawText(label, 0, (int) dia + 19 - off, 100, 16, Justification::centred); g.setFont(semi(16)); g.setColour(Colour(0xfff1ede4).withAlpha(a)); g.drawText(getTextFromValue(getValue()), 0, (int) dia + 35 - 2 * off, 100, 18, Justification::centred);
    }
    bool hitTest(int x, int y) override { return Point<float>((float) x, (float) y).getDistanceFrom(centre()) < dia * .64f; }
    void mouseEnter(const MouseEvent& e) override { Slider::mouseEnter(e); if (style == rendered) shared.hover(this, bubbleOffset()); repaint(); }
    void mouseExit(const MouseEvent& e) override { Slider::mouseExit(e); if (! isMouseButtonDown()) shared.hover(nullptr, 0); repaint(); }
    void mouseUp(const MouseEvent& e) override { Slider::mouseUp(e); if (! isMouseOver()) shared.hover(nullptr, 0); repaint(); }
    void enablementChanged() override { repaint(); }
    int bubbleOffset() const { return (int) (dia * .5f) + 17; }
    void setStrip(char c) { strip = c; repaint(); }
    const String id, label; const float dia; const Style style; char strip;
private:
    Shared& shared; bool bipolar = false; std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment> att;
};

class Push final : public Component, public SettableTooltipClient { // lit hardware button (rack page)
public:
    Push(RackProcessor& p, Shared& s, const layout::Button& b) : shared(s), value(b.value), colour(b.color) {
        setTitle(b.label); setMouseCursor(MouseCursor::PointingHandCursor); if (auto* q = p.apvts.getParameter(b.id)) { att = std::make_unique<ParameterAttachment>(*q, [this](float v) { const bool l = value < 0 ? v > .5f : roundToInt(v) == value; if (l != lit) { lit = l; repaint(); } }); att->sendInitialUpdate(); }
    }
    void paint(Graphics& g) override {
        const auto r = getLocalBounds().toFloat(); const int i = colour == "amber" ? 0 : colour == "green" ? 1 : colour == "red" ? 2 : 3; if (lit) glow(g, r.getCentre(), 34, ledColour(colour), .34f);
        (lit || flash ? shared.on[i] : shared.off).draw(g, r.withSizeKeepingCentre(56, 42).translated(0, down ? .8f : 0)); if (isMouseOver() && ! lit) { g.setColour(Colours::white.withAlpha(.05f)); g.fillRoundedRectangle(r.withSizeKeepingCentre(32, 21), 3); }
    }
    void mouseEnter(const MouseEvent&) override { repaint(); } void mouseExit(const MouseEvent&) override { repaint(); }
    void mouseDown(const MouseEvent&) override { down = true; if (onClick) { onClick(); flash = true; } else if (att) att->setValueAsCompleteGesture(value < 0 ? (lit ? 0.f : 1.f) : (float) value); repaint(); }
    void mouseUp(const MouseEvent&) override { down = flash = false; repaint(); }
    std::function<void()> onClick;
private:
    Shared& shared; const int value; const String colour; std::unique_ptr<ParameterAttachment> att; bool lit = false, down = false, flash = false;
};

struct FlatButton : Button { // text button; optionally bound to an on/off parameter
    explicit FlatButton(const String& t) : Button(t) { setMouseCursor(MouseCursor::PointingHandCursor); }
    void bind(RackProcessor& p, const char* id) { att = std::make_unique<ParameterAttachment>(*p.apvts.getParameter(id), [this](float v) { active = v > .5f; repaint(); if (onState) onState(active); }); onClick = [this] { att->setValueAsCompleteGesture(active ? 0.f : 1.f); }; att->sendInitialUpdate(); }
    bool active = false, left = false; float size = 0; Colour tint { 0xffd9ad5e }; std::function<void(bool)> onState; std::unique_ptr<ParameterAttachment> att;
    void paintButton(Graphics& g, bool over, bool down) override {
        const auto r = getLocalBounds().toFloat().reduced(.5f); const auto t = getButtonText(); const auto ink = active ? Colour(0xff15120c) : Colour(0xffe9e6dd); g.setColour(active ? tint : Colours::white.withAlpha(down ? .17f : over ? .12f : .06f)); g.fillRoundedRectangle(r, 6); g.setColour(ink);
        if (t == "<" || t == ">") { Path p; const float d = t == "<" ? -1.f : 1.f; p.startNewSubPath(r.getCentreX() - 3 * d, r.getCentreY() - 6); p.lineTo(r.getCentreX() + 3 * d, r.getCentreY()); p.lineTo(r.getCentreX() - 3 * d, r.getCentreY() + 6); g.strokePath(p, PathStrokeType(2, PathStrokeType::curved, PathStrokeType::rounded)); return; }
        if (t == "undo" || t == "redo") { const float d = t == "undo" ? -1.f : 1.f, x = r.getCentreX(), y = r.getCentreY(); Path p; p.startNewSubPath(x + 5 * d, y - 8); p.lineTo(x + 9 * d, y - 4); p.lineTo(x + 5 * d, y); p.startNewSubPath(x + 9 * d, y - 4); p.lineTo(x - 2 * d, y - 4); p.cubicTo(x - 10 * d, y - 4, x - 10 * d, y + 7, x - 2 * d, y + 7); p.lineTo(x + 3 * d, y + 7); g.setColour(ink.withAlpha(isEnabled() ? 1.f : .28f)); g.strokePath(p, PathStrokeType(1.9f, PathStrokeType::curved, PathStrokeType::rounded)); return; }
        g.setFont(semi(size > 0 ? size : 16)); g.drawText(t, left ? r.reduced(12, 0) : r, left ? Justification::centredLeft : Justification::centred);
        if (left) { Path p; const float x = r.getRight() - 18, y = r.getCentreY(); p.startNewSubPath(x - 5, y - 2.5f); p.lineTo(x, y + 2.5f); p.lineTo(x + 5, y - 2.5f); g.strokePath(p, PathStrokeType(1.8f)); }
    }
};
struct Power final : FlatButton { // round power toggle
    Power() : FlatButton("power") {}
    void paintButton(Graphics& g, bool over, bool) override { const auto r = getLocalBounds().toFloat().withSizeKeepingCentre(26, 26); const auto c = r.getCentre(); if (active) glow(g, c, 20, tint, .45f); g.setColour(active ? tint : Colours::white.withAlpha(over ? .4f : .25f)); g.drawEllipse(r.reduced(1), 1.8f); Path p; p.addCentredArc(c.x, c.y + .5f, 5.5f, 5.5f, 0, .65f, MathConstants<float>::twoPi - .65f, true); g.strokePath(p, PathStrokeType(1.8f)); g.drawLine(c.x, c.y - 7, c.x, c.y - 1, 1.8f); }
};

struct Panel : Component { // animated window in a rack unit
    explicit Panel(RackProcessor& p) : proc(p) {} RackProcessor& proc;
    float val(const char* id) const { return proc.apvts.getRawParameterValue(id)->load(); }
    bool on(const char* id) const { return val(id) > .5f; }
    void put(const char* id, float v) const { auto* p = proc.apvts.getParameter(id); p->beginChangeGesture(); p->setValueNotifyingHost(p->convertTo0to1(v)); p->endChangeGesture(); }
    virtual void tick() { repaint(); }
};

struct ChorusScope final : Panel {
    using Panel::Panel; double ph = 0;
    void tick() override { ph += .12 * std::pow(20.0, val("choRate") * .1) / 30; repaint(); }
    void paint(Graphics& g) override {
        const auto r = getLocalBounds().toFloat(); const bool o = on("choOn"); const float a = o ? 1.f : .16f; g.setColour(amber.withAlpha(.05f)); g.fillRect(r);
        const auto plot = r.reduced(18, 16).withTrimmedBottom(34); g.setColour(amber.withAlpha(.10f * a)); for (int i = 0; i <= 12; ++i) g.fillRect(plot.getX() + plot.getWidth() * (float) i / 12, plot.getY(), .8f, plot.getHeight()); for (int i = 0; i <= 4; ++i) g.fillRect(plot.getX(), plot.getY() + plot.getHeight() * (float) i / 4, plot.getWidth(), .8f);
        const float amp = plot.getHeight() * .46f * (.15f + .85f * val("choDepth") * .1f) * (.5f + .17f * (float) (int) val("choMode"));
        for (int v = 0; v < 2; ++v) { Path p; Point<float> hd; const Colour c = v ? Colour(0xffff6a3a) : amber;
            for (float x = 0; x <= plot.getWidth(); x += 3) { double t = ph + x / plot.getWidth() * 2.0; t -= std::floor(t); const double tr = 4 * std::abs(t - .5) - 1, s = tr * (1.5 - .5 * tr * tr); hd = { plot.getX() + x, plot.getCentreY() + (float) (v ? s : -s) * amp }; if (x <= 0) p.startNewSubPath(hd); else p.lineTo(hd); }
            g.setColour(c.withAlpha(.15f * a)); g.strokePath(p, PathStrokeType(6)); g.setColour(c.withAlpha(.95f * a)); g.strokePath(p, PathStrokeType(1.8f)); if (o) glow(g, hd, 11, c, .9f); }
        const auto f = r.withTop(r.getBottom() - 42).reduced(18, 6); g.setFont(segment(24)); glowText(g, "ST-" + String((int) val("choMode") + 1), f, Justification::centredLeft, amber, a); g.setFont(semi(18)); glowText(g, String(.12 * std::pow(20.0, val("choRate") * .1), 2) + " Hz", f, Justification::centredRight, amber, a * .85f); glassSheen(g, r);
    }
};
struct DelayLcd final : Panel {
    using Panel::Panel;
    void paint(Graphics& g) override {
        const auto r = getLocalBounds().toFloat(); const bool o = on("dlyOn"), sync = on("dlySync"); const float a = o ? 1.f : .16f; const double bpm = proc.tele.bpm; g.setColour(vfd.withAlpha(.045f)); g.fillRect(r); const float lvl = jmin(1.f, proc.tele.dly.load() * 5);
        for (int c = 0; c < 2; ++c) { auto h = r.withWidth(r.getWidth() / 2).translated(c ? r.getWidth() / 2 : 0, 0).reduced(18, 14); double ms = val(c ? "dlyTimeR" : "dlyTimeL"); String tag = "ms"; if (sync) { const auto& d = RackProcessor::divisions()[(size_t) RackProcessor::nearestDivision(ms, bpm)]; ms = d.beats * 60000 / bpm; tag = d.name; }
            g.setFont(semi(17)); glowText(g, c ? "RIGHT" : "LEFT", h.withHeight(18), Justification::centredLeft, vfd, a * .75f); glowText(g, tag, h.withHeight(18), Justification::centredRight, sync ? amber : vfd, a * .9f);
            const auto dr = h.withTrimmedTop(32).withHeight(50); g.setFont(segment(48)); g.setColour(vfd.withAlpha(.05f)); g.drawText("8888", dr, Justification::centredRight, false); glowText(g, String(roundToInt(ms)), dr, Justification::centredRight, vfd, a);
            const float fb = val("dlyFb") * .095f; float e = 1; for (int i = 0; i < 12; ++i) { const float bh = 34 * std::sqrt(e) + 1.5f; g.setColour(vfd.withAlpha(a * jlimit(.08f, 1.f, e * (.35f + lvl)))); g.fillRect(h.getX() + (float) i * h.getWidth() / 12, h.getBottom() - bh, h.getWidth() / 12 - 3.5f, bh); e *= fb; } }
        g.setColour(vfd.withAlpha(.12f)); g.fillRect(r.getCentreX(), r.getY() + 12, 1.f, r.getHeight() - 24); glassSheen(g, r);
    }
};
struct ReverbView final : Panel {
    using Panel::Panel; float t = 0, lv = 0;
    void tick() override { t += .04f; lv += .25f * (jmin(1.f, proc.tele.rev.load() * 4) - lv); repaint(); }
    void paint(Graphics& g) override {
        const auto r = getLocalBounds().toFloat(); const bool o = on("revOn"); const float a = o ? 1.f : .16f; g.setColour(ice.withAlpha(.045f)); g.fillRect(r); const int ty = (int) val("revType"); const double d = val("revDecay") * .1, sec = ty == 0 ? .5 * std::pow(9.0, d) : ty == 1 ? .8 * std::pow(11.0, d) : .18 * std::pow(6.0, d);
        const auto p = r.reduced(18, 14).withTrimmedBottom(34); const int n = 64; const float pre = val("revPre") * .001f, span = 3.2f;
        for (int i = 0; i < n; ++i) { const float s = span * (float) i / n - pre; const float e = s < 0 ? 0 : std::pow(10.f, -3 * s / (float) sec * .75f); const float rip = .82f + .18f * std::sin((float) i * 2.4f + t * 2.2f) * std::sin((float) i * .7f - t); const float h = jmax(1.5f, p.getHeight() * e * rip);
            const Colour c = ice.interpolatedWith(Colour(0xff2d62ff), jmin(1.f, (float) i / n * (1.5f - val("revTone") * .1f))); const auto b = Rectangle<float>(p.getX() + (float) i * p.getWidth() / n, p.getCentreY() - h / 2, p.getWidth() / n - 2, h); g.setColour(c.withAlpha(a * (.16f + .2f * lv) * (e > 0 ? 1 : .3f))); g.fillRect(b.expanded(1.4f)); g.setColour(c.withAlpha(a * (e > 0 ? .55f + .45f * lv : .12f))); g.fillRect(b); }
        const auto f = r.withTop(r.getBottom() - 42).reduced(18, 6); g.setFont(bold(26)); glowText(g, String(sec, 1) + " s", f, Justification::centredLeft, ice, a); g.setFont(semi(18)); glowText(g, ty == 0 ? "PLATE" : ty == 1 ? "HALL" : "ROOM", f, Justification::centredRight, ice, a * .85f); glassSheen(g, r);
    }
};
struct LevelMeter final : Component { // slim vertical peak meter
    float v = 0; void push(float peak) { const float d = jlimit(0.f, 1.f, (Decibels::gainToDecibels(peak, -60.f) + 60) / 60); v = d > v ? d : v + .2f * (d - v); repaint(); }
    void paint(Graphics& g) override { const auto r = getLocalBounds().toFloat(); const int n = 18; for (int i = 0; i < n; ++i) { const Colour c = i < 12 ? Colour(0xff46e070) : i < 16 ? amber : Colour(0xffff4028); g.setColour(c.withAlpha(v * n > (float) i + .3f ? 1.f : .13f)); g.fillRoundedRectangle(r.getX(), r.getBottom() - (float) (i + 1) * r.getHeight() / n, r.getWidth(), r.getHeight() / n - 1.6f, 1); } }
};

struct TunerView final : Component {
    explicit TunerView(RackProcessor& p) : proc(p) { setInterceptsMouseClicks(false, false); } RackProcessor& proc; float hz = 0, cents = 0; int note = -1, miss = 0;
    void tick() {
        const double fs = proc.getSampleRate(); if (fs <= 0) return; const int dec = fs > 60000 ? 4 : 2, n = 8192 / dec; const float sr = (float) fs / (float) dec; std::vector<float> x((size_t) n); const int p = proc.tele.pos.load(std::memory_order_acquire); float e = 0;
        for (int i = 0; i < n; ++i) { float s = 0; for (int k = 0; k < dec; ++k) s += proc.tele.ring[(size_t) ((p + i * dec + k) & 8191)].load(std::memory_order_relaxed); x[(size_t) i] = s / (float) dec; e += x[(size_t) i] * x[(size_t) i]; }
        if (e / (float) n < 1e-7f) { if (++miss > 15) note = -1; repaint(); return; }
        const int lo = (int) (sr / 1000), hi = jmin((int) (sr / 38), n / 2 - 2), w = n - hi - 2; std::vector<float> m((size_t) hi + 2, 0.f); float best = 0; // McLeod normalised autocorrelation
        for (int l = lo; l <= hi; ++l) { float ac = 0, en = 0; for (int i = 0; i < w; ++i) { const float a = x[(size_t) i], b = x[(size_t) (i + l)]; ac += a * b; en += a * a + b * b; } m[(size_t) l] = 2 * ac / (en + 1e-12f); best = jmax(best, m[(size_t) l]); }
        if (best < .75f) { if (++miss > 15) note = -1; repaint(); return; }
        int l = lo + 1; while (l < hi && m[(size_t) l] > 0) ++l; for (; l < hi; ++l) if (m[(size_t) l] > best * .92f && m[(size_t) l] >= m[(size_t) l - 1] && m[(size_t) l] >= m[(size_t) l + 1]) break;
        if (l < hi) { const float a = m[(size_t) l - 1], b = m[(size_t) l], c = m[(size_t) l + 1], q = a - 2 * b + c; hz = sr / ((float) l + (q != 0 ? .5f * (a - c) / q : 0)); const float mn = 69 + 12 * std::log2(hz / 440); const int nn = roundToInt(mn); const float cc = (mn - (float) nn) * 100; cents = nn == note ? cents + .35f * (cc - cents) : cc; note = nn; miss = 0; } repaint();
    }
    void paint(Graphics& g) override {
        const auto r = getLocalBounds().toFloat(); g.setColour(Colour(0xf2070809)); g.fillRoundedRectangle(r, 10); g.setColour(Colours::white.withAlpha(.12f)); g.drawRoundedRectangle(r.reduced(.5f), 10, 1);
        const bool ok = note >= 0 && std::abs(cents) < 3; const Colour c = note < 0 ? Colour(0xff6b6b70) : ok ? Colour(0xff46ff78) : amber; g.setFont(bold(92)); glowText(g, note < 0 ? "-" : MidiMessage::getMidiNoteName(note, true, true, 4), r.withHeight(130).translated(0, 8), Justification::centred, c, 1);
        const float cx = r.getCentreX(), y = r.getY() + 152; for (int i = -25; i <= 25; ++i) { const float x = cx + (float) i * 9; const bool l = note >= 0 && std::abs((float) i * 2 - cents) < 1.1f; g.setColour(l ? c : Colours::white.withAlpha(i == 0 ? .5f : .13f)); if (l) glow(g, { x, y + 13 }, 24, c, .7f); g.setColour(l ? c : Colours::white.withAlpha(i == 0 ? .5f : .13f)); g.fillRoundedRectangle(x - 2, y, 4, 26, 1.5f); }
        g.setFont(semi(17)); g.setColour(Colour(0xffa8a49a)); g.drawText(note < 0 ? String("Play a string. Output is muted.") : String(hz, 1) + " Hz    " + (cents >= 0 ? "+" : "") + String(cents, 1) + " cents", r.withTop(r.getBottom() - 38), Justification::centredTop);
    }
};


// Bottom row: every model is a picture you can click.
struct Browser final : Component {
    Browser(RackProcessor& p, Shared& s, bool amp) : shared(s), isAmp(amp) {
        for (int i = 0; i < 8; ++i) { const Image im = scene(amp, i); thumbs[i] = Sprite(im.getClippedImage(amp ? Rectangle<int>(im.getWidth() * 13 / 100, 0, im.getWidth() * 74 / 100, im.getHeight()) : im.getBounds())); }
        att = std::make_unique<ParameterAttachment>(*p.apvts.getParameter(amp ? "ampModel" : "cabType"), [this](float v) { sel = roundToInt(v); repaint(); if (onChange) onChange(sel); }); att->sendInitialUpdate(); setMouseCursor(MouseCursor::PointingHandCursor); setTitle(amp ? "Amplifier" : "Cabinet");
    }
    static Image scene(bool amp, int i) { int n = 0; const char* d = BinaryData::getNamedResource(((amp ? "amp" : "cab") + String(i) + "_jpg").toRawUTF8(), n); return asset(d, n); }
    Rectangle<float> cell(int i) const { const float w = (float) getWidth() / 8; return { (float) i * w + 5, 3, w - 10, (float) getHeight() - 6 }; }
    int at(Point<int> p) const { return jlimit(0, 7, p.x * 8 / jmax(1, getWidth())); }
    void step(int d) { att->setValueAsCompleteGesture((float) ((sel + d + 8) % 8)); }
    void paint(Graphics& g) override {
        for (int i = 0; i < 8; ++i) { const auto c = cell(i); const auto pic = c.withTrimmedBottom(23); Path clip; clip.addRoundedRectangle(c, 7); g.saveState(); g.reduceClipRegion(clip); g.setColour(Colour(0xff17181b)); g.fillRect(c); const auto src = thumbs[i].src.getBounds().toFloat(); const float k = jmax(pic.getWidth() / src.getWidth(), pic.getHeight() / src.getHeight()); thumbs[i].draw(g, Rectangle<float>(src.getWidth() * k, src.getHeight() * k).withCentre(pic.getCentre()), i == sel ? 1.f : i == over ? .92f : .62f); g.setColour(Colour(0xff131417)); g.fillRect(c.withTop(pic.getBottom())); g.restoreState();
            g.setColour(i == sel ? shared.tint : Colours::white.withAlpha(i == over ? .3f : .10f)); g.drawRoundedRectangle(c, 7, i == sel ? 2.f : 1.f); g.setFont(semi(15.5f)); g.setColour(i == sel ? shared.tint.brighter(.2f) : Colour(0xffc9c6be)); g.drawText(isAmp ? layout::amps[i].name : layout::cabs[i].name, c.withTop(pic.getBottom()), Justification::centred, false); }
    }
    void mouseMove(const MouseEvent& e) override { const int o = at(e.getPosition()); if (o != over) { over = o; repaint(); } } void mouseExit(const MouseEvent&) override { over = -1; repaint(); }
    void mouseDown(const MouseEvent& e) override { att->setValueAsCompleteGesture((float) at(e.getPosition())); }
    Shared& shared; const bool isAmp; Sprite thumbs[8]; int sel = 0, over = -1; std::unique_ptr<ParameterAttachment> att; std::function<void(int)> onChange;
};

struct Page : Component { virtual void tick() {} };
void heading(Graphics& g, int x, int y, const char* name, const char* ref, const String& desc, Colour tint) {
    g.setFont(bold(30)); g.setColour(Colour(0xfff4f0e6)); g.drawText(name, x, y, 340, 32, Justification::centredLeft); g.setFont(semi(16)); g.setColour(tint); g.drawText(ref, x, y + 30, 340, 19, Justification::centredLeft); g.setColour(Colour(0xffa9abb2)); g.drawText(desc, x, y + 49, 340, 19, Justification::centredLeft);
}
void backdrop(Graphics& g, Colour tint) { g.setGradientFill(ColourGradient(Colour(0xff24272d).interpolatedWith(tint, .10f), 700, 150, Colour(0xff0d0e10), 700, 880, false)); g.fillRect(0, 150, layout::W, layout::H - 150); }
void fadeEdges(Graphics& g, Rectangle<float> r, Colour c, float n) { // melts a rendered scene into the page
    g.setGradientFill(ColourGradient(c, r.getX(), 0, c.withAlpha(0.f), r.getX() + n, 0, false)); g.fillRect(r.withWidth(n)); g.setGradientFill(ColourGradient(c, r.getRight(), 0, c.withAlpha(0.f), r.getRight() - n, 0, false)); g.fillRect(r.withLeft(r.getRight() - n));
    g.setGradientFill(ColourGradient(c, 0, r.getBottom(), c.withAlpha(0.f), 0, r.getBottom() - n, false)); g.fillRect(r.withTop(r.getBottom() - n));
}

struct AmpPage final : Page {
    AmpPage(RackProcessor& p, Shared& s) : proc(p), shared(s), browser(p, s, true) {
        for (auto& k : layout::knobs) if (String(k.page) == "amp") { auto* q = knobs.add(new Knob(p, s, k.id, k.label, k.d, Knob::rendered, 'A')); addAndMakeVisible(q); q->place(k.x, k.y); }
        const std::pair<const char*, const char*> shape[] = { { "tight", "TIGHT" }, { "harmonics", "HARMONICS" }, { "depth", "DEPTH" }, { "sag", "SAG" } }; const char* help[] = { "Cleans up the low end before the gain: higher = harder, faster palm mutes", "Adds 2nd and 3rd harmonics that follow your picking", "Low-end weight of the power amp", "How much the power supply gives under your pick" };
        for (int i = 0; i < 4; ++i) { auto* q = macros.add(new Knob(p, s, shape[i].first, shape[i].second, 50, Knob::flat)); addAndMakeVisible(q); q->place(480 + i * 112, 694); q->setTooltip(help[i]); }
        for (auto* b : { &bright, &fat }) addAndMakeVisible(b); bright.bind(p, "bright"); fat.bind(p, "fat"); bright.setBounds(906, 680, 84, 34); fat.setBounds(998, 680, 70, 34);
        for (auto* b : { &prev, &next }) addAndMakeVisible(b); prev.setBounds(60, 380, 40, 56); next.setBounds(1300, 380, 40, 56); prev.onClick = [this] { browser.step(-1); }; next.onClick = [this] { browser.step(1); };
        addAndMakeVisible(browser); browser.setBounds(30, 766, 1340, 104); browser.onChange = [this](int i) { change(i); }; change(browser.sel);
    }
    void change(int i) { model = i; const auto& a = layout::amps[i]; shared.tint = Colour(a.tint); img = Sprite(Browser::scene(true, i)); int n = 0; for (auto* k : knobs) { k->setStrip(a.strip); for (auto& l : layout::knobs) if (k->id == l.id) k->place(l.x, a.knobY); ++n; } for (auto* b : { &bright, &fat }) b->tint = shared.tint; repaint(); if (onTint) onTint(); }
    void tick() override { const float h = proc.tele.heat.load(); heat += .2f * (h - heat); if (std::abs(heat - drawn) > .02f) { drawn = heat; repaint(1030, 200, 100, 360); } }
    void paint(Graphics& g) override {
        const auto& a = layout::amps[model]; const Colour t(a.tint); backdrop(g, t); const Rectangle<float> r(0, 150, 1400, 500); img.draw(g, r); fadeEdges(g, r, Colour(0xff121316), 60);
        g.setGradientFill(ColourGradient(Colour(0xff121316), 0, 650, Colour(0xff0d0e10), 0, 880, false)); g.fillRect(0, 650, 1400, 230); heading(g, 60, 668, a.name, a.ref, a.desc, t); glow(g, { 1076, (float) a.knobY - 32 }, 14 + 16 * heat, model == 5 ? Colour(0xff4a90ff) : Colour(0xffff5030), .35f + .5f * heat);
    }
    RackProcessor& proc; Shared& shared; Browser browser; OwnedArray<Knob> knobs, macros; FlatButton bright { "BRIGHT" }, fat { "FAT" }, prev { "<" }, next { ">" }; Sprite img; int model = 0; float heat = 0, drawn = -1; std::function<void()> onTint;
};

struct CabPage final : Page {
    static const char* id(int m, int k) { static const char* n[2][8] = { { "micAOn", "micType", "micPos", "micDist", "micLvl", "micPan", "", "" }, { "micBOn", "micBType", "micBPos", "micBDist", "micBLvl", "micBPan", "", "" } }; return n[m][k]; }
    CabPage(RackProcessor& p, Shared& s) : proc(p), shared(s), browser(p, s, false) {
        const char* lab[] = { "POSITION", "DISTANCE", "LEVEL", "PAN" };
        for (int m = 0; m < 2; ++m) { const int x = m ? 1080 : 40; addAndMakeVisible(power[m]); power[m].setBounds(x + 240, 218, 34, 34); power[m].setTitle(m ? "Mic B on" : "Mic A on"); addAndMakeVisible(type[m]); type[m].left = true; type[m].setBounds(x + 6, 262, 268, 38); type[m].onClick = [this, m] { micMenu(m); };
            for (int k = 0; k < 4; ++k) { auto* q = knobs.add(new Knob(p, s, id(m, k + 2), lab[k], 56, Knob::flat)); addAndMakeVisible(q); q->place(x + 72 + (k % 2) * 136, 354 + (k / 2) * 122); mk[m][k] = q; }
            power[m].onState = [this, m](bool o) { for (auto* q : mk[m]) q->setEnabled(o); type[m].setAlpha(o ? 1.f : .45f); repaint(); }; power[m].bind(p, id(m, 0)); tatt[m] = std::make_unique<ParameterAttachment>(*p.apvts.getParameter(id(m, 1)), [this, m](float v) { mt[m] = roundToInt(v); type[m].setButtonText(names[mt[m]]); repaint(); }); tatt[m]->sendInitialUpdate(); }
        const std::tuple<const char*, const char*, int> ex[] = { { "loCut", "LOW CUT", 112 }, { "hiCut", "HIGH CUT", 248 }, { "cabRoom", "ROOM", 1152 } }; for (auto& e : ex) { auto* q = knobs.add(new Knob(p, s, std::get<0>(e), std::get<1>(e), 48, Knob::flat)); addAndMakeVisible(q); q->place(std::get<2>(e), 646); }
        for (auto* b : std::initializer_list<FlatButton*> { &phase, &load, &user, &cabOn, &prev, &next }) addAndMakeVisible(b); phase.bind(p, "micBPhase"); phase.setBounds(1232, 624, 112, 30); load.setBounds(1232, 660, 112, 30); user.bind(p, "userIR"); user.setBounds(1232, 696, 112, 30); cabOn.bind(p, "cabOn"); cabOn.setBounds(1320, 162, 34, 34); cabOn.setTooltip("Cabinet on / off (turn off when using a real cab or another IR loader)"); load.onClick = [this] { if (onLoadIR) onLoadIR(); }; phase.setTooltip("Flips mic B polarity"); user.setTooltip("Use the loaded impulse response instead of the cabinets");
        prev.setBounds(376, 410, 34, 50); next.setBounds(990, 410, 34, 50); prev.onClick = [this] { browser.step(-1); }; next.onClick = [this] { browser.step(1); };
        addAndMakeVisible(browser); browser.setBounds(30, 766, 1340, 104); browser.onChange = [this](int i) { cab = i; img = Sprite(Browser::scene(false, i)); repaint(); }; cab = browser.sel; img = Sprite(Browser::scene(false, cab));
        mic[0] = Sprite(ASSET(mic0_png)); mic[1] = Sprite(ASSET(mic1_png)); mic[2] = Sprite(ASSET(mic2_png)); mic[3] = Sprite(ASSET(mic3_png)); mic[4] = Sprite(ASSET(mic4_png));
        for (int i = 0; i < 5; ++i) { { Image im = mic[i].src.createCopy().convertedToFormat(Image::ARGB); for (int y = 270; y < im.getHeight(); ++y) for (int x = 0; x < im.getWidth(); ++x) im.multiplyAlphaAt(x, y, jmax(0.f, 1 - (float) (y - 270) / 100)); mic[i] = Sprite(im); } Image sm = shrink(mic[i].src, 96, 96).convertedToFormat(Image::ARGB); for (int f = 0; f < 2; ++f) { Image b(Image::ARGB, 96, 96, true); { Graphics g(b); g.setColour(Colours::black); g.drawImageTransformed(sm, f ? AffineTransform::scale(-1, 1).translated(96, 0) : AffineTransform(), true); } Image o = b.createCopy(); ImageConvolutionKernel k(9); k.createGaussianBlur(3.2f); k.applyToImage(o, b, o.getBounds()); shadow[f][i] = Sprite(o); }
            Image fl(Image::ARGB, 384, 384, true); { Graphics g(fl); g.drawImageTransformed(mic[i].src, AffineTransform::scale(-1, 1).translated(384, 0)); } flipped[i] = Sprite(fl); }
    }
    float val(const char* i) const { return proc.apvts.getRawParameterValue(i)->load(); }
    Point<float> nose(int m) const { const auto& c = layout::cabs[cab]; const float d = (float) c.r * .76f * val(id(m, 2)) * .1f; return m ? Point<float>((float) c.bx + d, (float) c.by) : Point<float>((float) c.ax - d, (float) c.ay); }
    Rectangle<float> micBox(int m) const { const auto n = nose(m); const float d = val(id(m, 3)) * .1f, sz = 158 * std::pow((float) layout::cabs[cab].r / 117.f, .5f) + 34 * d, ox = 14 * d, oy = 10 * d; return Rectangle<float>(sz, sz).withPosition(m ? n.x - sz * .32f + ox : n.x - sz * .68f - ox, n.y - sz * .235f + oy); }
    void tick() override { String k; for (int m = 0; m < 2; ++m) for (int i = 0; i < 4; ++i) k << val(id(m, i)) << ","; k << val("userIR") << val("cabOn") << proc.irName(); if (k != key) { key = k; repaint(); } }
    void paint(Graphics& g) override {
        backdrop(g, shared.tint); const Rectangle<float> r(360, 152, 680, 560); img.draw(g, r); fadeEdges(g, r, Colour(0xff1b1d21), 46); g.setGradientFill(ColourGradient(Colours::black.withAlpha(.0f), 0, 640, Colour(0xff0d0e10), 0, 760, false)); g.fillRect(0, 640, 1400, 240);
        for (int m = 0; m < 2; ++m) if (val(id(m, 0)) > .5f) { const auto b = micBox(m); const float d = val(id(m, 3)) * .1f; shadow[1 - m][mt[m]].draw(g, b.translated((m ? 1.f : -1.f) * (10 + 34 * d), 12 + 26 * d), .75f - .35f * d); (m ? mic[mt[m]] : flipped[mt[m]]).draw(g, b);
            const auto n = nose(m); const auto tag = Rectangle<float>(22, 22).withCentre({ n.x, n.y - 20 }); g.setColour(Colours::black.withAlpha(.7f)); g.fillEllipse(tag); g.setColour(shared.tint); g.drawEllipse(tag, 1.4f); g.setFont(bold(15)); g.drawText(m ? "B" : "A", tag, Justification::centred, false); }
        const bool ir = val("userIR") > .5f && proc.irName().isNotEmpty(), off = val("cabOn") < .5f; if (ir || off) { const auto b = Rectangle<float>(420, 60).withCentre(r.getCentre()); g.setColour(Colours::black.withAlpha(.5f)); g.fillRect(r); g.setColour(Colour(0xf0121316)); g.fillRoundedRectangle(b, 8); g.setFont(bold(24)); g.setColour(shared.tint); g.drawText(off ? String("CABINET OFF") : "IR: " + proc.irName(), b.reduced(14, 0), Justification::centred); }
        for (int m = 0; m < 2; ++m) { const float x = m ? 1080.f : 40.f; g.setColour(Colours::black.withAlpha(.22f)); g.fillRoundedRectangle(x - 8, 208, 296, 372, 10); g.fillRoundedRectangle(x - 8, 592, 296, 146, 10); g.setFont(bold(21)); g.setColour(Colour(0xfff4f0e6)); g.drawText(m ? "MIC B" : "MIC A", (int) x + 8, 220, 120, 30, Justification::centredLeft); }
        heading(g, 42, 153, layout::cabs[cab].name, layout::cabs[cab].ref, "", shared.tint); g.setFont(semi(16)); g.setColour(Colour(0xffa9abb2)); g.drawText("CABINET", 1080, 162, 224, 34, Justification::centredRight);
    }
    void mouseMove(const MouseEvent& e) override { setMouseCursor(pick(e.position) >= 0 ? MouseCursor::DraggingHandCursor : MouseCursor::NormalCursor); }
    int pick(Point<float> p) const { int best = -1; float bd = 1e9f; for (int m = 0; m < 2; ++m) if (val(id(m, 0)) > .5f && micBox(m).reduced(8).contains(p)) { const float d = p.getDistanceFrom(nose(m)); if (d < bd) { bd = d; best = m; } } return best; }
    void set(const char* i, float v) { auto* p = proc.apvts.getParameter(i); p->setValueNotifyingHost(p->convertTo0to1(jlimit(0.f, 10.f, v))); }
    void mouseDown(const MouseEvent& e) override { drag = pick(e.position); if (drag < 0) return; for (int k : { 2, 3 }) proc.apvts.getParameter(id(drag, k))->beginChangeGesture(); p0 = val(id(drag, 2)); d0 = val(id(drag, 3)); }
    void mouseDrag(const MouseEvent& e) override { if (drag < 0) return; const float w = (float) layout::cabs[cab].r * .076f; set(id(drag, 2), p0 + (drag ? 1.f : -1.f) * (float) e.getDistanceFromDragStartX() / w); set(id(drag, 3), d0 + (float) e.getDistanceFromDragStartY() / 14.f); }
    void mouseUp(const MouseEvent&) override { if (drag < 0) return; for (int k : { 2, 3 }) proc.apvts.getParameter(id(drag, k))->endChangeGesture(); drag = -1; }
    void micMenu(int m) { PopupMenu q; q.setLookAndFeel(&*shared.skin); for (int i = 0; i < 5; ++i) q.addItem(i + 1, names[i], true, mt[m] == i); Component::SafePointer<CabPage> safe(this); q.showMenuAsync(PopupMenu::Options().withTargetComponent(type[m]).withMinimumWidth(268), [safe, m](int r) { if (safe != nullptr && r > 0) safe->tatt[m]->setValueAsCompleteGesture((float) (r - 1)); }); }
    const char* names[5] = { "Dynamic 57", "Ribbon 121", "Condenser 87", "Dynamic 421", "Condenser 184" };
    RackProcessor& proc; Shared& shared; Browser browser; OwnedArray<Knob> knobs; Knob* mk[2][4] {}; Power power[2], cabOn; FlatButton type[2] { FlatButton { "" }, FlatButton { "" } }, phase { "B PHASE" }, load { "LOAD IR" }, user { "USER IR" }, prev { "<" }, next { ">" }; std::unique_ptr<ParameterAttachment> tatt[2]; int mt[2] {}, cab = 0, drag = -1; float p0 = 0, d0 = 0; Sprite img, mic[5], flipped[5], shadow[2][5]; String key; std::function<void()> onLoadIR;
};

struct PedalPage final : Page {
    PedalPage(RackProcessor& p, Shared& s) : proc(p), img(ASSET(pedal_jpg)) {
        for (auto& k : layout::knobs) if (String(k.page) == "pedal") { auto* q = knobs.add(new Knob(p, s, k.id, k.label, k.d, Knob::rendered, k.strip)); addAndMakeVisible(q); q->place(k.x, k.y); }
        int i = 0; for (auto& d : layout::pedals) { auto* f = sw.add(new Foot()); addAndMakeVisible(f); f->setBounds(d.x - 60, 586, 120, 124); f->bind(p, d.id); f->setTitle(d.name); f->onState = [this](bool) { repaint(); }; ++i; }
    }
    struct Foot final : FlatButton { Foot() : FlatButton("foot") {} void paintButton(Graphics& g, bool over, bool down) override { const Point<float> led(60, 18), c(60, 68); if (active) { glow(g, led, 30, Colour(0xffff3a20), .75f); g.setColour(Colour(0xffff8a70)); g.fillEllipse(Rectangle<float>(13, 13).withCentre(led)); g.setColour(Colours::white.withAlpha(.8f)); g.fillEllipse(Rectangle<float>(5, 5).withCentre(led.translated(-1, -1))); } if (over || down) { g.setColour(down ? Colours::black.withAlpha(.3f) : Colours::white.withAlpha(.08f)); g.fillEllipse(Rectangle<float>(84, 84).withCentre(c)); } } };
    void paint(Graphics& g) override { img.draw(g, { 0, 150, 1400, 730 }); int i = 0; for (auto& d : layout::pedals) if (! sw[i++]->active) { g.setColour(Colours::black.withAlpha(.30f)); g.fillRoundedRectangle((float) d.x - 143, 277, 286, 470, 12); }
        if (sw[0]->active) { const float gr = proc.tele.gr.load(); for (int k = 0; k < 10; ++k) { const bool l = gr > (float) k * 1.8f + .6f; const auto b = Rectangle<float>(11, 5).withCentre({ 370.f - 63 + (float) k * 14, 304 }); if (l) glow(g, b.getCentre(), 11, amber, .5f); g.setColour(l ? amber : Colours::black.withAlpha(.45f)); g.fillRoundedRectangle(b, 1.5f); } } }
    void tick() override { repaint(290, 290, 160, 30); }
    RackProcessor& proc; Sprite img; OwnedArray<Knob> knobs; OwnedArray<Foot> sw;
};

// One EQ fader. It lies on top of the response graph, on its own frequency.
struct Band final : Slider {
    Band(RackProcessor& p, Shared& s, int i) : shared(s), index(i) { setLookAndFeel(&*s.skin); /* before the first resize, which fixes the drag range */ setSliderStyle(LinearVertical); setTextBoxStyle(NoTextBox, false, 0, 0); att = std::make_unique<AudioProcessorValueTreeState::SliderAttachment>(p.apvts, RackProcessor::eqIds[i], *this); setDoubleClickReturnValue(true, 0); setTitle(p.apvts.getParameter(RackProcessor::eqIds[i])->getName(40)); setMouseCursor(MouseCursor::UpDownResizeCursor); setSliderSnapsToMousePosition(false); }
    ~Band() override { setLookAndFeel(nullptr); }
    enum { travel = faderTravel, pad = faderPad }; // the graph uses the same scale
    static float yFor(double db) { return pad + (float) (.5 - db / 24) * travel; }
    void paint(Graphics& g) override {
        const float x = (float) getWidth() * .5f, y = yFor(getValue()), a = isEnabled() ? 1.f : .35f; const bool hot = isMouseOverOrDragging() && isEnabled(); g.setColour(Colours::white.withAlpha(.07f * a)); g.fillRoundedRectangle(x - 2, pad, 4, travel, 2);
        g.setColour(shared.tint.withAlpha(.55f * a)); const float z = yFor(0); g.fillRoundedRectangle(x - 2, jmin(y, z), 4, std::abs(y - z), 2); if (hot) glow(g, { x, y }, 34, shared.tint, .35f);
        const auto c = Rectangle<float>(44, 22).withCentre({ x, y }); g.setColour(Colours::black.withAlpha(.5f * a)); g.fillRoundedRectangle(c.translated(0, 3).expanded(1), 5); g.setGradientFill(ColourGradient(Colour(hot ? 0xff5a5e67 : 0xff494c54), 0, c.getY(), Colour(0xff1f2024), 0, c.getBottom(), false)); g.fillRoundedRectangle(c, 5); g.setColour(Colours::white.withAlpha(.2f * a)); g.drawRoundedRectangle(c.reduced(.5f), 5, 1); g.setColour(shared.tint.withAlpha(a)); g.fillRect(c.getX() + 7, c.getCentreY() - 1, c.getWidth() - 14, 2.f);
        const double f = ::dsp::eqFreq[index]; g.setFont(semi(16)); g.setColour(Colour(0xffa9abb2).withAlpha(a)); g.drawText(f < 1000 ? String((int) f) : String(f / 1000, f == 1250 ? 2 : f == 2500 ? 1 : 0) + "k", 0, 442, getWidth(), 18, Justification::centred); g.setFont(semi(17)); g.setColour(Colour(0xfff1ede4).withAlpha(a)); g.drawText((getValue() > .04 ? "+" : "") + String(getValue(), 1), 0, 462, getWidth(), 20, Justification::centred);
    }
    void mouseEnter(const MouseEvent& e) override { Slider::mouseEnter(e); repaint(); } void mouseExit(const MouseEvent& e) override { Slider::mouseExit(e); repaint(); }
    void enablementChanged() override { repaint(); }
    Shared& shared; const int index; std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment> att;
};

struct EqPage final : Page {
    static constexpr int left = 60, top = 226, width = 1280, height = 500;
    EqPage(RackProcessor& p, Shared& s) : proc(p), shared(s) {
        for (int i = 0; i < ::dsp::eqBands; ++i) { auto* b = bands.add(new Band(p, s, i)); addAndMakeVisible(b); b->setBounds(roundToInt(xFor(::dsp::eqFreq[i])) - 32, top, 64, 486); }
        addAndMakeVisible(power); power.setBounds(1300, 170, 34, 34); power.setTitle("EQ on"); power.onState = [this](bool o) { for (auto* b : bands) b->setEnabled(o); repaint(); }; power.bind(p, "eqOn");
        int x = 60; for (auto& c : curves()) { auto* b = shapes.add(new FlatButton(c.name)); addAndMakeVisible(b); b->setBounds(x, 750, 130, 36); x += 140; b->setTooltip(c.help); b->onClick = [this, &c] { proc.edit([&] { for (int i = 0; i < ::dsp::eqBands; ++i) set(RackProcessor::eqIds[i], c.db[i]); set("eqOn", 1); }); }; }
        smooth.assign(size / 2, -120.f);
    }
    struct Curve { const char *name, *help; float db[::dsp::eqBands]; };
    static const std::vector<Curve>& curves() { static const std::vector<Curve> c {
        { "FLAT", "All bands to zero", { 0, 0, 0, 0, 0, 0, 0, 0 } }, { "LEAD LIFT", "Brings a solo forward without more level on the lows", { -2, -1, 0, 2, 3.5f, 3, .5f, -1 } }, { "RHYTHM SCOOP", "Leaves room for the vocal", { 1.5f, 1, -1, -3, -2, 1, 2, .5f } },
        { "WARM", "Rounder, darker clean", { 1, 2, 1.5f, 0, 0, -1.5f, -3, -4 } }, { "SPARKLE", "Air and pick attack", { -1, -1, -1, -.5f, 0, 1.5f, 3, 3.5f } }, { "MIX CUT", "Clears mud and fizz so it sits in a band mix", { -5, -2.5f, -2, 0, 1.5f, 1, -1, -4 } } }; return c; }
    void set(const char* id, float v) { auto* p = proc.apvts.getParameter(id); p->setValueNotifyingHost(p->convertTo0to1(v)); }
    static float xFor(double f) { return left + (float) (std::log2(f / 45) / std::log2(18000.0 / 45)) * width; }
    static double fFor(float x) { return 45 * std::pow(18000.0 / 45, (x - left) / width); }
    static float yFor(double db) { return (float) top + Band::yFor(db); }
    void visibilityChanged() override { std::fill(smooth.begin(), smooth.end(), -120.f); }
    void tick() override { // the spectrum of what the EQ puts out
        const int p = proc.tele.postPos.load(std::memory_order_acquire); std::vector<float> d(size * 2, 0.f); for (int i = 0; i < size; ++i) d[(size_t) i] = proc.tele.post[(size_t) ((p + 8192 - size + i) & 8191)].load(std::memory_order_relaxed);
        window.multiplyWithWindowingTable(d.data(), size); fft.performFrequencyOnlyForwardTransform(d.data(), true); for (int i = 0; i < size / 2; ++i) { const float v = Decibels::gainToDecibels(d[(size_t) i] * 2 / size, -120.f); auto& s = smooth[(size_t) i]; s = v > s ? s + .6f * (v - s) : jmax(v, s - 1.4f); }
        repaint(left, top, width, 440);
    }
    void paint(Graphics& g) override {
        backdrop(g, shared.tint); heading(g, 60, 158, "Graphic EQ", "After the cabinet, before the rack effects", "", shared.tint); const Rectangle<float> box(left, top, width, height); g.setColour(Colour(0xff101114)); g.fillRoundedRectangle(box, 10); g.setColour(Colours::white.withAlpha(.08f)); g.drawRoundedRectangle(box.reduced(.5f), 10, 1);
        const float a = power.active ? 1.f : .3f; g.setFont(semi(13.5f)); for (int db = -12; db <= 12; db += 6) { g.setColour(Colours::white.withAlpha(db == 0 ? .16f : .06f)); g.fillRect((float) left + 46, yFor(db), (float) width - 60, 1.f); g.setColour(Colour(0xff777a82)); g.drawText((db > 0 ? "+" : "") + String(db), left + 8, (int) yFor(db) - 9, 30, 18, Justification::centredRight); }
        g.saveState(); g.reduceClipRegion(left + 46, top + 4, width - 60, 432); const double sr = jmax(8000.0, proc.getSampleRate()); const float x0 = left + 46, x1 = left + width - 14, floorY = (float) top + 436;
        Path sp; sp.startNewSubPath(x0, floorY); for (float x = x0; x <= x1; x += 3) { const double lo = fFor(x) * size / sr, hi = fFor(x + 3) * size / sr; float v = -120; if (hi - lo < 1) { const int k = jlimit(0, size / 2 - 2, (int) lo); v = smooth[(size_t) k] + (float) (lo - k) * (smooth[(size_t) k + 1] - smooth[(size_t) k]); } else for (int k = (int) lo; k <= jmin(size / 2 - 1, (int) hi); ++k) v = jmax(v, smooth[(size_t) k]); v += 3.f * (float) std::log2(fFor(x) / 1000); sp.lineTo(x, jmap(jlimit(-84.f, -12.f, v), -84.f, -12.f, floorY, (float) top + 40)); }
        sp.lineTo(x1, floorY); sp.closeSubPath(); g.setGradientFill(ColourGradient(ice.withAlpha(.26f), 0, (float) top, ice.withAlpha(.04f), 0, floorY, false)); g.fillPath(sp);
        ::dsp::Biquad f[::dsp::eqBands]; for (int i = 0; i < ::dsp::eqBands; ++i) f[i].peak(sr, ::dsp::eqFreq[i], ::dsp::eqQ, bands[i]->getValue()); Path c; for (float x = x0; x <= x1; x += 4) { double m = 1; for (auto& b : f) m *= b.magnitude(sr, jmin(fFor(x), sr * .49)); const Point<float> q(x, yFor(20 * std::log10(m))); if (x <= x0) c.startNewSubPath(q); else c.lineTo(q); }
        g.setColour(shared.tint.withAlpha(.16f * a)); g.strokePath(c, PathStrokeType(8, PathStrokeType::curved)); g.setColour(shared.tint.withAlpha(a)); g.strokePath(c, PathStrokeType(2.4f, PathStrokeType::curved)); g.restoreState();
    }
    enum { size = 4096 }; RackProcessor& proc; Shared& shared; OwnedArray<Band> bands; OwnedArray<FlatButton> shapes; Power power; std::vector<float> smooth; juce::dsp::FFT fft { 12 }; juce::dsp::WindowingFunction<float> window { (size_t) size, juce::dsp::WindowingFunction<float>::hann };
};

struct FxPage final : Page {
    FxPage(RackProcessor& p, Shared& s) : img(ASSET(rack_jpg)) {
        for (auto& w : layout::windows) { const String i(w.id); Panel* q = i == "scope" ? (Panel*) new ChorusScope(p) : i == "dlyLcd" ? (Panel*) new DelayLcd(p) : (Panel*) new ReverbView(p); panels.add(q); addAndMakeVisible(q); q->setBounds(w.x, w.y, w.w, w.h); }
        for (auto& k : layout::knobs) if (String(k.page) == "rack") { auto* q = knobs.add(new Knob(p, s, k.id, k.label, k.d, Knob::rendered, k.strip)); addAndMakeVisible(q); q->place(k.x, k.y); }
        for (auto& b : layout::buttons) { auto* q = pushes.add(new Push(p, s, b)); addAndMakeVisible(q); q->setBounds(b.x - 30, b.y - 24, 60, 48); if (String(b.id) == "dlyTap") { q->onClick = [this] { if (onTap) onTap(); }; q->setTooltip("Tap a tempo: left = quarter, right = dotted eighth"); } }
    }
    void paint(Graphics& g) override { img.draw(g, { 0, 150, 1400, 730 }); } void tick() override { for (auto* p : panels) p->tick(); }
    Sprite img; OwnedArray<Panel> panels; OwnedArray<Knob> knobs; OwnedArray<Push> pushes; std::function<void()> onTap;
};

struct NavTab final : Button {
    NavTab(const String& n, int i, Shared& s) : Button(n), icon(i), shared(s) { setMouseCursor(MouseCursor::PointingHandCursor); }
    void paintButton(Graphics& g, bool over, bool) override {
        const bool on = getToggleState(); const Colour c = on ? shared.tint : Colour(0xffd6d3cb).withAlpha(over ? .95f : .6f); const float x = (float) getWidth() * .5f, y = 21; g.setColour(c); const PathStrokeType st(1.9f, PathStrokeType::curved, PathStrokeType::rounded); Path p;
        if (icon == 0) { p.addRoundedRectangle(x - 9, y - 13, 18, 26, 3); p.addEllipse(x - 5, y - 8, 4, 4); p.addEllipse(x + 1, y - 8, 4, 4); p.addEllipse(x - 3.5f, y + 3, 7, 7); } else if (icon == 1) { p.addRoundedRectangle(x - 18, y - 9, 36, 20, 3); p.startNewSubPath(x - 18, y + 3); p.lineTo(x + 18, y + 3); for (int k = -2; k <= 2; ++k) p.addEllipse(x + (float) k * 6 - 1, y + 6, 2, 2); p.startNewSubPath(x - 6, y - 9); p.quadraticTo(x, y - 15, x + 6, y - 9); }
        else if (icon == 3) { const float h[] = { -4, 5, -1 }; for (int k = 0; k < 3; ++k) { const float bx = x + (float) (k - 1) * 11; p.startNewSubPath(bx, y - 13); p.lineTo(bx, y + h[k] - 3); p.addEllipse(bx - 3, y + h[k] - 3, 6, 6); p.startNewSubPath(bx, y + h[k] + 3); p.lineTo(bx, y + 13); } }
        else if (icon == 2) { p.addRoundedRectangle(x - 13, y - 13, 26, 26, 3); p.addEllipse(x - 9, y - 9, 18, 18); p.addEllipse(x - 3, y - 3, 6, 6); } else { for (int k = -1; k <= 1; ++k) { p.addRoundedRectangle(x - 17, y + (float) k * 9 - 3.5f, 34, 7, 1.5f); p.startNewSubPath(x + 6, y + (float) k * 9); p.lineTo(x + 12, y + (float) k * 9); } }
        g.strokePath(p, st); g.setFont(semi(14)); g.drawText(getButtonText(), 0, 38, getWidth(), 16, Justification::centred); if (on) { glow(g, { x, 60 }, 34, c, .3f); g.fillRoundedRectangle(x - 20, 58, 40, 2.5f, 1); }
    }
    const int icon; Shared& shared;
};

class RackView final : public Component, private Timer {
public:
    explicit RackView(RackProcessor& p) : proc(p), tuner(p) {
        shared.strip[0].strip = ASSET(knobA_png); shared.strip[1].strip = ASSET(knobB_png); shared.strip[2].strip = ASSET(knobD_png); shared.off = Sprite(ASSET(btn_off_png)); shared.on[0] = Sprite(ASSET(btn_amber_png)); shared.on[1] = Sprite(ASSET(btn_green_png)); shared.on[2] = Sprite(ASSET(btn_red_png)); shared.on[3] = Sprite(ASSET(btn_blue_png)); shared.hover = [this](Slider* k, int dy) { hover(k, dy); };
        setLookAndFeel(&*shared.skin); setSize(layout::W, layout::H); setOpaque(true);
        auto* a = new AmpPage(p, shared); auto* c = new CabPage(p, shared); auto* f = new FxPage(p, shared); pages.add(new PedalPage(p, shared)); pages.add(a); pages.add(c); pages.add(new EqPage(p, shared)); pages.add(f); a->onTint = [this] { retint(); }; c->onLoadIR = [this] { chooseIR(); }; f->onTap = [this] { tap(); };
        const char* nm[] = { "PEDALS", "AMP", "CAB", "EQ", "RACK FX" }; for (int i = 0; i < 5; ++i) { addChildComponent(pages[i]); pages[i]->setBounds(getLocalBounds()); pages[i]->setInterceptsMouseClicks(true, true); auto* t = tabs.add(new NavTab(nm[i], i, shared)); addAndMakeVisible(t); t->setBounds(450 + i * 100, 4, 100, 64); t->onClick = [this, i] { show(i); }; }
        for (auto k : { std::tuple<const char*, const char*, int> { "inGain", "INPUT", 112 }, { "gateThr", "GATE", 232 }, { "outGain", "OUTPUT", 1288 } }) { auto* q = knobs.add(new Knob(p, shared, std::get<0>(k), std::get<1>(k), 34, Knob::flat)); addAndMakeVisible(q); q->place(std::get<2>(k), 93); }
        for (auto* b : { &prev, &next, &name, &save, &tune }) addAndMakeVisible(b); name.size = 21; prev.setBounds(462, 90, 38, 38); name.setBounds(506, 90, 388, 38); next.setBounds(900, 90, 38, 38); save.setBounds(950, 92, 66, 34); tune.bind(p, "tuner"); tune.setBounds(1024, 92, 76, 34); addAndMakeVisible(gate); gate.setBounds(276, 75, 34, 34); gate.setTitle("Gate on"); gate.onState = [this](bool o) { knobs[1]->setEnabled(o); }; gate.bind(p, "gateOn");
        prev.onClick = [this] { proc.stepPreset(-1); }; next.onClick = [this] { proc.stepPreset(1); }; name.onClick = [this] { menu(); }; save.onClick = [this] { savePreset(); };
        for (auto* b : { &undo, &redo, &slotA, &slotB, &copy }) addAndMakeVisible(b); undo.setBounds(1006, 17, 38, 34); redo.setBounds(1048, 17, 38, 34); slotA.setBounds(1106, 17, 34, 34); slotB.setBounds(1142, 17, 34, 34); copy.setBounds(1182, 17, 72, 34); undo.setTooltip("Undo"); redo.setTooltip("Redo"); slotA.setTooltip("Tone A"); slotB.setTooltip("Tone B: starts as a copy of A, then change anything and compare");
        undo.onClick = [this] { proc.undo(); }; redo.onClick = [this] { proc.redo(); }; slotA.onClick = [this] { proc.selectSlot(0); sync(); }; slotB.onClick = [this] { proc.selectSlot(1); sync(); }; copy.onClick = [this] { proc.copyToOtherSlot(); }; sync();
        for (auto* m : { &inM, &outM }) { addAndMakeVisible(m); } inM.setBounds(48, 72, 7, 66); outM.setBounds(1345, 72, 7, 66);
        addChildComponent(tuner); tuner.setBounds(440, 158, 520, 226); addChildComponent(bubble); bubble.setInterceptsMouseClicks(false, false); show((int) p.apvts.state.getProperty("page", 1)); retint(); startTimerHz(30);
    }
    ~RackView() override { stopTimer(); setLookAndFeel(nullptr); }
    void show(int i) { page = jlimit(0, 4, i); for (int k = 0; k < 5; ++k) { pages[k]->setVisible(k == page); tabs[k]->setToggleState(k == page, dontSendNotification); tabs[k]->repaint(); } proc.apvts.state.setProperty("page", page, nullptr); hover(nullptr, 0); }
    void paint(Graphics& g) override { g.setGradientFill(ColourGradient(Colour(0xff16171a), 0, 0, Colour(0xff1c1e22), 0, 150, false)); g.fillRect(0, 0, layout::W, 150); g.setColour(Colours::black.withAlpha(.35f)); g.fillRect(0, 0, layout::W, 68); g.setFont(script(36)); g.setColour(Colour(0xffe0b566)); g.drawText("Session Rack", 40, 10, 260, 46, Justification::centredLeft); g.setFont(semi(14)); g.setColour(Colour(0xff777a82)); g.drawText("v" JucePlugin_VersionString, 1260, 22, 100, 24, Justification::centredRight); }
    void step() { timerCallback(); }
private:
    void sync() { undo.setEnabled(proc.canUndo()); redo.setEnabled(proc.canRedo()); const int s = proc.activeSlot(); if (slotA.active != (s == 0) || slotB.active != (s == 1)) { slotA.active = s == 0; slotB.active = s == 1; slotA.repaint(); slotB.repaint(); } const String t = s ? "B > A" : "A > B"; if (copy.getButtonText() != t) { copy.setButtonText(t); copy.setTooltip(s ? "Copy tone B over tone A" : "Copy tone A over tone B"); } }
    void retint() { for (auto* b : { &tune, &slotA, &slotB }) b->tint = shared.tint; gate.tint = shared.tint; if (auto* c = dynamic_cast<CabPage*>(pages[2])) { for (auto* b : std::initializer_list<FlatButton*> { &c->phase, &c->user, &c->cabOn, &c->power[0], &c->power[1] }) b->tint = shared.tint; } repaint(); }
    void timerCallback() override {
        if (pages[page]->isVisible()) pages[page]->tick(); sync(); inM.push(proc.tele.in); outM.push(proc.tele.out); const auto n = proc.presetName(); if (n != name.getButtonText()) name.setButtonText(n);
        const bool t = tune.active; if (t != tuner.isVisible()) { tuner.setVisible(t); tuner.toFront(false); } if (t) tuner.tick();
        if (hot != nullptr) { const auto s = hot->getTextFromValue(hot->getValue()); if (s != bubble.text) { bubble.text = s; bubble.repaint(); } }
    }
    void hover(Slider* k, int dy) { hot = k; bubble.setVisible(k != nullptr); if (k == nullptr) return; bubble.text = k->getTextFromValue(k->getValue()); const auto c = getLocalPoint(k, k->getLocalBounds().getCentre()); bubble.setBounds(c.x - 40, c.y + dy - 10, 80, 24); bubble.toFront(false); bubble.repaint(); }
    void menu() {
        PopupMenu m; m.setLookAndFeel(&*shared.skin); const auto& f = factoryPresets(); String grp; for (int i = 0; i < (int) f.size(); ++i) { if (grp != f[(size_t) i].group) { grp = f[(size_t) i].group; m.addSectionHeader(grp); } m.addItem(i + 1, f[(size_t) i].name, true, proc.presetName() == f[(size_t) i].name); }
        const auto files = RackProcessor::userPresets(); if (! files.isEmpty()) { m.addSectionHeader("USER"); for (int i = 0; i < files.size(); ++i) m.addItem(1000 + i, files[i].getFileNameWithoutExtension(), true, proc.presetName() == files[i].getFileNameWithoutExtension()); }
        Component::SafePointer<RackView> safe(this); m.showMenuAsync(PopupMenu::Options().withTargetComponent(name).withMinimumWidth(300), [safe, files](int r) { if (safe == nullptr || r == 0) return; if (r >= 1000) safe->proc.loadPreset(files[r - 1000]); else safe->proc.loadFactory(r - 1); });
    }
    void savePreset() { RackProcessor::presetFolder().createDirectory(); chooser = std::make_unique<FileChooser>("Save preset", RackProcessor::presetFolder().getChildFile("My Tone.srpreset"), "*.srpreset"); chooser->launchAsync(FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::warnAboutOverwriting, [this](const FileChooser& c) { if (c.getResult() != File()) proc.savePreset(c.getResult().withFileExtension("srpreset")); }); }
    void chooseIR() { chooser = std::make_unique<FileChooser>("Load a cabinet impulse response", File(), "*.wav;*.aif;*.aiff;*.flac"); chooser->launchAsync(FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [this](const FileChooser& c) { proc.edit([&] { if (c.getResult() != File() && proc.loadUserIR(c.getResult())) proc.apvts.getParameter("userIR")->setValueNotifyingHost(1.f); }); }); }
    void tap() { const double t = Time::getMillisecondCounterHiRes(); if (t - lastTap < 2000 && t - lastTap > 150) { taps.add(t - lastTap); if (taps.size() > 4) taps.remove(0); double s = 0; for (auto v : taps) s += v; proc.setTapTempo(jmin(1500.0, s / taps.size())); } else taps.clear(); lastTap = t; }
    struct Bubble final : Component { String text; void paint(Graphics& g) override { const auto r = getLocalBounds().toFloat().reduced(.5f); g.setColour(Colour(0xf5101012)); g.fillRoundedRectangle(r, 5); g.setColour(Colour(0xffd9ad5e)); g.drawRoundedRectangle(r, 5, 1); g.setFont(semi(17)); g.setColour(Colour(0xfffff2d8)); g.drawText(text, r, Justification::centred, false); } } bubble;

    RackProcessor& proc; Shared shared; OwnedArray<Page> pages; OwnedArray<NavTab> tabs; OwnedArray<Knob> knobs; LevelMeter inM, outM; FlatButton prev { "<" }, next { ">" }, name { "" }, save { "SAVE" }, tune { "TUNER" }, undo { "undo" }, redo { "redo" }, slotA { "A" }, slotB { "B" }, copy { "A > B" }; Power gate; TunerView tuner; Component::SafePointer<Slider> hot; std::unique_ptr<FileChooser> chooser; double lastTap = 0; Array<double> taps; int page = 1;
};

RackEditor::RackEditor(RackProcessor& p) : AudioProcessorEditor(p), proc(p), view(std::make_unique<RackView>(p)) {
    addAndMakeVisible(*view); setResizable(true, true); getConstrainer()->setFixedAspectRatio((double) layout::W / layout::H); setResizeLimits(840, 528, 2100, 1320);
    int w = (int) p.apvts.state.getProperty("width", 0); if (w == 0) { w = 1180; if (auto* d = Desktop::getInstance().getDisplays().getPrimaryDisplay()) w = jmin(1260, roundToInt((float) d->userBounds.getHeight() * .84f * layout::W / layout::H)); } w = jlimit(840, 2100, w); setSize(w, roundToInt((float) w * layout::H / layout::W));
}
RackEditor::~RackEditor() = default;
void RackEditor::resized() { if (view == nullptr) return; const float s = jmin((float) getWidth() / layout::W, (float) getHeight() / layout::H); view->setTransform(AffineTransform::scale(s)); proc.apvts.state.setProperty("width", getWidth(), nullptr); }
void RackEditor::tick() { view->step(); }
