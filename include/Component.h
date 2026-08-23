#pragma once
#include "PlotArea.h"
#include "Drawable.h"

class Component : public Drawable
{
public:
    virtual ~Component() = default;

    void SetPosition(float x, float y);
    void SetSize(float width, float height);
    virtual void SetBounds(const PlotArea& plotArea);
protected:
    float x = 0.0f;
    float y = 0.0f;

    float width = 0.0f;
    float height = 0.0f;
};
