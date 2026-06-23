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
    juce::ComboBox namComboBox { "LOAD AMP" };
    juce::ComboBox irComboBox { "LOAD CAB" };

    class FileScannerThread : public juce::Thread
    {
    public:
        FileScannerThread(juce::String name, juce::File directoryToScan, juce::String wildcard, juce::Component::SafePointer<ThunderforgeAudioProcessorEditor> editorSafePointer, bool isNam)
            : Thread(name), directory(directoryToScan), pattern(wildcard), editor(editorSafePointer), isNamMode(isNam) {}

        ~FileScannerThread() override { stopThread(1000); }

        void run() override
        {
            std::vector<juce::File> foundFiles;
            juce::DirectoryIterator iter(directory, true, pattern);
            while (iter.next())
            {
                if (threadShouldExit())
                    return;
                foundFiles.push_back(iter.getFile());
            }

            if (!threadShouldExit())
            {
                juce::MessageManager::callAsync([sp = editor, files = std::move(foundFiles), isNamMode = this->isNamMode]() {
                    if (sp != nullptr)
                    {
                        if (isNamMode)
                            sp->onNamFilesScanned(files);
                        else
                            sp->onIrFilesScanned(files);
                    }
                });
            }
        }

    private:
        juce::File directory;
        juce::String pattern;
        juce::Component::SafePointer<ThunderforgeAudioProcessorEditor> editor;
        bool isNamMode;
    };

    std::unique_ptr<FileScannerThread> namScannerThread;
    std::unique_ptr<FileScannerThread> irScannerThread;

    std::vector<juce::File> scannedNamFiles;
    std::vector<juce::File> scannedIrFiles;

    void onNamFilesScanned(const std::vector<juce::File>& files);
    void onIrFilesScanned(const std::vector<juce::File>& files);

    float lfoPhase = 0.0f;
    uint32_t lastPaintTime = 0;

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
