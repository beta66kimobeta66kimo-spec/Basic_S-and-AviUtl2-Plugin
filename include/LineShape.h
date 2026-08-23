#pragma once

#include "Drawable.h"
#include "Color.h"

class ChartRenderer;

class LineShape : public Drawable
{
public:
    void SetStart(float x, float y);
    void SetEnd(float x, float y);

    void SetThickness(float thickness);
    void SetColor(const Color& color);

    void Draw(ChartRenderer& renderer) override;
    void SetLine(
      float x1,
      float y1,
      float x2,
      float y2
                );
private:
    float x1 = 0.0f;
    float y1 = 0.0f;

    float x2 = 0.0f;
    float y2 = 0.0f;

    float thickness = 1.0f;

    Color color = Colors::White;
};

