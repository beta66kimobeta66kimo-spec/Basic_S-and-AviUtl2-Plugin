#pragma once
#include <vector>
#include "PolarGeometry.h"
#include "ChartRenderer.h"

// Renderer draws provided polar geometry; it must not access FilterItems.
void DrawPolarSectors(ChartRenderer& renderer, const std::vector<PolarSector>& sectors, float centerX, float centerY);
