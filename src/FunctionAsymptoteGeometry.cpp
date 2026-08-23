#include "FunctionAsymptoteGeometry.h"
#include "CartesianNumericMapper.h"

#include <cmath>

#if defined(_WIN32) && defined(_DEBUG)
#include <windows.h>
#endif

namespace
{
bool FiniteViewport(const FunctionAsymptoteViewport& viewport)
{
    return std::isfinite(viewport.plotLeft) &&
        std::isfinite(viewport.plotTop) &&
        std::isfinite(viewport.plotRight) &&
        std::isfinite(viewport.plotBottom) &&
        std::isfinite(viewport.xMinimum) &&
        std::isfinite(viewport.xMaximum) &&
        std::isfinite(viewport.xDataLeft) &&
        std::isfinite(viewport.xDataRight) &&
        std::isfinite(viewport.yMinimum) &&
        std::isfinite(viewport.yMaximum) &&
        viewport.plotRight > viewport.plotLeft &&
        viewport.plotBottom > viewport.plotTop &&
        viewport.xMaximum > viewport.xMinimum &&
        viewport.xDataRight > viewport.xDataLeft &&
        viewport.yMaximum > viewport.yMinimum;
}

}

std::size_t FunctionAsymptoteRenderGeometry::DashSegmentCount() const noexcept
{
    std::size_t count = 0;
    for (const auto& item : items) count += item.dashes.size();
    return count;
}

FunctionAsymptoteRenderGeometry BuildFunctionAsymptoteRenderGeometry(
    const FunctionSampling::FunctionCurveGeometry& geometry,
    const FunctionAsymptoteViewport& viewport,
    double dashLength, double gapLength)
{
    FunctionAsymptoteRenderGeometry result;
    result.viewportValid = FiniteViewport(viewport) &&
        std::isfinite(dashLength) && dashLength > 0.0 &&
        std::isfinite(gapLength) && gapLength >= 0.0;
    const CartesianNumericMapper mapper{
        MakeCartesianNumericDomain(viewport.xMinimum, viewport.xMaximum),
        MakeCartesianNumericDomain(viewport.yMinimum, viewport.yMaximum),
        {viewport.xDataLeft, viewport.plotTop,
            viewport.xDataRight, viewport.plotBottom}};
    result.viewportValid = result.viewportValid && mapper.IsValid();
    result.items.reserve(geometry.asymptotes.size());
    for (const auto& asymptote : geometry.asymptotes)
    {
        FunctionAsymptoteRenderItem item;
        item.asymptote = asymptote;
        if (!result.viewportValid || !std::isfinite(asymptote.value))
        {
            result.items.push_back(std::move(item));
            continue;
        }
        CurvePoint start{}, end{};
        if (asymptote.kind == FunctionSampling::FunctionAsymptoteKind::Vertical)
        {
            item.visibleByDomain = asymptote.value >= viewport.xMinimum &&
                asymptote.value <= viewport.xMaximum;
            const auto mapped = mapper.MapX(asymptote.value);
            item.mappedCoordinate = mapped ? *mapped :
                std::numeric_limits<double>::quiet_NaN();
            item.clipAccepted = item.visibleByDomain &&
                item.mappedCoordinate >= viewport.plotLeft &&
                item.mappedCoordinate <= viewport.plotRight;
            start = {item.mappedCoordinate, viewport.plotTop};
            end = {item.mappedCoordinate, viewport.plotBottom};
        }
        else
        {
            item.visibleByDomain = asymptote.value >= viewport.yMinimum &&
                asymptote.value <= viewport.yMaximum;
            const auto mapped = mapper.MapY(asymptote.value);
            item.mappedCoordinate = mapped ? *mapped :
                std::numeric_limits<double>::quiet_NaN();
            item.clipAccepted = item.visibleByDomain &&
                item.mappedCoordinate >= viewport.plotTop &&
                item.mappedCoordinate <= viewport.plotBottom;
            start = {viewport.plotLeft, item.mappedCoordinate};
            end = {viewport.plotRight, item.mappedCoordinate};
        }
        if (item.clipAccepted)
            item.dashes = BuildDashedLineGeometry(start, end,
                dashLength, gapLength);
        result.items.push_back(std::move(item));
    }
    return result;
}

void ReportFunctionAsymptoteRenderFailure(std::wstring_view path,
    std::wstring_view expression, double functionXMinimum,
    double functionXMaximum, const FunctionAsymptoteViewport& viewport,
    const FunctionAsymptoteRenderGeometry& renderGeometry)
{
#if defined(_WIN32) && defined(_DEBUG)
    if (renderGeometry.items.empty() || renderGeometry.DashSegmentCount() != 0)
        return;
    wchar_t header[640]{};
    swprintf_s(header,
        L"[FUNCTION_ASYMPTOTE_RENDER] path=%.*s expression=%.*s functionX=[%.9g,%.9g] plotX=[%.9g,%.9g] plotY=[%.9g,%.9g] count=%zu viewportValid=%d\n",
        static_cast<int>(path.size()), path.data(),
        static_cast<int>(expression.size()), expression.data(),
        functionXMinimum, functionXMaximum,
        viewport.xMinimum, viewport.xMaximum,
        viewport.yMinimum, viewport.yMaximum,
        renderGeometry.items.size(), renderGeometry.viewportValid ? 1 : 0);
    OutputDebugStringW(header);
    for (const auto& item : renderGeometry.items)
    {
        wchar_t detail[384]{};
        swprintf_s(detail,
            L"[FUNCTION_ASYMPTOTE_RENDER] kind=%d value=%.12g direction=%d confidence=%d visible=%d mapped=%.9g clip=%d dashes=%zu\n",
            static_cast<int>(item.asymptote.kind), item.asymptote.value,
            static_cast<int>(item.asymptote.direction),
            static_cast<int>(item.asymptote.confidence),
            item.visibleByDomain ? 1 : 0, item.mappedCoordinate,
            item.clipAccepted ? 1 : 0, item.dashes.size());
        OutputDebugStringW(detail);
    }
#else
    (void)path; (void)expression; (void)functionXMinimum;
    (void)functionXMaximum; (void)viewport; (void)renderGeometry;
#endif
}
