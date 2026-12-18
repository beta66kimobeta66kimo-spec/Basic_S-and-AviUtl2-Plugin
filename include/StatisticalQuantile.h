#pragma once
#include <cmath>
#include <vector>
namespace DataModel {
inline double QuantileType7(const std::vector<double>& sorted, double p)
{
    const double h = static_cast<double>(sorted.size()-1)*p;
    const auto lo = static_cast<std::size_t>(std::floor(h));
    return std::lerp(sorted[lo],sorted[static_cast<std::size_t>(std::ceil(h))],h-lo);
}
}
