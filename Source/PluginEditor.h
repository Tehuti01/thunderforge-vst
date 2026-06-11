#pragma once

#include <JuceHeader.h>
#include <lh_thunderforge/lh_thunderforge.h>
#include "PluginProcessor.h"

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
    juce::ComboBox namComboBox;
    juce::ComboBox irComboBox;

    // 300x Metrics
    thunderforge::VU_Meter inputMeter;
    thunderforge::VU_Meter outputMeter;

    double lfoPhase = 0.0;
    double lastTime = 0.0;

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

    juce::Component::SafePointer<ThunderforgeAudioProcessorEditor> safePointer { this };

    class FileScannerThread : public juce::Thread
    {
    public:
        FileScannerThread (juce::Component::SafePointer<ThunderforgeAudioProcessorEditor> editorPtr)
            : juce::Thread ("FileScannerThread"), editor (editorPtr) {}

        ~FileScannerThread() override { stopThread (1000); }

        void run() override
        {
            auto appDataDir = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                                  .getChildFile ("Lukas Hansen Audio")
                                  .getChildFile ("LH Thunderforge");

            auto namDir = appDataDir.getChildFile ("NAM Profiles");
            auto irDir = appDataDir.getChildFile ("Impulse Responses");

            if (namDir.isDirectory())
            {
                auto namFilesArray = namDir.findChildFiles (juce::File::findFiles, true, "*.nam");
                for (auto& f : namFilesArray) namFiles.push_back (f);
            }

            if (irDir.isDirectory())
            {
                auto irFilesArray = irDir.findChildFiles (juce::File::findFiles, true, "*.wav");
                for (auto& f : irFilesArray) irFiles.push_back (f);
            }

            juce::MessageManager::callAsync ([sp = editor, n = namFiles, ir = irFiles]() {
                if (sp != nullptr)
                {
                    sp->updateComboBoxes (n, ir);
                }
            });
        }

    private:
        juce::Component::SafePointer<ThunderforgeAudioProcessorEditor> editor;
        std::vector<juce::File> namFiles;
        std::vector<juce::File> irFiles;
    };

    std::unique_ptr<FileScannerThread> fileScannerThread;
    std::vector<juce::File> foundNAMFiles;
    std::vector<juce::File> foundIRFiles;

public:
    void updateComboBoxes (const std::vector<juce::File>& namFiles, const std::vector<juce::File>& irFiles);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ThunderforgeAudioProcessorEditor)
};
