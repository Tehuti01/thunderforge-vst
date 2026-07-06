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
        FileScannerThread (const juce::String& threadName, const juce::File& dirToScan, const juce::String& wildcard, juce::Component::SafePointer<ThunderforgeAudioProcessorEditor> editorSafePtr, bool isNam)
            : juce::Thread (threadName), dir (dirToScan), extPattern (wildcard), editor (editorSafePtr), isNamThread (isNam) {}

        ~FileScannerThread() override { stopThread (1000); }

        void run() override
        {
            std::vector<juce::File> foundFiles;
            juce::DirectoryIterator iter (dir, true, extPattern);
            while (iter.next())
            {
                if (threadShouldExit()) return;
                foundFiles.push_back (iter.getFile());
            }

            juce::MessageManager::callAsync ([sp = editor, files = std::move (foundFiles), isNam = isNamThread] {
                if (sp != nullptr)
                {
                    if (isNam) sp->onNamFilesScanned (files);
                    else       sp->onIrFilesScanned (files);
                }
            });
        }

    private:
        juce::File dir;
        juce::String extPattern;
        juce::Component::SafePointer<ThunderforgeAudioProcessorEditor> editor;
        bool isNamThread;
    };

    std::unique_ptr<FileScannerThread> namScannerThread;
    std::unique_ptr<FileScannerThread> irScannerThread;

    void onNamFilesScanned (const std::vector<juce::File>& files);
    void onIrFilesScanned (const std::vector<juce::File>& files);

    float lfoPhase = 0.0f;
    double lastTimeMs = 0.0;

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
