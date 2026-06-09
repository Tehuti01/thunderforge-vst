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

    class FileScannerThread : public juce::Thread
    {
    public:
        FileScannerThread(ThunderforgeAudioProcessorEditor* editor, const juce::File& dir, const juce::String& pattern, juce::ComboBox& box, bool isNam)
            : juce::Thread("Scanner"),
              editorSafePointer(editor),
              directory(dir),
              searchPattern(pattern),
              targetBox(box),
              isNamScanner(isNam)
        {}

        void run() override
        {
            if (!directory.isDirectory()) return;

            juce::Array<juce::File> foundFiles = directory.findChildFiles(juce::File::findFiles, true, searchPattern);
            std::vector<juce::File> files;
            for (auto f : foundFiles)
                files.push_back(f);

            juce::MessageManager::callAsync([sp = editorSafePointer, files, &box = targetBox, isNam = isNamScanner] {
                if (sp != nullptr)
                {
                    box.clear();
                    int i = 1;
                    for (const auto& file : files)
                    {
                        box.addItem(file.getFileName(), i++);
                    }

                    if (isNam)
                        sp->namFiles = files;
                    else
                        sp->irFiles = files;
                }
            });
        }

    private:
        juce::Component::SafePointer<ThunderforgeAudioProcessorEditor> editorSafePointer;
        juce::File directory;
        juce::String searchPattern;
        juce::ComboBox& targetBox;
        bool isNamScanner;
    };

    std::vector<juce::File> namFiles;
    std::vector<juce::File> irFiles;

    std::unique_ptr<FileScannerThread> namScannerThread;
    std::unique_ptr<FileScannerThread> irScannerThread;

    float lfoPhase = 0.0f;
    double lastTime = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ThunderforgeAudioProcessorEditor)
};
