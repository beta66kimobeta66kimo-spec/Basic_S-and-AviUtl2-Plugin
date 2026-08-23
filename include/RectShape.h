#pragma once
#include "Drawable.h"
#include "Color.h"

class ChartRenderer;

class RectShape : public Drawable
{
public:
    void SetPosition(float x, float y);
    void SetSize(float width, float height);
    void SetColor(const Color& color);

    void Draw(ChartRenderer& renderer) override;
    void SetBounds(
    float x,
    float y,
    float width,
    float height
);
private:
    float x = 0.0f;
    float y = 0.0f;

    float width = 100.0f;
    float height = 100.0f;

    Color color = Colors::White;
};
