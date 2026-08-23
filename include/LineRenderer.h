#pragma once
#include "ChartRenderer.h"
#include "LineStyle.h"

// Line rendering helpers (Solid / Dashed / style dispatch)
// This is a thin refactor extraction; behavior is unchanged.

void DrawSolidLine(ChartRenderer& renderer, float x1, float y1, float x2, float y2, float thickness, Color color);
void DrawDashedLine(ChartRenderer& renderer, float x1, float y1, float x2, float y2, float thickness, Color color);
void DrawLineByStyle(ChartRenderer& renderer, LineStyle style, float x1, float y1, float x2, float y2, float thickness, Color color);
