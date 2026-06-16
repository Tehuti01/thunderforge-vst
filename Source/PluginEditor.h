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

    juce::ComboBox namSelector;
    juce::ComboBox irSelector;

    std::vector<juce::File> availableNAMFiles;
    std::vector<juce::File> availableIRFiles;

    class FileScannerThread : public juce::Thread
    {
    public:
        FileScannerThread (const juce::String& name, ThunderforgeAudioProcessorEditor* editor, const juce::File& directory, const juce::String& extension, bool isNAM)
            : juce::Thread (name), editorPtr (juce::Component::SafePointer<ThunderforgeAudioProcessorEditor>(editor)), targetDirectory (directory), fileExtension (extension), isNAMModule(isNAM)
        {}

        ~FileScannerThread() override { stopThread (2000); }

        void run() override
        {
            if (targetDirectory.isDirectory())
            {
                auto filesArray = targetDirectory.findChildFiles (juce::File::findFiles, true, fileExtension);
                std::vector<juce::File> files;
                for (auto& file : filesArray)
                {
                    files.push_back (file);
                }

                juce::MessageManager::callAsync ([editor = editorPtr, filesToLoad = files, nam = isNAMModule] () mutable
                {
                    if (editor != nullptr)
                        editor->updateFileList (filesToLoad, nam);
                });
            }
        }

    private:
        juce::Component::SafePointer<ThunderforgeAudioProcessorEditor> editorPtr;
        juce::File targetDirectory;
        juce::String fileExtension;
        bool isNAMModule;
    };

    std::unique_ptr<FileScannerThread> namScannerThread;
    std::unique_ptr<FileScannerThread> irScannerThread;

public:
    void updateFileList (const std::vector<juce::File>& files, bool isNAM);

private:
    // 300x Metrics
    thunderforge::VU_Meter inputMeter;
    thunderforge::VU_Meter outputMeter;

    float lfoPhase = 0.0f;
    uint32_t lastTimeMs = 0;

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
