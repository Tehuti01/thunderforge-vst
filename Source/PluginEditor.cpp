#include <JuceHeader.h>
#include <lh_thunderforge/lh_thunderforge.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"

class FileScannerThread : public juce::Thread
{
public:
    FileScannerThread(juce::String threadName, juce::File searchDir, juce::String extension,
                      bool isNAM, juce::Component::SafePointer<ThunderforgeAudioProcessorEditor> editorPtr)
        : juce::Thread(threadName), searchDir(searchDir), extension(extension), isNAM(isNAM), editorPtr(editorPtr) {}

    ~FileScannerThread() override
    {
        stopThread(2000);
    }

    void run() override
    {
        std::vector<juce::File> foundFiles;

        if (searchDir.isDirectory())
        {
            juce::DirectoryIterator iter(searchDir, true, extension, juce::File::findFiles);
            while (iter.next() && !threadShouldExit())
            {
                foundFiles.push_back(iter.getFile());
            }
        }

        if (!threadShouldExit())
        {
            juce::MessageManager::callAsync([sp = editorPtr, files = foundFiles, isNAM = this->isNAM]() {
                if (sp != nullptr)
                {
                    sp->onFilesScanned(files, isNAM);
                }
            });
        }
    }

private:
    juce::File searchDir;
    juce::String extension;
    bool isNAM;
    juce::Component::SafePointer<ThunderforgeAudioProcessorEditor> editorPtr;
};

ThunderforgeAudioProcessorEditor::ThunderforgeAudioProcessorEditor (ThunderforgeAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setLookAndFeel (&lookAndFeel);

    addAndMakeVisible (lcd);
    addAndMakeVisible (gateKnob);
    addAndMakeVisible (compKnob);
    addAndMakeVisible (gainKnob);
    addAndMakeVisible (bassKnob);
    addAndMakeVisible (midKnob);
    addAndMakeVisible (trebleKnob);
    addAndMakeVisible (delayKnob);
    addAndMakeVisible (reverbKnob);
    addAndMakeVisible (masterKnob);
    addAndMakeVisible (widthKnob); // Added widthKnob

    addAndMakeVisible (testNoteButton);
    addAndMakeVisible (prevButton);
    addAndMakeVisible (nextButton);
    addAndMakeVisible (presetLabel);
    addAndMakeVisible (inputMeter);
    addAndMakeVisible (outputMeter);

    presetLabel.setJustificationType (juce::Justification::centred);
    presetLabel.setFont (juce::FontOptions().withName ("JetBrains Mono").withHeight (14.0f));
    presetLabel.setColour (juce::Label::textColourId, thunderforge::ThunderforgeLookAndFeel::aeroCyan);

    prevButton.onClick = [this] {
        int nextIdx = (audioProcessor.getCurrentPresetIndex() + 4) % 5;
        audioProcessor.loadPreset (nextIdx);
    };

    nextButton.onClick = [this] {
        int nextIdx = (audioProcessor.getCurrentPresetIndex() + 1) % 5;
        audioProcessor.loadPreset (nextIdx);
    };

    static const juce::String acdcNames[] = { "BACK IN BLACK", "HIGHWAY", "THUNDER", "HELLS BELLS", "SHOOK ME" };
    for (int i = 0; i < 5; ++i)
    {
        acdcButtons[i].setButtonText (acdcNames[i]);
        addAndMakeVisible (acdcButtons[i]);
        acdcButtons[i].onClick = [this, i] { audioProcessor.loadPreset (i); };
    }

    testNoteButton.onStateChange = [this] { 
        audioProcessor.triggerTestNote (testNoteButton.isMouseButtonDown()); 
    };

    gateAttachment   = std::make_unique<Attachment> (audioProcessor.apvts, "gate_threshold", gateKnob);
    compAttachment   = std::make_unique<Attachment> (audioProcessor.apvts, "comp_threshold", compKnob);
    gainAttachment   = std::make_unique<Attachment> (audioProcessor.apvts, "ts_drive", gainKnob);
    bassAttachment   = std::make_unique<Attachment> (audioProcessor.apvts, "eq_bass", bassKnob);
    midAttachment    = std::make_unique<Attachment> (audioProcessor.apvts, "eq_mid", midKnob);
    trebleAttachment = std::make_unique<Attachment> (audioProcessor.apvts, "eq_treble", trebleKnob);
    delayAttachment  = std::make_unique<Attachment> (audioProcessor.apvts, "delay_mix", delayKnob);
    reverbAttachment = std::make_unique<Attachment> (audioProcessor.getAPVTS(), "reverb_mix", reverbKnob);
    masterAttachment = std::make_unique<Attachment> (audioProcessor.getAPVTS(), "output_gain", masterKnob);
    widthAttachment  = std::make_unique<Attachment> (audioProcessor.getAPVTS(), "stereo_width", widthKnob);

    // Set slider names for LookAndFeel logic
    gainKnob.setName ("Drive");

    addAndMakeVisible (namComboBox);
    addAndMakeVisible (irComboBox);

    namComboBox.setTextWhenNothingSelected("Loading NAMs...");
    irComboBox.setTextWhenNothingSelected("Loading IRs...");

    namComboBox.onChange = [this] {
        int id = namComboBox.getSelectedId();
        if (id == 999999)
        {
            chooser = std::make_unique<juce::FileChooser> ("Select NAM Model...", juce::File::getSpecialLocation (juce::File::userHomeDirectory), "*.nam");
            auto flags = juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles;
            chooser->launchAsync (flags, [this] (const juce::FileChooser& fc) {
                auto file = fc.getResult();
                if (file.existsAsFile()) audioProcessor.loadNAMModel (file);
                namComboBox.setSelectedId(0, juce::dontSendNotification);
            });
        }
        else if (id > 0 && id <= namFiles.size())
        {
            audioProcessor.loadNAMModel(namFiles[id - 1]);
        }
    };

    irComboBox.onChange = [this] {
        int id = irComboBox.getSelectedId();
        if (id == 999999)
        {
            chooser = std::make_unique<juce::FileChooser> ("Select Cabinet IR...", juce::File::getSpecialLocation (juce::File::userHomeDirectory), "*.wav");
            auto flags = juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles;
            chooser->launchAsync (flags, [this] (const juce::FileChooser& fc) {
                auto file = fc.getResult();
                if (file.existsAsFile()) audioProcessor.loadCabinetIR (file);
                irComboBox.setSelectedId(0, juce::dontSendNotification);
            });
        }
        else if (id > 0 && id <= irFiles.size())
        {
            audioProcessor.loadCabinetIR(irFiles[id - 1]);
        }
    };

    juce::File namDir = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("NAM Profiles");
    juce::File irDir = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("Impulse Responses");

    juce::Component::SafePointer<ThunderforgeAudioProcessorEditor> safePtr(this);

    namScannerThread = std::make_unique<FileScannerThread>("NAM Scanner", namDir, "*.nam", true, safePtr);
    namScannerThread->startThread();

    irScannerThread = std::make_unique<FileScannerThread>("IR Scanner", irDir, "*.wav", false, safePtr);
    irScannerThread->startThread();

    setSize (1000, 650);
    startTimerHz (60);
}

ThunderforgeAudioProcessorEditor::~ThunderforgeAudioProcessorEditor() 
{
    if (namScannerThread) namScannerThread->stopThread(2000);
    if (irScannerThread) irScannerThread->stopThread(2000);

    setLookAndFeel (nullptr);
}

void ThunderforgeAudioProcessorEditor::onFilesScanned(std::vector<juce::File> files, bool isNAM)
{
    if (isNAM)
    {
        namFiles = std::move(files);
        namComboBox.clear();
        int id = 1;
        for (const auto& f : namFiles)
        {
            namComboBox.addItem(f.getFileNameWithoutExtension(), id++);
        }
        namComboBox.addItem("Browse...", 999999);
        if (!namFiles.empty())
        {
            namComboBox.setTextWhenNothingSelected("Select NAM");
        }
        else
        {
            namComboBox.setTextWhenNothingSelected("No NAMs Found");
        }
    }
    else
    {
        irFiles = std::move(files);
        irComboBox.clear();
        int id = 1;
        for (const auto& f : irFiles)
        {
            irComboBox.addItem(f.getFileNameWithoutExtension(), id++);
        }
        irComboBox.addItem("Browse...", 999999);
        if (!irFiles.empty())
        {
            irComboBox.setTextWhenNothingSelected("Select IR");
        }
        else
        {
            irComboBox.setTextWhenNothingSelected("No IRs Found");
        }
    }
}

void ThunderforgeAudioProcessorEditor::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    
    g.fillAll (thunderforge::ThunderforgeLookAndFeel::aeroDark);
    
    // --- 300x TUBE GLOW ---
    auto driveVal = (float)*audioProcessor.getAPVTS().getRawParameterValue ("ts_drive") / 100.0f;
    auto widthVal = (float)*audioProcessor.getAPVTS().getRawParameterValue ("stereo_width") / 200.0f;
    auto peak     = audioProcessor.getPeakLevel();
    auto glowAlpha = (driveVal * 0.3f + peak * 0.2f + widthVal * 0.1f) * (0.8f + 0.2f * std::sin (tubeFlickerPhase));
    
    auto area = getLocalBounds().toFloat().reduced (40);
    auto preampArea = area.removeFromLeft (140).reduced (10);
    
    juce::ColourGradient tubeGlow (thunderforge::ThunderforgeLookAndFeel::amberGold.withAlpha ((float)glowAlpha * 0.2f),
                                   preampArea.getCentreX(), preampArea.getCentreY(),
                                   thunderforge::ThunderforgeLookAndFeel::aeroDark,
                                   preampArea.getCentreX(), preampArea.getY(), true);
    g.setGradientFill (tubeGlow);
    g.fillRoundedRectangle (preampArea, 10.0f);
    
    // LCD Refraction & Labels
    auto lcdArea = lcd.getBounds().toFloat();
    g.setColour (juce::Colours::white.withAlpha (0.03f));
    g.fillRoundedRectangle (lcdArea.removeFromTop (40), 5.0f); // Glass Glint
    
    g.setColour (thunderforge::ThunderforgeLookAndFeel::aeroCyan.withAlpha (0.6f));
    g.setFont (juce::FontOptions().withName ("JetBrains Mono").withHeight (10.0f));
    g.drawText ("AMP: " + audioProcessor.getLoadedNAMName(), lcdArea.removeFromTop (20).reduced (10, 0), juce::Justification::left);
    g.drawText ("CAB: " + audioProcessor.getLoadedIRName(), lcdArea.removeFromTop (20).reduced (10, 0), juce::Justification::left);

    // --- MODULE HEADERS ---
    // 1. Overall Chassis (Machined Metal Gradient)
    juce::ColourGradient chassis (thunderforge::ThunderforgeLookAndFeel::aeroPanelLight, 0, 0,
                                  thunderforge::ThunderforgeLookAndFeel::aeroDark, 0, bounds.getHeight(), false);
    g.setGradientFill (chassis);
    g.fillRoundedRectangle (bounds, 16.0f);
    
    // Subtle metal noise/texture could go here if we had an image, but we'll use a fine grid
    g.setColour (juce::Colours::white.withAlpha (0.02f));
    for (int i=0; i < bounds.getWidth(); i += 2)
        g.drawVerticalLine (i, 0.0f, bounds.getHeight());

    // 2. Bezel
    g.setColour (thunderforge::ThunderforgeLookAndFeel::aeroBorder);
    g.drawRoundedRectangle (bounds.reduced (1.0f), 16.0f, 2.0f);
    
    // 3. Header Text
    auto headerArea = bounds.reduced (30, 20).removeFromTop (60);
    lookAndFeel.drawHeader (g, headerArea.toNearestInt(), "AeroTone");
}

void ThunderforgeAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (30, 25);
    auto headerArea = area.removeFromTop (80);
    
    // 300x LAYOUT - METERS & HEADERS
    auto inputArea = area.removeFromLeft (30).reduced (5);
    inputMeter.setBounds (inputArea.toNearestInt());
    
    auto outputAreaR = area.removeFromRight (30).reduced (5);
    outputMeter.setBounds (outputAreaR.toNearestInt());

    // 2. Dynamics Section
    auto dynamicsArea = area.removeFromLeft (140);
    
    // Snapshot Buttons
    auto buttonsArea = area.removeFromTop (30);
    namComboBox.setBounds (buttonsArea.removeFromLeft (150).reduced (2));
    irComboBox.setBounds (buttonsArea.removeFromLeft (150).reduced (2));

    // LCD Layout
    lcd.setBounds (area.removeFromTop (220).reduced (10, 0).toNearestInt());
    
    area.removeFromTop (24); // Gap
    
    // Modules Grid
    auto moduleArea = area;
    auto colW = moduleArea.getWidth() / 12;
    
    // 1. DYNAMICS Module (2 cols)
    auto dynArea = moduleArea.removeFromLeft (colW * 2).reduced (4);
    gateKnob.setBounds (dynArea.removeFromTop (dynArea.getHeight() / 2).withSizeKeepingCentre (75, 90).toNearestInt());
    compKnob.setBounds (dynArea.withSizeKeepingCentre (75, 90).toNearestInt());
    
    // 2. PREAMP Module (2 cols)
    auto preampArea = moduleArea.removeFromLeft (colW * 2).reduced (4);
    gainKnob.setBounds (preampArea.withSizeKeepingCentre (90, 110).toNearestInt());
    
    // 3. EQ Module (4 cols)
    auto eqArea = moduleArea.removeFromLeft (colW * 4).reduced (4);
    auto knobW = eqArea.getWidth() / 3;
    bassKnob.setBounds (eqArea.removeFromLeft (knobW).withSizeKeepingCentre (85, 105).toNearestInt());
    midKnob.setBounds (eqArea.removeFromLeft (knobW).withSizeKeepingCentre (85, 105).toNearestInt());
    trebleKnob.setBounds (eqArea.removeFromLeft (knobW).withSizeKeepingCentre (85, 105).toNearestInt());
    
    // 4. POST FX Module (2 cols)
    auto fxArea = moduleArea.removeFromLeft (colW * 2).reduced (4);
    delayKnob.setBounds (fxArea.removeFromTop (fxArea.getHeight() / 2).withSizeKeepingCentre (75, 90).toNearestInt());
    reverbKnob.setBounds (fxArea.withSizeKeepingCentre (75, 90).toNearestInt());
    
    // 5. OUTPUT & WIDTH Module (2 cols)
    auto outputArea = moduleArea.reduced (4);
    auto outKnobW = outputArea.getWidth() / 2;
    widthKnob.setBounds (outputArea.removeFromLeft (outKnobW).withSizeKeepingCentre (75, 90).toNearestInt());
    masterKnob.setBounds (outputArea.withSizeKeepingCentre (90, 110).toNearestInt());
    
    // 6. PRESET VAULT & TEST NOTE (Bottom Row)
    auto bottomArea = area.removeFromBottom (45);
    testNoteButton.setBounds (bottomArea.removeFromLeft (100).reduced (5).toNearestInt());
    
    // Preset Nav Group
    auto navArea = bottomArea.removeFromRight (250);
    prevButton.setBounds (navArea.removeFromLeft (40).reduced (5).toNearestInt());
    nextButton.setBounds (navArea.removeFromRight (40).reduced (5).toNearestInt());
    presetLabel.setBounds (navArea.reduced (5).toNearestInt());

    auto presetW = bottomArea.getWidth() / 5;
    for (int i = 0; i < 5; ++i)
        acdcButtons[i].setBounds (bottomArea.removeFromLeft (presetW).reduced (2).toNearestInt());
}

void ThunderforgeAudioProcessorEditor::timerCallback()
{
    // Update Visualizer
    std::vector<float> fftBuffer;
    float peakHz = 0.0f;
    audioProcessor.getNextFFTBlock (fftBuffer, peakHz);
    
    if (! fftBuffer.empty())
        lcd.pushNextFFTData (fftBuffer, peakHz);

    // Update Knob Glows
    float level = audioProcessor.getPeakLevel();
    gateKnob.setLevel (level);
    compKnob.setLevel (level);
    gainKnob.setLevel (level);
    bassKnob.setLevel (level);
    midKnob.setLevel (level);
    trebleKnob.setLevel (level);
    delayKnob.setLevel (level);
    reverbKnob.setLevel (level);
    widthKnob.setLevel (level);
    masterKnob.setLevel (level);

    // Update Meters
    inputMeter.setLevel (audioProcessor.getInputLevel());
    outputMeter.setLevel (audioProcessor.getOutputLevel());

    // Update Preset Label
    presetLabel.setText (audioProcessor.getPresetName (audioProcessor.getCurrentPresetIndex()), juce::dontSendNotification);

    // Update Tube Flicker Phase
    auto driveVal = (float)*audioProcessor.getAPVTS().getRawParameterValue ("ts_drive");
    float freq = juce::jmap(driveVal, 0.0f, 100.0f, 0.05f, 0.3f);
    tubeFlickerPhase += freq;
    tubeFlickerPhase = std::fmod(tubeFlickerPhase, juce::MathConstants<float>::twoPi);

    repaint();
}
