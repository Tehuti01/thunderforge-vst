#pragma once

#include <JuceHeader.h>
#include <lh_thunderforge/lh_thunderforge.h>
#include "PluginProcessor.h"

class FileScannerThread : public juce::Thread
{
public:
    FileScannerThread(juce::Component::SafePointer<juce::Component> sp,
                      std::function<void(std::vector<juce::File>, std::vector<juce::File>)> callback)
        : juce::Thread("FileScannerThread"),
          editorPointer(sp),
          onFilesScanned(std::move(callback))
    {
    }

    ~FileScannerThread() override
    {
        stopThread(1000);
    }

    void run() override
    {
        std::vector<juce::File> namFiles;
        std::vector<juce::File> irFiles;

        auto docsDir = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory);

        auto namDir = docsDir.getChildFile("NAM Profiles");
        if (namDir.isDirectory())
        {
            juce::DirectoryIterator iter(namDir, true, "*.nam");
            while (iter.next())
            {
                if (threadShouldExit()) return;
                namFiles.push_back(iter.getFile());
            }
        }

        auto irDir = docsDir.getChildFile("Impulse Responses");
        if (irDir.isDirectory())
        {
            juce::DirectoryIterator iter(irDir, true, "*.wav");
            while (iter.next())
            {
                if (threadShouldExit()) return;
                irFiles.push_back(iter.getFile());
            }
        }

        if (threadShouldExit()) return;

        juce::MessageManager::callAsync([sp = editorPointer,
                                         cb = onFilesScanned,
                                         namCopy = namFiles,
                                         irCopy = irFiles]() mutable
        {
            if (sp != nullptr)
            {
                cb(std::move(namCopy), std::move(irCopy));
            }
        });
    }

private:
    juce::Component::SafePointer<juce::Component> editorPointer;
    std::function<void(std::vector<juce::File>, std::vector<juce::File>)> onFilesScanned;
};

class ThunderforgeAudioProcessorEditor : public juce::AudioProcessorEditor, public juce::Timer
{
public:
    ThunderforgeAudioProcessorEditor (ThunderforgeAudioProcessor&);
    ~ThunderforgeAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

private:
    ThunderforgeAudioProcessor& audioProcessor;

    thunderforge::ThunderforgeLookAndFeel lookAndFeel;

    thunderforge::KnobComponent gateKnob    { "GATE" };
    thunderforge::KnobComponent compKnob    { "COMP" };
    thunderforge::KnobComponent gainKnob    { "GAIN" };
    thunderforge::KnobComponent bassKnob    { "BASS" };
    thunderforge::KnobComponent midKnob     { "MID" };
    thunderforge::KnobComponent trebleKnob  { "TREBLE" };
    thunderforge::KnobComponent delayKnob   { "DELAY" };
    thunderforge::KnobComponent reverbKnob { "Reverb" };
    thunderforge::KnobComponent masterKnob { "Output" };
    thunderforge::KnobComponent widthKnob  { "Width" };

    thunderforge::LCDComponent lcd;
    
    juce::TextButton acdcButtons[5];
    juce::TextButton prevButton { "<" };
    juce::TextButton nextButton { ">" };
    juce::Label presetLabel;
    juce::TextButton testNoteButton { "TEST NOTE" };

    juce::ComboBox namComboBox { "NAM" };
    juce::ComboBox irComboBox { "IR" };
    std::vector<juce::File> namFiles;
    std::vector<juce::File> irFiles;
    std::unique_ptr<FileScannerThread> fileScanner;
    float tubeFlickerPhase = 0.0f;

    // 300x Metrics
    thunderforge::VU_Meter inputMeter;
    thunderforge::VU_Meter outputMeter;

    using Attachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<Attachment> gateAttachment;
    std::unique_ptr<Attachment> compAttachment;
    std::unique_ptr<Attachment> gainAttachment;
    std::unique_ptr<Attachment> bassAttachment;
    std::unique_ptr<Attachment> midAttachment;
    std::unique_ptr<Attachment> trebleAttachment;
    std::unique_ptr<Attachment> delayAttachment;
    std::unique_ptr<Attachment> reverbAttachment;
    std::unique_ptr<Attachment> masterAttachment;
    std::unique_ptr<Attachment> widthAttachment;
    
    std::unique_ptr<juce::FileChooser> chooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ThunderforgeAudioProcessorEditor)
};
