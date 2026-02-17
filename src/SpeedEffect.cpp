#include "SpeedEffect.h"

SpeedEffect::SpeedEffect()
{
    setInterceptsMouseClicks(false, false);
    startTimerHz(60);
}

SpeedEffect::~SpeedEffect()
{
    stopTimer();
}

void SpeedEffect::setDriveAmount(float drive)
{
    driveAmount = juce::jlimit(0.0f, 1.0f, drive);
}

void SpeedEffect::setEnabled(bool enabled)
{
    effectEnabled = enabled;
    if (!enabled) lines.clear();
}

void SpeedEffect::spawnLine()
{
    float w = static_cast<float>(getWidth());
    float h = static_cast<float>(getHeight());
    if (w <= 0.0f || h <= 0.0f) return;

    SpeedLine line;
    line.x = -(30.0f + rng.nextFloat() * 50.0f);
    line.y = rng.nextFloat() * h;
    line.length = 30.0f + rng.nextFloat() * 120.0f * driveAmount;
    line.speed = 3.0f + rng.nextFloat() * 12.0f * driveAmount;
    line.alpha = 0.1f + rng.nextFloat() * 0.4f * driveAmount;
    line.thickness = 0.5f + rng.nextFloat() * 2.0f * driveAmount;
    lines.push_back(line);
}

void SpeedEffect::timerCallback()
{
    if (!effectEnabled || driveAmount < 0.05f)
    {
        lines.clear();
        shakeOffsetX = 0.0f;
        shakeOffsetY = 0.0f;
        repaint();
        return;
    }

    // Spawn new lines based on drive amount
    int spawnCount = static_cast<int>(driveAmount * 4.0f);
    for (int i = 0; i < spawnCount; ++i)
    {
        if (rng.nextFloat() < driveAmount * 0.7f)
            spawnLine();
    }

    // Update existing lines
    for (auto it = lines.begin(); it != lines.end();)
    {
        it->x += it->speed;
        it->alpha *= 0.98f;

        float w = static_cast<float>(getWidth());
        if (it->x > w || it->alpha < 0.01f)
            it = lines.erase(it);
        else
            ++it;
    }

    // Car shake effect at high drive
    if (driveAmount > 0.5f)
    {
        float shakeIntensity = (driveAmount - 0.5f) * 3.0f;
        shakeOffsetX = (rng.nextFloat() - 0.5f) * shakeIntensity;
        shakeOffsetY = (rng.nextFloat() - 0.5f) * shakeIntensity * 0.5f;
    }
    else
    {
        shakeOffsetX = 0.0f;
        shakeOffsetY = 0.0f;
    }

    repaint();
}

void SpeedEffect::paint(juce::Graphics& g)
{
    if (!effectEnabled || driveAmount < 0.05f) return;

    // Speed lines
    for (auto& line : lines)
    {
        g.setColour(juce::Colours::white.withAlpha(line.alpha));
        g.drawLine(line.x, line.y, line.x + line.length, line.y, line.thickness);
    }

    // Ground speed streaks (lower portion)
    float h = static_cast<float>(getHeight());
    float groundY = h * 0.78f;

    for (auto& line : lines)
    {
        if (line.y > groundY)
        {
            // Road streak effect - darker, longer
            g.setColour(juce::Colour(100, 100, 100).withAlpha(line.alpha * 0.5f));
            g.drawLine(line.x, line.y, line.x + line.length * 1.5f, line.y, line.thickness * 0.8f);
        }
    }
}
