#pragma once

#include "Component.h"
#include "Color.h"
#include <vector>

class ChartRenderer;

class Axis : public Component
{
public:
    void SetStart(float x, float y);
    void SetEnd(float x, float y);

    void SetTickCount(int count);
    void SetTickLength(float length);

    void SetThickness(float thickness);
    void SetColor(const Color& color);
    void SetOpacity(int opacity);
    void SetTickDirection(float direction);
    void SetNormalizedTickPositions(const std::vector<float>& positions);
    void ClearNormalizedTickPositions();

    void Draw(ChartRenderer& renderer) override;
    void SetVisible(bool visible);
    void SetTicksVisible(bool visible);
    void SetTickColor(const Color& color);
    void SetTickThickness(float thickness);

    bool IsVisible() const;
    bool AreTicksVisible() const;
    float GetTickLength() const;
    float GetTickDirection() const;
    Color GetColor() const;
    int GetOpacity() const;
    float GetBaselineY() const;
    float GetBaselineX() const;
    const std::vector<float>& GetNormalizedTickPositions() const;
    
private:
    float x1 = 0.0f;
    float y1 = 0.0f;

    float x2 = 100.0f;
    float y2 = 0.0f;

    int tickCount = 5;
    float tickLength = 10.0f;

    float thickness = 2.0f;

   Color color = Colors::White;
   int opacity = 100;

   bool visible = true;
   bool ticksVisible = true;
   Color tickColor = Colors::White;
   float tickThickness = 2.0f;
   float tickDirection = 1.0f;
   std::vector<float> normalizedTickPositions;
   bool usesCustomTickPositions = false;
};
