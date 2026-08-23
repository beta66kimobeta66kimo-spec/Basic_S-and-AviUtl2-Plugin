#pragma once

#include <array>

#include "Color.h"

constexpr float kMeanComparisonEpsilon = 1.0e-5f;

enum class MeanSide { Above, Below };
enum class MeanPosition { Below, OnMean, Above };

struct AboveBelowMeanStyle
{
    bool enabled = false;
    float mean = 0.0f;
    Color aboveColor = Colors::Green;
    Color belowColor = Colors::Red;
};

struct MeanValuePoint { float x = 0.0f; float y = 0.0f; float value = 0.0f; };
struct MeanColoredSegment { float x0 = 0.0f; float y0 = 0.0f; float x1 = 0.0f; float y1 = 0.0f; MeanSide side = MeanSide::Above; };
struct MeanSegmentSplit { std::array<MeanColoredSegment, 2> segments{}; int count = 0; };

MeanSide ClassifyMeanSide(float value, float mean);
MeanPosition ClassifyMeanPosition(float value, float mean);
Color ResolveAboveBelowMeanColor(Color originalColor, float value, const AboveBelowMeanStyle& style);
Color ResolveAboveBelowMeanSideColor(Color originalColor, MeanSide side, const AboveBelowMeanStyle& style);
MeanSegmentSplit SplitLineSegmentAtMean(const MeanValuePoint& start, const MeanValuePoint& end, float mean);
