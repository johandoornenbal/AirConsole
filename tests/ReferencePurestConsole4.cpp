#include <set>
#include <string>
#include <cmath>
#include <array>
#include <iostream>
#include <stdexcept>
#include <type_traits>
#include "audioeffectx.h"
#define private public
#include "../third_party/airwindows/PurestConsole4/PurestConsole4.h"
#undef private
#include "../third_party/airwindows/PurestConsole4/PurestConsole4.cpp"
#include "../third_party/airwindows/PurestConsole4/PurestConsole4Proc.cpp"
#include "PurestConsole4Engine.h"

template<class Sample>
void compare(double rate,float mode) {
    PurestConsole4 upstream(nullptr);
    upstream.setSampleRate(rate);
    upstream.fpdL=0x12345678u;
    upstream.fpdR=0x87654321u;
    PurestConsole4Engine engine;
    engine.reset(rate);
    std::array<Sample,1025> left{},right{},expectedL{},expectedR{};
    for(int block=0;block<40;++block) {
        const auto smooth=block<15?.5f:.23f;
        const auto pan=block<20?.5f:.19f;
        const auto fader=block<25?1.f:.74f;
        engine.setParameters(mode,smooth,pan,fader);
        upstream.setParameter(kParamMDE,mode);
        upstream.setParameter(kParamSMO,smooth);
        upstream.setParameter(kParamPAN,pan);
        upstream.setParameter(kParamFAD,fader);
        const auto size=std::array<int,4>{1,37,512,1025}[static_cast<size_t>(block%4)];
        for(int i=0;i<size;++i) {
            left[i]=expectedL[i]=block<3?Sample{}:static_cast<Sample>(1.15*std::sin((block*1025+i)*.023));
            right[i]=expectedR[i]=block<3?Sample{}:static_cast<Sample>(.24*std::cos((block*1025+i)*.047));
        }
        Sample* actual[]{left.data(),right.data()};
        Sample* expected[]{expectedL.data(),expectedR.data()};
        if constexpr(std::is_same_v<Sample,float>) {
            engine.processReplacing(actual,actual,size);
            upstream.processReplacing(expected,expected,size);
        } else {
            engine.processDoubleReplacing(actual,actual,size);
            upstream.processDoubleReplacing(expected,expected,size);
        }
        for(int channel=0;channel<2;++channel)
            for(int i=0;i<size;++i)
                if(!std::isfinite(actual[channel][i]) || actual[channel][i]!=expected[channel][i])
                    throw std::runtime_error("DSP differs from upstream");
    }
}
int main() try {
    for(auto rate:{44100.,48000.,96000.,192000.})
        for(auto mode:{0.f,.25f,.49f,.51f,.75f,1.f}) {
            compare<float>(rate,mode);
            compare<double>(rate,mode);
        }
    std::cout<<"48 exact PurestConsole4 reference comparisons passed\n";
} catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
