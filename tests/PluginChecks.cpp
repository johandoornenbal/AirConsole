#include "Plugin.h"
#include <iostream>
#include <stdexcept>

void check(bool valid,const char* message) {
    if(!valid) throw std::runtime_error(message);
}

template<class Sample>
void routing(ConsoleProcessor& processor) {
    constexpr int size=4609;
    juce::AudioBuffer<Sample> input(2,size),actual,expected;
    for(int i=0;i<size;++i) {
        input.setSample(0,i,static_cast<Sample>(.28*std::sin(i*.042)));
        input.setSample(1,i,static_cast<Sample>(-.2*std::cos(i*.027)));
    }
    auto set=[&](const char* id,float value) {
        auto* p=processor.state.getParameter(id);
        p->setValueNotifyingHost(p->convertTo0to1(value));
    };
    set("smooth",.32f); set("pan",.41f); set("fader",.85f);
    set("channelBlend",.25f); set("busBlend",.75f);
    juce::MidiBuffer midi;
    for(auto mode:{ConsoleProcessor::channel,ConsoleProcessor::dry,ConsoleProcessor::bus}) {
        set("mode",static_cast<float>(mode));
        processor.prepareToPlay(48000,size);
        actual.makeCopyOf(input);
        expected.makeCopyOf(input);
        processor.processBlock(actual,midi);
        if(mode!=ConsoleProcessor::dry) {
            PurestConsole4Engine engine;
            engine.reset(48000);
            engine.setParameters(mode==ConsoleProcessor::bus?.75f:.25f,.32f,.41f,.85f);
            Sample* channels[]{expected.getWritePointer(0),expected.getWritePointer(1)};
            if constexpr(std::is_same_v<Sample,float>) engine.processReplacing(channels,channels,size);
            else engine.processDoubleReplacing(channels,channels,size);
        }
        for(int ch=0;ch<2;++ch) {
            for(int i=0;i<size;++i)
                check(actual.getSample(ch,i)==expected.getSample(ch,i),"Mode output differs from expected");
            check(std::abs(processor.takePeak(static_cast<size_t>(ch))-static_cast<float>(expected.getMagnitude(ch,0,size)))<1.e-6f,
                  "Analog meter missed output peak");
        }
        SpectrumFeed::Frame fft;
        BusMeterFeed::Frame meter;
        check(processor.spectrum.pop(fft)==(mode==ConsoleProcessor::bus),"Spectrum capture is not Bus-only");
        check(processor.busMeter.pop(meter)==(mode==ConsoleProcessor::bus),"Airwindows Meter capture is not Bus-only");
        if(mode==ConsoleProcessor::bus) {
            for(int i=0;i<SpectrumFeed::size;++i) {
                check(fft.channels[0][i]==static_cast<float>(input.getSample(0,i)),"Spectrum input tap is incorrect");
                check(fft.channels[2][i]==static_cast<float>(actual.getSample(0,i)),"Spectrum output tap is incorrect");
            }
            while(processor.busMeter.pop(meter)) {}
            while(processor.spectrum.pop(fft)) {}
        }
        actual.makeCopyOf(input);
        processor.processBlockBypassed(actual,midi);
        for(int ch=0;ch<2;++ch)
            for(int i=0;i<size;++i) check(actual.getSample(ch,i)==input.getSample(ch,i),"Host bypass altered the input");
        while(processor.busMeter.pop(meter)) {}
        while(processor.spectrum.pop(fft)) {}
    }
}

void renderPreview(ConsoleProcessor& processor,juce::AudioProcessorEditor& editor,const char* path) {
    for(const auto* id:{"smooth","pan","fader"}) {
        auto* parameter=processor.state.getParameter(id);
        parameter->setValueNotifyingHost(parameter->getDefaultValue());
    }
    processor.state.getParameter("fader")->setValueNotifyingHost(.76f);
    auto* channel=processor.state.getParameter("channelBlend");
    auto* bus=processor.state.getParameter("busBlend");
    channel->setValueNotifyingHost(channel->convertTo0to1(.24f));
    bus->setValueNotifyingHost(bus->convertTo0to1(.76f));
    constexpr int blockSize=2048*12;
    processor.prepareToPlay(48000,blockSize);
    juce::AudioBuffer<float> audio(2,blockSize);
    juce::MidiBuffer midi;
    for(int block=0;block<56;++block) {
        for(int i=0;i<blockSize;++i) {
            const double t=(block*blockSize+i)/48000.;
            for(int ch=0;ch<2;++ch) {
                double sample=0.;
                for(int harmonic=1;harmonic<=32;++harmonic) {
                    const double amp=1./std::pow(harmonic,1.15);
                    sample+=amp*std::sin(juce::MathConstants<double>::twoPi*(t*(ch==0?81.:109.)*harmonic
                                                                           +.17*harmonic*harmonic));
                }
                audio.setSample(ch,i,static_cast<float>(sample*(.30+.13*std::sin(9*t))));
            }
        }
        processor.processBlock(audio,midi);
        juce::Thread::sleep(35);
        juce::Timer::callPendingTimersSynchronously();
    }
    juce::FileOutputStream stream{juce::File{juce::String::fromUTF8(path)}};
    check(stream.openedOk() && stream.setPosition(0) && stream.truncate().wasOk(),"Cannot open preview");
    check(juce::PNGImageFormat().writeImageToStream(editor.createComponentSnapshot(editor.getLocalBounds()),stream),
          "Cannot write preview");
}

int main(int argc,char** argv) try {
    juce::ScopedJuceInitialiser_GUI gui;
    ConsoleProcessor processor;
    auto* mode=processor.state.getParameter("mode");
    check(mode->getNumSteps()==3 && mode->convertTo0to1(1.f)==.5f,"Mode is not a three-way host parameter");
    std::unique_ptr<juce::AudioProcessorEditor> editor(processor.createEditor());
    auto* panel=editor->getChildComponent(0);
    auto button=[&](const char* id) { return dynamic_cast<juce::TextButton*>(panel->findChildWithID(id)); };
    auto* spectrum=panel->findChildWithID("spectrum");
    auto* meter=panel->findChildWithID("airwindowsMeter");
    auto* left=panel->findChildWithID("outputL");
    auto* right=panel->findChildWithID("outputR");
    check(spectrum && meter && left && right,"Editor monitors missing");
    auto* fader=dynamic_cast<juce::Slider*>(panel->findChildWithID("fader"));
    check(fader && fader->getSliderStyle()==juce::Slider::LinearVertical,"Fader must be vertical");
    fader->setValue(.64,juce::sendNotificationSync);
    check(std::abs(processor.state.getRawParameterValue("fader")->load()-.64f)<1.e-6f,"Fader is not attached to DSP");
    auto* channelBlend=dynamic_cast<juce::Slider*>(panel->findChildWithID("channelBlend"));
    auto* busBlend=dynamic_cast<juce::Slider*>(panel->findChildWithID("busBlend"));
    check(channelBlend && busBlend && channelBlend->getMinimum()==0. && busBlend->getMaximum()==1.
          && std::abs(channelBlend->getMaximum()-.49)<1.e-6
          && std::abs(busBlend->getMinimum()-.51)<1.e-6,"Blend control ranges are incorrect");
    const int compact=editor->getHeight();
    for(auto id:{"modeBus","modeDry","modeChannel","modeBus"}) {
        auto* target=button(id);
        check(target!=nullptr,"Mode button missing");
        target->onClick();
        const bool bus=juce::String(id)=="modeBus";
        check(target->getToggleState() && spectrum->isVisible()==bus && meter->isVisible()==bus,
              "Mode controls or Bus monitor visibility are wrong");
        check((editor->getHeight()>compact)==bus && left->isVisible() && right->isVisible(),"Analog meters or sizing changed");
        check(channelBlend->isEnabled()==(juce::String(id)=="modeChannel") && busBlend->isEnabled()==bus,
              "Only the selected mode may enable its blend control");
        const int contentBottom=bus?meter->getBottom():right->getBottom();
        check(fader->getX()>right->getRight() && fader->getY()<right->getY()
              && fader->getBottom()>contentBottom,"Fader does not span the meter area");
        check(fader->isEnabled()==(juce::String(id)!="modeDry"),"Fader should be disabled only in No processing");
    }

    routing<float>(processor);
    routing<double>(processor);
    auto* sizes=dynamic_cast<juce::ComboBox*>(panel->findChildWithID("uiSize"));
    check(sizes!=nullptr,"UI size selector missing");
    sizes->setSelectedId(1,juce::sendNotificationSync);
    juce::MemoryBlock bytes;
    processor.getStateInformation(bytes);
    ConsoleProcessor restored;
    restored.setStateInformation(bytes.getData(),static_cast<int>(bytes.getSize()));
    check(restored.getMode()==ConsoleProcessor::bus && restored.uiSize.load()==1
          && std::abs(restored.state.getRawParameterValue("fader")->load()-.85f)<1.e-6f,"Project state was not preserved");
    check(std::abs(restored.state.getRawParameterValue("channelBlend")->load()-.25f)<1.e-6f
          && std::abs(restored.state.getRawParameterValue("busBlend")->load()-.75f)<1.e-6f,
          "Project lost the independent blend settings");
    auto xml=juce::AudioProcessor::getXmlFromBinary(bytes.getData(),static_cast<int>(bytes.getSize()));
    auto legacy=juce::ValueTree::fromXml(*xml);
    for(const auto* id:{"channelBlend","busBlend"})
        legacy.removeChild(legacy.getChildWithProperty("id",id),nullptr);
    juce::AudioProcessor::copyXmlToBinary(*legacy.createXml(),bytes);
    restored.setStateInformation(bytes.getData(),static_cast<int>(bytes.getSize()));
    check(restored.getMode()==ConsoleProcessor::bus && restored.state.getRawParameterValue("channelBlend")->load()==0.f
          && restored.state.getRawParameterValue("busBlend")->load()==1.f,"Older projects must restore the original endpoints");
    if(argc==3) {
        sizes->setSelectedId(2,juce::sendNotificationSync);
        renderPreview(processor,*editor,argv[1]);
        button("modeChannel")->onClick();
        renderPreview(processor,*editor,argv[2]);
    }
    std::cout<<"Float/double routing, exact dry, monitor taps, mode controls, and project restore passed\n";
} catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
