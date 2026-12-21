#include "PluginEditor.h"

using namespace juce;

namespace
{
    // --- geometria (coordenadas base, la ventana es de 860 x 584) -------------
    constexpr int   kW = 860, kH = 584;
    constexpr float kHeaderH = 70.0f, kTrayBottom = 396.0f, kStripTop = 512.0f;
    constexpr float kInstX = 50.0f, kPitch = 46.0f, kBarW = 40.0f, kBlackW = 28.0f, kGap = 70.0f;
    constexpr int   kLeftNaturals = 6;       // barras naturales del grupo izquierdo (B C D E F G)
    constexpr float kBarMargin = 7.0f;
    constexpr float kFrontCY = 298.0f, kBackCY = 170.0f;
    constexpr float kKeysStart = 32.0f, kKeysSpan = 796.0f, kKeysY = 522.0f, kKeysH = 54.0f;
    constexpr int   kNumWhite = 15;

    const char* const kLetter[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    const char* const kSolfe [12] = { "Do", "Do#", "Re", "Re#", "Mi", "Fa", "Fa#", "Sol", "Sol#", "La", "La#", "Si" };

    Font makeFont (float height, bool bold = true, bool italic = false)
    {
        return Font (FontOptions (height, (bold ? Font::bold : 0) | (italic ? Font::italic : 0)));
    }

    // altura de las barras segun su posicion (graves largas, agudas cortas)
    float frontHeight (float idx) { return jmap (idx / 14.0f, 152.0f, 104.0f); }
    float backHeight  (float idx) { return jmap (idx / 14.0f, 104.0f, 70.0f); }

    void drawVinyl (Graphics& g, Rectangle<float> r, int seed)
    {
        g.setColour (Colour (0xff0e0e0e));
        g.fillRect (r);

        Random rnd (seed);
        const int count = (int) (r.getWidth() * r.getHeight() / 16.0f);
        for (int i = 0; i < count; ++i)
        {
            const float x = r.getX() + rnd.nextFloat() * r.getWidth();
            const float y = r.getY() + rnd.nextFloat() * r.getHeight();
            g.setColour (Colour::greyLevel (0.04f + 0.20f * rnd.nextFloat()).withAlpha (0.55f));
            g.fillRect (x, y, 1.2f, 1.2f);
        }
    }

    void drawLatch (Graphics& g, Rectangle<float> r)
    {
        g.setColour (Colours::black.withAlpha (0.6f));
        g.fillRoundedRectangle (r.translated (1.5f, 2.5f), 4.0f);

        ColourGradient grad (Colour (0xfff2f2f2), r.getX(), r.getY(), Colour (0xff6d6d6d), r.getX(), r.getBottom(), false);
        grad.addColour (0.5, Colour (0xffbdbdbd));
        g.setGradientFill (grad);
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (Colour (0xff2a2a2a));
        g.drawRoundedRectangle (r, 4.0f, 1.0f);

        auto slot = r.withSizeKeepingCentre (r.getWidth() * 0.55f, 5.0f);
        g.setColour (Colour (0xff141414));
        g.fillRoundedRectangle (slot, 2.0f);
        g.setColour (Colours::white.withAlpha (0.5f));
        g.drawLine (r.getX() + 4.0f, r.getY() + 1.5f, r.getRight() - 4.0f, r.getY() + 1.5f, 1.0f);
    }
}

//==============================================================================
LiraLookAndFeel::LiraLookAndFeel()
{
    setColour (BubbleComponent::backgroundColourId, Colour (0xf0151515));
    setColour (BubbleComponent::outlineColourId,    Colour (0xffe3c46a));
    setColour (TooltipWindow::textColourId,         Colour (0xfff4e7b4));
}

void LiraLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int width, int height,
                                        float sliderPos, float startAngle, float endAngle, Slider& slider)
{
    const auto bounds = Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (2.0f);
    const float dia   = jmin (bounds.getWidth(), bounds.getHeight());
    const auto  c     = bounds.getCentre();
    const float ringR = dia * 0.5f - 2.0f;
    const float knobR = ringR * 0.80f;
    const float angle = startAngle + sliderPos * (endAngle - startAngle);
    const bool  hot   = slider.isMouseOverOrDragging();

    // anillo: pista y valor
    Path track;
    track.addCentredArc (c.x, c.y, ringR, ringR, 0.0f, startAngle, endAngle, true);
    g.setColour (Colours::white.withAlpha (0.22f));
    g.strokePath (track, PathStrokeType (2.4f, PathStrokeType::curved, PathStrokeType::rounded));

    Path val;
    val.addCentredArc (c.x, c.y, ringR, ringR, 0.0f, startAngle, jmax (startAngle + 0.001f, angle), true);
    g.setColour (Colour (hot ? 0xffffe9a0 : 0xfff1d77a));
    g.strokePath (val, PathStrokeType (3.2f, PathStrokeType::curved, PathStrokeType::rounded));

    // sombra y cuerpo de la perilla
    g.setColour (Colours::black.withAlpha (0.6f));
    g.fillEllipse (Rectangle<float> (knobR * 2.0f, knobR * 2.0f).withCentre ({ c.x + 1.5f, c.y + 3.5f }));

    const auto knob = Rectangle<float> (knobR * 2.0f, knobR * 2.0f).withCentre (c);
    ColourGradient body (Colour (0xff565656), c.x - knobR * 0.30f, c.y - knobR * 0.50f,
                         Colour (0xff000000), c.x + knobR * 0.90f, c.y + knobR * 0.90f, true);
    body.addColour (0.42, Colour (0xff1b1b1b));
    g.setGradientFill (body);
    g.fillEllipse (knob);

    g.setColour (Colours::white.withAlpha (hot ? 0.30f : 0.18f));
    g.drawEllipse (knob.reduced (0.6f), 1.2f);

    // brillo especular
    const auto spec = Rectangle<float> (knobR * 1.0f, knobR * 0.55f).withCentre ({ c.x - knobR * 0.18f, c.y - knobR * 0.55f });
    g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.34f), spec.getCentreX(), spec.getY(),
                                       Colours::transparentWhite, spec.getCentreX(), spec.getBottom(), false));
    g.fillEllipse (spec);

    // marca
    const float s = std::sin (angle), co = std::cos (angle);
    g.setColour (Colours::white);
    g.drawLine (c.x + s * knobR * 0.36f, c.y - co * knobR * 0.36f,
                c.x + s * knobR * 0.88f, c.y - co * knobR * 0.88f, 3.0f);
}

void LiraLookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const float cr = r.getHeight() * 0.5f;
    const bool on = b.getToggleState();

    if (on)
    {
        g.setGradientFill (ColourGradient (Colour (0xfff7e6a6), 0, r.getY(), Colour (0xffbf9632), 0, r.getBottom(), false));
        g.fillRoundedRectangle (r, cr);
        g.setColour (Colour (0xff3a2a08));
        g.drawRoundedRectangle (r, cr, 1.4f);
    }
    else
    {
        const float lift = down ? 0.0f : (over ? 0.06f : 0.0f);
        g.setGradientFill (ColourGradient (Colour (0xff3a3a3a).brighter (lift), 0, r.getY(), Colour (0xff121212), 0, r.getBottom(), false));
        g.fillRoundedRectangle (r, cr);
        g.setColour (Colour (0xff6a6a6a));
        g.drawRoundedRectangle (r, cr, 1.2f);
    }
}

void LiraLookAndFeel::drawButtonText (Graphics& g, TextButton& b, bool, bool)
{
    g.setFont (makeFont (13.0f, true, true));
    g.setColour (b.getToggleState() ? Colour (0xff2a1d05) : Colour (0xffd8d8d8));
    g.drawText (b.getButtonText(), b.getLocalBounds(), Justification::centred, false);
}

//==============================================================================
LiraEditor::LiraEditor (LiraProcessor& p)
    : AudioProcessorEditor (&p),
      lira (p),
      timbreAttach (*p.apvts.getParameter ("timbre"), [this] (float v) { updateTimbre ((int) (v + 0.5f)); })
{
    setLookAndFeel (&lnf);
    setSize (kW, kH);
    setResizable (false, false);

    for (auto* s : { &dynamicSlider, &sustainSlider, &releaseSlider, &volumeSlider })
    {
        s->setSliderStyle (Slider::RotaryVerticalDrag);
        s->setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
        s->setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
        s->setMouseDragSensitivity (200);
        s->setPopupDisplayEnabled (true, false, this);
        addAndMakeVisible (*s);
    }

    dynamicAttach = std::make_unique<SliderAttachment> (p.apvts, "dynamic", dynamicSlider);
    sustainAttach = std::make_unique<SliderAttachment> (p.apvts, "sustain", sustainSlider);
    releaseAttach = std::make_unique<SliderAttachment> (p.apvts, "release", releaseSlider);
    volumeAttach  = std::make_unique<SliderAttachment> (p.apvts, "volume",  volumeSlider);

    liraButton.setButtonText ("LIRA");
    woodButton.setButtonText (String::fromUTF8 ("XIL\xC3\x93" "FONO"));
    liraButton.onClick = [this] { timbreAttach.setValueAsCompleteGesture (0.0f); };
    woodButton.onClick = [this] { timbreAttach.setValueAsCompleteGesture (1.0f); };
    addAndMakeVisible (liraButton);
    addAndMakeVisible (woodButton);

    buildLayout();
    cacheScale = displayScale();
    rebuildCaches();
    timbreAttach.sendInitialUpdate();

    startTimerHz (30);
}

LiraEditor::~LiraEditor()
{
    stopTimer();
    stopMouseNote();
    setLookAndFeel (nullptr);
}

float LiraEditor::displayScale() const
{
    float s = 1.0f;
    if (auto* d = Desktop::getInstance().getDisplays().getDisplayForRect (getScreenBounds()))
        s = (float) d->scale;
    return jlimit (1.0f, 3.0f, std::round (s * 2.0f) / 2.0f);
}

//==============================================================================
void LiraEditor::buildLayout()
{
    int nat = 0;      // barras naturales colocadas hasta ahora
    for (int i = 0; i < lira::kNumNotes; ++i)
    {
        auto& b = bars[(size_t) i];
        auto& k = keys[(size_t) i];
        b.note  = lira::kFirstNote + i;
        b.black = lira::isBlackKey (b.note);
        b.valid = lira::isPlayable (b.note);
        k.black = b.black;
        k.valid = b.valid;

        if (! b.valid)
        {
            b.rect = {};
            k.rect = {};
            continue;
        }

        const float kw    = kKeysSpan / (float) kNumWhite;
        const float shift = nat >= kLeftNaturals ? kGap : 0.0f;       // hueco entre los dos grupos

        if (! b.black)
        {
            const float h = frontHeight ((float) nat);
            const float x = kInstX + (float) nat * kPitch + shift + (kPitch - kBarW) * 0.5f;
            b.rect = { x, kFrontCY - h * 0.5f, kBarW, h };
            k.rect = { kKeysStart + (float) nat * kw, kKeysY, kw, kKeysH };
            ++nat;
        }
        else
        {
            const float h  = backHeight ((float) (nat - 1));
            const float cx = kInstX + (float) nat * kPitch + shift;
            b.rect = { cx - kBlackW * 0.5f, kBackCY - h * 0.5f, kBlackW, h };

            const float bw = kw * 0.60f;
            k.rect = { kKeysStart + (float) nat * kw - bw * 0.5f, kKeysY, bw, kKeysH * 0.62f };
        }
    }
}

void LiraEditor::resized()
{
    liraButton.setBounds (50, 424, 150, 30);
    woodButton.setBounds (50, 462, 150, 30);

    const int cy = 452, r = 42;
    dynamicSlider.setBounds (310 - r, cy - r, r * 2, r * 2);
    sustainSlider.setBounds (460 - r, cy - r, r * 2, r * 2);
    releaseSlider.setBounds (610 - r, cy - r, r * 2, r * 2);
    volumeSlider .setBounds (760 - r, cy - r, r * 2, r * 2);
}

void LiraEditor::updateTimbre (int index)
{
    const bool wood = index == 1;
    liraButton.setToggleState (! wood, dontSendNotification);
    woodButton.setToggleState (wood, dontSendNotification);

    if (wood != woodMode)
    {
        woodMode = wood;
        rebuildBarImages();
        repaint();
    }
}

//==============================================================================
Image LiraEditor::renderBar (const Bar& b) const
{
    const float s = cacheScale;
    const float bw = b.rect.getWidth(), bh = b.rect.getHeight();
    Image img (Image::ARGB, roundToInt ((bw + 2 * kBarMargin) * s), roundToInt ((bh + 2 * kBarMargin) * s), true);
    Graphics g (img);
    g.addTransform (AffineTransform::scale (s));

    const Rectangle<float> r (kBarMargin, kBarMargin, bw, bh);
    DropShadow (Colours::black.withAlpha (0.65f), 5, { 2, 3 }).drawForRectangle (g, r.getSmallestIntegerContainer());

    Path p;
    p.addRoundedRectangle (r, 3.5f);

    const uint32 metal[5] = { 0xff8a816a, 0xffd8cfb0, 0xffece4c9, 0xffbdb394, 0xff7b725c };
    const uint32 wood [5] = { 0xff8a5428, 0xffd79a5a, 0xffe8b97e, 0xffb87a42, 0xff7a4a22 };
    const uint32* pal = woodMode ? wood : metal;
    const float dim = b.black ? 0.10f : 0.0f;
    const double stops[5] = { 0.0, 0.20, 0.45, 0.80, 1.0 };

    ColourGradient hg (Colour (pal[0]).darker (dim), r.getX(), 0, Colour (pal[4]).darker (dim), r.getRight(), 0, false);
    for (int i = 1; i < 4; ++i)
        hg.addColour (stops[i], Colour (pal[i]).darker (dim));
    g.setGradientFill (hg);
    g.fillPath (p);

    g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.22f), 0, r.getY(),
                                       Colours::transparentWhite, 0, r.getY() + r.getHeight() * 0.40f, false));
    g.fillPath (p);
    g.setGradientFill (ColourGradient (Colours::transparentBlack, 0, r.getY() + r.getHeight() * 0.60f,
                                       Colours::black.withAlpha (0.24f), 0, r.getBottom(), false));
    g.fillPath (p);

    {   // acabado cepillado
        Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (p);
        Random rnd (b.note * 31 + 7);
        for (int i = 0; i < (int) (r.getWidth() * 2.2f); ++i)
        {
            const float x = r.getX() + rnd.nextFloat() * r.getWidth();
            g.setColour ((rnd.nextBool() ? Colours::white : Colours::black).withAlpha (0.03f + 0.07f * rnd.nextFloat()));
            g.drawLine (x, r.getY(), x, r.getBottom(), 0.8f);
        }
    }

    // bisel
    g.setColour (Colours::white.withAlpha (0.55f));
    g.drawLine (r.getX() + 1.4f, r.getY() + 3.0f, r.getX() + 1.4f, r.getBottom() - 3.0f, 1.0f);
    g.drawLine (r.getX() + 3.0f, r.getY() + 1.2f, r.getRight() - 3.0f, r.getY() + 1.2f, 1.0f);
    g.setColour (Colours::black.withAlpha (0.28f));
    g.drawLine (r.getRight() - 1.4f, r.getY() + 3.0f, r.getRight() - 1.4f, r.getBottom() - 3.0f, 1.0f);
    g.setColour (Colours::black.withAlpha (0.6f));
    g.strokePath (p, PathStrokeType (1.0f));

    // agujeros de los pasadores (en los puntos nodales de la barra)
    for (float f : { 0.224f, 0.776f })
    {
        const float d  = b.black ? 4.6f : 5.6f;
        const auto  hole = Rectangle<float> (d, d).withCentre ({ r.getCentreX(), r.getY() + f * r.getHeight() });
        g.setColour (Colours::white.withAlpha (0.55f));
        g.fillEllipse (hole.expanded (0.9f).translated (0, 0.5f));
        g.setColour (Colour (0xff050505));
        g.fillEllipse (hole);
        g.setColour (Colours::white.withAlpha (0.12f));
        g.fillEllipse (hole.reduced (d * 0.3f).translated (0, d * 0.12f));
    }

    // notas grabadas en la barra
    const int pc = ((b.note % 12) + 12) % 12;
    const Colour ink (woodMode ? 0xff3d2410 : 0xff2b2415);
    auto engrave = [&] (const String& text, Rectangle<float> area, float height)
    {
        g.setFont (makeFont (height));
        g.setColour (Colours::white.withAlpha (0.38f));
        g.drawText (text, area.translated (0, 1.0f), Justification::centred, false);
        g.setColour (ink);
        g.drawText (text, area, Justification::centred, false);
    };

    if (! b.black)
    {
        String letter (kLetter[pc]);
        if (pc == 0)
            letter << (b.note / 12);                      // octava (convencion FL Studio: C5 = MIDI 60)
        engrave (letter, { r.getX(), r.getY() + r.getHeight() * 0.36f, r.getWidth(), 18.0f }, 15.0f);
        engrave (kSolfe[pc], { r.getX(), r.getY() + r.getHeight() * 0.36f + 17.0f, r.getWidth(), 12.0f }, 10.0f);
    }
    else
    {
        engrave (kLetter[pc], { r.getX(), r.getY() + r.getHeight() * 0.34f, r.getWidth(), 14.0f }, 10.5f);
    }

    return img;
}

void LiraEditor::rebuildBarImages()
{
    for (auto& b : bars)
        if (b.valid)
            b.image = renderBar (b);
}

void LiraEditor::paintBackground (Graphics& g) const
{
    const float W = (float) kW, H = (float) kH;

    // ---- caja negra de vinilo (bandeja del instrumento y panel de controles)
    drawVinyl (g, { 0, kHeaderH, W, kTrayBottom - kHeaderH }, 11);
    drawVinyl (g, { 0, kTrayBottom, W, kStripTop - kTrayBottom }, 23);

    g.setGradientFill (ColourGradient (Colours::transparentBlack, W * 0.5f, 235.0f,
                                       Colours::black.withAlpha (0.65f), 0.0f, kHeaderH, true));
    g.fillRect (0.0f, kHeaderH, W, kTrayBottom - kHeaderH);

    // costura de la caja + cierres cromados
    g.setColour (Colour (0xff050505));
    g.fillRect (0.0f, kTrayBottom - 2.0f, W, 4.0f);
    g.setColour (Colours::white.withAlpha (0.14f));
    g.fillRect (0.0f, kTrayBottom + 2.0f, W, 1.0f);
    drawLatch (g, { 10.0f, kTrayBottom - 12.0f, 36.0f, 26.0f });
    drawLatch (g, { W - 46.0f, kTrayBottom - 12.0f, 36.0f, 26.0f });

    // ---- rieles de las barras
    auto natIdx = [] (float x)      // indice (fraccionario) de la barra natural que esta en x
    {
        const float mid   = kInstX + (float) kLeftNaturals * kPitch + kGap * 0.5f;
        const float shift = x > mid ? kGap : 0.0f;
        return (x - kInstX - shift) / kPitch - 0.5f;
    };
    auto frontY = [natIdx] (float x, float f)
    {
        const float h = frontHeight (natIdx (x));
        return kFrontCY - h * 0.5f + f * h;
    };
    auto backY = [natIdx] (float x, float f)
    {
        const float h = backHeight (natIdx (x) - 0.5f);
        return kBackCY - h * 0.5f + f * h;
    };
    auto rail = [&g] (float x0, float x1, std::function<float (float)> y)
    {
        Path p;
        p.startNewSubPath (x0, y (x0));
        p.lineTo (x1, y (x1));
        g.setColour (Colours::black.withAlpha (0.55f));
        g.strokePath (p, PathStrokeType (9.0f));
        g.setColour (Colour (0xff2a2a2a));
        g.strokePath (p, PathStrokeType (6.0f));
        p.applyTransform (AffineTransform::translation (0.0f, -1.8f));
        g.setColour (Colour (0xff767676).withAlpha (0.75f));
        g.strokePath (p, PathStrokeType (1.1f));
    };

    const float rightX = kInstX + (float) kLeftNaturals * kPitch + kGap;     // inicio del grupo derecho
    for (float f : { 0.224f, 0.776f })
    {
        // fila trasera (sostenidos): A#..F#  |  A#..A#
        rail (kInstX - kBlackW * 0.5f - 8.0f, kInstX + 5.0f * kPitch + kBlackW * 0.5f + 8.0f,
              [=] (float x) { return backY (x, f); });
        rail (rightX + kPitch - kBlackW * 0.5f - 8.0f, kInstX + 14.0f * kPitch + kGap + kBlackW * 0.5f + 8.0f,
              [=] (float x) { return backY (x, f); });
        // fila delantera (naturales): B..G  |  A..B
        rail (kInstX - 10.0f, kInstX + (float) kLeftNaturals * kPitch + 10.0f,
              [=] (float x) { return frontY (x, f); });
        rail (rightX - 10.0f, kInstX + 15.0f * kPitch + kGap + 10.0f,
              [=] (float x) { return frontY (x, f); });
    }

    // ---- cabecera dorada
    {
        const Rectangle<float> hdr (0, 0, W, kHeaderH);
        ColourGradient gold (Colour (0xfff6e7ac), 0, 0, Colour (0xffb08a30), 0, kHeaderH, false);
        gold.addColour (0.40, Colour (0xffe2c466));
        gold.addColour (0.70, Colour (0xffcfa94a));
        g.setGradientFill (gold);
        g.fillRect (hdr);

        Random rnd (7);
        for (int i = 0; i < 420; ++i)
        {
            const float x = rnd.nextFloat() * W, y = rnd.nextFloat() * kHeaderH;
            g.setColour ((rnd.nextBool() ? Colours::white : Colours::black).withAlpha (0.03f + 0.07f * rnd.nextFloat()));
            g.drawLine (x, y, x + 20.0f + rnd.nextFloat() * 140.0f, y, 1.0f);
        }

        g.setColour (Colours::white.withAlpha (0.55f));
        g.fillRect (0.0f, 0.0f, W, 1.5f);
        g.setColour (Colour (0xff2c1f06));
        g.fillRect (0.0f, kHeaderH - 3.0f, W, 3.0f);
        g.setColour (Colour (0xfff3dc8c).withAlpha (0.8f));
        g.fillRect (0.0f, kHeaderH - 4.0f, W, 1.0f);

        // titulo: LIRA (blanco con contorno) + INGLESA (oscuro, grabado)
        const Font f = makeFont (50.0f, true, true);
        GlyphArrangement a1, a2;
        a1.addLineOfText (f, "LIRA", 24.0f, 54.0f);
        const float w1 = a1.getBoundingBox (0, -1, true).getWidth();
        a2.addLineOfText (f, "INGLESA", 24.0f + w1 + 12.0f, 54.0f);

        Path p1, p2;
        a1.createPath (p1);
        a2.createPath (p2);

        g.setColour (Colours::black.withAlpha (0.35f));
        g.fillPath (p1, AffineTransform::translation (2.0f, 3.0f));
        g.setColour (Colour (0xff120d03));
        g.strokePath (p1, PathStrokeType (5.0f, PathStrokeType::curved));
        g.setColour (Colours::white);
        g.fillPath (p1);

        g.setColour (Colours::white.withAlpha (0.55f));
        g.fillPath (p2, AffineTransform::translation (0.0f, 1.6f));
        g.setColour (Colour (0xff1c1405));
        g.fillPath (p2);

        // rango MIDI (a la derecha)
        const Rectangle<float> rg (W - 440.0f, 0.0f, 422.0f, 0.0f);
        g.setColour (Colour (0xff2c1f06));
        g.setFont (makeFont (12.0f, false));
        g.drawText ("Rango MIDI", rg.withY (14.0f).withHeight (16.0f), Justification::centredRight, false);
        g.setFont (makeFont (15.5f, true));
        g.drawText (String::fromUTF8 ("A#5 (70) \xE2\x80\x93 G6 (79)   \xC2\xB7   A6 (81) \xE2\x80\x93 B7 (95)"),
                    rg.withY (30.0f).withHeight (22.0f), Justification::centredRight, false);
        g.setFont (makeFont (10.5f, false, true));
        g.setColour (Colour (0xff4a3810));
        g.drawText (String::fromUTF8 ("Glockenspiel / Xylophone  \xC2\xB7  VST3"), rg.withY (50.0f).withHeight (14.0f),
                    Justification::centredRight, false);
    }

    // ---- etiquetas de los controles
    {
        g.setColour (Colour (0xffb9b9b9));
        g.setFont (makeFont (11.0f, true));
        g.drawText ("TIMBRE", Rectangle<float> (50.0f, 404.0f, 150.0f, 14.0f), Justification::centred, false);

        const struct { float cx; String text; } labels[] = {
            { 310.0f, String::fromUTF8 ("Din\xC3\xA1" "mica") }, { 460.0f, "Sustain" },
            { 610.0f, "Release" }, { 760.0f, "Volumen" } };
        g.setFont (makeFont (16.0f, true, true));
        for (auto& l : labels)
        {
            g.setColour (Colours::black.withAlpha (0.7f));
            g.drawText (l.text, Rectangle<float> (l.cx - 70.0f, 491.0f, 140.0f, 20.0f).translated (1.0f, 1.0f), Justification::centred, false);
            g.setColour (Colours::white);
            g.drawText (l.text, Rectangle<float> (l.cx - 70.0f, 491.0f, 140.0f, 20.0f), Justification::centred, false);
        }
    }

    // ---- franja inferior con el teclado de referencia
    {
        const Rectangle<float> strip (0, kStripTop, W, H - kStripTop);
        g.setGradientFill (ColourGradient (Colour (0xfff2eedf), 0, strip.getY(), Colour (0xffcfc7ad), 0, strip.getBottom(), false));
        g.fillRect (strip);
        g.setColour (Colour (0xff3a2a08));
        g.fillRect (0.0f, kStripTop, W, 2.0f);
        g.setColour (Colours::white.withAlpha (0.7f));
        g.fillRect (0.0f, kStripTop + 2.0f, W, 1.0f);

        for (int pass = 0; pass < 2; ++pass)
            for (const auto& k : keys)
            {
                if (! k.valid || k.black != (pass == 1))
                    continue;

                if (! k.black)
                {
                    g.setGradientFill (ColourGradient (Colours::white, 0, k.rect.getY(), Colour (0xffe4e0d2), 0, k.rect.getBottom(), false));
                    g.fillRect (k.rect);
                    g.setColour (Colour (0xff4a4a4a));
                    g.drawRect (k.rect, 1.0f);
                }
                else
                {
                    g.setGradientFill (ColourGradient (Colour (0xff3a3a3a), 0, k.rect.getY(), Colour (0xff050505), 0, k.rect.getBottom(), false));
                    g.fillRect (k.rect);
                    g.setColour (Colours::black);
                    g.drawRect (k.rect, 1.0f);
                }
            }

        g.setFont (makeFont (10.0f, true));
        g.setColour (Colour (0xff3a3a3a));
        for (int i = 0; i < lira::kNumNotes; ++i)
            if (keys[(size_t) i].valid && ! keys[(size_t) i].black && (lira::kFirstNote + i) % 12 == 0)
                g.drawText ("C" + String ((lira::kFirstNote + i) / 12),
                            keys[(size_t) i].rect.withTrimmedTop (kKeysH - 16.0f).translated (2.0f, 0.0f),
                            Justification::centredLeft, false);
    }
}

void LiraEditor::rebuildCaches()
{
    const float s = cacheScale;
    background = Image (Image::ARGB, roundToInt (kW * s), roundToInt (kH * s), true);
    {
        Graphics g (background);
        g.addTransform (AffineTransform::scale (s));
        paintBackground (g);
    }
    rebuildBarImages();
}

//==============================================================================
void LiraEditor::paint (Graphics& g)
{
    const auto toBase = AffineTransform::scale (1.0f / cacheScale);
    g.drawImageTransformed (background, toBase);

    for (int pass = 0; pass < 2; ++pass)           // primero la fila trasera (sostenidos)
        for (const auto& b : bars)
        {
            if (! b.valid || b.black != (pass == 0))
                continue;

            const float dy = b.glow * 1.2f;
            g.drawImageTransformed (b.image, toBase.translated (b.rect.getX() - kBarMargin,
                                                                b.rect.getY() - kBarMargin + dy));
            if (b.glow > 0.01f)
            {
                const auto r = b.rect.translated (0.0f, dy);
                g.setGradientFill (ColourGradient (Colour (0xffffefb0).withAlpha (b.glow * 0.50f), r.getX(), r.getY(),
                                                   Colour (0xffffc94d).withAlpha (b.glow * 0.22f), r.getX(), r.getBottom(), false));
                g.fillRoundedRectangle (r.reduced (0.5f), 3.5f);
            }
        }

    // teclas iluminadas en la franja inferior
    for (int pass = 0; pass < 2; ++pass)
        for (int i = 0; i < lira::kNumNotes; ++i)
        {
            const auto& k = keys[(size_t) i];
            const float glow = bars[(size_t) i].glow;
            if (! k.valid || k.black != (pass == 1) || glow <= 0.01f)
                continue;
            g.setColour (Colour (0xffffc94d).withAlpha (glow * 0.95f));
            g.fillRect (k.rect.reduced (1.0f));
        }
}

void LiraEditor::timerCallback()
{
    const float s = displayScale();
    if (std::abs (s - cacheScale) > 0.01f)
    {
        cacheScale = s;
        rebuildCaches();
        repaint();
        return;
    }

    const uint64_t strikes = lira.strikeMask.exchange (0);
    const uint64_t held    = lira.heldMask.load();
    bool dirty = false;

    for (int i = 0; i < lira::kNumNotes; ++i)
    {
        auto& b = bars[(size_t) i];
        const float before = b.glow;

        if ((strikes >> i) & 1ull)             b.glow = 1.0f;
        else if ((held >> i) & 1ull)           b.glow = jmax (b.glow * 0.94f, 0.55f);
        else if (b.glow > 0.0f)                b.glow = b.glow < 0.02f ? 0.0f : b.glow * 0.88f;

        dirty |= (b.glow != before);
    }

    if (dirty)
    {
        repaint (0, (int) kHeaderH, kW, (int) (kTrayBottom - kHeaderH));
        repaint (0, (int) kStripTop, kW, kH - (int) kStripTop);
    }
}

//==============================================================================
int LiraEditor::barAt (Point<float> p) const
{
    for (int pass = 0; pass < 2; ++pass)           // primero las de delante
        for (int i = 0; i < lira::kNumNotes; ++i)
            if (bars[(size_t) i].valid && bars[(size_t) i].black == (pass == 1) && bars[(size_t) i].rect.contains (p))
                return i;
    return -1;
}

void LiraEditor::playBar (int index, Point<float> position)
{
    stopMouseNote();
    const auto& b = bars[(size_t) index];
    const float rel = jlimit (0.0f, 1.0f, (position.y - b.rect.getY()) / b.rect.getHeight());
    const float vel = 0.45f + 0.55f * (1.0f - rel);        // mas arriba en la barra = mas fuerte
    lira.keyboardState.noteOn (1, b.note, vel);
    mouseNote = b.note;
    mouseBar  = index;
}

void LiraEditor::stopMouseNote()
{
    if (mouseNote >= 0)
        lira.keyboardState.noteOff (1, mouseNote, 0.0f);
    mouseNote = -1;
    mouseBar  = -1;
}

void LiraEditor::mouseDown (const MouseEvent& e)
{
    const int i = barAt (e.position);
    if (i >= 0)
        playBar (i, e.position);
}

void LiraEditor::mouseDrag (const MouseEvent& e)             // glissando arrastrando por las barras
{
    const int i = barAt (e.position);
    if (i >= 0 && i != mouseBar)
        playBar (i, e.position);
}

void LiraEditor::mouseUp (const MouseEvent&)
{
    stopMouseNote();
}
