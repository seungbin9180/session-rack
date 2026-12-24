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

struct Skin : LookAndFeel_V4 {
    Skin() {
        setColour(PopupMenu::backgroundColourId, Colour(0xff151517)); setColour(PopupMenu::textColourId, Colour(0xffe9e6dd)); setColour(PopupMenu::headerTextColourId, Colour(0xffd9ad5e));
        setColour(PopupMenu::highlightedBackgroundColourId, Colour(0xffd9ad5e)); setColour(PopupMenu::highlightedTextColourId, Colour(0xff17120a));
        setColour(TooltipWindow::backgroundColourId, Colour(0xff151517)); setColour(TooltipWindow::textColourId, Colour(0xffe9e6dd)); setColour(TooltipWindow::outlineColourId, Colour(0xff3a3a3e));
    }
    Font getPopupMenuFont() override { return semi(19); }
};
} // namespace

struct Shared { KnobStrip strip[2]; Sprite off, on[4]; SharedResourcePointer<Skin> skin; };

class Knob final : public Slider {
public:
    Knob(RackProcessor& p, Shared& s, String id_, int d_, std::function<void(Knob*)> hover) : id(std::move(id_)), dia((float) d_), shared(s), onHover(std::move(hover)) {
        setSliderStyle(RotaryHorizontalVerticalDrag); setTextBoxStyle(NoTextBox, false, 0, 0); setMouseDragSensitivity(230); setVelocityModeParameters(.6, 1, .09, true, ModifierKeys::shiftModifier);
        att = std::make_unique<AudioProcessorValueTreeState::SliderAttachment>(p.apvts, id, *this);
        auto* r = p.apvts.getParameter(id); setDoubleClickReturnValue(true, r->convertFrom0to1(r->getDefaultValue())); setTitle(r->getName(40));
    }
    void paint(Graphics& g) override {
        const auto r = getLocalBounds().toFloat(); if (isMouseOverOrDragging()) glow(g, r.getCentre(), dia * .74f, Colour(0xffffd9a0), .26f);
        shared.strip[dia > 70 ? 1 : 0].draw(g, r.withSizeKeepingCentre(dia * 1.55f, dia * 1.55f), (float) valueToProportionOfLength(getValue()));
    }
    bool hitTest(int x, int y) override { return Point<float>((float) x, (float) y).getDistanceFrom(getLocalBounds().toFloat().getCentre()) < dia * .62f; }
    void mouseEnter(const MouseEvent& e) override { Slider::mouseEnter(e); onHover(this); repaint(); }
    void mouseExit(const MouseEvent& e) override { Slider::mouseExit(e); if (! isMouseButtonDown()) onHover(nullptr); repaint(); }
    void mouseUp(const MouseEvent& e) override { Slider::mouseUp(e); if (! isMouseOver()) onHover(nullptr); repaint(); }
    const String id; const float dia;
private:
    Shared& shared; std::function<void(Knob*)> onHover; std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment> att;
};

class Push final : public Component, public SettableTooltipClient {
public:
    Push(RackProcessor& p, Shared& s, const layout::Button& b) : shared(s), value(b.value), colour(b.color) {
        setTitle(b.label); setMouseCursor(MouseCursor::PointingHandCursor); if (auto* q = p.apvts.getParameter(b.id)) { att = std::make_unique<ParameterAttachment>(*q, [this](float v) { setLit(value < 0 ? v > .5f : roundToInt(v) == value); }); att->sendInitialUpdate(); }
    }
    void setLit(bool b) { if (lit != b) { lit = b; repaint(); } }
    bool isLit() const { return lit; }
    void paint(Graphics& g) override {
        const auto r = getLocalBounds().toFloat(); const int i = colour == "amber" ? 0 : colour == "green" ? 1 : colour == "red" ? 2 : 3; const float w = 56;
        const auto img = r.withSizeKeepingCentre(w, w * .75f).translated(0, down ? .8f : 0);
        if (lit) glow(g, r.getCentre(), 34, ledColour(colour), .34f);
        (lit || flash ? shared.on[i] : shared.off).draw(g, img);
        if (isMouseOver() && ! lit) { g.setColour(Colours::white.withAlpha(.05f)); g.fillRoundedRectangle(r.withSizeKeepingCentre(32, 21), 3); }
    }
    void mouseEnter(const MouseEvent&) override { repaint(); } void mouseExit(const MouseEvent&) override { repaint(); }
    void mouseDown(const MouseEvent&) override { down = true; if (onClick) { onClick(); flash = true; } else if (att) att->setValueAsCompleteGesture(value < 0 ? (lit ? 0.f : 1.f) : (float) value); repaint(); }
    void mouseUp(const MouseEvent&) override { down = flash = false; repaint(); }
    std::function<void()> onClick;
private:
    Shared& shared; const int value; const String colour; std::unique_ptr<ParameterAttachment> att; bool lit = false, down = false, flash = false;
};

struct Panel : Component { // animated window in a rack unit
    explicit Panel(RackProcessor& p) : proc(p) {} RackProcessor& proc;
    float val(const char* id) const { return proc.apvts.getRawParameterValue(id)->load(); }
    bool on(const char* id) const { return val(id) > .5f; }
    virtual void tick() { repaint(); }
};

struct TubeWindow final : Panel {
    using Panel::Panel; Sprite off { ASSET(tubes_off_jpg) }, lit { ASSET(tubes_on_jpg) }; float h = .4f, last = -1;
    void tick() override { h += .16f * (proc.tele.heat.load() - h); if (std::abs(h - last) > .004f) { last = h; repaint(); } }
    void paint(Graphics& g) override { const auto r = getLocalBounds().toFloat(); off.draw(g, r); const float a = jlimit(0.f, 1.f, .62f + .38f * h); lit.draw(g, r, a); glow(g, { r.getWidth() * .5f, r.getBottom() }, r.getWidth() * .6f, Colour(0xffff6a10), .05f + .13f * h); glassSheen(g, r); }
};

struct CabWindow final : Panel {
    Sprite cab[4], mic[3], shadow[3]; String key; const char* names[3] = { "DYNAMIC 57", "RIBBON 121", "CONDENSER 87" }; const char* cabs[4] = { "4x10 US OPEN", "2x12 UK BLUE", "4x12 UK GREEN", "4x12 V-THIRTY" };
    explicit CabWindow(RackProcessor& p) : Panel(p) {
        setMouseCursor(MouseCursor::DraggingHandCursor); cab[0] = Sprite(ASSET(cab0_jpg)); cab[1] = Sprite(ASSET(cab1_jpg)); cab[2] = Sprite(ASSET(cab2_jpg)); cab[3] = Sprite(ASSET(cab3_jpg)); mic[0] = Sprite(ASSET(mic0_png)); mic[1] = Sprite(ASSET(mic1_png)); mic[2] = Sprite(ASSET(mic2_png));
        for (int i = 0; i < 3; ++i) { // soft drop shadow from the sprite's own alpha
            Image s = shrink(mic[i].src, 96, 96).convertedToFormat(Image::ARGB); ImageConvolutionKernel k(9); k.createGaussianBlur(3.2f); Image b(Image::ARGB, 96, 96, true); { Graphics g(b); g.setColour(Colours::black); g.drawImageAt(s, 0, 0, true); } Image o = b.createCopy(); k.applyToImage(o, b, o.getBounds()); shadow[i] = Sprite(o); }
    }
    Point<float> nose() const { return { 220 - 122 * val("micPos") * .1f, 84 }; }
    void tick() override { String k; for (auto* n : { "micPos", "micDist", "micType", "cabType", "cabOn", "userIR" }) k << val(n) << ","; k << proc.irName(); if (k != key) { key = k; repaint(); } }
    void paint(Graphics& g) override {
        const auto r = getLocalBounds().toFloat(); const int c = jlimit(0, 3, (int) val("cabType")), m = jlimit(0, 2, (int) val("micType")); const float d = val("micDist") * .1f; cab[c].draw(g, r);
        const float sz = 196 + 34 * d; const auto n = nose(); const auto box = Rectangle<float>(sz, sz).withPosition(n.x - sz * .32f + 14 * d, n.y - sz * .235f + 10 * d);
        shadow[m].draw(g, box.translated(12 + 34 * d, 14 + 26 * d), .75f - .35f * d); mic[m].draw(g, box);
        g.setGradientFill(ColourGradient(Colours::transparentBlack, r.getCentre(), Colours::black.withAlpha(.62f), r.getTopLeft(), true)); g.fillRect(r);
        const bool ir = on("userIR") && proc.irName().isNotEmpty(); if (ir || ! on("cabOn")) { g.setColour(Colours::black.withAlpha(.62f)); g.fillRect(r); g.setFont(bold(24)); glowText(g, ir && on("cabOn") ? proc.irName() : String("CABINET OFF"), r, Justification::centred, amber, 1); }
        else { const auto strip = r.withTop(r.getBottom() - 25); g.setColour(Colours::black.withAlpha(.55f)); g.fillRect(strip); g.setFont(semi(15)); g.setColour(Colour(0xffe9e6dd)); g.drawText(String(cabs[c]) + "   /   " + names[m], strip.reduced(10, 0), Justification::centredLeft);
            const float p = val("micPos"); g.setColour(amber); g.drawText(String(p < 2.f ? "CAP" : p < 4 ? "CAP EDGE" : p < 6 ? "MID CONE" : p < 8 ? "OUTER CONE" : "SURROUND") + "   " + String(1 + 29 * d, 0) + " cm", strip.reduced(10, 0), Justification::centredRight); }
        glassSheen(g, r);
    }
    void set(const char* id, float v) { auto* p = proc.apvts.getParameter(id); p->setValueNotifyingHost(p->convertTo0to1(jlimit(0.f, 10.f, v))); }
    void mouseDown(const MouseEvent&) override { for (auto* i : { "micPos", "micDist" }) proc.apvts.getParameter(i)->beginChangeGesture(); p0 = val("micPos"); d0 = val("micDist"); }
    void mouseDrag(const MouseEvent& e) override { set("micPos", p0 - (float) e.getDistanceFromDragStartX() / 12.2f); set("micDist", d0 + (float) e.getDistanceFromDragStartY() / 14.f); }
    void mouseUp(const MouseEvent&) override { for (auto* i : { "micPos", "micDist" }) proc.apvts.getParameter(i)->endChangeGesture(); }
    float p0 = 0, d0 = 0;
};

struct ChorusScope final : Panel {
    using Panel::Panel; double ph = 0;
    void tick() override { ph += .12 * std::pow(20.0, val("choRate") * .1) / 30; repaint(); }
    void paint(Graphics& g) override {
        const auto r = getLocalBounds().toFloat(); const bool o = on("choOn"); const float a = o ? 1.f : .16f; g.setColour(amber.withAlpha(.05f)); g.fillRect(r);
        const auto plot = r.reduced(14, 10).withTrimmedRight(118); g.setColour(amber.withAlpha(.10f * a)); for (int i = 0; i <= 12; ++i) g.fillRect(plot.getX() + plot.getWidth() * (float) i / 12, plot.getY(), .8f, plot.getHeight()); for (int i = 0; i <= 4; ++i) g.fillRect(plot.getX(), plot.getY() + plot.getHeight() * (float) i / 4, plot.getWidth(), .8f);
        const float amp = plot.getHeight() * .46f * (.15f + .85f * val("choDepth") * .1f) * (.5f + .17f * (float) (int) val("choMode"));
        for (int v = 0; v < 2; ++v) { Path p; Point<float> head; const Colour c = v ? Colour(0xffff6a3a) : amber;
            for (float x = 0; x <= plot.getWidth(); x += 3) { double t = ph + x / plot.getWidth() * 2.0; t -= std::floor(t); const double tr = 4 * std::abs(t - .5) - 1, s = tr * (1.5 - .5 * tr * tr); head = { plot.getX() + x, plot.getCentreY() + (float) (v ? s : -s) * amp }; if (x == 0) p.startNewSubPath(head); else p.lineTo(head); }
            g.setColour(c.withAlpha(.15f * a)); g.strokePath(p, PathStrokeType(6)); g.setColour(c.withAlpha(.95f * a)); g.strokePath(p, PathStrokeType(1.7f)); if (o) { glow(g, head, 10, c, .9f); } }
        g.setFont(segment(23)); glowText(g, "ST-" + String((int) val("choMode") + 1), r.withTrimmedLeft(r.getWidth() - 116).withTrimmedBottom(26).reduced(4, 6), Justification::centredBottom, amber, a);
        g.setFont(semi(14)); glowText(g, String(.12 * std::pow(20.0, val("choRate") * .1), 2) + " Hz", r.withTrimmedLeft(r.getWidth() - 116).withTrimmedTop(52), Justification::centredTop, amber, a * .85f); glassSheen(g, r);
    }
};

struct DelayLcd final : Panel {
    using Panel::Panel;
    void paint(Graphics& g) override {
        const auto r = getLocalBounds().toFloat(); const bool o = on("dlyOn"), sync = on("dlySync"); const float a = o ? 1.f : .16f; const double bpm = proc.tele.bpm; g.setColour(vfd.withAlpha(.045f)); g.fillRect(r); const float lvl = jmin(1.f, proc.tele.dly.load() * 5);
        for (int c = 0; c < 2; ++c) { auto h = r.withWidth(r.getWidth() / 2).translated(c ? r.getWidth() / 2 : 0, 0).reduced(12, 8); double ms = val(c ? "dlyTimeR" : "dlyTimeL"); String tag = "ms"; if (sync) { const auto& d = RackProcessor::divisions()[(size_t) RackProcessor::nearestDivision(ms, bpm)]; ms = d.beats * 60000 / bpm; tag = d.name; }
            g.setFont(semi(13)); glowText(g, c ? "RIGHT" : "LEFT", h.withHeight(14), Justification::centredLeft, vfd, a * .75f); glowText(g, tag, h.withHeight(14), Justification::centredRight, sync ? amber : vfd, a * .9f);
            const auto dr = h.withTrimmedTop(17).withHeight(31); g.setFont(segment(31)); g.setColour(vfd.withAlpha(.05f)); g.drawText("8888", dr, Justification::centredRight, false); glowText(g, String(roundToInt(ms)), dr, Justification::centredRight, vfd, a);
            const float fb = val("dlyFb") * .095f; float e = 1; for (int i = 0; i < 12; ++i) { g.setColour(vfd.withAlpha(a * jlimit(.06f, 1.f, e * (.35f + lvl)))); g.fillRect(h.getX() + (float) i * h.getWidth() / 12, h.getBottom() - 9 * std::sqrt(e) - 1, h.getWidth() / 12 - 3, 9 * std::sqrt(e) + 1); e *= fb; } }
        g.setColour(vfd.withAlpha(.12f)); g.fillRect(r.getCentreX(), r.getY() + 8, 1.f, r.getHeight() - 16); glassSheen(g, r);
    }
};

struct ReverbView final : Panel {
    using Panel::Panel; float t = 0, lv = 0;
    void tick() override { t += .04f; lv += .25f * (jmin(1.f, proc.tele.rev.load() * 4) - lv); repaint(); }
    void paint(Graphics& g) override {
        const auto r = getLocalBounds().toFloat(); const bool o = on("revOn"); const float a = o ? 1.f : .16f; g.setColour(ice.withAlpha(.045f)); g.fillRect(r); const int ty = (int) val("revType"); const double d = val("revDecay") * .1, sec = ty == 0 ? .5 * std::pow(9.0, d) : ty == 1 ? .8 * std::pow(11.0, d) : .18 * std::pow(6.0, d);
        const auto p = r.reduced(12, 9).withTrimmedRight(96); const int n = 56; const float pre = val("revPre") * .001f, span = 3.2f;
        for (int i = 0; i < n; ++i) { const float s = span * (float) i / n - pre; const float e = s < 0 ? 0 : std::pow(10.f, -3 * s / (float) sec * .75f); const float rip = .82f + .18f * std::sin((float) i * 2.4f + t * 2.2f) * std::sin((float) i * .7f - t); const float h = jmax(1.5f, p.getHeight() * e * rip);
            const Colour c = ice.interpolatedWith(Colour(0xff2d62ff), jmin(1.f, (float) i / n * (1.5f - val("revTone") * .1f))); const auto b = Rectangle<float>(p.getX() + (float) i * p.getWidth() / n, p.getCentreY() - h / 2, p.getWidth() / n - 2, h); g.setColour(c.withAlpha(a * (.16f + .2f * lv) * (e > 0 ? 1 : .3f))); g.fillRect(b.expanded(1.4f)); g.setColour(c.withAlpha(a * (e > 0 ? .55f + .45f * lv : .12f))); g.fillRect(b); }
        const auto q = r.withTrimmedLeft(r.getWidth() - 100).reduced(4, 8); g.setFont(bold(30)); glowText(g, String(sec, 1), q.withTrimmedBottom(26), Justification::centredBottom, ice, a); g.setFont(semi(14)); glowText(g, String(ty == 0 ? "PLATE" : ty == 1 ? "HALL" : "ROOM") + "  SEC", q.withTrimmedTop(42), Justification::centredTop, ice, a * .85f); glassSheen(g, r);
    }
};

struct GrMeter final : Panel {
    using Panel::Panel; float v = 0;
    void tick() override { v += .4f * (proc.tele.gr.load() - v); repaint(); }
    void paint(Graphics& g) override { const auto r = getLocalBounds().toFloat().reduced(9, 6); const int n = 9; for (int i = 0; i < n; ++i) { const auto b = Rectangle<float>(r.getX(), r.getY() + (float) i * r.getHeight() / n, r.getWidth(), r.getHeight() / n - 2.5f); const bool l = v > (float) i * 2 + .7f; const Colour c = i < 5 ? amber : Colour(0xffff4028); if (l) glow(g, b.getCentre(), 14, c, .5f); g.setColour(l ? c : c.withAlpha(.13f)); g.fillRoundedRectangle(b, 1.2f); } }
};

struct LevelMeter final : Component {
    float v = 0; void push(float peak) { const float d = jlimit(0.f, 1.f, (Decibels::gainToDecibels(peak, -60.f) + 60) / 60); v = d > v ? d : v + .2f * (d - v); repaint(); }
    void paint(Graphics& g) override { const auto r = getLocalBounds().toFloat(); const int n = 24; for (int i = 0; i < n; ++i) { const Colour c = i < 16 ? Colour(0xff46e070) : i < 21 ? amber : Colour(0xffff4028); g.setColour(c.withAlpha(v * n > (float) i + .3f ? 1.f : .13f)); g.fillRoundedRectangle(r.getX() + (float) i * r.getWidth() / n, r.getY(), r.getWidth() / n - 1.8f, r.getHeight(), 1); } }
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

struct FlatButton final : Button { // header controls
    explicit FlatButton(const String& t) : Button(t) { setMouseCursor(MouseCursor::PointingHandCursor); }
    bool active = false;
    void paintButton(Graphics& g, bool over, bool down) override {
        const auto r = getLocalBounds().toFloat().reduced(.5f); const auto t = getButtonText(); g.setColour(active ? Colour(0xffd9ad5e) : Colours::white.withAlpha(down ? .16f : over ? .11f : .055f)); g.fillRoundedRectangle(r, 5); g.setColour(active ? Colour(0xff17120a) : Colour(0xffe9e6dd));
        if (t == "<" || t == ">") { Path p; const float d = t == "<" ? -1.f : 1.f; p.startNewSubPath(r.getCentreX() - 3 * d, r.getCentreY() - 6); p.lineTo(r.getCentreX() + 3 * d, r.getCentreY()); p.lineTo(r.getCentreX() - 3 * d, r.getCentreY() + 6); g.strokePath(p, PathStrokeType(2, PathStrokeType::curved, PathStrokeType::rounded)); }
        else { g.setFont(semi(getHeight() > 34 ? 21.f : 16.f)); g.drawText(t, r, Justification::centred); }
    }
};

class RackView final : public Component, private Timer {
public:
    explicit RackView(RackProcessor& p) : proc(p), rack(ASSET(rack_jpg)), tuner(p) {
        setLookAndFeel(&*shared.skin); setSize(layout::W, layout::H); shared.strip[0].strip = ASSET(knobA_png); shared.strip[1].strip = ASSET(knobB_png); shared.off = Sprite(ASSET(btn_off_png)); shared.on[0] = Sprite(ASSET(btn_amber_png)); shared.on[1] = Sprite(ASSET(btn_green_png)); shared.on[2] = Sprite(ASSET(btn_red_png)); shared.on[3] = Sprite(ASSET(btn_blue_png));
        setOpaque(true);
        for (auto& w : layout::windows) { const String id(w.id); Panel* q = id == "tubes" ? (Panel*) new TubeWindow(p) : id == "cabView" ? (Panel*) new CabWindow(p) : id == "scope" ? (Panel*) new ChorusScope(p) : id == "dlyLcd" ? (Panel*) new DelayLcd(p) : id == "revView" ? (Panel*) new ReverbView(p) : (Panel*) new GrMeter(p); panels.add(q); addAndMakeVisible(q); q->setBounds(w.x, w.y, w.w, w.h); }
        for (auto& k : layout::knobs) addKnob(k.id, k.x, k.y, k.d);
        addKnob("inGain", 1010, 30, 32); addKnob("outGain", 1212, 30, 32);
        for (auto& b : layout::buttons) { auto* q = pushes.add(new Push(p, shared, b)); addAndMakeVisible(q); q->setBounds(b.x - 30, b.y - 24, 60, 48); const String id(b.id); if (id == "loadIR") q->onClick = [this] { chooseIR(); }; if (id == "dlyTap") { q->onClick = [this] { tap(); }; q->setTooltip("Tap a tempo: left = quarter, right = dotted eighth"); } if (id == "userIR") q->setTooltip("Use the loaded impulse response instead of the built-in cabinets"); }
        for (auto* m : { &inM, &outM }) addAndMakeVisible(m); inM.setBounds(1044, 24, 104, 12); outM.setBounds(1246, 24, 104, 12);
        for (auto* b : { &prev, &next, &name, &save, &tune }) addAndMakeVisible(b); prev.setBounds(352, 11, 36, 36); name.setBounds(394, 11, 330, 36); next.setBounds(730, 11, 36, 36); save.setBounds(776, 13, 62, 32); tune.setBounds(848, 13, 70, 32);
        prev.onClick = [this] { proc.stepPreset(-1); }; next.onClick = [this] { proc.stepPreset(1); }; name.onClick = [this] { menu(); }; save.onClick = [this] { savePreset(); }; tune.onClick = [this] { auto* q = proc.apvts.getParameter("tuner"); q->setValueNotifyingHost(q->getValue() > .5f ? 0.f : 1.f); };
        addChildComponent(tuner); tuner.setBounds(440, 74, 520, 226); addChildComponent(bubble); bubble.setInterceptsMouseClicks(false, false); startTimerHz(30);
    }
    ~RackView() override { stopTimer(); setLookAndFeel(nullptr); }
    void paint(Graphics& g) override {
        rack.draw(g, getLocalBounds().toFloat()); const Rectangle<float> h(0, 0, layout::W, 58); g.setGradientFill(ColourGradient(Colour(0xff1a1a1c), 0, 0, Colour(0xff0c0c0d), 0, 58, false)); g.fillRect(h); g.setColour(Colours::white.withAlpha(.07f)); g.fillRect(0.f, 0.f, (float) layout::W, 1.f); g.setColour(Colours::black); g.fillRect(0.f, 57.f, (float) layout::W, 1.5f);
        g.setFont(script(37)); g.setColour(Colour(0xffe0b566)); g.drawText("Session Rack", 40, 6, 240, 44, Justification::centredLeft); g.setFont(semi(15)); g.setColour(Colour(0xffa8a49a)); g.drawText("IN", 950, 20, 34, 20, Justification::centredRight); g.drawText("OUT", 1152, 20, 34, 20, Justification::centredRight);
    }
    void step() { timerCallback(); }
    void showValue(const String& id) { for (auto* k : knobs) if (k->id == id) hover(k); }
private:
    void addKnob(const char* id, int x, int y, int d) { auto* k = knobs.add(new Knob(proc, shared, id, d, [this](Knob* q) { hover(q); })); addAndMakeVisible(k); const int s = (int) std::ceil((float) d * 1.56f); k->setBounds(x - s / 2, y - s / 2, s, s); }
    void timerCallback() override {
        for (auto* p : panels) p->tick(); inM.push(proc.tele.in); outM.push(proc.tele.out); const auto n = proc.presetName(); if (n != name.getButtonText()) name.setButtonText(n);
        const bool t = proc.apvts.getRawParameterValue("tuner")->load() > .5f; if (t != tuner.isVisible()) { tuner.setVisible(t); tuner.toFront(false); tune.active = t; tune.repaint(); } if (t) tuner.tick();
        if (hot != nullptr) { const auto s = hot->getTextFromValue(hot->getValue()); if (s != bubble.text) { bubble.text = s; bubble.repaint(); } }
    }
    void hover(Knob* k) { hot = k; bubble.setVisible(k != nullptr); if (k == nullptr) return; bubble.text = k->getTextFromValue(k->getValue()); const auto c = k->getBounds().getCentre(); const int dy = k->dia > 70 ? 65 : k->dia < 40 ? 34 : 43; bubble.setBounds(c.x - 40, c.y + dy - 12, 80, 24); bubble.toFront(false); bubble.repaint(); }
    void menu() {
        PopupMenu m; m.setLookAndFeel(&*shared.skin); const auto& f = factoryPresets(); String grp; for (int i = 0; i < (int) f.size(); ++i) { if (grp != f[(size_t) i].group) { grp = f[(size_t) i].group; m.addSectionHeader(grp); } m.addItem(i + 1, f[(size_t) i].name, true, proc.presetName() == f[(size_t) i].name); }
        const auto files = RackProcessor::userPresets(); if (! files.isEmpty()) { m.addSectionHeader("USER"); for (int i = 0; i < files.size(); ++i) m.addItem(1000 + i, files[i].getFileNameWithoutExtension(), true, proc.presetName() == files[i].getFileNameWithoutExtension()); }
        Component::SafePointer<RackView> safe(this); m.showMenuAsync(PopupMenu::Options().withTargetComponent(name).withMinimumWidth(300), [safe, files](int r) { if (safe == nullptr || r == 0) return; if (r >= 1000) safe->proc.loadPreset(files[r - 1000]); else safe->proc.loadFactory(r - 1); });
    }
    void savePreset() { RackProcessor::presetFolder().createDirectory(); chooser = std::make_unique<FileChooser>("Save preset", RackProcessor::presetFolder().getChildFile("My Tone.srpreset"), "*.srpreset"); chooser->launchAsync(FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::warnAboutOverwriting, [this](const FileChooser& c) { if (c.getResult() != File()) proc.savePreset(c.getResult().withFileExtension("srpreset")); }); }
    void chooseIR() { chooser = std::make_unique<FileChooser>("Load a cabinet impulse response", File(), "*.wav;*.aif;*.aiff;*.flac"); chooser->launchAsync(FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [this](const FileChooser& c) { if (c.getResult() != File() && proc.loadUserIR(c.getResult())) proc.apvts.getParameter("userIR")->setValueNotifyingHost(1.f); }); }
    void tap() { const double t = Time::getMillisecondCounterHiRes(); if (t - lastTap < 2000 && t - lastTap > 150) { taps.add(t - lastTap); if (taps.size() > 4) taps.remove(0); double s = 0; for (auto v : taps) s += v; proc.setTapTempo(jmin(1500.0, s / taps.size())); } else taps.clear(); lastTap = t; }
    struct Bubble final : Component { String text; void paint(Graphics& g) override { const auto r = getLocalBounds().toFloat().reduced(.5f); g.setColour(Colour(0xf5101012)); g.fillRoundedRectangle(r, 5); g.setColour(Colour(0xffd9ad5e)); g.drawRoundedRectangle(r, 5, 1); g.setFont(semi(17)); g.setColour(Colour(0xfffff2d8)); g.drawText(text, r, Justification::centred, false); } } bubble;
    RackProcessor& proc; Shared shared; Sprite rack; OwnedArray<Panel> panels; OwnedArray<Knob> knobs; OwnedArray<Push> pushes; LevelMeter inM, outM; FlatButton prev { "<" }, next { ">" }, name { "" }, save { "SAVE" }, tune { "TUNER" }; TunerView tuner; Component::SafePointer<Knob> hot; std::unique_ptr<FileChooser> chooser; double lastTap = 0; Array<double> taps;
};

RackEditor::RackEditor(RackProcessor& p) : AudioProcessorEditor(p), proc(p), view(std::make_unique<RackView>(p)) {
    addAndMakeVisible(*view); setResizable(true, true); getConstrainer()->setFixedAspectRatio((double) layout::W / layout::H); setResizeLimits(700, 515, 2100, 1545);
    int w = (int) p.apvts.state.getProperty("width", 0); if (w == 0) { w = 1120; if (auto* d = Desktop::getInstance().getDisplays().getPrimaryDisplay()) w = jmin(1260, roundToInt((float) d->userBounds.getHeight() * .86f * layout::W / layout::H)); } w = jlimit(700, 2100, w); setSize(w, roundToInt((float) w * layout::H / layout::W));
}
RackEditor::~RackEditor() = default;
void RackEditor::resized() { if (view == nullptr) return; const float s = jmin((float) getWidth() / layout::W, (float) getHeight() / layout::H); view->setTransform(AffineTransform::scale(s)); proc.apvts.state.setProperty("width", getWidth(), nullptr); }
void RackEditor::tick() { view->step(); }
