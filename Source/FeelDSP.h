// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <complex>

namespace feel {
constexpr double pi = 3.1415926535897932384626433832795;
constexpr int bands = 6;
constexpr std::array<double, bands> centers {18, 65, 280, 2800, 12000, 40000};
constexpr std::array<float, bands> ranges {6, 9, 9, 9, 9, 6};
inline double amplitude(double db) { return std::pow(10.0, db / 20.0); }

struct Coeff { double b0=1, b1=0, b2=0, a1=0, a2=0; };
inline Coeff between(const Coeff& a, const Coeff& b, double x) {
    return {a.b0+(b.b0-a.b0)*x,a.b1+(b.b1-a.b1)*x,a.b2+(b.b2-a.b2)*x,
            a.a1+(b.a1-a.a1)*x,a.a2+(b.a2-a.a2)*x};
}

// Gentle first-order BLT shelves. Centre is the half-gain frequency.
inline Coeff shelf(double fs, double f, double db, bool high) {
    const double g=amplitude(db), p=std::sqrt(g), k=std::tan(pi*std::clamp(f,1.0,fs*0.45)/fs);
    if (high) {
        const double a=p*k; return {(g+a)/(1+a),(a-g)/(1+a),0,(a-1)/(a+1),0};
    }
    const double a=k/p; return {(1+g*a)/(1+a),(g*a-1)/(1+a),0,(a-1)/(a+1),0};
}

// Map a 40 kHz analog first-order shelf into the digitally available band.
// Match analog magnitude at Nyquist and half Nyquist. Unlike clamping
// frequency to just below Nyquist, this retains a subtle audible slope.
inline Coeff airRiser(double fs, double db) {
    if (std::abs(db)<1e-8) return {};
    const double g=amplitude(db), p=40000.0*std::sqrt(g);
    auto power=[&](double f) { const double x=f/p; return (1+g*g*x*x)/(1+x*x); };
    const double ny=power(fs*0.5), mid=power(fs*0.25);
    const double r=(mid-1)/(ny-mid);
    if (!(r>0) || !std::isfinite(r)) return {};
    const double pole=1/std::sqrt(r), h=std::sqrt(ny);
    return {(pole+h)/(pole+1),(pole-h)/(pole+1),0,(pole-1)/(pole+1),0};
}

inline Coeff bell(double fs,double f,double db,double q) {
    const double A=std::pow(10.0,db/40.0), w=2*pi*std::clamp(f,1.0,fs*0.45)/fs;
    const double c=std::cos(w), alpha=std::sin(w)/(2*q), a0=1+alpha/A;
    return {(1+alpha*A)/a0,-2*c/a0,(1-alpha*A)/a0,-2*c/a0,(1-alpha/A)/a0};
}
inline Coeff design(int band,double fs,double db) {
    if (std::abs(db)<1e-8) return {};
    switch (band) {
        case 0: return shelf(fs,centers[0],db,false);
        case 1: return shelf(fs,centers[1],db,false);
        case 2: return bell(fs,centers[2],db,.70);
        case 3: return bell(fs,centers[3],db,.80);
        case 4: return shelf(fs,centers[4],db,true);
        case 5: return airRiser(fs,db);
        default: return {};
    }
}
inline double response(const Coeff& c,double fs,double f) {
    const auto z=std::polar(1.0,-2*pi*f/fs), z2=z*z;
    return 20*std::log10(std::max(1e-15,std::abs((c.b0+c.b1*z+c.b2*z2)/(1.0+c.a1*z+c.a2*z2))));
}
inline double response(const std::array<float,bands>& g,double fs,double f) {
    double sum=0; for(int i=0;i<bands;++i) sum+=response(design(i,fs,g[i]),fs,f); return sum;
}
struct Filter {
    double z1=0,z2=0;
    double tick(double x,const Coeff& c) {
        const double y=c.b0*x+z1;
        z1=c.b1*x-c.a1*y+z2; z2=c.b2*x-c.a2*y;
        if(std::abs(z1)<1e-28) z1=0;
        if(std::abs(z2)<1e-28) z2=0;
        return y;
    }
};
class Engine {
    static constexpr int stride=16;
    double fs=48000, gainAlpha=.01, outputAlpha=.001, bypassAlpha=.001;
    struct Band { double gain=0,target=0; Coeff from{},to{},current{}; std::array<Filter,2> filters; };
    std::array<Band,bands> band;
    int phase=0;
    double output=1,outputTarget=1,wet=1,wetTarget=1;
public:
    void prepare(double rate,const std::array<float,bands>& initial={},float trim=0,bool bypass=false) {
        fs=std::max(8000.0,rate); phase=0;
        gainAlpha=1-std::exp(-stride/(fs*.035));
        outputAlpha=1-std::exp(-1/(fs*.025)); bypassAlpha=1-std::exp(-1/(fs*.008));
        output=outputTarget=amplitude(trim); wet=wetTarget=bypass?0:1;
        for(int i=0;i<bands;++i) {
            band[i]={}; auto& b=band[i]; b.gain=b.target=initial[i];
            b.from=b.to=b.current=design(i,fs,initial[i]);
        }
    }
    void targets(const std::array<float,bands>& values,float trim,bool bypass) {
        for(int i=0;i<bands;++i) band[i].target=std::clamp(values[i],-ranges[i],ranges[i]);
        outputTarget=amplitude(std::clamp(trim,-18.0f,18.0f)); wetTarget=bypass?0:1;
    }
    // Call once per frame, then tick once per channel. No allocation, locks or lookahead.
    void advance() {
        if(phase==0) for(int i=0;i<bands;++i) {
            auto& b=band[i]; b.from=b.current;
            b.gain+=(b.target-b.gain)*gainAlpha;
            if(std::abs(b.gain-b.target)<1e-6) b.gain=b.target;
            b.to=design(i,fs,b.gain);
        }
        const double t=double(phase+1)/stride;
        for(auto& b:band) b.current=between(b.from,b.to,t);
        phase=(phase+1)%stride;
        output+=(outputTarget-output)*outputAlpha; wet+=(wetTarget-wet)*bypassAlpha;
        if(std::abs(outputTarget-output)<1e-9) output=outputTarget;
        if(std::abs(wetTarget-wet)<1e-9) wet=wetTarget;
    }
    float tick(int channel,float input) {
        double x=input; for(auto& b:band) x=b.filters[channel].tick(x,b.current);
        return (float)(input+(x*output-input)*wet);
    }
};
} // namespace feel
