#pragma once
// Adapted from Airwindows PurestConsole4 (MIT).
#include <cstdint>
#include <cmath>

class PurestConsole4Engine {
public:
    PurestConsole4Engine() { reset(44100.); }
    void reset(double sampleRate);
    void setParameters(float mode,float smooth,float pan,float fader);
    void processReplacing(float** inputs,float** outputs,int sampleFrames);
    void processDoubleReplacing(double** inputs,double** outputs,int sampleFrames);
    double getSampleRate() const { return rate; }
private:
    double rate=44100.;
    float MDE=0.f,SMO=.5f,PAN=.5f,FAD=1.f;

	enum {
		bezierGainL_A,bezierGainL_B,bezierGainL_C,bezierGainL_Out,
		bezierGainR_A,bezierGainR_B,bezierGainR_C,bezierGainR_Out,
		bezier_cycle,
		bezier_total
	}; //control smoothing as basic use of bezier curves
	double bezier[bezier_total];
	enum {
		bip_dvLA, bip_dvLB, bip_dvLC, bip_dvLD, bip_pvLA, bip_pvLB, bip_pvLC, bip_pvLD,
		bip_dvRA, bip_dvRB, bip_dvRC, bip_dvRD, bip_pvRA, bip_pvRB, bip_pvRC, bip_pvRD,
		bip_total //each distortion section can have one of these, it stacks well
	}; //not remotely elliptic BLEP antialiasing, instead it is derivative BIP :D
	double bip[bip_total];

	uint32_t fpdL;
	uint32_t fpdR;
};
