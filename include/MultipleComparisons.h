#pragma once
#include <algorithm>
#include <cmath>
#include <numeric>
#include <stdexcept>
#include <vector>

namespace Statistics {
struct AdjustedP { double bonferroni,holm,bh; };
// Pass the estimable tests from one predeclared family, in caller order.
inline std::vector<AdjustedP> AdjustFamily(const std::vector<double>& p){
    for(double x:p)if(!std::isfinite(x)||x<0||x>1)
        throw std::invalid_argument("Invalid probability in comparison family");
    const size_t m=p.size();
    std::vector<size_t> order(m);
    std::iota(order.begin(),order.end(),0);
    std::stable_sort(order.begin(),order.end(),[&](size_t a,size_t b){return p[a]<p[b];});
    std::vector<AdjustedP> out(m);
    double h=0,b=1;
    for(size_t i=0;i<m;++i){
        auto j=order[i];
        h=(std::max)(h,p[j]*(m-i));
        out[j]={(std::min)(1.,p[j]*m),(std::min)(1.,h),0};
    }
    for(size_t i=m;i>0;--i){
        auto j=order[i-1];
        b=(std::min)(b,p[j]*m/i);
        out[j].bh=b;
    }
    return out;
}
}
