#include "PluginEditor.h"

DreamWashEditor::DreamWashEditor (DreamWashProcessor& p)
    : AudioProcessorEditor (p),
      processor (p),
      natt     (p.apvts, fonts),
      ekko     (p.apvts, fonts),
      nordlys  (p.apvts, fonts),
      tvilling (p.apvts, fonts),
      washBlock    (fonts, "the wash",    [&p] { p.applyPreset (0); }),
      rhythmBlock  (fonts, "just rhythm", [&p] { p.applyPreset (1); }),
      shimmerBlock (fonts, "yes, shimmer", [&p] { p.applyPreset (2); })
{
    content.setBounds (0, 0, baseWidth, baseHeight);
    addAndMakeVisible (content);

    content.addAndMakeVisible (table);
    table.setBounds (content.getLocalBounds());

    natt.setBounds     (42,  122, ui::NattPedal::width,     ui::NattPedal::height);
    ekko.setBounds     (376, 102, ui::EkkoPedal::width,     ui::EkkoPedal::height);
    nordlys.setBounds  (625,  88, ui::NordlysPedal::width,  ui::NordlysPedal::height);
    tvilling.setBounds (959,  98, ui::TvillingPedal::width, ui::TvillingPedal::height);

    ui::Pedal* pedals[] = { &natt, &ekko, &nordlys, &tvilling };
    juce::Array<juce::Rectangle<int>> bounds;

    for (auto* pedal : pedals)
    {
        content.addAndMakeVisible (pedal);
        pedal->setPopupParent (&content);
        bounds.add (pedal->getBounds());
    }

    table.setPedals (bounds);

    juce::Component* blocks[] = { &washBlock, &rhythmBlock, &shimmerBlock };
    const float tilt[] = { -0.07f, 0.04f, -0.03f };

    for (int i = 0; i < 3; ++i)
    {
        content.addAndMakeVisible (blocks[i]);
        const juce::Rectangle<int> r (390 + i * 158, 514, 140, 52);
        blocks[i]->setBounds (r);
        blocks[i]->setTransform (juce::AffineTransform::rotation (tilt[i], (float) r.getCentreX(), (float) r.getCentreY()));
    }

    const int startWidth = p.editorWidth;      // resized() overwrites it
    setResizable (true, true);
    setResizeLimits (800, 800 * baseHeight / baseWidth, 2480, 2 * baseHeight);
    getConstrainer()->setFixedAspectRatio ((double) baseWidth / (double) baseHeight);
    setSize (startWidth, juce::roundToInt ((double) startWidth * baseHeight / baseWidth));
}

void DreamWashEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff4a2d18));
}

void DreamWashEditor::resized()
{
    content.setTransform (juce::AffineTransform::scale ((float) getWidth()  / (float) baseWidth,
                                                        (float) getHeight() / (float) baseHeight));
    processor.editorWidth = getWidth();
}
