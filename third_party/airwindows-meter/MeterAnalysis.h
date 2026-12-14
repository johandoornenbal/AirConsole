// Airwindows Meter analysis by Chris Johnson. See LICENSE.
// Extracted from the upstream double-precision processBlock. The host wrapper
// supplies stereo samples and consumes one complete measurement window at a time.
#pragma once
#include <cmath>

class AirwindowsMeterAnalysis {
public:
    struct Frame {
        float peakL, peakR, slewL, slewR, zeroL, zeroR;
        float beamSlewL, beamSlewR, beamRmsL, beamRmsR, beamZeroL, beamZeroR;
        float departureSlewL, departureSlewR, departureRmsL, departureRmsR, departureZeroL, departureZeroR;
    };

    void prepare(double rate) {
        *this = AirwindowsMeterAnalysis{};
        sampleRate = rate;
        windowSize = (1881.0 / 44100.0)*rate;
        zeroCrossScale = (1.0 / rate)*44100.0;
        beamLinePos = 1.0/rate;
        beamLineWeight = 1.618/rate;
    }

    bool push(double inputSampleL, double inputSampleR, Frame& frame) {
        using std::fabs;
        using std::sqrt;
        double currentslewL = (fabs(inputSampleL-previousLeft)/32000.0)*sampleRate;
        double currentslewR = (fabs(inputSampleR-previousRight)/32000.0)*sampleRate;
        if (currentslewL > slewLeft) slewLeft = currentslewL;
        if (currentslewR > slewRight) slewRight = currentslewR;
        previousLeft = inputSampleL;
        previousRight = inputSampleR;

        if (fabs(beamSlewL-currentslewL) < 0.2) beamSlewL = (beamSlewL*(1.0-beamLinePos)) + (currentslewL*beamLinePos);
        else beamSlewL = (beamSlewL*(1.0-beamLinePos));
        if (fabs(beamSlewR-currentslewR) < 0.2) beamSlewR = (beamSlewR*(1.0-beamLinePos)) + (currentslewR*beamLinePos);
        else beamSlewR = (beamSlewR*(1.0-beamLinePos));
        departureSlewL = (departureSlewL*(1.0-beamLineWeight)) + (fabs(beamSlewL-currentslewL)*beamLineWeight);
        departureSlewR = (departureSlewR*(1.0-beamLineWeight)) + (fabs(beamSlewR-currentslewR)*beamLineWeight);

        double rectifiedL = fabs(inputSampleL);
        double rectifiedR = fabs(inputSampleR);
        if (rectifiedL > peakLeft) peakLeft = rectifiedL;
        if (rectifiedR > peakRight) peakRight = rectifiedR;

        beamRMSL = (beamRMSL*(1.0-beamLinePos)) + (rectifiedL*beamLinePos);
        beamRMSR = (beamRMSR*(1.0-beamLinePos)) + (rectifiedR*beamLinePos);
        departureRMSL = (departureRMSL*(1.0-beamLineWeight)) + (fabs(fabs(beamRMSL)-holdPeakLeft)*beamLineWeight);
        departureRMSR = (departureRMSR*(1.0-beamLineWeight)) + (fabs(fabs(beamRMSR)-holdPeakRight)*beamLineWeight);

        zeroLeft += zeroCrossScale;
        if (longestZeroLeft < zeroLeft) longestZeroLeft = zeroLeft;
        if (wasPositiveL && inputSampleL < 0.0) {
            wasPositiveL = false;
            holdZeroLeft = zeroLeft;
            zeroLeft = 0.0;
        } else if (!wasPositiveL && inputSampleL > 0.0) {
            wasPositiveL = true;
            holdZeroLeft = zeroLeft;
            zeroLeft = 0.0;
        }
        zeroRight += zeroCrossScale;
        if (longestZeroRight < zeroRight) longestZeroRight = zeroRight;
        if (wasPositiveR && inputSampleR < 0.0) {
            wasPositiveR = false;
            holdZeroRight = zeroRight;
            zeroRight = 0.0;
        } else if (!wasPositiveR && inputSampleR > 0.0) {
            wasPositiveR = true;
            holdZeroRight = zeroRight;
            zeroRight = 0.0;
        }
        beamZeroL = (beamZeroL*(1.0-beamLinePos)) + (holdZeroLeft*beamLinePos);
        beamZeroR = (beamZeroR*(1.0-beamLinePos)) + (holdZeroRight*beamLinePos);
        departureZeroL = (departureZeroL*(1.0-beamLineWeight)) + (fabs(beamZeroL-holdZeroLeft)*beamLineWeight);
        departureZeroR = (departureZeroR*(1.0-beamLineWeight)) + (fabs(beamZeroR-holdZeroRight)*beamLineWeight);

        windowCount++;

        if (windowCount <= windowSize) return false;
        frame = {static_cast<float>(sqrt(peakLeft)), static_cast<float>(sqrt(peakRight)),
                 static_cast<float>(slewLeft), static_cast<float>(slewRight),
                 static_cast<float>(longestZeroLeft), static_cast<float>(longestZeroRight),
                 static_cast<float>(beamSlewL), static_cast<float>(beamSlewR),
                 static_cast<float>(beamRMSL), static_cast<float>(beamRMSR),
                 static_cast<float>(beamZeroL), static_cast<float>(beamZeroR),
                 static_cast<float>(departureSlewL), static_cast<float>(departureSlewR),
                 static_cast<float>(departureRMSL), static_cast<float>(departureRMSR),
                 static_cast<float>(departureZeroL), static_cast<float>(departureZeroR)};
        holdPeakLeft = peakLeft;
        holdPeakRight = peakRight;
        peakLeft = 0.0;
        peakRight = 0.0;
        slewLeft = 0.0;
        slewRight = 0.0; //reset our variables to do the RMS again
        zeroLeft = 0.0;
        zeroRight = 0.0;
        departureSlewL = 0.0;
        departureSlewR = 0.0;
        departureRMSL = 0.0;
        departureRMSR = 0.0;
        departureZeroL = 0.0;
        departureZeroR = 0.0;
        longestZeroLeft = 0.0;
        longestZeroRight = 0.0;
        windowCount = 0;
        return true;
    }

private:
    double sampleRate = 44100.0, windowSize = 1881.0;
    double zeroCrossScale = 1.0, beamLinePos = 1.0 / 44100.0, beamLineWeight = 1.618 / 44100.0;
    double peakLeft = 0.0;
    double peakRight = 0.0;
    double slewLeft = 0.0;
    double slewRight = 0.0;
    double previousLeft = 0.0;
    double previousRight = 0.0;
    double zeroLeft = 0.0;
    double zeroRight = 0.0;
    double holdZeroLeft = 0.0;
    double holdZeroRight = 0.0;
    double holdPeakLeft = 0.0;
    double holdPeakRight = 0.0;
    double longestZeroLeft = 0.0;
    double longestZeroRight = 0.0;
    double beamSlewL = 0.0;
    double beamSlewR = 0.0;
    double beamZeroL = 0.0;
    double beamZeroR = 0.0;
    double beamRMSL = 0.0;
    double beamRMSR = 0.0;
    double departureSlewL = 0.0;
    double departureSlewR = 0.0;
    double departureZeroL = 0.0;
    double departureZeroR = 0.0;
    double departureRMSL = 0.0;
    double departureRMSR = 0.0;
    bool wasPositiveL = false;
    bool wasPositiveR = false;
    int windowCount = 0;
};
