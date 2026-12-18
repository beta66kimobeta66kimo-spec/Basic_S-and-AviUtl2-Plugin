#pragma once
#include <algorithm>
#include <vector>
#include <cstdint>

namespace Application {
// Half-open rectangles in one immutable view. Rebind only by clearing on
// view replacement. Never carry positions to another permutation/revision.
struct GridRect {
    int top,left,bottom,right;
    bool operator==(const GridRect&) const = default;
    bool valid() const {return top>=0&&left>=0&&top<bottom&&left<right;}
    bool contains(int r,int c) const {return top<=r&&r<bottom&&left<=c&&c<right;}
    static GridRect span(int r,int c,int y,int x){
        return {(std::min)(r,y),(std::min)(c,x),(std::max)(r,y)+1,(std::max)(c,x)+1};
    }
};
class GridSelection {
    std::vector<GridRect> parts_;
    static void subtract(GridRect a,GridRect b,std::vector<GridRect>& result){
        const int t=(std::max)(a.top,b.top),l=(std::max)(a.left,b.left);
        const int y=(std::min)(a.bottom,b.bottom),x=(std::min)(a.right,b.right);
        if(t>=y||l>=x){result.push_back(a);return;}
        if(a.top<t)result.push_back({a.top,a.left,t,a.right});
        if(y<a.bottom)result.push_back({y,a.left,a.bottom,a.right});
        if(a.left<l)result.push_back({t,a.left,y,l});
        if(x<a.right)result.push_back({t,x,y,a.right});
    }
public:
    const auto& parts() const{return parts_;}
    void clear(){parts_.clear();}
    bool empty() const{return parts_.empty();}
    bool contains(int r,int c) const{
        for(auto a:parts_)if(a.contains(r,c))return true;
        return false;
    }
    std::uint64_t count() const{
        std::uint64_t n=0;
        for(auto a:parts_)n+=std::uint64_t(a.bottom-a.top)*(a.right-a.left);
        return n;
    }
    bool select(GridRect rect,bool toggle=false){
        if(!rect.valid())return false;
        if(!toggle){parts_.assign(1,rect);return true;}
        // Symmetric difference, independent of pointer sampling frequency.
        std::vector<GridRect> result,add{rect},next;
        for(auto old:parts_){
            subtract(old,rect,result);
            next.clear();
            for(auto a:add)subtract(a,old,next);
            add.swap(next);
            if(result.size()+add.size()>1024)return false;
        }
        result.insert(result.end(),add.begin(),add.end());
        parts_.swap(result);
        return true;
    }
};
}
