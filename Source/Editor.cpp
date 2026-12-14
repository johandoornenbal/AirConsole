#include "Plugin.h"
#include "MeterBallistics.h"
#include "OutputMeter.h"

namespace {
const juce::Colour cream{0xfff4eddb}, ink{0xff252b29}, gold{0xffd7ac61}, muted{0xff858b80};
class Look final : public juce::LookAndFeel_V4 {
public:
    Look() {
        setColour(juce::Slider::textBoxTextColourId, cream);
        setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        setColour(juce::TextEditor::highlightColourId, gold.withAlpha(.4f));
    }
    void drawRotarySlider(juce::Graphics& g,int x,int y,int w,int h,float pos,float start,float end,juce::Slider&) override {
        auto r=juce::Rectangle<float>(static_cast<float>(x),static_cast<float>(y),static_cast<float>(w),static_cast<float>(h)).reduced(16);
        auto radius=juce::jmin(r.getWidth(),r.getHeight())*.5f;
        auto cx=r.getCentreX(), cy=r.getCentreY();
        juce::Path track, active;
        track.addCentredArc(cx,cy,radius,radius,0,start,end,true);
        active.addCentredArc(cx,cy,radius,radius,0,start,start+pos*(end-start),true);
        g.setColour(cream.withAlpha(.12f)); g.strokePath(track,juce::PathStrokeType(3));
        g.setColour(gold); g.strokePath(active,juce::PathStrokeType(3));
        auto dial=juce::Rectangle<float>(radius*1.58f,radius*1.58f).withCentre({cx,cy});
        g.setColour(juce::Colours::black.withAlpha(.3f)); g.fillEllipse(dial.translated(0,5));
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff535a52),cx,cy-radius,ink,cx,cy+radius,false));
        g.fillEllipse(dial); g.setColour(cream.withAlpha(.15f)); g.drawEllipse(dial,1);
        const auto angle=start+pos*(end-start);
        g.setColour(gold);
        g.drawLine(cx+std::sin(angle)*radius*.48f,cy-std::cos(angle)*radius*.48f,
                   cx+std::sin(angle)*radius*.68f,cy-std::cos(angle)*radius*.68f,3);
    }
};

class ConsolePanel final : public juce::Component, private juce::Timer {
public:
    static constexpr int width=800, compactHeight=430, busHeight=924;

    explicit ConsolePanel(ConsoleProcessor& p)
        : processor(p), spectrum(p.spectrum), meter(p.busMeter) {
        setLookAndFeel(&look);
        for(size_t i=0;i<modeButtons.size();++i) {
            auto& button=modeButtons[i];
            button.setButtonText(modeNames[i]);
            button.setComponentID(modeIds[i]);
            button.setColour(juce::TextButton::buttonColourId,ink.brighter(.10f));
            button.setColour(juce::TextButton::buttonOnColourId,gold);
            button.setColour(juce::TextButton::textColourOffId,cream);
            button.setColour(juce::TextButton::textColourOnId,ink);
            button.onClick=[this,i] { modeAttachment->setValueAsCompleteGesture(static_cast<float>(i)); };
            addAndMakeVisible(button);
        }
        modeAttachment=std::make_unique<juce::ParameterAttachment>(*p.state.getParameter("mode"),
            [this](float value) { refreshMode(static_cast<int>(value)); });
        for(size_t i=0;i<knobs.size();++i) {
            auto& knob=knobs[i];
            knob.setName(knobNames[i]);
            knob.setComponentID(knobIds[i]);
            knob.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
            knob.setRotaryParameters(juce::MathConstants<float>::pi*1.25f,juce::MathConstants<float>::pi*2.75f,true);
            knob.setTextBoxStyle(juce::Slider::TextBoxBelow,false,90,22);
            addAndMakeVisible(knob);
            attachments[i]=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.state,knobIds[i],knob);
            knob.textFromValueFunction=[](double value) { return juce::String(value*100.,1)+" %"; };
            knob.valueFromTextFunction=[](const juce::String& text) { return text.getDoubleValue()/100.; };
            knob.setDoubleClickReturnValue(true,i==2?1.:.5);
            knob.updateText();
        }

        sizes.setComponentID("uiSize");
        sizes.addItemList({"Small (75%)","Medium (100%)","Large (125%)"},1);
        sizes.setSelectedId(p.uiSize.load(),juce::dontSendNotification);
        sizes.setColour(juce::ComboBox::backgroundColourId,ink);
        sizes.setColour(juce::ComboBox::textColourId,cream);
        sizes.onChange=[this] {
            processor.uiSize=sizes.getSelectedId();
            processor.updateHostDisplay(juce::AudioProcessor::ChangeDetails{}.withNonParameterStateChanged(true));
            if(sizeChanged) sizeChanged();
        };
        addAndMakeVisible(sizes);
        for(auto* component:std::array<juce::Component*,4>{&left,&right,&spectrum,&meter})
            addAndMakeVisible(*component);
        left.setComponentID("outputL");
        right.setComponentID("outputR");
        modeAttachment->sendInitialUpdate();
        processor.editorOpen=true;
        startTimerHz(30);
    }
    ~ConsolePanel() override {
        stopTimer();
        processor.editorOpen=false;
        setLookAndFeel(nullptr);
    }

    int logicalHeight() const { return selected==ConsoleProcessor::bus?busHeight:compactHeight; }
    std::function<void()> sizeChanged;

    void resized() override {
        sizes.setBounds(596,21,172,26);
        left.setBounds(32,94,360,127);
        right.setBounds(408,94,360,127);
        for(int i=0;i<3;++i) {
            const auto index=static_cast<size_t>(i);
            modeButtons[index].setBounds(152+i*170,242,164,34);
            knobs[index].setBounds(181+i*170,301,106,105);
        }
        spectrum.setBounds(32,428,736,236);
        meter.setBounds(32,680,736,216);
    }

    void paint(juce::Graphics& g) override {
        g.setGradientFill(juce::ColourGradient(cream,0,0,juce::Colour(0xffddd0af),0,100,false));
        g.fillRect(0,0,getWidth(),83);
        g.setColour(ink);
        g.fillRect(0,83,getWidth(),getHeight()-83);
        g.setColour(gold);
        g.fillRect(0,81,getWidth(),2);
        g.setColour(ink);
        g.setFont(juce::FontOptions(32.f).withStyle("Bold"));
        g.drawText("AirConsole",32,14,300,42,juce::Justification::centredLeft);
        g.setFont(juce::FontOptions(13.f));
        g.drawText("AIRWINDOWS  /  PURESTCONSOLE4",34,55,315,18,juce::Justification::centredLeft);
        g.setColour(cream.withAlpha(.75f));
        g.setFont(juce::FontOptions(13.f));
        g.drawText("CHA / BUS",32,242,100,34,juce::Justification::centredLeft);
        for(int i=0;i<3;++i)
            g.drawText(knobNames[static_cast<size_t>(i)],181+i*170,287,106,22,juce::Justification::centred);
        if(selected==ConsoleProcessor::bus) {
            g.setColour(gold.withAlpha(.42f));
            g.drawHorizontalLine(416,32.f,768.f);
        }
    }
private:
    void refreshMode(int next) {
        selected=next;
        for(int i=0;i<3;++i)
            modeButtons[static_cast<size_t>(i)].setToggleState(i==selected,juce::dontSendNotification);
        for(auto& knob:knobs) knob.setEnabled(selected!=ConsoleProcessor::dry);
        const bool showingBus=selected==ConsoleProcessor::bus;
        if(showingBus!=spectrum.isVisible()) {
            spectrum.clear();
            meter.clear();
        }
        spectrum.setVisible(showingBus);
        meter.setVisible(showingBus);
        if(sizeChanged) sizeChanged();
        repaint();
    }

    void timerCallback() override {
        const auto now=juce::Time::getMillisecondCounterHiRes();
        const auto elapsed=(now-lastUpdate)*.001;
        lastUpdate=now;
        left.setLevelDb(ballistics[0].advance(processor.takePeak(0),elapsed));
        right.setLevelDb(ballistics[1].advance(processor.takePeak(1),elapsed));
        if(spectrum.isVisible()) { spectrum.update(elapsed); meter.update(); }
        if(sizes.getSelectedId()!=processor.uiSize.load()) {
            sizes.setSelectedId(processor.uiSize.load(),juce::dontSendNotification);
            if(sizeChanged) sizeChanged();
        }
    }

    ConsoleProcessor& processor;
    Look look;
    static constexpr std::array modeNames{"Channel","No processing","Bus"};
    static constexpr std::array modeIds{"modeChannel","modeDry","modeBus"};
    static constexpr std::array knobNames{"Smooth","Pan","Fader"};
    static constexpr std::array knobIds{"smooth","pan","fader"};
    std::array<juce::TextButton,3> modeButtons;
    std::array<juce::Slider,3> knobs;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>,3> attachments;
    std::unique_ptr<juce::ParameterAttachment> modeAttachment;
    juce::ComboBox sizes;
    OutputMeter left{"L"},right{"R"};
    SpectrumDisplay spectrum;
    BusMeter meter;
    std::array<MeterBallistics,2> ballistics;
    double lastUpdate=juce::Time::getMillisecondCounterHiRes();
    int selected=-1;
};

class ConsoleEditor final : public juce::AudioProcessorEditor {
public:
    explicit ConsoleEditor(ConsoleProcessor& p):AudioProcessorEditor(p),processor(p),panel(p) {
        addAndMakeVisible(panel);
        panel.sizeChanged=[this] { fit(); };
        fit();
    }
private:
    void fit() {
        const double scale=processor.uiSize.load()==1?.75:processor.uiSize.load()==3?1.25:1.;
        panel.setTransform(juce::AffineTransform::scale(static_cast<float>(scale)));
        panel.setBounds(0,0,ConsolePanel::width,panel.logicalHeight());
        setSize(juce::roundToInt(ConsolePanel::width*scale),juce::roundToInt(panel.logicalHeight()*scale));
    }
    ConsoleProcessor& processor;
    ConsolePanel panel;
};
}

juce::AudioProcessorEditor* ConsoleProcessor::createEditor() { return new ConsoleEditor(*this); }
