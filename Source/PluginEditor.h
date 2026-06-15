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
    std::vector<juce::File> namFiles;
    std::vector<juce::File> irFiles;

    // 300x Metrics
    thunderforge::VU_Meter inputMeter;
    thunderforge::VU_Meter outputMeter;

    float lfoPhase = 0.0f;
    juce::uint32 lastTime = 0;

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

    class FileScannerThread : public juce::Thread
    {
    public:
        FileScannerThread (juce::Component::SafePointer<ThunderforgeAudioProcessorEditor> editor)
            : juce::Thread ("FileScannerThread"), safeEditor (editor) {}

        ~FileScannerThread() override { stopThread (1000); }

        void run() override
        {
            auto userDocs = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory);
            auto namDir = userDocs.getChildFile ("NAM Profiles");
            auto irDir = userDocs.getChildFile ("Impulse Responses");

            std::vector<juce::File> localNamFiles;
            std::vector<juce::File> localIrFiles;

            if (namDir.isDirectory())
            {
                auto arr = namDir.findChildFiles (juce::File::findFiles, true, "*.nam");
                for (auto& f : arr) localNamFiles.push_back (f);
            }
            if (irDir.isDirectory())
            {
                auto arr = irDir.findChildFiles (juce::File::findFiles, true, "*.wav");
                for (auto& f : arr) localIrFiles.push_back (f);
            }

            juce::MessageManager::callAsync ([safeEditor = this->safeEditor, localNamFiles, localIrFiles]() {
                if (safeEditor != nullptr)
                {
                    safeEditor->namFiles = localNamFiles;
                    safeEditor->irFiles = localIrFiles;

                    safeEditor->namComboBox.clear (juce::dontSendNotification);
                    safeEditor->irComboBox.clear (juce::dontSendNotification);

                    int id = 1;
                    for (const auto& f : localNamFiles) safeEditor->namComboBox.addItem (f.getFileNameWithoutExtension(), id++);
                    safeEditor->namComboBox.addItem ("Browse...", 999999);

                    id = 1;
                    for (const auto& f : localIrFiles) safeEditor->irComboBox.addItem (f.getFileNameWithoutExtension(), id++);
                    safeEditor->irComboBox.addItem ("Browse...", 999999);
                }
            });
        }

    private:
        juce::Component::SafePointer<ThunderforgeAudioProcessorEditor> safeEditor;
    };

    std::unique_ptr<FileScannerThread> fileScannerThread;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ThunderforgeAudioProcessorEditor)
};
