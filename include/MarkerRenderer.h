#pragma once

#include "ChartRenderer.h"
#include "Color.h"

enum class MarkerShape
{
	Circle = 0,
	Square,
	Triangle,
	Diamond,
	Cross,
};

// Draw a filled marker at (x,y) with given diameter and color.
// diameter: size in pixels (1..20)
void DrawMarker(ChartRenderer& renderer, MarkerShape shape, float x, float y, float diameter, Color color);
