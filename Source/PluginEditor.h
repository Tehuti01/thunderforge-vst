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

    // Thermal Simulation state
    float lfoPhase = 0.0f;
    uint32_t lastTime = 0;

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

    class FileScannerThread : public juce::Thread
    {
    public:
        FileScannerThread (juce::Component::SafePointer<ThunderforgeAudioProcessorEditor> p)
            : juce::Thread ("FileScannerThread"), editorPointer (p) {}

        ~FileScannerThread() override { stopThread (2000); }

        void run() override
        {
            auto docsDir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory);
            auto namDir = docsDir.getChildFile ("NAM Profiles");
            auto irDir = docsDir.getChildFile ("Impulse Responses");

            std::vector<juce::File> foundNamFiles;
            std::vector<juce::File> foundIrFiles;

            if (namDir.isDirectory())
            {
                juce::DirectoryIterator iter (namDir, true, "*.nam");
                while (iter.next())
                {
                    if (threadShouldExit()) return;
                    foundNamFiles.push_back (iter.getFile());
                }
            }

            if (irDir.isDirectory())
            {
                juce::DirectoryIterator iter (irDir, true, "*.wav");
                while (iter.next())
                {
                    if (threadShouldExit()) return;
                    foundIrFiles.push_back (iter.getFile());
                }
            }

            if (threadShouldExit()) return;

            juce::MessageManager::callAsync ([sp = editorPointer, n = std::move(foundNamFiles), i = std::move(foundIrFiles)]() mutable {
                if (sp != nullptr)
                {
                    sp->namFiles = std::move (n);
                    sp->irFiles = std::move (i);
                    sp->namComboBox.clear();
                    sp->irComboBox.clear();

                    int id = 1;
                    for (const auto& file : sp->namFiles)
                        sp->namComboBox.addItem (file.getFileNameWithoutExtension(), id++);
                    sp->namComboBox.addItem ("Browse...", 999999);

                    id = 1;
                    for (const auto& file : sp->irFiles)
                        sp->irComboBox.addItem (file.getFileNameWithoutExtension(), id++);
                    sp->irComboBox.addItem ("Browse...", 999999);
                }
            });
        }

    private:
        juce::Component::SafePointer<ThunderforgeAudioProcessorEditor> editorPointer;
    };

    std::unique_ptr<FileScannerThread> scannerThread;
    juce::Component::SafePointer<ThunderforgeAudioProcessorEditor> safePointer { this };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ThunderforgeAudioProcessorEditor)
};
