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

    juce::Array<juce::File> namFiles;
    juce::Array<juce::File> irFiles;

    class DirectoryScannerThread : public juce::Thread
    {
    public:
        DirectoryScannerThread(const juce::String& threadName, const juce::File& rootDir, const juce::String& extension, std::function<void(juce::Array<juce::File>)> onComplete)
            : juce::Thread(threadName), directory(rootDir), ext(extension), completionCallback(onComplete)
        {}

        void run() override
        {
            juce::Array<juce::File> foundFiles;
            juce::RangedDirectoryIterator iter (directory, false, "*." + ext, juce::File::findFiles);
            for (auto& file : iter)
            {
                if (threadShouldExit()) return;
                foundFiles.add (file.getFile());
            }

            if (! threadShouldExit() && completionCallback)
                completionCallback(foundFiles);
        }

    private:
        juce::File directory;
        juce::String ext;
        std::function<void(juce::Array<juce::File>)> completionCallback;
    };

    std::unique_ptr<DirectoryScannerThread> namScannerThread;
    std::unique_ptr<DirectoryScannerThread> irScannerThread;

    juce::Component::SafePointer<ThunderforgeAudioProcessorEditor> safePointer { this };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ThunderforgeAudioProcessorEditor)
};
