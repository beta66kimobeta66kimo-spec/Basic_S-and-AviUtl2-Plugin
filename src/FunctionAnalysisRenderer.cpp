#include "FunctionAnalysisRenderer.h"

#include "ChartRenderer.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace
{
bool ClipLine(const PlotArea& plot, float& x0, float& y0,
    float& x1, float& y1) noexcept
{
    const float left = plot.x, right = plot.x + plot.width;
    const float top = plot.y, bottom = plot.y + plot.height;
    const float dx = x1 - x0, dy = y1 - y0;
    float enter = 0.0f, leave = 1.0f;
    auto edge = [&](float p, float q)
    {
        if (std::abs(p) <= 1.0e-12f) return q >= 0.0f;
        const float value = q / p;
        if (p < 0.0f) enter = (std::max)(enter, value);
        else leave = (std::min)(leave, value);
        return enter <= leave;
    };
    if (!edge(-dx, x0 - left) || !edge(dx, right - x0) ||
        !edge(-dy, y0 - top) || !edge(dy, bottom - y0)) return false;
    const float sourceX = x0, sourceY = y0;
    x0 = sourceX + enter * dx; y0 = sourceY + enter * dy;
    x1 = sourceX + leave * dx; y1 = sourceY + leave * dy;
    return true;
}
}

void DrawFunctionAnalysisPresentation(ChartRenderer& renderer,
    const PlotArea& plot, const CartesianNumericMapper& mapper,
    const MathematicalAnalysisState& analysis,
    const MathematicalAnalysisResult& result,
    const FunctionAnalysisRenderStyle& style)
{
    if (!mapper.IsValid()) return;
    if (analysis.integralEnabled && result.integralValid &&
        result.integralSamples.size() >= 2)
    {
        const auto baseline = mapper.MapY(0.0);
        if (baseline)
        {
            for (std::size_t index = 1;
                index < result.integralSamples.size(); ++index)
            {
                const auto& a = result.integralSamples[index - 1];
                const auto& b = result.integralSamples[index];
                const auto ax = mapper.MapX(a.x), ay = mapper.MapY(a.y);
                const auto bx = mapper.MapX(b.x), by = mapper.MapY(b.y);
                if (!ax || !ay || !bx || !by) continue;
                renderer.DrawTriangle(static_cast<float>(*ax),
                    static_cast<float>(*baseline), static_cast<float>(*ax),
                    static_cast<float>(*ay), static_cast<float>(*bx),
                    static_cast<float>(*by), style.integralColor);
                renderer.DrawTriangle(static_cast<float>(*ax),
                    static_cast<float>(*baseline), static_cast<float>(*bx),
                    static_cast<float>(*by), static_cast<float>(*bx),
                    static_cast<float>(*baseline), style.integralColor);
            }
        }
    }
    if (analysis.tangentEnabled && result.tangent.valid)
    {
        const double xSpan = mapper.x.maximum - mapper.x.minimum;
        const double ySpan = mapper.y.maximum - mapper.y.minimum;
        const double magnitude = (std::max)(1.0 / (std::max)(xSpan, 1.0e-12),
            std::abs(result.tangent.slope) / (std::max)(ySpan, 1.0e-12));
        const double extent = 2.0 / magnitude;
        const auto x0 = mapper.MapX(result.tangent.pointX - extent);
        const auto y0 = mapper.MapY(result.tangent.pointY -
            result.tangent.slope * extent);
        const auto x1 = mapper.MapX(result.tangent.pointX + extent);
        const auto y1 = mapper.MapY(result.tangent.pointY +
            result.tangent.slope * extent);
        if (x0 && y0 && x1 && y1)
        {
            float left = static_cast<float>(*x0), top = static_cast<float>(*y0);
            float right = static_cast<float>(*x1), bottom = static_cast<float>(*y1);
            if (ClipLine(plot, left, top, right, bottom))
                renderer.DrawLine(left, top, right, bottom,
                    style.lineWidth, style.tangentColor);
        }
    }
    if (analysis.pointEnabled && result.pointValid)
    {
        const auto x = mapper.MapX(result.pointX);
        const auto y = mapper.MapY(result.value);
        if (x && y)
        {
            const float radius = (std::max)(style.pointRadius, 1.0f);
            renderer.DrawRectangle(static_cast<float>(*x) - radius,
                static_cast<float>(*y) - radius,
                static_cast<float>(*x) + radius,
                static_cast<float>(*y) + radius, style.pointColor);
        }
    }
}
