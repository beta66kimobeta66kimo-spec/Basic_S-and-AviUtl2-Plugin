// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "ScientificCalculus.h"
#include <complex>
#include <span>
#include <bit>

namespace ScientificData::Signal {
using namespace Calculus;
using Complex=std::complex<double>;
enum class Window {Rectangular,Hann,Hamming};
inline void transform(std::vector<Complex>& y,bool inverse,std::stop_token stop={}){
    size_t n=y.size();
    check(n>=2&&n<=1048576,"Transform budget");
    for(auto a:y){finiteValue(a.real());finiteValue(a.imag());}
    double direction=(inverse?2.:-2.)*std::numbers::pi;
    if(!std::has_single_bit(n)){
        check(n<=2048,"For more than 2048 samples use a power of two. No implicit padding.");
        std::vector<Complex> out(n);
        for(size_t k=0;k<n;k++){
            poll(stop);
            for(size_t j=0;j<n;j++)out[k]+=y[j]*std::polar(1.,direction*((j*k)%n)/n);
        }
        y.swap(out);
    }else{
        for(size_t k=1,j=0;k<n;k++){
            size_t b=n/2;
            while(j&b){j^=b;b>>=1;}
            j^=b;if(k<j)std::swap(y[k],y[j]);
        }
        for(size_t width=2;width<=n;width*=2){
            for(size_t k=0;k<width/2;k++){
                poll(stop);
                auto w=std::polar(1.,direction*k/width);
                for(size_t j=k;j<n;j+=width){
                    auto a=y[j],b=w*y[j+width/2];
                    y[j]=a+b;y[j+width/2]=a-b;
                }
            }
        }
    }
    for(auto& a:y){
        if(inverse)a/=double(n);
        finiteValue(a.real());finiteValue(a.imag());
    }
}
struct Bin {double hz,amplitude,psd;Complex coefficient;};
inline std::vector<Bin> spectrum(std::span<const double> x,double rate,Window window,std::stop_token stop={}){
    size_t n=x.size();
    check(n>=4&&n<=1048576&&finiteValue(rate)>0&&rate/n>0,"Invalid sample count or sampling rate");
    std::vector<Complex> y(n);Sum weight,power;
    for(size_t i=0;i<n;i++){
        poll(stop);
        double c=std::cos(2*std::numbers::pi*i/n);
        double w=window==Window::Rectangular?1.:window==Window::Hann?.5-.5*c:.54-.46*c;
        weight.add(w);power.add(w*w);y[i]=finiteValue(x[i])*w;
    }
    transform(y,false,stop);
    std::vector<Bin> out;out.reserve(n/2+1);
    for(size_t k=0;k<=n/2;k++){
        double factor=(k==0||2*k==n)?1:2;
        double a=std::abs(y[k]);
        out.push_back({k*(rate/n),finiteValue(factor*(a/weight.add(0))),
                       finiteValue(factor*(a/rate)*(a/power.add(0))),y[k]});
    }
    return out;
}
template<class Sink> void stft(std::span<const double> x,double rate,size_t n,size_t hop,Window w,Sink sink,std::stop_token stop={}){
    check(n>=4&&n<=x.size()&&hop&&hop<=n&&std::has_single_bit(n)&&1+(x.size()-n)/hop<=8000000/n,"STFT budget");
    for(size_t start=0;start<=x.size()-n;start+=hop){
        poll(stop);auto frame=spectrum(x.subspan(start,n),rate,w,stop);
        sink(start,frame);
    }
}
}
