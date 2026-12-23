#pragma once

#include "PluginProcessor.h"
#include "ui/Pedals.h"
#include "ui/Table.h"

class DreamWashEditor : public juce::AudioProcessorEditor
{
public:
    explicit DreamWashEditor (DreamWashProcessor&);
    ~DreamWashEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

    static constexpr int baseWidth = 1240, baseHeight = 590;

private:
    DreamWashProcessor& processor;
    ui::Fonts fonts;                 // must outlive every component below
    juce::Component content;         // fixed-size canvas, scaled to the window

    ui::Table table         { fonts };
    ui::NattPedal natt;
    ui::EkkoPedal ekko;
    ui::NordlysPedal nordlys;
    ui::TvillingPedal tvilling;
    ui::WoodBlock washBlock, rhythmBlock, shimmerBlock;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DreamWashEditor)
};
