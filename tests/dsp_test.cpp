// SPDX-License-Identifier: AGPL-3.0-only
#include "../Source/FeelDSP.h"
#include <iostream>
#include <cassert>
#include <random>
int main() {
    using namespace feel;
    for(double fs: {44100.,48000.,88200.,96000.,192000.}) {
        for(int b=0;b<bands;++b) {
            for(float gain: {-ranges[b],0.f,ranges[b]}) {
                auto c=design(b,fs,gain);
                for(int i=1;i<1000;++i) {
                    const double f=fs*.5*i/1000.;
                    double r=response(c,fs,f);
                    assert(std::isfinite(r) && std::abs(r)<=ranges[b]+.01);
                }
                std::complex<double> disc(c.a1*c.a1-4*c.a2,0);
                assert(std::abs((-c.a1+std::sqrt(disc))/2.0)<1);
                assert(std::abs((-c.a1-std::sqrt(disc))/2.0)<1);
                if(gain==0) assert(c.b0==1 && c.b1==0 && c.a1==0);
                if(b<5 && gain!=0) assert(std::abs(response(c,fs,centers[b])-gain*(b==2||b==3?1:.5))<.05);
            }
        }
        auto c=design(5,fs,6);
        std::cout << fs << " Hz: +6 dB Riser yields " << response(c,fs,10000) << " dB at 10k, "
                  << response(c,fs,20000) << " dB at 20k\n";
        Engine e; e.prepare(fs);
        std::mt19937 rng(113); std::uniform_real_distribution<float> d(-.25,.25);
        for(int n=0;n<100000;++n) { e.advance(); auto x=d(rng); assert(e.tick(0,x)==x); assert(e.tick(1,x)==x); }
        for(int n=0;n<200000;++n) {
            if(n%521==0) { std::array<float,bands> g; for(int b=0;b<bands;++b) g[b]=d(rng)*ranges[b]*4; e.targets(g,d(rng)*24,(n%1042)==0); }
            e.advance(); auto a=e.tick(0,d(rng)),b=e.tick(1,d(rng));
            assert(std::isfinite(a)&&std::isfinite(b)&&std::abs(a)<20&&std::abs(b)<20);
        }
        e.targets({},0,true);
        for(int n=0;n<fs;++n) { e.advance(); e.tick(0,0); e.tick(1,0); }
        e.advance(); assert(e.tick(0,.1f)==.1f);
    }
    std::cout<<"DSP tests passed: flat identity, filter response/stability, automated controls and bypass.\n";
}
