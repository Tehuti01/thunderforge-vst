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
    juce::ComboBox namComboBox { "NAM Model" };
    juce::ComboBox irComboBox { "Cabinet IR" };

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
    float lastTimeMs = 0.0f;

    juce::Component::SafePointer<ThunderforgeAudioProcessorEditor> safePointer { this };

    class FileScannerThread : public juce::Thread
    {
    public:
        FileScannerThread (juce::Component::SafePointer<ThunderforgeAudioProcessorEditor> editorPtr, const juce::File& folder, const juce::String& pattern, bool isNAM)
            : juce::Thread ("FileScanner"), editor (editorPtr), directory (folder), searchPattern (pattern), isNAMModel (isNAM)
        {
        }

        void run() override
        {
            if (! directory.isDirectory())
                return;

            juce::Array<juce::File> files = directory.findChildFiles (juce::File::findFiles, true, searchPattern);
            std::vector<juce::File> foundFiles;
            for (auto& f : files)
                foundFiles.push_back (f);

            juce::MessageManager::callAsync ([sp = editor, foundFiles, isNAM = this->isNAMModel]() {
                if (sp != nullptr)
                {
                    if (isNAM)
                        sp->updateNAMFiles (foundFiles);
                    else
                        sp->updateIRFiles (foundFiles);
                }
            });
        }

    private:
        juce::Component::SafePointer<ThunderforgeAudioProcessorEditor> editor;
        juce::File directory;
        juce::String searchPattern;
        bool isNAMModel;
    };

    std::unique_ptr<FileScannerThread> namScannerThread;
    std::unique_ptr<FileScannerThread> irScannerThread;

    std::vector<juce::File> namFiles;
    std::vector<juce::File> irFiles;

public:
    void updateNAMFiles (const std::vector<juce::File>& files);
    void updateIRFiles (const std::vector<juce::File>& files);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ThunderforgeAudioProcessorEditor)
};
