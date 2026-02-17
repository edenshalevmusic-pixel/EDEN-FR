#include "IntroAnimation.h"

IntroAnimation::IntroAnimation()
{
    setInterceptsMouseClicks(true, false);
}

IntroAnimation::~IntroAnimation()
{
    stopTimer();
}

void IntroAnimation::start()
{
    started = true;
    finished = false;
    totalProgress = 0.0f;
    phaseProgress = 0.0f;
    currentPhase = Phase::FadeIn;
    blackAlpha = 1.0f;
    textGlow = 0.0f;
    setVisible(true);
    startTimerHz(60);
}

void IntroAnimation::timerCallback()
{
    if (!started || finished) return;

    float speed = 1.0f / 120.0f; // ~2 seconds total at 60fps
    totalProgress += speed;

    if (totalProgress >= 1.0f)
    {
        totalProgress = 1.0f;
        finished = true;
        setVisible(false);
        stopTimer();
        if (onFinished) onFinished();
        return;
    }

    // Phase transitions
    if (totalProgress < 0.2f)
    {
        currentPhase = Phase::FadeIn;
        phaseProgress = totalProgress / 0.2f;
        blackAlpha = 1.0f - phaseProgress;
    }
    else if (totalProgress < 0.7f)
    {
        currentPhase = Phase::RotateToSide;
        phaseProgress = (totalProgress - 0.2f) / 0.5f;
    }
    else if (totalProgress < 0.85f)
    {
        currentPhase = Phase::SettleIn;
        phaseProgress = (totalProgress - 0.7f) / 0.15f;
    }
    else
    {
        currentPhase = Phase::FadeOut;
        phaseProgress = (totalProgress - 0.85f) / 0.15f;
        blackAlpha = phaseProgress;
    }

    textGlow = std::sin(totalProgress * juce::MathConstants<float>::pi * 4.0f) * 0.3f + 0.7f;

    repaint();
}

void IntroAnimation::drawCarBody(juce::Graphics& g, float x, float y, float w, float h,
                                  float perspective)
{
    // perspective: 0 = front view, 0.5 = 3/4, 1 = full side view
    // This creates a morphing car shape

    juce::Path carPath;
    float bodyBottom = y + h * 0.75f;
    float bodyTop = y + h * 0.25f;
    float roofTop = y + h * 0.05f;

    // Width narrows for front view, full for side
    float visibleWidth = w * (0.3f + perspective * 0.7f);
    float startX = x + (w - visibleWidth) / 2.0f;

    // Car body outline
    carPath.startNewSubPath(startX, bodyBottom);

    // Front bumper
    carPath.lineTo(startX, bodyTop + h * 0.15f);
    carPath.quadraticTo(startX + visibleWidth * 0.02f, bodyTop,
                        startX + visibleWidth * 0.08f, bodyTop);

    // Hood
    carPath.lineTo(startX + visibleWidth * 0.25f, bodyTop);

    // Windshield
    carPath.lineTo(startX + visibleWidth * 0.32f, roofTop + h * 0.08f);

    // Roof
    carPath.quadraticTo(startX + visibleWidth * 0.5f, roofTop,
                        startX + visibleWidth * 0.7f, roofTop + h * 0.05f);

    // Rear window
    carPath.lineTo(startX + visibleWidth * 0.82f, bodyTop + h * 0.05f);

    // Trunk / rear
    carPath.lineTo(startX + visibleWidth * 0.88f, bodyTop + h * 0.1f);
    carPath.lineTo(startX + visibleWidth, bodyTop + h * 0.12f);

    // Rear bumper
    carPath.lineTo(startX + visibleWidth, bodyBottom);

    // Underside
    carPath.closeSubPath();

    // Fill body - black with subtle gradient
    juce::ColourGradient bodyGrad(
        juce::Colour(35, 35, 38), startX, roofTop,
        juce::Colour(15, 15, 18), startX, bodyBottom, false);
    g.setGradientFill(bodyGrad);
    g.fillPath(carPath);

    // Body outline
    g.setColour(juce::Colour(60, 60, 65));
    g.strokePath(carPath, juce::PathStrokeType(1.5f));

    // Window glass
    if (perspective > 0.2f)
    {
        juce::Path windowPath;
        float winAlpha = juce::jmin(1.0f, perspective * 1.5f);

        windowPath.startNewSubPath(startX + visibleWidth * 0.27f, bodyTop + h * 0.02f);
        windowPath.lineTo(startX + visibleWidth * 0.33f, roofTop + h * 0.1f);
        windowPath.quadraticTo(startX + visibleWidth * 0.5f, roofTop + h * 0.02f,
                               startX + visibleWidth * 0.69f, roofTop + h * 0.07f);
        windowPath.lineTo(startX + visibleWidth * 0.78f, bodyTop + h * 0.07f);
        windowPath.closeSubPath();

        g.setColour(juce::Colour(30, 35, 50).withAlpha(winAlpha * 0.8f));
        g.fillPath(windowPath);

        // Window frame
        g.setColour(juce::Colour(80, 80, 85).withAlpha(winAlpha));
        g.strokePath(windowPath, juce::PathStrokeType(1.0f));
    }

    // Headlights / taillights
    float lightSize = h * 0.06f;
    // Front headlight
    g.setColour(juce::Colour(220, 230, 255).withAlpha(0.7f + perspective * 0.3f));
    g.fillEllipse(startX + visibleWidth * 0.04f, bodyTop + h * 0.05f, lightSize * 1.5f, lightSize);

    // Rear taillight
    g.setColour(juce::Colour(200, 0, 0).withAlpha(0.8f));
    g.fillRoundedRectangle(startX + visibleWidth * 0.9f, bodyTop + h * 0.08f,
                           lightSize * 1.2f, lightSize * 0.7f, 2.0f);

    // FR badge
    if (perspective > 0.4f)
    {
        g.setColour(juce::Colour(200, 0, 0).withAlpha(perspective));
        g.setFont(juce::Font(h * 0.06f, juce::Font::bold));
        g.drawText("FR", juce::Rectangle<float>(
            startX + visibleWidth * 0.85f, bodyTop + h * 0.2f,
            visibleWidth * 0.1f, h * 0.08f),
            juce::Justification::centred, false);
    }

    // Wheels
    float wheelR = h * 0.14f;
    float wheelY = bodyBottom - wheelR * 0.3f;

    // Front wheel
    float frontWheelX = startX + visibleWidth * 0.18f;
    g.setColour(juce::Colour(25, 25, 25));
    g.fillEllipse(frontWheelX - wheelR, wheelY - wheelR, wheelR * 2.0f, wheelR * 2.0f);
    g.setColour(juce::Colour(70, 70, 75));
    g.fillEllipse(frontWheelX - wheelR * 0.7f, wheelY - wheelR * 0.7f,
                  wheelR * 1.4f, wheelR * 1.4f);
    g.setColour(juce::Colour(50, 50, 55));
    g.fillEllipse(frontWheelX - wheelR * 0.25f, wheelY - wheelR * 0.25f,
                  wheelR * 0.5f, wheelR * 0.5f);

    // Rear wheel
    float rearWheelX = startX + visibleWidth * 0.78f;
    g.setColour(juce::Colour(25, 25, 25));
    g.fillEllipse(rearWheelX - wheelR, wheelY - wheelR, wheelR * 2.0f, wheelR * 2.0f);
    g.setColour(juce::Colour(70, 70, 75));
    g.fillEllipse(rearWheelX - wheelR * 0.7f, wheelY - wheelR * 0.7f,
                  wheelR * 1.4f, wheelR * 1.4f);
    g.setColour(juce::Colour(50, 50, 55));
    g.fillEllipse(rearWheelX - wheelR * 0.25f, wheelY - wheelR * 0.25f,
                  wheelR * 0.5f, wheelR * 0.5f);
}

void IntroAnimation::paint(juce::Graphics& g)
{
    if (!started || finished) return;

    auto bounds = getLocalBounds().toFloat();

    // Background
    g.setColour(juce::Colour(10, 10, 12));
    g.fillRect(bounds);

    float carW = bounds.getWidth() * 0.7f;
    float carH = bounds.getHeight() * 0.5f;
    float carX = bounds.getCentreX() - carW / 2.0f;
    float carY = bounds.getCentreY() - carH / 2.0f;

    // Calculate perspective based on animation phase
    float perspective = 0.0f;

    switch (currentPhase)
    {
        case Phase::FadeIn:
            perspective = 0.0f; // Front view
            break;
        case Phase::RotateToSide:
            // Smooth ease-in-out rotation from front to side
            perspective = 0.5f - 0.5f * std::cos(phaseProgress * juce::MathConstants<float>::pi);
            break;
        case Phase::SettleIn:
            perspective = 1.0f; // Side view with slight bounce
            {
                float bounce = std::sin(phaseProgress * juce::MathConstants<float>::pi * 2.0f)
                    * 0.02f * (1.0f - phaseProgress);
                perspective += bounce;
            }
            break;
        case Phase::FadeOut:
            perspective = 1.0f;
            break;
        default:
            break;
    }

    drawCarBody(g, carX, carY, carW, carH, perspective);

    // EDEN FR title text
    float titleAlpha = 1.0f;
    if (currentPhase == Phase::FadeIn) titleAlpha = phaseProgress;
    if (currentPhase == Phase::FadeOut) titleAlpha = 1.0f - phaseProgress;

    g.setColour(juce::Colour(200, 0, 0).withAlpha(titleAlpha * textGlow));
    g.setFont(juce::Font(32.0f, juce::Font::bold));
    g.drawText("EDEN FR", bounds.removeFromBottom(bounds.getHeight() * 0.25f),
               juce::Justification::centred, false);

    // Subtitle
    g.setColour(juce::Colours::white.withAlpha(titleAlpha * 0.5f));
    g.setFont(juce::Font(12.0f));
    g.drawText("DISTORTION MACHINE",
               juce::Rectangle<float>(0.0f, bounds.getBottom() - 20.0f,
                                       static_cast<float>(getWidth()), 20.0f),
               juce::Justification::centred, false);

    // Black overlay for fade in/out
    if (blackAlpha > 0.01f)
    {
        g.setColour(juce::Colours::black.withAlpha(blackAlpha));
        g.fillRect(getLocalBounds());
    }
}
