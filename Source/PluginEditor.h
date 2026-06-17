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

    std::vector<juce::File> namFiles;
    std::vector<juce::File> irFiles;

    class FileScannerThread : public juce::Thread {
    public:
        FileScannerThread(const juce::String& threadName, const juce::File& folderToScan, const juce::String& extensionPattern, std::function<void(std::vector<juce::File>)> onCompletion)
            : Thread(threadName), folder(folderToScan), pattern(extensionPattern), callback(onCompletion) {}

        ~FileScannerThread() override {
            stopThread(2000);
        }

        void run() override {
            std::vector<juce::File> foundFiles;
            if (folder.isDirectory()) {
                auto files = folder.findChildFiles(juce::File::findFiles, true, pattern);
                for (auto f : files) {
                    foundFiles.push_back(f);
                }
            }
            if (callback && !threadShouldExit()) {
                juce::MessageManager::callAsync([cb = callback, files = foundFiles]() { cb(files); });
            }
        }

    private:
        juce::File folder;
        juce::String pattern;
        std::function<void(std::vector<juce::File>)> callback;
    };

    std::unique_ptr<FileScannerThread> namScannerThread;
    std::unique_ptr<FileScannerThread> irScannerThread;

    juce::Component::SafePointer<ThunderforgeAudioProcessorEditor> safePointer { this };

    // Thermal Simulation
    float lfoPhase = 0.0f;
    juce::uint32 lastFrameTime = 0;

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
