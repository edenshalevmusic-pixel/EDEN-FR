#include "PluginEditor.h"

EdenFREditor::EdenFREditor(EdenFRProcessor& p)
    : AudioProcessorEditor(&p), processorRef(p)
{
    setSize(750, 420);
    setResizable(false, false);

    // Load embedded car body image (wheels removed/inpainted)
    carBodyImage = juce::ImageCache::getFromMemory(carImageData, carImageDataSize);

    // Load wheel images into the photo wheel knobs
    driveWheel.setWheelImage(wheelFrontData, wheelFrontDataSize);
    mixWheel.setWheelImage(wheelRearData, wheelRearDataSize);

    // Drive wheel (front/left wheel)
    addAndMakeVisible(driveWheel);
    driveWheel.setAttachment(processorRef.getAPVTS(), "drive");

    // Mix wheel (rear/right wheel)
    addAndMakeVisible(mixWheel);
    mixWheel.setAttachment(processorRef.getAPVTS(), "mix");

    // Speed effect layer (behind car, above background)
    addAndMakeVisible(speedEffect);

    // Backfire effect layer (on top of car, behind UI)
    addAndMakeVisible(backfireEffect);

    // Gearbox panel (overlay, initially hidden)
    addChildComponent(gearboxPanel);

    // Hidden gear slider for APVTS
    hiddenGearSlider.setRange(1, 6, 1);
    addChildComponent(hiddenGearSlider);
    gearAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processorRef.getAPVTS(), "gear", hiddenGearSlider);

    gearboxPanel.setCurrentGear(static_cast<int>(hiddenGearSlider.getValue()));
    gearboxPanel.setGearChangedCallback([this](int gear)
    {
        hiddenGearSlider.setValue(gear, juce::sendNotificationSync);
    });

    // Intro animation (topmost layer)
    addAndMakeVisible(introAnimation);
    introAnimation.setOnFinished([this]()
    {
        introAnimation.setVisible(false);
    });
    introAnimation.start();

    // Update timer for visual sync
    startTimerHz(30);
}

EdenFREditor::~EdenFREditor()
{
    stopTimer();
}

void EdenFREditor::timerCallback()
{
    // Sync drive value for visual effects
    currentDrive = processorRef.getAPVTS().getRawParameterValue("drive")->load();
    smoothedDrive += (currentDrive - smoothedDrive) * 0.15f;

    speedEffect.setDriveAmount(smoothedDrive);
    backfireEffect.setDriveAmount(smoothedDrive);

    // Update gear display
    int gear = static_cast<int>(processorRef.getAPVTS().getRawParameterValue("gear")->load());
    gearboxPanel.setCurrentGear(gear);

    repaint();
}

void EdenFREditor::mouseDown(const juce::MouseEvent& e)
{
    // Check if click is on the windshield area
    if (windowClickZone.contains(e.position) && !gearboxPanel.isShowing())
    {
        gearboxPanel.show();
    }
}

void EdenFREditor::resized()
{
    auto bounds = getLocalBounds();

    // Full-size layers
    speedEffect.setBounds(bounds);
    backfireEffect.setBounds(bounds);
    gearboxPanel.setBounds(bounds);
    introAnimation.setBounds(bounds);

    // Car body image area (must match drawCar calculations)
    float carW = bounds.getWidth() * 0.88f;
    float imgAspect = carBodyImage.isValid()
        ? static_cast<float>(carBodyImage.getHeight()) / carBodyImage.getWidth()
        : 0.38f;  // fallback aspect ratio for 680x259
    float carH = carW * imgAspect;
    float carX = (bounds.getWidth() - carW) / 2.0f;
    float carY = (bounds.getHeight() - carH) * 0.42f;

    // Photo wheel positions - placed exactly over where wheels were in the photo
    // Front wheel
    float fwCenterX = carX + carW * frontWheelRelX;
    float fwCenterY = carY + carH * frontWheelRelY;
    float fwRadius = carW * frontWheelRelR;
    float fwSize = fwRadius * 2.0f;
    driveWheel.setBounds(static_cast<int>(fwCenterX - fwRadius),
                         static_cast<int>(fwCenterY - fwRadius),
                         static_cast<int>(fwSize),
                         static_cast<int>(fwSize + 22.0f));  // extra for label

    // Rear wheel
    float rwCenterX = carX + carW * rearWheelRelX;
    float rwCenterY = carY + carH * rearWheelRelY;
    float rwRadius = carW * rearWheelRelR;
    float rwSize = rwRadius * 2.0f;
    mixWheel.setBounds(static_cast<int>(rwCenterX - rwRadius),
                       static_cast<int>(rwCenterY - rwRadius),
                       static_cast<int>(rwSize),
                       static_cast<int>(rwSize + 22.0f));

    // Windshield click zone (on the car's windows in the photo)
    windowClickZone = juce::Rectangle<float>(
        carX + carW * 0.30f, carY + carH * 0.02f,
        carW * 0.42f, carH * 0.30f);

    // Backfire exhaust position (rear bumper bottom-right, near actual exhaust pipe)
    backfireEffect.setExhaustPosition(carX + carW * 0.99f, carY + carH * 0.88f);
}

//=============================================================================
// CAR DRAWING - Embedded photo of SEAT Leon FR 2015
//=============================================================================

void EdenFREditor::drawWindshieldClickArea(juce::Graphics& g, juce::Rectangle<float>)
{
    // Subtle hover hint on window area
    bool isHovered = windowClickZone.contains(
        getMouseXYRelative().toFloat());

    if (isHovered && !gearboxPanel.isShowing())
    {
        g.setColour(juce::Colours::white.withAlpha(0.08f));
        g.fillRoundedRectangle(windowClickZone, 4.0f);

        g.setColour(juce::Colours::white.withAlpha(0.3f));
        g.setFont(juce::Font(11.0f));
        g.drawText("CLICK FOR GEARBOX",
                   windowClickZone.withTrimmedTop(windowClickZone.getHeight() * 0.6f),
                   juce::Justification::centred, false);
    }
}

void EdenFREditor::drawStatusBar(juce::Graphics& g, juce::Rectangle<float> area)
{
    // Bottom status bar
    g.setColour(juce::Colour(15, 15, 18).withAlpha(0.8f));
    g.fillRect(area);

    // Plugin name
    g.setColour(juce::Colour(200, 0, 0).withAlpha(0.9f));
    g.setFont(juce::Font(14.0f, juce::Font::bold));
    g.drawText("EDEN FR", area.withTrimmedRight(area.getWidth() * 0.6f),
               juce::Justification::left, false);

    // Current gear display
    int gear = static_cast<int>(processorRef.getAPVTS().getRawParameterValue("gear")->load());
    const juce::String gearNames[] = { "SOFT CLIP", "HARD CLIP", "TUBE", "FUZZ", "BITCRUSH", "RECTIFIER", "FLANGER", "PHASER", "REVERB" };
    juce::String gearText = "GEAR " + juce::String(gear);
    if (gear >= 1 && gear <= 9)
        gearText += " - " + gearNames[gear - 1];

    g.setColour(juce::Colours::white.withAlpha(0.6f));
    g.setFont(juce::Font(11.0f));
    g.drawText(gearText, area, juce::Justification::centred, false);

    // SEAT Leon FR identifier
    g.setColour(juce::Colours::white.withAlpha(0.3f));
    g.setFont(juce::Font(10.0f));
    g.drawText("SEAT LEON FR 2015", area.withTrimmedLeft(area.getWidth() * 0.6f),
               juce::Justification::right, false);
}

void EdenFREditor::drawCar(juce::Graphics& g, juce::Rectangle<float> area)
{
    if (!carBodyImage.isValid())
        return;

    // Car body image area - sized and positioned to fit nicely
    float carW = area.getWidth() * 0.88f;
    float imgAspect = static_cast<float>(carBodyImage.getHeight()) / carBodyImage.getWidth();
    float carH = carW * imgAspect;
    float carX = area.getX() + (area.getWidth() - carW) / 2.0f;
    float carY = area.getY() + (area.getHeight() - carH) * 0.42f;

    // Apply shake from speed effect
    float shakeX = 0.0f, shakeY = 0.0f;
    if (smoothedDrive > 0.5f)
    {
        float intensity = (smoothedDrive - 0.5f) * 2.0f;
        juce::Random r;
        shakeX = (r.nextFloat() - 0.5f) * intensity * 1.5f;
        shakeY = (r.nextFloat() - 0.5f) * intensity * 0.8f;
    }

    // Draw the car body photo (wheels are separate rotating components)
    g.drawImage(carBodyImage,
                carX + shakeX, carY + shakeY, carW, carH,
                0, 0, carBodyImage.getWidth(), carBodyImage.getHeight());
}

//=============================================================================
// MAIN PAINT
//=============================================================================

void EdenFREditor::paint(juce::Graphics& g)
{
    // Background - dark gradient
    juce::ColourGradient bgGrad(
        juce::Colour(18, 18, 22), 0.0f, 0.0f,
        juce::Colour(8, 8, 12), 0.0f, static_cast<float>(getHeight()), false);
    g.setGradientFill(bgGrad);
    g.fillRect(getLocalBounds());

    // Subtle ground reflection area
    float groundY = getHeight() * 0.82f;
    g.setColour(juce::Colour(20, 20, 24));
    g.fillRect(juce::Rectangle<float>(0.0f, groundY,
                                       static_cast<float>(getWidth()),
                                       static_cast<float>(getHeight()) - groundY));

    // Ground line
    g.setColour(juce::Colour(40, 40, 45).withAlpha(0.5f));
    g.drawLine(0.0f, groundY, static_cast<float>(getWidth()), groundY, 1.0f);

    // Draw the car body (without wheels)
    drawCar(g, getLocalBounds().toFloat());

    // Windshield click hint
    drawWindshieldClickArea(g, getLocalBounds().toFloat());

    // Status bar at bottom
    float statusH = 28.0f;
    drawStatusBar(g, juce::Rectangle<float>(
        10.0f, static_cast<float>(getHeight()) - statusH - 5.0f,
        static_cast<float>(getWidth()) - 20.0f, statusH));

    // Top title
    g.setColour(juce::Colour(200, 0, 0).withAlpha(0.15f));
    g.setFont(juce::Font(42.0f, juce::Font::bold));
    g.drawText("EDEN FR",
               juce::Rectangle<float>(0.0f, 5.0f, static_cast<float>(getWidth()), 45.0f),
               juce::Justification::centred, false);
}
