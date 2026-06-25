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

    float lfoPhase = 0.0f;
    juce::uint32 lastTime = 0;

    std::vector<juce::File> namFiles;
    std::vector<juce::File> irFiles;

    class FileScannerThread : public juce::Thread {
    public:
        FileScannerThread (juce::Component::SafePointer<ThunderforgeAudioProcessorEditor> ed)
            : juce::Thread ("FileScannerThread"), editor (ed) {}

        ~FileScannerThread() override { stopThread (2000); }

        void run() override {
            auto appData = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                               .getChildFile("Lukas Hansen Audio")
                               .getChildFile("LH Thunderforge");

            auto namDir = appData.getChildFile("NAM Profiles");
            auto irDir = appData.getChildFile("Impulse Responses");

            std::vector<juce::File> scannedNam;
            if (namDir.isDirectory()) {
                juce::DirectoryIterator iter (namDir, true, "*.nam");
                while (iter.next()) {
                    if (threadShouldExit()) return;
                    scannedNam.push_back (iter.getFile());
                }
            }

            std::vector<juce::File> scannedIr;
            if (irDir.isDirectory()) {
                juce::DirectoryIterator iter (irDir, true, "*.wav");
                while (iter.next()) {
                    if (threadShouldExit()) return;
                    scannedIr.push_back (iter.getFile());
                }
            }

            juce::MessageManager::callAsync ([sp = editor, n = scannedNam, i = scannedIr]() {
                if (sp != nullptr) {
                    sp->namFiles = n;
                    sp->irFiles = i;
                    sp->namComboBox.clear();
                    int id = 1;
                    for (const auto& f : sp->namFiles)
                        sp->namComboBox.addItem (f.getFileNameWithoutExtension(), id++);
                    sp->namComboBox.addItem ("Browse...", 999999);

                    sp->irComboBox.clear();
                    id = 1;
                    for (const auto& f : sp->irFiles)
                        sp->irComboBox.addItem (f.getFileNameWithoutExtension(), id++);
                    sp->irComboBox.addItem ("Browse...", 999999);
                }
            });
        }
    private:
        juce::Component::SafePointer<ThunderforgeAudioProcessorEditor> editor;
    };

    std::unique_ptr<FileScannerThread> scannerThread;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ThunderforgeAudioProcessorEditor)
};
