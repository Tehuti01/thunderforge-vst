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
    juce::ComboBox namCombo;
    juce::ComboBox irCombo;

    std::vector<juce::File> namFiles;
    std::vector<juce::File> irFiles;

    double lastTimeMs = 0.0;
    float lfoPhase = 0.0f;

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

public:
    void updateFileLists(const std::vector<juce::File>& newNam, const std::vector<juce::File>& newIr);

private:
    class FileScannerThread : public juce::Thread
    {
    public:
        FileScannerThread(juce::Component::SafePointer<ThunderforgeAudioProcessorEditor> editorPtr)
            : juce::Thread("FileScannerThread"), safeEditor(editorPtr) {}

        ~FileScannerThread() override { stopThread(4000); }

        void run() override
        {
            auto userDocs = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory);
            auto namDir = userDocs.getChildFile("NAM Profiles");
            auto irDir = userDocs.getChildFile("Impulse Responses");

            std::vector<juce::File> tempNam;
            std::vector<juce::File> tempIr;

            if (namDir.isDirectory())
            {
                juce::DirectoryIterator iter(namDir, true, "*.nam");
                while (iter.next() && !threadShouldExit())
                    tempNam.push_back(iter.getFile());
            }

            if (irDir.isDirectory())
            {
                juce::DirectoryIterator iter(irDir, true, "*.wav");
                while (iter.next() && !threadShouldExit())
                    tempIr.push_back(iter.getFile());
            }

            if (threadShouldExit()) return;

            juce::MessageManager::callAsync([sp = safeEditor, n = tempNam, i = tempIr]() {
                if (sp != nullptr)
                    sp->updateFileLists(n, i);
            });
        }
    private:
        juce::Component::SafePointer<ThunderforgeAudioProcessorEditor> safeEditor;
    };

    std::unique_ptr<FileScannerThread> scannerThread;
    juce::Component::SafePointer<ThunderforgeAudioProcessorEditor> safePointer;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ThunderforgeAudioProcessorEditor)
};
