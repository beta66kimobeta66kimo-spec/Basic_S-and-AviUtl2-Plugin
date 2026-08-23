#pragma once

#include "Color.h"
#include "ImagePlacement.h"
#include <string>

class ChartBackground
{
public:
    void SetVisible(bool visible);
    bool IsVisible() const;

    void SetFillColor(const Color& color);
    const Color& GetFillColor() const;
    void SetOpacity(int opacity);
    int GetOpacity() const;

    void SetBorderColor(const Color& color);
    const Color& GetBorderColor() const;

    void SetBorderThickness(float thickness);
    float GetBorderThickness() const;
    void SetBorderOpacity(int opacity);
    int GetBorderOpacity() const;
    void SetImage(bool enabled, std::wstring path,
        BackgroundImageFitMode fitMode, double opacity, double scale);
    bool IsImageEnabled() const;
    const std::wstring& GetImagePath() const;
    BackgroundImageFitMode GetImageFitMode() const;
    double GetImageOpacity() const;
    double GetImageScale() const;
private:
    bool visible = false;

    Color fillColor = Colors::White;
    Color borderColor = Colors::Black;

    float borderThickness = 1.0f;

    int opacity = 100;
    int borderOpacity = 100;
    bool imageEnabled = false;
    std::wstring imagePath;
    BackgroundImageFitMode imageFitMode = BackgroundImageFitMode::Fit;
    double imageOpacity = 100.0;
    double imageScale = 100.0;
};
