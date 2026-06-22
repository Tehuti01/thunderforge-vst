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

    float flickerPhase = 0.0f;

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

    std::vector<juce::File> availableNAMFiles;
    std::vector<juce::File> availableIRFiles;

    class FileScannerThread : public juce::Thread
    {
    public:
        FileScannerThread(juce::Component::SafePointer<ThunderforgeAudioProcessorEditor> editorPtr)
            : juce::Thread("FileScannerThread"), editor(editorPtr) {}

        ~FileScannerThread() override { stopThread(4000); }

        void run() override
        {
            auto docsDir = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory);
            auto namDir = docsDir.getChildFile("NAM Profiles");
            auto irDir = docsDir.getChildFile("Impulse Responses");

            std::vector<juce::File> foundNAMs;
            std::vector<juce::File> foundIRs;

            if (namDir.isDirectory())
            {
                for (juce::DirectoryIterator iter(namDir, true, "*.nam"); iter.next();)
                {
                    if (threadShouldExit()) return;
                    foundNAMs.push_back(iter.getFile());
                }
            }

            if (irDir.isDirectory())
            {
                for (juce::DirectoryIterator iter(irDir, true, "*.wav"); iter.next();)
                {
                    if (threadShouldExit()) return;
                    foundIRs.push_back(iter.getFile());
                }
            }

            juce::MessageManager::callAsync([sp = editor, nams = std::move(foundNAMs), irs = std::move(foundIRs)]() mutable {
                if (sp != nullptr)
                {
                    sp->availableNAMFiles = std::move(nams);
                    sp->availableIRFiles = std::move(irs);
                    sp->populateComboBoxes();
                }
            });
        }

    private:
        juce::Component::SafePointer<ThunderforgeAudioProcessorEditor> editor;
    };

    std::unique_ptr<FileScannerThread> scannerThread;

    void populateComboBoxes();

    juce::Component::SafePointer<ThunderforgeAudioProcessorEditor> safePointer { this };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ThunderforgeAudioProcessorEditor)
};
