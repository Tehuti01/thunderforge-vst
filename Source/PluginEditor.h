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

    std::vector<juce::File> availableNAMs;
    std::vector<juce::File> availableIRs;

    class FileScannerThread : public juce::Thread
    {
    public:
        FileScannerThread (ThunderforgeAudioProcessorEditor& ed, const juce::String& threadName, const juce::File& dirToScan, const juce::String& ext, bool isNAM)
            : juce::Thread (threadName), editor (ed), directoryToScan (dirToScan), extension (ext), isNAMScanner (isNAM)
        {
        }

        ~FileScannerThread() override
        {
            stopThread (1000);
        }

        void run() override
        {
            std::vector<juce::File> foundFiles;
            if (directoryToScan.isDirectory())
            {
                juce::DirectoryIterator iter (directoryToScan, true, extension);
                while (iter.next())
                {
                    if (threadShouldExit()) return;
                    foundFiles.push_back (iter.getFile());
                }
            }

            juce::MessageManager::callAsync ([sp = editor.safePointer, files = std::move(foundFiles), isNAM = isNAMScanner] {
                if (sp != nullptr)
                {
                    if (isNAM)
                    {
                        sp->availableNAMs = files;
                        sp->namComboBox.clear();
                        for (size_t i = 0; i < files.size(); ++i)
                            sp->namComboBox.addItem (files[i].getFileNameWithoutExtension(), (int)i + 1);
                        sp->namComboBox.addItem ("Browse...", 999999);
                    }
                    else
                    {
                        sp->availableIRs = files;
                        sp->irComboBox.clear();
                        for (size_t i = 0; i < files.size(); ++i)
                            sp->irComboBox.addItem (files[i].getFileNameWithoutExtension(), (int)i + 1);
                        sp->irComboBox.addItem ("Browse...", 999999);
                    }
                }
            });
        }

    private:
        ThunderforgeAudioProcessorEditor& editor;
        juce::File directoryToScan;
        juce::String extension;
        bool isNAMScanner;
    };

    std::unique_ptr<FileScannerThread> namScannerThread;
    std::unique_ptr<FileScannerThread> irScannerThread;

    juce::Component::SafePointer<ThunderforgeAudioProcessorEditor> safePointer;

    float lfoPhase = 0.0f;
    float lastTime = 0.0f;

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
