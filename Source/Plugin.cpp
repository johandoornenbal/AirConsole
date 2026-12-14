#include "Plugin.h"

ConsoleProcessor::ConsoleProcessor()
    : AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true)
                                      .withOutput("Output",juce::AudioChannelSet::stereo(),true)),
      state(*this,nullptr,"AirConsole",layout()) {
    mode=state.getRawParameterValue("mode");
    channelBlend=state.getRawParameterValue("channelBlend");
    busBlend=state.getRawParameterValue("busBlend");
    smooth=state.getRawParameterValue("smooth");
    pan=state.getRawParameterValue("pan");
    fader=state.getRawParameterValue("fader");
}

juce::AudioProcessorValueTreeState::ParameterLayout ConsoleProcessor::layout() {
    juce::AudioProcessorValueTreeState::ParameterLayout parameters;
    parameters.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"mode",1},"Cha / Bus",
        juce::StringArray{"Channel","No processing","Bus"},channel));
    parameters.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"smooth",1},"Smooth",juce::NormalisableRange<float>{0.f,1.f},.5f));
    parameters.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"pan",1},"Pan",juce::NormalisableRange<float>{0.f,1.f},.5f));
    parameters.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"fader",1},"Fader",juce::NormalisableRange<float>{0.f,1.f},1.f));
    parameters.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"channelBlend",1},
        "Channel Blend",juce::NormalisableRange<float>{0.f,.49f,.01f},0.f));
    parameters.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"busBlend",1},
        "Bus Blend",juce::NormalisableRange<float>{.51f,1.f,.01f},1.f));
    return parameters;
}

bool ConsoleProcessor::isBusesLayoutSupported(const BusesLayout& layout) const {
    return layout.getMainInputChannelSet()==juce::AudioChannelSet::stereo()
        && layout.getMainOutputChannelSet()==juce::AudioChannelSet::stereo();
}

void ConsoleProcessor::prepareToPlay(double rate,int) {
    sampleRate=rate;
    engine.reset(rate);
    monitoring=false;
    for(auto& peak:peaks) peak=0.f;
}

template<class Sample>
void ConsoleProcessor::process(juce::AudioBuffer<Sample>& audio,bool bypassed) {
    juce::ScopedNoDenormals noDenormals;
    const auto selected=getMode();
    const bool show=editorOpen.load(std::memory_order_relaxed);
    const bool busMonitoring=show && selected==bus;
    if(busMonitoring && !monitoring) {
        spectrum.prepare(sampleRate);
        busMeter.prepare(sampleRate);
    }
    monitoring=busMonitoring;
    const bool render=!bypassed && selected!=dry;
    if(!render && !show) return;

    engine.setParameters(selected==bus?busBlend->load():channelBlend->load(),smooth->load(),pan->load(),fader->load());
    auto* left=audio.getWritePointer(0);
    auto* right=audio.getWritePointer(1);
    auto processSamples=[&](Sample* l,Sample* r,int count) {
        Sample* channels[]{l,r};
        if constexpr(std::is_same_v<Sample,float>) engine.processReplacing(channels,channels,count);
        else engine.processDoubleReplacing(channels,channels,count);
    };
    if(busMonitoring) {
        constexpr int capacity=512;
        std::array<float,capacity> inputL,inputR;
        for(int offset=0;offset<audio.getNumSamples();offset+=capacity) {
            const int count=std::min(capacity,audio.getNumSamples()-offset);
            std::copy_n(left+offset,count,inputL.begin());
            std::copy_n(right+offset,count,inputR.begin());
            if(render) processSamples(left+offset,right+offset,count);
            for(int i=0;i<count;++i) {
                const auto l=left[offset+i],r=right[offset+i];
                spectrum.push(inputL[i],inputR[i],static_cast<float>(l),static_cast<float>(r));
                busMeter.push(static_cast<double>(l),static_cast<double>(r));
            }
        }
    } else if(render) processSamples(left,right,audio.getNumSamples());
    if(show && audio.getNumSamples()>0) {
        for(int index=0;index<2;++index) {
            const auto peak=static_cast<float>(audio.getMagnitude(index,0,audio.getNumSamples()));
            auto& target=peaks[static_cast<size_t>(index)];
            auto previous=target.load(std::memory_order_relaxed);
            while(std::isfinite(peak) && previous<peak
                && !target.compare_exchange_weak(previous,peak,std::memory_order_relaxed)) {}
        }
    }
}

void ConsoleProcessor::processBlock(juce::AudioBuffer<float>& b,juce::MidiBuffer&) { process(b,false); }
void ConsoleProcessor::processBlock(juce::AudioBuffer<double>& b,juce::MidiBuffer&) { process(b,false); }
void ConsoleProcessor::processBlockBypassed(juce::AudioBuffer<float>& b,juce::MidiBuffer&) { process(b,true); }
void ConsoleProcessor::processBlockBypassed(juce::AudioBuffer<double>& b,juce::MidiBuffer&) { process(b,true); }

void ConsoleProcessor::getStateInformation(juce::MemoryBlock& bytes) {
    auto saved=state.copyState();
    saved.setProperty("uiSize",uiSize.load(),nullptr);
    if(auto xml=saved.createXml()) copyXmlToBinary(*xml,bytes);
}
void ConsoleProcessor::setStateInformation(const void* bytes,int size) {
    if(auto xml=getXmlFromBinary(bytes,size); xml && xml->hasTagName(state.state.getType())) {
        auto saved=juce::ValueTree::fromXml(*xml);
        uiSize=juce::jlimit(1,3,static_cast<int>(saved.getProperty("uiSize",2)));
        // Earlier sessions always used the two full-strength endpoints.
        for(const auto* id:{"channelBlend","busBlend"}) {
            if(saved.getChildWithProperty("id",id).isValid()) continue;
            const auto* param=state.getParameter(id);
            juce::ValueTree value("PARAM");
            value.setProperty("id",id,nullptr);
            value.setProperty("value",param->convertFrom0to1(param->getDefaultValue()),nullptr);
            saved.addChild(value,-1,nullptr);
        }
        state.replaceState(saved);
    }
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ConsoleProcessor; }
