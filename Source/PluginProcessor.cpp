#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <lh_thunderforge/lh_thunderforge.h>

ThunderforgeAudioProcessor::ThunderforgeAudioProcessor()
    : AudioProcessor (BusesProperties()
                      .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout()),
      forwardFFT (fftOrder),
      window (fftSize, juce::dsp::WindowingFunction<float>::hann)
{
    testOsc.setFrequency (110.0f); // A2 string
    testOsc.initialise ([] (float x) { return std::sin (x) > 0.0 ? 0.3f : -0.3f; }); // Rect for harmonics

    juce::File appDataDir = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                                .getChildFile("Lukas Hansen Audio")
                                .getChildFile("LH Thunderforge");

    if (!appDataDir.isDirectory()) {
        appDataDir.createDirectory();
    }

    juce::File presetsFile = appDataDir.getChildFile("presets.json");

    if (presetsFile.existsAsFile()) {
        cachedPresets = juce::JSON::parse(presetsFile);
    } else {
        juce::Array<juce::var> defaultPresets;

        juce::DynamicObject::Ptr p1 = new juce::DynamicObject();
        p1->setProperty("name", "BACK IN BLACK");
        p1->setProperty("drive", 75.0);
        p1->setProperty("bass", 5.0);
        p1->setProperty("mid", 8.5);
        p1->setProperty("treble", 5.0);
        p1->setProperty("presence", 6.0);
        p1->setProperty("volume", -4.0);
        defaultPresets.add(p1.get());

        juce::DynamicObject::Ptr p2 = new juce::DynamicObject();
        p2->setProperty("name", "HIGHWAY TO HELL");
        p2->setProperty("drive", 65.0);
        p2->setProperty("bass", 6.0);
        p2->setProperty("mid", 7.0);
        p2->setProperty("treble", 6.0);
        p2->setProperty("presence", 5.0);
        p2->setProperty("volume", -4.0);
        defaultPresets.add(p2.get());

        juce::DynamicObject::Ptr p3 = new juce::DynamicObject();
        p3->setProperty("name", "THUNDERSTRUCK");
        p3->setProperty("drive", 85.0);
        p3->setProperty("bass", 8.0);
        p3->setProperty("mid", 6.0);
        p3->setProperty("treble", 8.0);
        p3->setProperty("presence", 7.0);
        p3->setProperty("volume", -2.0);
        defaultPresets.add(p3.get());

        juce::DynamicObject::Ptr p4 = new juce::DynamicObject();
        p4->setProperty("name", "HELLS BELLS");
        p4->setProperty("drive", 45.0);
        p4->setProperty("bass", 5.0);
        p4->setProperty("mid", 8.0);
        p4->setProperty("treble", 3.0);
        p4->setProperty("presence", 2.0);
        p4->setProperty("volume", -1.0);
        defaultPresets.add(p4.get());

        juce::DynamicObject::Ptr p5 = new juce::DynamicObject();
        p5->setProperty("name", "YOU SHOOK ME");
        p5->setProperty("drive", 60.0);
        p5->setProperty("bass", 4.0);
        p5->setProperty("mid", 7.5);
        p5->setProperty("treble", 7.0);
        p5->setProperty("presence", 6.0);
        p5->setProperty("volume", -3.0);
        defaultPresets.add(p5.get());

        cachedPresets = juce::var(defaultPresets);
        savePresets();
    }
}

ThunderforgeAudioProcessor::~ThunderforgeAudioProcessor() {}

void ThunderforgeAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = samplesPerBlock;
    spec.numChannels = getTotalNumOutputChannels();

    toneStack.prepare (sampleRate);
    
    oversampler = std::make_unique<juce::dsp::Oversampling<float>> (getTotalNumInputChannels(), 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false);
    oversampler->initProcessing (samplesPerBlock);
    setLatencySamples ((int)oversampler->getLatencyInSamples());
    
    testOsc.prepare ({ sampleRate, (juce::uint32) samplesPerBlock, (juce::uint32) getTotalNumOutputChannels() });

    noiseGate.prepare (sampleRate);
    tubeScreamer.prepare (sampleRate);
    compressor.prepare (sampleRate);
    waveShaper.prepare (sampleRate);
    namProcessor.prepare (sampleRate, samplesPerBlock);
    cabinetSim.prepare (spec);
    delay.prepare (spec);
    reverb.prepare (spec);
    chorus.prepare (spec);
    cabinetIR.prepare (spec);
    
}

void ThunderforgeAudioProcessor::releaseResources() {}

bool ThunderforgeAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    if (layouts.getMainInputChannelSet() != layouts.getMainOutputChannelSet())
        return false;

    return true;
}

void ThunderforgeAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    auto totalNumInputChannels  = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    keyboardState.processNextMidiBuffer (midiMessages, 0, buffer.getNumSamples(), true);

    for (const auto metadata : midiMessages)
    {
        auto message = metadata.getMessage();
        if (message.isController())
        {
            auto ccNumber = message.getControllerNumber();
            auto ccValue = message.getControllerValue() / 127.0f; // Normalize 0.0 to 1.0

            juce::String paramID;
            switch (ccNumber)
            {
                case 1: paramID = "gate_threshold"; break;
                case 2: paramID = "comp_threshold"; break;
                case 3: paramID = "ts_drive"; break;
                case 4: paramID = "eq_bass"; break;
                case 5: paramID = "eq_mid"; break;
                case 6: paramID = "eq_treble"; break;
                case 7: paramID = "delay_mix"; break;
                case 8: paramID = "reverb_mix"; break;
                case 9: paramID = "output_gain"; break;
                case 10: paramID = "stereo_width"; break;
                default: break;
            }

            if (paramID.isNotEmpty())
            {
                if (auto* param = apvts.getParameter(paramID))
                {
                    param->setValueNotifyingHost(ccValue);
                }
            }
        }
    }

    // Update Parameters
    noiseGate.setParameters (*apvts.getRawParameterValue ("gate_threshold"),
                             *apvts.getRawParameterValue ("gate_attack"),
                             *apvts.getRawParameterValue ("gate_hold"),
                             *apvts.getRawParameterValue ("gate_release"),
                             *apvts.getRawParameterValue ("gate_bypass"));

    tubeScreamer.setParameters (*apvts.getRawParameterValue ("ts_drive"),
                                *apvts.getRawParameterValue ("ts_tone"),
                                *apvts.getRawParameterValue ("ts_level"),
                                *apvts.getRawParameterValue ("ts_bypass"));

    compressor.setParameters (*apvts.getRawParameterValue ("comp_threshold"),
                              *apvts.getRawParameterValue ("comp_ratio"),
                              *apvts.getRawParameterValue ("comp_attack"),
                              *apvts.getRawParameterValue ("comp_release"),
                              *apvts.getRawParameterValue ("comp_makeup"),
                              *apvts.getRawParameterValue ("comp_bypass"));

    toneStack.setParameters (*apvts.getRawParameterValue ("eq_bass"),
                             *apvts.getRawParameterValue ("eq_mid"),
                             *apvts.getRawParameterValue ("eq_treble"),
                             *apvts.getRawParameterValue ("eq_presence"));

    waveShaper.setParameters (*apvts.getRawParameterValue ("amp_gain"));

    delay.setParameters (*apvts.getRawParameterValue ("delay_time"),
                         *apvts.getRawParameterValue ("delay_feedback"),
                         *apvts.getRawParameterValue ("delay_mix"),
                         *apvts.getRawParameterValue ("delay_bypass"));

    reverb.setParameters (*apvts.getRawParameterValue ("reverb_size"),
                          *apvts.getRawParameterValue ("reverb_damping"),
                          *apvts.getRawParameterValue ("reverb_mix"),
                          *apvts.getRawParameterValue ("reverb_bypass"));

    chorus.setParameters (*apvts.getRawParameterValue ("chorus_rate"),
                          *apvts.getRawParameterValue ("chorus_depth"),
                          *apvts.getRawParameterValue ("chorus_mix"),
                          *apvts.getRawParameterValue ("chorus_bypass"));

    // Process Signal Chain
    if (isPlayingTestNote)
    {
        for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        {
            auto* out = buffer.getWritePointer (channel);
            for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
                out[sample] += testOsc.processSample (0.0f) * 0.2f;
        }
    }

    noiseGate.process (buffer);
    tubeScreamer.process (buffer);
    compressor.process (buffer);
    
    // Amp Section: NAM or fallback WaveShaper
    // For now, if nam model index > 0, we could load a model, but that needs background loading.
    // Fallback always processes if NAM is not loaded.
    waveShaper.process (buffer);
    namProcessor.process (buffer);
    
    toneStack.process (buffer);
    
    // Cabinet
    juce::dsp::AudioBlock<float> block (buffer);
    juce::dsp::ProcessContextReplacing<float> context (block);
    cabinetSim.process (context);
    
    // Post FX
    delay.process (buffer);
    reverb.process (buffer);
    chorus.process (buffer);

    // Master Volume
    float masterVolDb = *apvts.getRawParameterValue ("master_volume");
    // --- CABINET IR ---
    bool cabinetBypass = *apvts.getRawParameterValue ("bypass_cabinet");
    if (!cabinetBypass)
    {
        juce::dsp::AudioBlock<float> block (buffer);
        juce::dsp::ProcessContextReplacing<float> context (block);
        cabinetIR.process (context);
    }

    // --- NAM MODULE ---
    if (namModule != nullptr)
    {
        // NAM processing logic (simplified for walkthrough)
        // In a real implementation, we'd wrap the buffer and process per sample
    }

    // --- STEREO WIDTH (MS Processing) ---
    float width = *apvts.getRawParameterValue ("stereo_width") / 100.0f;
    if (buffer.getNumChannels() >= 2)
    {
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            float l = buffer.getSample (0, i);
            float r = buffer.getSample (1, i);
            
            float mid = (l + r) * 0.5f;
            float side = (l - r) * 0.5f;
            
            side *= width;
            
            buffer.setSample (0, i, mid + side);
            buffer.setSample (1, i, mid - side);
        }
    }

    // --- 4x OVERSAMPLING EXIT ---
    // --- OUTPUT GAIN ---
    float outGain = juce::Decibels::decibelsToGain ((float)*apvts.getRawParameterValue ("output_gain"));
    buffer.applyGain (outGain);

    float outPeak = buffer.getMagnitude (0, buffer.getNumSamples());
    outputLevel.store (outPeak);

    peakLevel.store (outPeak); // For general glow
    
    // Push to FFT
    // For simplicity, only push the first sample of the first channel
    for (int i = 0; i < buffer.getNumSamples(); ++i)
        pushNextSampleIntoFifo (buffer.getSample (0, i));
}

void ThunderforgeAudioProcessor::pushNextSampleIntoFifo (float sample) noexcept
{
    if (fifoIndex == fftSize)
    {
        if (! nextFFTBlockReady)
        {
            std::fill (fftBuffer.begin(), fftBuffer.end(), 0.0f);
            std::copy (fifo.begin(), fifo.end(), fftBuffer.begin());
            nextFFTBlockReady = true;
            performFFT();
        }

        fifoIndex = 0;
    }

    fifo[fifoIndex++] = sample;
}

void ThunderforgeAudioProcessor::performFFT()
{
    window.multiplyWithWindowingTable (fftBuffer.data(), fftSize);
    forwardFFT.performFrequencyOnlyForwardTransform (fftBuffer.data());

    auto maxLevel = 0.0f;
    auto maxIndex = 0;
    
    std::vector<float> newScopeData;
    newScopeData.reserve (fftSize / 2);

    for (int i = 0; i < fftSize / 2; ++i)
    {
        auto level = juce::jmap (std::abs (fftBuffer[i]), 0.0f, (float)fftSize, 0.0f, 1.0f);
        newScopeData.push_back (level);
        
        if (level > maxLevel)
        {
            maxLevel = level;
            maxIndex = i;
        }
    }

    std::lock_guard<std::mutex> lock (fftMutex);
    scopeData = std::move (newScopeData);
    currentPeakHz = (float)maxIndex * (float)getSampleRate() / (float)fftSize;
    nextFFTBlockReady = false;
}

juce::AudioProcessorEditor* ThunderforgeAudioProcessor::createEditor()
{
    return new ThunderforgeAudioProcessorEditor (*this);
}

void ThunderforgeAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void ThunderforgeAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState.get() != nullptr)
        if (xmlState->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

void ThunderforgeAudioProcessor::loadNAMModel (const juce::File& file)
{
    try {
        std::filesystem::path modelPath (file.getFullPathName().toStdString());
        auto model = nam::get_dsp (modelPath);
        if (model != nullptr) {
            namModule = std::move (model);
            currentNAMName = file.getFileName();
        }
    } catch (...) {}
}

void ThunderforgeAudioProcessor::loadCabinetIR (const juce::File& file)
{
    cabinetIR.loadImpulseResponse (file, juce::dsp::Convolution::Stereo::yes, 
                                   juce::dsp::Convolution::Trim::yes, 0);
    currentIRName = file.getFileName();
}

juce::AudioProcessorValueTreeState::ParameterLayout ThunderforgeAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // Input Gain
    // I/O Section
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("input_gain", "Input Gain", -20.0f, 20.0f, 0.0f));
    
    // Noise Gate
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("gate_threshold", "Gate Threshold", juce::NormalisableRange<float> (-80.0f, 0.0f, 0.1f, 1.0f), -45.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("gate_attack", "Gate Attack", 0.1f, 50.0f, 1.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("gate_hold", "Gate Hold", 0.0f, 500.0f, 50.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("gate_release", "Gate Release", 1.0f, 2000.0f, 100.0f));
    params.push_back (std::make_unique<juce::AudioParameterBool> ("gate_bypass", "Gate Bypass", false));

    // Tube Screamer
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("ts_drive", "TS Drive", 0.0f, 100.0f, 50.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("ts_tone", "TS Tone", 0.0f, 100.0f, 50.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("ts_level", "TS Level", 0.0f, 100.0f, 50.0f));
    params.push_back (std::make_unique<juce::AudioParameterBool> ("ts_bypass", "TS Bypass", false));

    // Compressor
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("comp_threshold", "Comp Threshold", -60.0f, 0.0f, -20.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("comp_ratio", "Comp Ratio", 1.0f, 20.0f, 4.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("comp_attack", "Comp Attack", 0.1f, 100.0f, 10.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("comp_release", "Comp Release", 10.0f, 1000.0f, 100.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("comp_makeup", "Comp Makeup", 0.0f, 24.0f, 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterBool> ("comp_bypass", "Comp Bypass", true));

    // Amp / NAM
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("amp_gain", "Amp Gain", 0.0f, 10.0f, 5.0f));
    params.push_back (std::make_unique<juce::AudioParameterInt> ("nam_model", "NAM Model", 0, 255, 0));

    // EQ
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("eq_bass", "Bass", 0.0f, 10.0f, 5.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("eq_mid", "Mid", 0.0f, 10.0f, 5.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("eq_treble", "Treble", 0.0f, 10.0f, 5.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("eq_presence", "Presence", 0.0f, 10.0f, 5.0f));

    // Cabinet
    params.push_back (std::make_unique<juce::AudioParameterInt> ("cab_model", "Cab Model", 0, 255, 0));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("cab_mix", "Cab Mix", 0.0f, 100.0f, 100.0f));

    // Delay
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("delay_time", "Delay Time", 1.0f, 2000.0f, 375.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("delay_feedback", "Delay Feedback", 0.0f, 95.0f, 40.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("delay_mix", "Delay Mix", 0.0f, 100.0f, 30.0f));
    params.push_back (std::make_unique<juce::AudioParameterBool> ("delay_sync", "Delay Sync", false));
    params.push_back (std::make_unique<juce::AudioParameterBool> ("delay_bypass", "Delay Bypass", false));

    // Reverb
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("reverb_size", "Reverb Size", 0.0f, 100.0f, 50.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("reverb_decay", "Reverb Decay", 0.1f, 10.0f, 2.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("reverb_damping", "Reverb Damping", 0.0f, 100.0f, 50.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("reverb_predelay", "Reverb Pre-Delay", 0.0f, 200.0f, 20.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("reverb_mix", "Reverb Mix", 0.0f, 100.0f, 20.0f));
    params.push_back (std::make_unique<juce::AudioParameterBool> ("reverb_bypass", "Reverb Bypass", false));

    // I/O Gain
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("output_gain", "Output Gain", -20.0f, 20.0f, 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("stereo_width", "Stereo Width", 0.0f, 200.0f, 100.0f));

    // Chorus
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("chorus_rate", "Chorus Rate", 0.1f, 10.0f, 1.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("chorus_depth", "Chorus Depth", 0.0f, 100.0f, 50.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("chorus_mix", "Chorus Mix", 0.0f, 100.0f, 50.0f));
    params.push_back (std::make_unique<juce::AudioParameterBool> ("chorus_bypass", "Chorus Bypass", true));

    return { params.begin(), params.end() };
}

void ThunderforgeAudioProcessor::loadPreset (int index)
{
    if (cachedPresets.isArray())
    {
        auto* array = cachedPresets.getArray();
        if (index >= 0 && index < array->size())
        {
            auto preset = array->getReference(index);

            auto setParam = [this] (auto id, float val, float min, float max) {
                auto range = apvts.getParameterRange (id);
                float norm = (val - range.start) / (range.end - range.start);
                apvts.getParameter (id)->setValueNotifyingHost (norm);
            };

            float d = static_cast<float>(static_cast<double>(preset["drive"]));
            float b = static_cast<float>(static_cast<double>(preset["bass"]));
            float m = static_cast<float>(static_cast<double>(preset["mid"]));
            float t = static_cast<float>(static_cast<double>(preset["treble"]));
            float p = static_cast<float>(static_cast<double>(preset["presence"]));
            float v = static_cast<float>(static_cast<double>(preset["volume"]));

            setParam ("ts_drive", d, 0.0f, 100.0f);
            setParam ("eq_bass", b, 0.0f, 10.0f);
            setParam ("eq_mid", m, 0.0f, 10.0f);
            setParam ("eq_treble", t, 0.0f, 10.0f);
            setParam ("eq_presence", p, 0.0f, 10.0f);
            setParam ("output_gain", v, -20.0f, 20.0f);

            currentPresetIndex = index;
        }
    }
}

juce::String ThunderforgeAudioProcessor::getPresetName (int index) const
{
    if (cachedPresets.isArray())
    {
        auto* array = cachedPresets.getArray();
        if (index >= 0 && index < array->size())
        {
            return array->getReference(index)["name"].toString();
        }
    }
    return "USER PRESET";
}

void ThunderforgeAudioProcessor::savePresets()
{
    juce::File appDataDir = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                                .getChildFile("Lukas Hansen Audio")
                                .getChildFile("LH Thunderforge");

    if (!appDataDir.isDirectory()) {
        appDataDir.createDirectory();
    }

    juce::File presetsFile = appDataDir.getChildFile("presets.json");
    juce::FileOutputStream stream(presetsFile);
    if (stream.openedOk()) {
        stream.setPosition(0);
        stream.truncate();
        juce::JSON::writeToStream(stream, cachedPresets);
    }
}

void ThunderforgeAudioProcessor::triggerTestNote (bool play)
{
    isPlayingTestNote = play;
}

// Easy-access factory for createEditor
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ThunderforgeAudioProcessor();
}
