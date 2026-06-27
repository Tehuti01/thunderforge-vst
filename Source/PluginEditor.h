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

    std::vector<juce::File> namFiles;
    std::vector<juce::File> irFiles;

    juce::Component::SafePointer<ThunderforgeAudioProcessorEditor> safePointer { this };

    class FileScannerThread : public juce::Thread
    {
    public:
        FileScannerThread(const juce::String& threadName, const juce::File& directory, const juce::String& wildcard, std::function<void(std::vector<juce::File>)> callback)
            : juce::Thread(threadName), dirToScan(directory), searchWildcard(wildcard), onComplete(callback)
        {
        }

        ~FileScannerThread() override
        {
            stopThread(1000);
        }

        void run() override
        {
            std::vector<juce::File> foundFiles;
            if (dirToScan.isDirectory())
            {
                juce::DirectoryIterator iter(dirToScan, true, searchWildcard);
                while (iter.next())
                {
                    if (threadShouldExit())
                        return;
                    foundFiles.push_back(iter.getFile());
                }
            }
            if (!threadShouldExit() && onComplete)
            {
                juce::MessageManager::callAsync([cb = onComplete, files = foundFiles]() {
                    cb(files);
                });
            }
        }

    private:
        juce::File dirToScan;
        juce::String searchWildcard;
        std::function<void(std::vector<juce::File>)> onComplete;
    };

    std::unique_ptr<FileScannerThread> namScannerThread;
    std::unique_ptr<FileScannerThread> irScannerThread;

    float tubeLfoPhase = 0.0f;
    double lastTime = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ThunderforgeAudioProcessorEditor)
};
