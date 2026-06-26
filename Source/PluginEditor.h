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
    juce::TextButton loadNAMButton { "LOAD AMP" };
    juce::TextButton loadIRButton { "LOAD CAB" };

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

    std::vector<juce::File> foundNAMFiles;
    std::vector<juce::File> foundIRFiles;

    class FileScannerThread : public juce::Thread
    {
    public:
        FileScannerThread(ThunderforgeAudioProcessorEditor* editorPtr, const juce::File& dir, const juce::String& ext, bool isNAM)
            : juce::Thread(isNAM ? "NAMScanner" : "IRScanner"), editor(editorPtr), directory(dir), extension(ext), scanningNAM(isNAM)
        {
        }

        ~FileScannerThread() override
        {
            stopThread(4000);
        }

        void run() override
        {
            std::vector<juce::File> files;
            if (directory.isDirectory())
            {
                juce::DirectoryIterator iter(directory, true, extension);
                while (iter.next() && !threadShouldExit())
                {
                    files.push_back(iter.getFile());
                }
            }

            if (!threadShouldExit() && editor != nullptr)
            {
                juce::MessageManager::callAsync([sp = editor, files = std::move(files), isNAM = scanningNAM]()
                {
                    if (sp != nullptr)
                    {
                        if (isNAM)
                            sp->updateNAMList(files);
                        else
                            sp->updateIRList(files);
                    }
                });
            }
        }

    private:
        juce::Component::SafePointer<ThunderforgeAudioProcessorEditor> editor;
        juce::File directory;
        juce::String extension;
        bool scanningNAM;
    };

    std::unique_ptr<FileScannerThread> namScannerThread;
    std::unique_ptr<FileScannerThread> irScannerThread;

    float lfoPhase = 0.0f;
    juce::uint32 lastTime = 0;

public:
    void updateNAMList(const std::vector<juce::File>& files);
    void updateIRList(const std::vector<juce::File>& files);

private:

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ThunderforgeAudioProcessorEditor)
};
