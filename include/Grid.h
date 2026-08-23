#pragma once

#include "Component.h"
#include "Color.h"
#include "TickGenerator.h"
#include <vector>
class ChartRenderer;

class Grid : public Component
{
public:
    void SetRows(int rows);
    void SetColumns(int columns);

    void SetColor(const Color& color);
    void SetThickness(float thickness);
    void SetVisible(bool visible);
    void SetOpacity(int opacity);
    bool IsVisible() const;
    

    

    int GetRows() const;
    int GetColumns() const;
    int GetOpacity() const;
    Color GetColor() const;
    float GetThickness() const;

    void Draw(ChartRenderer& renderer) override;
    void SetHorizontalLines(
    const std::vector<float>& positions
);
    const std::vector<float>& GetHorizontalLines() const;
    void SetNormalizedVerticalLines(const std::vector<float>& positions);
    void ClearNormalizedVerticalLines();
private:
    std::vector<float> horizontalLines;
    std::vector<float> normalizedVerticalLines;
    bool usesCustomVerticalLines = false;
    TickGenerator tickGenerator;
    int rows = 5;
    int columns = 5;

    Color color = Colors::White;

   float thickness = 1.0f;
int opacity = 100;
bool visible = true;
};
