// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "MindMapDocument.h"
#include <algorithm>
#include <array>
#include <cmath>
namespace MindMap {
// Estimate for opaque COLORREF fills only. No image, table or canvas inference.
inline double SampledContrast(const NodeStyle& style) {
    static const auto linear=[]{
        std::array<double,256> values{};
        for(int i=0;i<256;++i){
            const double v=i/255.;
            values[i]=v<=.04045?v/12.92:std::pow((v+.055)/1.055,2.4);
        }
        return values;
    }();
    auto luminance=[](unsigned start,unsigned end,int step){
        auto channel=[&](int shift){
            return linear[(((start>>shift)&255)*(256-step)+((end>>shift)&255)*step+128)/256];
        };
        return .2126*channel(0)+.7152*channel(8)+.0722*channel(16);
    };
    const double text=luminance(style.textColor,style.textColor,0);
    double worst=21.;
    for(int i=0;i<=(style.gradient?256:0);++i){
        const double bg=luminance(style.fillColor,style.gradientEnd,i);
        worst=(std::min)(worst,((std::max)(text,bg)+.05)/((std::min)(text,bg)+.05));
    }
    return worst;
}
}
