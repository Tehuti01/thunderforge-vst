#pragma once

#include <JuceHeader.h>
#include <lh_thunderforge/lh_thunderforge.h>
#include "PluginProcessor.h"



class FileScannerThread : public juce::Thread
{
public:
    FileScannerThread(juce::Component::SafePointer<juce::Component> sp,
                      std::vector<juce::File>* namF,
                      std::vector<juce::File>* irF,
                      juce::ComboBox* namC,
                      juce::ComboBox* irC)
        : juce::Thread("FileScannerThread"), editor(sp), namFiles(namF), irFiles(irF), namSelector(namC), irSelector(irC)
    {
    }

    ~FileScannerThread() override
    {
        stopThread(2000);
    }

    void run() override
    {
        auto docsDir = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory);

        juce::Array<juce::File> foundNam;
        juce::Array<juce::File> foundIr;

        auto namDir = docsDir.getChildFile("NAM Profiles");
        if (namDir.isDirectory())
        {
            juce::DirectoryIterator iter(namDir, true, "*.nam");
            while (iter.next())
            {
                if (threadShouldExit()) return;
                foundNam.add(iter.getFile());
            }
        }

        auto irDir = docsDir.getChildFile("Impulse Responses");
        if (irDir.isDirectory())
        {
            juce::DirectoryIterator iter(irDir, true, "*.wav");
            while (iter.next())
            {
                if (threadShouldExit()) return;
                foundIr.add(iter.getFile());
            }
        }

        if (threadShouldExit()) return;

        juce::MessageManager::callAsync([ed = editor, nf = namFiles, inf = irFiles, ns = namSelector, is = irSelector, foundNam, foundIr]() {
            if (ed == nullptr) return;

            nf->clear();
            inf->clear();

            ns->clear();
            is->clear();

            int id = 1;
            for (auto f : foundNam)
            {
                nf->push_back(f);
                ns->addItem(f.getFileNameWithoutExtension(), id++);
            }
            ns->addItem("Browse...", 999999);

            id = 1;
            for (auto f : foundIr)
            {
                inf->push_back(f);
                is->addItem(f.getFileNameWithoutExtension(), id++);
            }
            is->addItem("Browse...", 999999);
        });
    }

private:
    juce::Component::SafePointer<juce::Component> editor;
    std::vector<juce::File>* namFiles;
    std::vector<juce::File>* irFiles;
    juce::ComboBox* namSelector;
    juce::ComboBox* irSelector;
};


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
    float lfoPhase = 0.0f;
    juce::ComboBox namSelector { "namSelector" };
    juce::ComboBox irSelector { "irSelector" };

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
    std::unique_ptr<FileScannerThread> scannerThread;


    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ThunderforgeAudioProcessorEditor)
};
