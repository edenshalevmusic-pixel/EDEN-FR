#include "BackfireEffect.h"

BackfireEffect::BackfireEffect()
{
    setInterceptsMouseClicks(false, false);
    startTimerHz(60);
}

BackfireEffect::~BackfireEffect()
{
    stopTimer();
}

void BackfireEffect::setExhaustPosition(float x, float y)
{
    exhaustX = x;
    exhaustY = y;
}

void BackfireEffect::setDriveAmount(float drive)
{
    driveAmount = juce::jlimit(0.0f, 1.0f, drive);
}

void BackfireEffect::triggerBackfire()
{
    isFiring = true;
    fireFramesLeft = 8 + rng.nextInt(12); // 8-20 frames burst
}

void BackfireEffect::spawnFlameParticle()
{
    FlameParticle p;
    p.x = exhaustX + rng.nextFloat() * 6.0f - 3.0f;
    p.y = exhaustY + rng.nextFloat() * 4.0f - 2.0f;

    // Flames shoot backwards (right, since car faces left in profile)
    p.vx = (2.0f + rng.nextFloat() * 6.0f);
    p.vy = (rng.nextFloat() - 0.5f) * 3.0f;

    p.size = 4.0f + rng.nextFloat() * 12.0f;
    p.life = 1.0f;
    p.decay = 0.04f + rng.nextFloat() * 0.06f;

    // Flame colors: bright yellow core -> orange -> red -> dark
    float colorRand = rng.nextFloat();
    if (colorRand < 0.3f)
        p.colour = juce::Colour(255, 220, 50);   // Bright yellow
    else if (colorRand < 0.6f)
        p.colour = juce::Colour(255, 140, 20);   // Orange
    else if (colorRand < 0.85f)
        p.colour = juce::Colour(255, 60, 10);    // Red-orange
    else
        p.colour = juce::Colour(200, 30, 5);     // Dark red

    particles.push_back(p);
}

void BackfireEffect::timerCallback()
{
    // Determine if we should trigger a backfire
    float frameTime = 1.0f / 60.0f;
    timeSinceLastFire += frameTime;

    // Backfire frequency based on drive amount
    // Higher drive = more frequent backfires
    float baseInterval = 8.0f - driveAmount * 6.0f; // 8s at 0 drive, 2s at max
    float randomVariation = rng.nextFloat() * 3.0f;
    nextFireInterval = juce::jmax(1.0f, baseInterval + randomVariation);

    if (driveAmount > 0.15f && timeSinceLastFire > nextFireInterval && !isFiring)
    {
        if (rng.nextFloat() < driveAmount * 0.3f) // Probability increases with drive
        {
            triggerBackfire();
            timeSinceLastFire = 0.0f;
        }
    }

    // Spawn particles during backfire
    if (isFiring && fireFramesLeft > 0)
    {
        int particleCount = 2 + static_cast<int>(driveAmount * 4.0f);
        for (int i = 0; i < particleCount; ++i)
            spawnFlameParticle();
        fireFramesLeft--;
        if (fireFramesLeft <= 0)
            isFiring = false;
    }

    // Update particles
    for (auto it = particles.begin(); it != particles.end();)
    {
        it->x += it->vx;
        it->y += it->vy;
        it->vy += 0.05f; // Slight upward drift (negative = up)
        it->vy -= 0.1f;
        it->life -= it->decay;
        it->size *= 0.97f;

        if (it->life <= 0.0f || it->size < 0.5f)
            it = particles.erase(it);
        else
            ++it;
    }

    if (!particles.empty() || isFiring)
        repaint();
}

void BackfireEffect::paint(juce::Graphics& g)
{
    for (auto& p : particles)
    {
        float alpha = p.life * 0.9f;

        // Outer glow
        g.setColour(p.colour.withAlpha(alpha * 0.3f));
        float glowSize = p.size * 2.0f;
        g.fillEllipse(p.x - glowSize / 2.0f, p.y - glowSize / 2.0f, glowSize, glowSize);

        // Core flame
        g.setColour(p.colour.withAlpha(alpha));
        g.fillEllipse(p.x - p.size / 2.0f, p.y - p.size / 2.0f, p.size, p.size);

        // Bright center (for larger particles)
        if (p.size > 6.0f && p.life > 0.5f)
        {
            g.setColour(juce::Colour(255, 255, 200).withAlpha(alpha * 0.6f));
            float coreSize = p.size * 0.4f;
            g.fillEllipse(p.x - coreSize / 2.0f, p.y - coreSize / 2.0f, coreSize, coreSize);
        }
    }
}
