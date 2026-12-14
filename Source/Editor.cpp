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
        setColour(juce::TooltipWindow::backgroundColourId, cream);
        setColour(juce::TooltipWindow::textColourId, ink);
        setColour(juce::TooltipWindow::outlineColourId, gold);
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
    void drawLinearSlider(juce::Graphics& g,int x,int y,int w,int h,float sliderPos,float minimum,float maximum,
                          juce::Slider::SliderStyle style,juce::Slider& slider) override {
        if(style!=juce::Slider::LinearVertical) {
            LookAndFeel_V4::drawLinearSlider(g,x,y,w,h,sliderPos,minimum,maximum,style,slider);
            return;
        }

        const float railX=static_cast<float>(x)+static_cast<float>(w)*.63f;
        const float top=static_cast<float>(y),bottom=static_cast<float>(y+h);
        const float opacity=slider.isEnabled()?1.f:.38f;
        g.setColour(juce::Colours::black.withAlpha(.65f));
        g.fillRoundedRectangle(railX-3,top,6,bottom-top,3);
        g.setColour(gold.withAlpha(.55f*opacity));
        g.fillRoundedRectangle(railX-1,sliderPos,2,bottom-sliderPos,1);
        g.setFont(juce::FontOptions(10.f));
        for(int tick=0;tick<=20;++tick) {
            const float lineY=top+(bottom-top)*static_cast<float>(tick)/20.f;
            const bool labelled=tick%5==0;
            g.setColour(cream.withAlpha((labelled?.55f:.22f)*opacity));
            g.drawLine(railX-15,lineY,railX-(labelled?7.f:11.f),lineY,1);
            if(labelled)
                g.drawText(juce::String(100-tick*5),juce::roundToInt(railX)-46,juce::roundToInt(lineY)-7,
                           26,14,juce::Justification::centredRight);
        }

        const juce::Rectangle<float> cap{railX-18,sliderPos-11,36,22};
        g.setColour(juce::Colours::black.withAlpha(.42f));
        g.fillRoundedRectangle(cap.translated(0,2),4);
        g.setGradientFill(juce::ColourGradient(cream.withAlpha(opacity),0,cap.getY(),
                                              gold.withAlpha(opacity),0,cap.getBottom(),false));
        g.fillRoundedRectangle(cap,4);
        g.setColour(ink.withAlpha(.66f*opacity));
        g.drawHorizontalLine(juce::roundToInt(sliderPos),cap.getX()+5,cap.getRight()-5);
    }

};

class ConsolePanel final : public juce::Component, private juce::Timer {
public:
    static constexpr int mainWidth=800, faderWidth=112, width=mainWidth+faderWidth;
    static constexpr int compactHeight=470, busHeight=964;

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
            knob.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
            knob.setRotaryParameters(juce::MathConstants<float>::pi*1.25f,juce::MathConstants<float>::pi*2.75f,true);
            knob.setTextBoxStyle(juce::Slider::TextBoxBelow,false,90,22);
            bindSlider(knob,knobNames[i],knobIds[i],.5,attachments[i]);
        }
        fader.setSliderStyle(juce::Slider::LinearVertical);
        fader.setTextBoxStyle(juce::Slider::TextBoxBelow,false,72,24);
        bindSlider(fader,"Fader","fader",1.,faderAttachment);

        for(auto* blend:{&channelBlend,&busBlend}) {
            blend->setSliderStyle(juce::Slider::LinearHorizontal);
            blend->setTextBoxStyle(juce::Slider::TextBoxRight,false,48,22);
            blend->setColour(juce::Slider::trackColourId,gold.withAlpha(.65f));
            blend->setColour(juce::Slider::thumbColourId,gold);
        }
        bindSlider(channelBlend,"Channel Blend","channelBlend",0.,channelBlendAttachment,true);
        bindSlider(busBlend,"Bus Blend","busBlend",1.,busBlendAttachment,true);
        channelBlend.setTooltip("0.00 is full Channel processing. Move toward 0.50 to blend in dry signal and"
                                " tuck a driven channel farther back in the stereo image. Use Fader to lower the level.");
        busBlend.setTooltip("1.00 is full Bus processing. Move toward 0.50 to blend in dry signal, loosen the"
                            " console glue and bring the mix a little forward.");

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
        for(size_t i=0;i<modeButtons.size();++i)
            modeButtons[i].setBounds(152+static_cast<int>(i)*170,242,164,34);
        for(size_t i=0;i<knobs.size();++i)
            knobs[i].setBounds(262+static_cast<int>(i)*170,341,106,105);
        channelBlend.setBounds(152,284,164,26);
        busBlend.setBounds(492,284,164,26);
        fader.setBounds(mainWidth+8,55,faderWidth-16,getHeight()-71);
        spectrum.setBounds(32,468,736,236);
        meter.setBounds(32,720,736,216);
    }

    void paint(juce::Graphics& g) override {
        g.setGradientFill(juce::ColourGradient(cream,0,0,juce::Colour(0xffddd0af),0,100,false));
        g.fillRect(0,0,getWidth(),83);
        g.setColour(ink);
        g.fillRect(0,83,getWidth(),getHeight()-83);
        g.setColour(gold);
        g.fillRect(0,81,mainWidth,2);
        g.setColour(ink.darker(.25f));
        g.fillRect(mainWidth,0,faderWidth,getHeight());
        g.setColour(gold.withAlpha(.5f));
        g.drawVerticalLine(mainWidth,0.f,static_cast<float>(getHeight()));
        g.setColour(cream);
        g.setFont(juce::FontOptions(13.f).withStyle("Bold"));
        g.drawText("FADER",mainWidth,21,faderWidth,26,juce::Justification::centred);
        g.setColour(ink);
        g.setFont(juce::FontOptions(32.f).withStyle("Bold"));
        g.drawText("AirConsole",32,14,300,42,juce::Justification::centredLeft);
        g.setFont(juce::FontOptions(13.f));
        g.drawText("AIRWINDOWS  /  PURESTCONSOLE4",34,55,315,18,juce::Justification::centredLeft);
        g.setColour(cream.withAlpha(.75f));
        g.setFont(juce::FontOptions(13.f));
        g.drawText("CHA / BUS",32,242,100,34,juce::Justification::centredLeft);
        g.drawText("BLEND",32,284,100,26,juce::Justification::centredLeft);
        for(size_t i=0;i<knobNames.size();++i)
            g.drawText(knobNames[i],262+static_cast<int>(i)*170,327,106,22,juce::Justification::centred);
        if(selected==ConsoleProcessor::bus) {
            g.setColour(gold.withAlpha(.42f));
            g.drawHorizontalLine(456,32.f,768.f);
        }
    }
private:
    using SliderAttachment=juce::AudioProcessorValueTreeState::SliderAttachment;
    void bindSlider(juce::Slider& slider,const char* name,const char* id,double reset,
                    std::unique_ptr<SliderAttachment>& attachment,bool raw=false) {
        slider.setName(name);
        slider.setComponentID(id);
        addAndMakeVisible(slider);
        attachment=std::make_unique<SliderAttachment>(processor.state,id,slider);
        slider.textFromValueFunction=[raw](double value) { return raw?juce::String(value,2):juce::String(value*100.,1)+" %"; };
        slider.valueFromTextFunction=[raw](const juce::String& text) { return text.getDoubleValue()/(raw?1.:100.); };
        slider.setDoubleClickReturnValue(true,reset);
        slider.updateText();
    }

    void refreshMode(int next) {
        selected=next;
        for(int i=0;i<3;++i)
            modeButtons[static_cast<size_t>(i)].setToggleState(i==selected,juce::dontSendNotification);
        for(auto& knob:knobs) knob.setEnabled(selected!=ConsoleProcessor::dry);
        fader.setEnabled(selected!=ConsoleProcessor::dry);
        channelBlend.setEnabled(selected==ConsoleProcessor::channel);
        busBlend.setEnabled(selected==ConsoleProcessor::bus);
        channelBlend.setAlpha(channelBlend.isEnabled()?1.f:.55f);
        busBlend.setAlpha(busBlend.isEnabled()?1.f:.55f);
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
    static constexpr std::array knobNames{"Smooth","Pan"};
    static constexpr std::array knobIds{"smooth","pan"};
    std::array<juce::TextButton,3> modeButtons;
    std::array<juce::Slider,2> knobs;
    juce::Slider fader,channelBlend,busBlend;
    std::array<std::unique_ptr<SliderAttachment>,2> attachments;
    std::unique_ptr<SliderAttachment> faderAttachment,channelBlendAttachment,busBlendAttachment;
    std::unique_ptr<juce::ParameterAttachment> modeAttachment;
    juce::ComboBox sizes;
    OutputMeter left{"L"},right{"R"};
    SpectrumDisplay spectrum;
    BusMeter meter;
    std::array<MeterBallistics,2> ballistics;
    double lastUpdate=juce::Time::getMillisecondCounterHiRes();
    int selected=-1;
    juce::TooltipWindow tooltip{this,600};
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
