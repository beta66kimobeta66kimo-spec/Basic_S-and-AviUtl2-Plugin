#pragma once
#include <algorithm>
#include <numeric>
#include <vector>
namespace DataModel {
inline std::vector<double> AverageRanks(const std::vector<double>& values)
    {std::vector<std::size_t> order(values.size());std::iota(order.begin(),order.end(),0);
     std::stable_sort(order.begin(),order.end(),[&](auto a,auto b){return values[a]<values[b];});
     std::vector<double> result(values.size());std::size_t begin=0;
     while(begin<order.size()){std::size_t end=begin+1;while(end<order.size()&&
       values[order[end]]==values[order[begin]])++end;
       const double rank=(static_cast<double>(begin+1)+static_cast<double>(end))/2.0;
       for(std::size_t i=begin;i<end;++i)result[order[i]]=rank;begin=end;}return result;}
}
