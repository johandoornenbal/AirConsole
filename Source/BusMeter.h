#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "../third_party/airwindows-meter/MeterAnalysis.h"
#include "../third_party/airwindows-meter/MeterView.h"

class BusMeterFeed {
public:
    struct Frame {
        AirwindowsMeterAnalysis::Frame meter;
        unsigned generation=0;
    };
    void prepare(double rate) { analysis.prepare(rate); ++generation; }
    void push(double left,double right) {
        Frame frame;
        if(!analysis.push(std::isfinite(left)?left:0.,std::isfinite(right)?right:0.,frame.meter)) return;
        frame.generation=generation;
        const auto slot=fifo.write(1);
        if(slot.blockSize1) frames[static_cast<size_t>(slot.startIndex1)]=frame;
    }
    bool pop(Frame& frame) {
        const auto slot=fifo.read(1);
        if(!slot.blockSize1) return false;
        frame=frames[static_cast<size_t>(slot.startIndex1)];
        return true;
    }
    static constexpr int capacity=32;
private:
    AirwindowsMeterAnalysis analysis;
    juce::AbstractFifo fifo{capacity};
    std::array<Frame,capacity> frames{};
    unsigned generation=0;
};

class BusMeter final : public juce::Component {
public:
    explicit BusMeter(BusMeterFeed& source):feed(source) {
        setComponentID("airwindowsMeter");
        view.setTitle("Airwindows Meter: Bus output");
        view.setDescription("Click to pause or resume history. Double-click to clear.");
        view.setOpaque(true);
        view.resetArrays();
        addAndMakeVisible(view);
    }
    void resized() override {
        view.setBounds(getLocalBounds().withTrimmedTop(26));
        view.displayWidth=view.getWidth();
        view.displayHeight=view.getHeight();
    }
    void paint(juce::Graphics& g) override {
        g.setColour(juce::Colour(0xfff4eddb));
        g.setFont(juce::FontOptions(13.f));
        g.drawText("AIRWINDOWS METER  /  BUS OUTPUT",getLocalBounds().removeFromTop(24),juce::Justification::centredLeft);
    }
    void clear() {
        BusMeterFeed::Frame frame;
        for(int i=0;i<BusMeterFeed::capacity && feed.pop(frame);++i) {}
        view.resetArrays();
        view.repaint();
    }
    void update() {
        BusMeterFeed::Frame frame;
        bool received=false;
        for(int i=0;i<BusMeterFeed::capacity && feed.pop(frame);++i) {
            if(frame.generation!=generation) {
                generation=frame.generation;
                view.resetArrays();
            }
            if(view.meterPlaying) append(view,frame.meter);
            received=true;
        }
        if(received) view.repaint();
    }
private:
    static void append(AirwindowsMeter& view,const AirwindowsMeterAnalysis::Frame& frame) {
        view.pushPeakL(frame.peakL); view.pushPeakR(frame.peakR);
        view.pushSlewL(frame.slewL); view.pushSlewR(frame.slewR);
        view.pushZeroL(frame.zeroL); view.pushZeroR(frame.zeroR);
        view.pushBSLWL(frame.beamSlewL); view.pushBSLWR(frame.beamSlewR);
        view.pushBRMSL(frame.beamRmsL); view.pushBRMSR(frame.beamRmsR);
        view.pushBZERL(frame.beamZeroL); view.pushBZERR(frame.beamZeroR);
        view.pushDSLWL(frame.departureSlewL); view.pushDSLWR(frame.departureSlewR);
        view.pushDRMSL(frame.departureRmsL); view.pushDRMSR(frame.departureRmsR);
        view.pushDZERL(frame.departureZeroL); view.pushDZERR(frame.departureZeroR);
        view.pushIncrement();

        // Airwindows Meter's per-window tone-colour update from PluginEditor::idle.
        view.outputMax=std::fmax(std::fmax(view.outputR+0.000001f,view.outputG),view.outputB);
        view.outputMin=std::fmin(std::fmin(view.outputR,view.outputG),view.outputB)/view.outputMax;
        view.gradientMin=view.outputMin*view.outputMin*view.outputMin;
        view.outputMin=1.0f-((1.0f-view.outputMin)*0.125f*view.outputVol*view.outputVol);
        view.outputMin=std::fmax(std::fmin(view.outputMin,1.0f),0.0f);
        view.storeR=std::pow(view.outputR/view.outputMax,1.618033988749894f);
        view.storeG=std::pow(view.outputG/view.outputMax,1.618033988749894f);
        view.storeB=std::pow(view.outputB/view.outputMax,1.618033988749894f);
        view.cyanFix=std::pow((1.0f-view.storeR)*(1.0f-view.storeR)
                            *(1.0f-((view.storeG-view.storeB)*(view.storeG-view.storeB))),1.618033988749894f);
        view.storeG-=view.cyanFix;
        view.storeB-=view.cyanFix;
        view.backdropColour=juce::Colour::fromFloatRGBA(static_cast<float>(view.storeR),
                            static_cast<float>(view.storeG),static_cast<float>(view.storeB),1.0f);
        view.outputR*=view.outputMin;
        view.outputG*=view.outputMin;
        view.outputB*=view.outputMin;
    }

    BusMeterFeed& feed;
    AirwindowsMeter view;
    unsigned generation=0;
};
