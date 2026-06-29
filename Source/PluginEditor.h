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

    class FileScannerThread : public juce::Thread
    {
    public:
        FileScannerThread (juce::Component::SafePointer<ThunderforgeAudioProcessorEditor> editorPtr,
                           std::function<void(std::vector<juce::File>&, std::vector<juce::File>&)> onComplete)
            : juce::Thread ("FileScannerThread"), editor (editorPtr), onScanComplete (onComplete)
        {}

        ~FileScannerThread() override
        {
            stopThread (1000);
        }

        void run() override
        {
            std::vector<juce::File> foundNamFiles;
            std::vector<juce::File> foundIrFiles;

            auto docsDir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory);
            auto namDir = docsDir.getChildFile ("NAM Profiles");
            auto irDir = docsDir.getChildFile ("Impulse Responses");

            if (namDir.isDirectory())
            {
                juce::DirectoryIterator iter (namDir, true, "*.nam");
                while (iter.next() && ! threadShouldExit())
                    foundNamFiles.push_back (iter.getFile());
            }

            if (irDir.isDirectory())
            {
                juce::DirectoryIterator iter (irDir, true, "*.wav");
                while (iter.next() && ! threadShouldExit())
                    foundIrFiles.push_back (iter.getFile());
            }

            if (! threadShouldExit())
            {
                juce::MessageManager::callAsync ([sp = this->editor, cb = std::move (onScanComplete), nams = std::move (foundNamFiles), irs = std::move (foundIrFiles)]() mutable {
                    if (sp != nullptr)
                        cb (nams, irs);
                });
            }
        }

    private:
        juce::Component::SafePointer<ThunderforgeAudioProcessorEditor> editor;
        std::function<void(std::vector<juce::File>&, std::vector<juce::File>&)> onScanComplete;
    };

    std::unique_ptr<FileScannerThread> scannerThread;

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

    float lfoPhase = 0.0f;
    double lastTime = juce::Time::getMillisecondCounterHiRes();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ThunderforgeAudioProcessorEditor)
};
