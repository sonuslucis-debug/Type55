#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "ui/PanelMetrics.h"
#include "ui/Palette.h"

Type55AudioProcessorEditor::Type55AudioProcessorEditor (Type55AudioProcessor& p)
    : AudioProcessorEditor (&p),
      processorRef (p),
      faceplate (p)
{
    addAndMakeVisible (faceplate);

    setResizable (true, true);

    if (auto* c = getConstrainer())
        c->setFixedAspectRatio ((double) PanelMetrics::canvasWidth
                                / (double) PanelMetrics::canvasHeight);

    setResizeLimits (juce::roundToInt (PanelMetrics::canvasWidth  * PanelMetrics::minScale),
                     juce::roundToInt (PanelMetrics::canvasHeight * PanelMetrics::minScale),
                     juce::roundToInt (PanelMetrics::canvasWidth  * PanelMetrics::maxScale),
                     juce::roundToInt (PanelMetrics::canvasHeight * PanelMetrics::maxScale));

    // Open as large as the display allows, within the locked scale range.
    auto scale = PanelMetrics::defaultScale;

    if (auto* display = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
    {
        const auto usable = display->userArea.toFloat();
        constexpr float margin = 40.0f;

        const auto fit = juce::jmin ((usable.getWidth() - margin) / (float) PanelMetrics::canvasWidth,
                                     (usable.getHeight() - margin) / (float) PanelMetrics::canvasHeight);

        scale = juce::jlimit (PanelMetrics::minScale, PanelMetrics::maxScale, fit);
    }

    setSize (juce::roundToInt (PanelMetrics::canvasWidth  * scale),
             juce::roundToInt (PanelMetrics::canvasHeight * scale));
}

void Type55AudioProcessorEditor::resized()
{
    const auto scale = (float) getWidth() / (float) PanelMetrics::canvasWidth;

    faceplate.setBounds (0, 0, PanelMetrics::canvasWidth, PanelMetrics::canvasHeight);
    faceplate.setTransform (juce::AffineTransform::scale (scale));
}
