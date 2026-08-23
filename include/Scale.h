#pragma once

class Scale
{
public:

    void SetRange(
        float minimum,
        float maximum
    );

    void SetArea(
        float y,
        float height
    );

    float ValueToY(float value) const;

    float RatioToY(float ratio) const;


    float GetTop() const;
    float GetHeight() const;
    float GetMinimum() const;
    float GetMaximum() const;
private:

    float minimum = 0.0f;
    float maximum = 100.0f;

    float top = 0.0f;
    float height = 100.0f;
};
