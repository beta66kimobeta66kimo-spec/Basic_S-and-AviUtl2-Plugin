#include "MathematicalAnimationFormalRenderer.h"
#include "MathematicalAnimationRenderer.h"
#include "MathematicalRelation.h"
#include "AviUtlRenderBackend.h"
#include "ChartRenderer.h"
#include "Color.h"
#include "ImageResource.h"

#include <algorithm>
#include <cmath>

namespace Mathematics::Formal
{
namespace
{
class Backend final : public IMathematicalAnimationRenderBackend
{
public:
    Backend(AviUtlRenderBackend& backend, int width, int height,
        MathRectD source) : backend_(backend), renderer_(&backend),
        transform_(CalculateMathematicalViewportTransform(source,
            {-width * 0.5, -height * 0.5, width * 0.5, height * 0.5}))
    {
    }
    void DrawMathematicalText(std::wstring_view text, MathRectD bounds,
        double baseline, std::uint32_t color, double opacity, double scale) override
    {
        TextStyle style; style.fontFamily = L"Cambria Math";
        style.fontSize = static_cast<float>((std::max)(8.0,
            bounds.Height() / kMathematicalTextLineBoxEm *
                transform_.scale * scale)); style.color = color;
        style.opacity = static_cast<float>(opacity);
        const TextMetrics metrics = backend_.MeasureText(text, style);
        TextDrawCommand command{text, {static_cast<float>(X(bounds.left)),
            static_cast<float>(Y(baseline) - metrics.baseline)}, style};
        (void)backend_.DrawFormalText(command);
    }
    void DrawMathematicalPath(std::span<const std::pair<double,double>> path,
        std::uint32_t color, double opacity, double reveal) override
    {
        if (path.size() < 2 || reveal <= 0.0) return;
        Color c = Colors::FromInt(static_cast<int>(color)); c.a = static_cast<float>(opacity);
        const double extent = reveal * (path.size() - 1);
        for (std::size_t i=0;i+1<path.size() && extent>i;++i)
        {
            const double part = (std::min)(extent-i, 1.0);
            const double ex = path[i].first+(path[i+1].first-path[i].first)*part;
            const double ey = path[i].second+(path[i+1].second-path[i].second)*part;
            renderer_.DrawLine(static_cast<float>(X(path[i].first)),
                static_cast<float>(Y(path[i].second)), static_cast<float>(X(ex)),
                static_cast<float>(Y(ey)), 2.0f, c);
        }
    }
    void DrawMathematicalImage(std::wstring_view resourcePath,
        std::span<const std::pair<double,double>,4> quad,
        double opacity) override
    {
        const auto resource = GetSharedImageResourceCache().Resolve(
            std::wstring(resourcePath));
        if (!resource || !resource->IsValid()) return;
        std::array<std::pair<double,double>,4> mapped{};
        for (std::size_t i=0;i<mapped.size();++i)
            mapped[i] = {X(quad[i].first),Y(quad[i].second)};
        (void)backend_.DrawImageResourceQuad(*resource,mapped,opacity);
    }
private:
    double X(double v) const { return transform_.MapX(v); }
    double Y(double v) const { return transform_.MapY(v); }
    AviUtlRenderBackend& backend_; ChartRenderer renderer_;
    MathematicalViewportTransform transform_;
};

std::optional<MathPresentationTree> Formula(
    std::wstring_view serialized)
{
    const auto relation = DeserializeMathematicalRelation(serialized);
    if (!relation.valid) return std::nullopt;
    return BuildMathPresentation(relation.relation);
}
}

bool Render(FILTER_PROC_VIDEO* video, const FormalTransport::Decoded& decoded,
    Workflow::TemporalEvaluationContext context, int width, int height) noexcept
{
    if (!video || !decoded.available || width < 1 || height < 1) return false;
    const auto& config = decoded.configuration;
    const auto a = decoded.formulaA.empty() ? std::nullopt : Formula(decoded.formulaA);
    const auto b = decoded.formulaB.empty() ? std::nullopt : Formula(decoded.formulaB);
    const MatrixData* matrix = decoded.matrix.IsValid() ? &decoded.matrix : nullptr;
    const auto evaluated = EvaluateMathematicalAnimation(config,
        a ? &*a : nullptr, b ? &*b : nullptr, matrix, context);
    if (!evaluated.valid) return false;
    AviUtlRenderBackend host(video,width,height); if (!host.IsReady()) return false;
    Backend backend(host,width,height,evaluated.bounds);
    return RenderEvaluatedMathematicalGeometry(evaluated,backend);
}
}
