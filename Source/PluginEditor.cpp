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

    setSize (juce::roundToInt (PanelMetrics::canvasWidth  * PanelMetrics::defaultScale),
             juce::roundToInt (PanelMetrics::canvasHeight * PanelMetrics::defaultScale));
}

void Type55AudioProcessorEditor::resized()
{
    const auto scale = (float) getWidth() / (float) PanelMetrics::canvasWidth;

    faceplate.setBounds (0, 0, PanelMetrics::canvasWidth, PanelMetrics::canvasHeight);
    faceplate.setTransform (juce::AffineTransform::scale (scale));
}
