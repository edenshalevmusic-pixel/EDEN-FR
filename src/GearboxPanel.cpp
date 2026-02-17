#include "GearboxPanel.h"

GearboxPanel::GearboxPanel()
{
    setWantsKeyboardFocus(true);

    // H-pattern gear positions (normalized 0-1 coordinates)
    // Layout:  1  3  5  |  7  9
    //          |  |  |  |  |  |
    //          2  4  6  |  8
    // Left block = distortion, Right block = FX
    gearPositions = {
        { 1, 0.12f, 0.25f, "1" },
        { 2, 0.12f, 0.75f, "2" },
        { 3, 0.30f, 0.25f, "3" },
        { 4, 0.30f, 0.75f, "4" },
        { 5, 0.48f, 0.25f, "5" },
        { 6, 0.48f, 0.75f, "6" },
        { 7, 0.70f, 0.25f, "7" },
        { 8, 0.70f, 0.75f, "8" },
        { 9, 0.88f, 0.25f, "9" }
    };
}

GearboxPanel::~GearboxPanel()
{
    stopTimer();
}

void GearboxPanel::show()
{
    visible = true;
    animationProgress = 0.0f;
    setVisible(true);
    grabKeyboardFocus();
    startTimerHz(60);
}

void GearboxPanel::hide()
{
    visible = false;
    startTimerHz(60);
}

void GearboxPanel::timerCallback()
{
    float target = visible ? 1.0f : 0.0f;
    float speed = 0.12f;

    animationProgress += (target - animationProgress) * speed;

    if (!visible && animationProgress < 0.01f)
    {
        animationProgress = 0.0f;
        setVisible(false);
        stopTimer();
    }
    else if (visible && animationProgress > 0.99f)
    {
        animationProgress = 1.0f;
        stopTimer();
    }

    repaint();
}

bool GearboxPanel::keyPressed(const juce::KeyPress& key)
{
    if (key == juce::KeyPress::escapeKey)
    {
        hide();
        return true;
    }
    // Number keys 1-9 to select gear directly
    int keyNum = key.getTextCharacter() - '0';
    if (keyNum >= 1 && keyNum <= 9)
    {
        currentGear = keyNum;
        if (onGearChanged) onGearChanged(currentGear);
        repaint();
        return true;
    }
    return false;
}

int GearboxPanel::getGearAtPosition(float mx, float my, juce::Rectangle<float> patternArea)
{
    float relX = (mx - patternArea.getX()) / patternArea.getWidth();
    float relY = (my - patternArea.getY()) / patternArea.getHeight();

    float bestDist = 0.15f; // Max click distance threshold
    int bestGear = -1;

    for (auto& gp : gearPositions)
    {
        float dx = relX - gp.x;
        float dy = relY - gp.y;
        float dist = std::sqrt(dx * dx + dy * dy);
        if (dist < bestDist)
        {
            bestDist = dist;
            bestGear = gp.gear;
        }
    }

    return bestGear;
}

void GearboxPanel::mouseDown(const juce::MouseEvent& e)
{
    auto bounds = getLocalBounds().toFloat();
    float panelWidth = bounds.getWidth() * 0.5f;
    float panelHeight = bounds.getHeight() * 0.7f;
    auto panelArea = juce::Rectangle<float>(
        bounds.getCentreX() - panelWidth / 2.0f,
        bounds.getCentreY() - panelHeight / 2.0f,
        panelWidth, panelHeight);

    // H-pattern area within the panel
    float patternPadding = panelWidth * 0.12f;
    auto patternArea = panelArea.reduced(patternPadding)
                                .withTrimmedTop(panelHeight * 0.25f)
                                .withTrimmedBottom(panelHeight * 0.15f);

    int clickedGear = getGearAtPosition(static_cast<float>(e.x), static_cast<float>(e.y), patternArea);

    if (clickedGear > 0)
    {
        currentGear = clickedGear;
        if (onGearChanged) onGearChanged(currentGear);
        repaint();
    }
    else if (!panelArea.contains(e.position))
    {
        // Clicked outside panel - close it
        hide();
    }
}

void GearboxPanel::mouseUp(const juce::MouseEvent&) {}

void GearboxPanel::mouseExit(const juce::MouseEvent&)
{
    hoveredGear = -1;
    repaint();
}

void GearboxPanel::resized() {}

void GearboxPanel::drawGearKnob(juce::Graphics& g, float x, float y, float size)
{
    // Gear knob sphere - black with red stitching line
    float r = size / 2.0f;

    // Shadow
    g.setColour(juce::Colours::black.withAlpha(0.5f));
    g.fillEllipse(x - r + 2.0f, y - r + 2.0f, size, size);

    // Main knob sphere
    juce::ColourGradient knobGrad(
        juce::Colour(60, 60, 60), x - r * 0.3f, y - r * 0.3f,
        juce::Colour(15, 15, 15), x + r * 0.5f, y + r * 0.5f, true);
    g.setGradientFill(knobGrad);
    g.fillEllipse(x - r, y - r, size, size);

    // Red stitching ring
    g.setColour(juce::Colour(180, 0, 0));
    g.drawEllipse(x - r * 0.7f, y - r * 0.7f, size * 0.7f, size * 0.7f, 1.5f);
}

void GearboxPanel::drawHPattern(juce::Graphics& g, juce::Rectangle<float> area)
{
    // Draw the H-pattern gate lines
    g.setColour(juce::Colour(120, 120, 125));
    float lineThickness = 2.5f;

    // Left block: 3 vertical slots (gears 1-6: distortion)
    float cols[] = { 0.12f, 0.30f, 0.48f, 0.70f, 0.88f };
    float topY = area.getY() + area.getHeight() * 0.15f;
    float bottomY = area.getY() + area.getHeight() * 0.85f;

    for (int col = 0; col < 5; ++col)
    {
        float x = area.getX() + area.getWidth() * cols[col];
        // Gear 9 slot is only top half
        if (col == 4)
            g.drawLine(x, topY, x, area.getY() + area.getHeight() * 0.50f, lineThickness);
        else
            g.drawLine(x, topY, x, bottomY, lineThickness);
    }

    // Horizontal connecting bar - left block (distortion gears 1-6)
    float midY = area.getY() + area.getHeight() * 0.5f;
    float leftX = area.getX() + area.getWidth() * 0.12f;
    float midBlockX = area.getX() + area.getWidth() * 0.48f;
    g.drawLine(leftX, midY, midBlockX, midY, lineThickness);

    // Horizontal connecting bar - right block (FX gears 7-9)
    float fxLeftX = area.getX() + area.getWidth() * 0.70f;
    float fxRightX = area.getX() + area.getWidth() * 0.88f;
    g.drawLine(fxLeftX, midY, fxRightX, midY, lineThickness);

    // Divider line between distortion and FX sections
    float divX = area.getX() + area.getWidth() * 0.59f;
    g.setColour(juce::Colour(80, 80, 85).withAlpha(0.6f));
    g.drawLine(divX, topY - 10.0f, divX, bottomY + 10.0f, 1.5f);

    // Section labels
    g.setFont(juce::Font(9.0f));
    g.setColour(juce::Colour(180, 180, 185).withAlpha(0.6f));
    g.drawText("DISTORTION", juce::Rectangle<float>(
        area.getX(), topY - 18.0f, area.getWidth() * 0.55f, 14.0f),
        juce::Justification::centred, false);
    g.drawText("FX", juce::Rectangle<float>(
        area.getX() + area.getWidth() * 0.60f, topY - 18.0f, area.getWidth() * 0.40f, 14.0f),
        juce::Justification::centred, false);

    // Draw gear numbers at positions
    g.setFont(juce::Font(13.0f, juce::Font::bold));

    for (auto& gp : gearPositions)
    {
        float gx = area.getX() + area.getWidth() * gp.x;
        float gy = area.getY() + area.getHeight() * gp.y;

        bool isActive = (gp.gear == currentGear);
        bool isFX = (gp.gear >= 7);

        // Gear number circle
        float circleR = 13.0f;
        if (isActive)
        {
            // Active gear - red glow
            g.setColour(juce::Colour(200, 0, 0).withAlpha(0.3f));
            g.fillEllipse(gx - circleR - 3.0f, gy - circleR - 3.0f,
                         (circleR + 3.0f) * 2.0f, (circleR + 3.0f) * 2.0f);
            g.setColour(juce::Colour(220, 30, 30));
        }
        else
        {
            g.setColour(isFX ? juce::Colour(80, 140, 200) : juce::Colour(160, 160, 165));
        }

        g.fillEllipse(gx - circleR, gy - circleR, circleR * 2.0f, circleR * 2.0f);

        // Number text
        g.setColour(isActive ? juce::Colours::white : juce::Colour(40, 40, 40));
        g.drawText(gp.label,
                   juce::Rectangle<float>(gx - circleR, gy - circleR, circleR * 2.0f, circleR * 2.0f),
                   juce::Justification::centred, false);
    }

    // Draw gear knob at current position
    auto& currentPos = gearPositions[static_cast<size_t>(currentGear - 1)];
    float knobX = area.getX() + area.getWidth() * currentPos.x;
    float knobY = area.getY() + area.getHeight() * currentPos.y;
    drawGearKnob(g, knobX, knobY, 28.0f);
}

void GearboxPanel::drawGearboxConsole(juce::Graphics& g, juce::Rectangle<float> area)
{
    // Console frame - dark chrome
    g.setColour(juce::Colour(35, 35, 38));
    g.fillRoundedRectangle(area, 12.0f);

    // Inner border - chrome trim
    g.setColour(juce::Colour(80, 80, 85));
    g.drawRoundedRectangle(area.reduced(2.0f), 10.0f, 2.0f);

    // Leather boot area (around gear stick)
    auto bootArea = area.reduced(20.0f).withTrimmedTop(area.getHeight() * 0.15f);
    juce::ColourGradient leatherGrad(
        juce::Colour(30, 28, 26), bootArea.getCentreX(), bootArea.getY(),
        juce::Colour(18, 16, 14), bootArea.getCentreX(), bootArea.getBottom(), false);
    g.setGradientFill(leatherGrad);
    g.fillRoundedRectangle(bootArea, 8.0f);

    // Red stitching on leather boot
    g.setColour(juce::Colour(160, 0, 0).withAlpha(0.7f));
    juce::Path stitchPath;
    auto stitchRect = bootArea.reduced(6.0f);
    stitchPath.addRoundedRectangle(stitchRect, 6.0f);
    float dashLengths[] = { 6.0f, 4.0f };
    juce::PathStrokeType strokeType(1.2f);
    strokeType.createDashedStroke(stitchPath, stitchPath, dashLengths, 2);
    g.strokePath(stitchPath, strokeType);

    // Title
    g.setColour(juce::Colours::white.withAlpha(0.9f));
    g.setFont(juce::Font(16.0f, juce::Font::bold));
    g.drawText("SELECT GEAR", area.removeFromTop(area.getHeight() * 0.18f),
               juce::Justification::centred, false);

    // Current gear name
    if (currentGear >= 1 && currentGear <= 9)
    {
        g.setColour(juce::Colour(220, 30, 30));
        g.setFont(juce::Font(13.0f, juce::Font::bold));
        g.drawText(juce::String("GEAR ") + juce::String(currentGear) + " - " + gearNames[currentGear - 1],
                   area.removeFromBottom(area.getHeight() * 0.12f),
                   juce::Justification::centred, false);
    }
}

void GearboxPanel::paint(juce::Graphics& g)
{
    if (animationProgress <= 0.0f) return;

    auto bounds = getLocalBounds().toFloat();

    // Dark overlay background
    g.setColour(juce::Colours::black.withAlpha(0.7f * animationProgress));
    g.fillRect(bounds);

    // Panel slides up from bottom
    float panelWidth = bounds.getWidth() * 0.5f;
    float panelHeight = bounds.getHeight() * 0.7f;
    float slideOffset = (1.0f - animationProgress) * panelHeight;

    auto panelArea = juce::Rectangle<float>(
        bounds.getCentreX() - panelWidth / 2.0f,
        bounds.getCentreY() - panelHeight / 2.0f + slideOffset,
        panelWidth, panelHeight);

    // Draw gearbox console
    drawGearboxConsole(g, panelArea);

    // H-pattern area
    float patternPadding = panelWidth * 0.12f;
    auto patternArea = panelArea.reduced(patternPadding)
                                .withTrimmedTop(panelHeight * 0.25f)
                                .withTrimmedBottom(panelHeight * 0.15f);
    drawHPattern(g, patternArea);

    // ESC hint
    g.setColour(juce::Colours::white.withAlpha(0.3f * animationProgress));
    g.setFont(juce::Font(10.0f));
    g.drawText("ESC to close | Keys 1-9 to select",
               bounds.removeFromBottom(30.0f), juce::Justification::centred, false);
}
