#pragma once

#include <algorithm>
#include <cstddef>
#include <span>

namespace Standalone::ChartGalleryLayout
{
struct Rectangle
{
    int x{}, y{}, width{}, height{};
    [[nodiscard]] constexpr int Right() const noexcept { return x + width; }
    [[nodiscard]] constexpr int Bottom() const noexcept { return y + height; }
    [[nodiscard]] constexpr bool HasPositiveArea() const noexcept
    { return width > 0 && height > 0; }
};

struct GridMetrics
{
    int columns = 1;
    int cardWidth{};
    int cardHeight{};
    int gap{};
    int contentHeight{};
};

struct BodyMetrics
{
    Rectangle grid{};
    Rectangle details{};
    bool stacked = false;
};

struct DetailSection
{
    int y{};
    int height{};
};

struct DetailMetrics
{
    int contentHeight{};
    int visibleSectionCount{};
};

[[nodiscard]] constexpr int Scale(int value, int dpi) noexcept
{ return value * (dpi > 0 ? dpi : 96) / 96; }

[[nodiscard]] constexpr GridMetrics CalculateGridMetrics(int availableWidth,
    std::size_t itemCount, int dpi) noexcept
{
    const int gap = Scale(12, dpi);
    const int minimumCardWidth = Scale(156, dpi);
    const int preferredCardWidth = Scale(196, dpi);
    // Reserve independent bands for the preview, title and a wrapped
    // two-line category summary.  Thumbnail geometry must never borrow the
    // text band's height.
    const int cardHeight = Scale(168, dpi);
    const int possible = (std::max)(1,
        (availableWidth + gap) / (minimumCardWidth + gap));
    const int columns = (std::clamp)(possible, 1, 3);
    const int fitted = (std::max)(minimumCardWidth,
        (availableWidth - gap * (columns - 1)) / columns);
    const int cardWidth = (std::min)(preferredCardWidth, fitted);
    const int rows = itemCount == 0 ? 0 :
        static_cast<int>((itemCount + static_cast<std::size_t>(columns) - 1) /
            static_cast<std::size_t>(columns));
    return {columns, cardWidth, cardHeight, gap,
        rows == 0 ? 0 : rows * cardHeight + (rows - 1) * gap};
}

[[nodiscard]] constexpr Rectangle ThumbnailRectangle(
    const Rectangle& card, int dpi) noexcept
{
    const int padding = Scale(10, dpi);
    const int textBand = Scale(48, dpi);
    return {card.x + padding, card.y + padding,
        (std::max)(0, card.width - padding * 2),
        (std::max)(0, card.height - padding * 2 - textBand)};
}

[[nodiscard]] constexpr bool Contains(const Rectangle& outer,
    const Rectangle& inner) noexcept
{
    return inner.x >= outer.x && inner.y >= outer.y &&
        inner.Right() <= outer.Right() && inner.Bottom() <= outer.Bottom();
}

[[nodiscard]] constexpr Rectangle CardRectangle(const GridMetrics& metrics,
    std::size_t index, int scrollOffset) noexcept
{
    const int column = static_cast<int>(index %
        static_cast<std::size_t>(metrics.columns));
    const int row = static_cast<int>(index /
        static_cast<std::size_t>(metrics.columns));
    return {column * (metrics.cardWidth + metrics.gap),
        row * (metrics.cardHeight + metrics.gap) - scrollOffset,
        metrics.cardWidth, metrics.cardHeight};
}

// CardRectangle is content-space projected by one scroll offset. This helper
// is the sole content -> grid-client transform and keeps the viewport inset
// independent of scrolling, preventing first-row clipping and double offset.
[[nodiscard]] constexpr Rectangle ViewportCardRectangle(
    const GridMetrics& metrics, std::size_t index, int scrollOffset,
    int viewportInset) noexcept
{
    auto rectangle=CardRectangle(metrics,index,scrollOffset);
    rectangle.x+=viewportInset;rectangle.y+=viewportInset;return rectangle;
}

[[nodiscard]] constexpr int ViewportContentHeight(
    const GridMetrics& metrics,int viewportInset) noexcept
{return metrics.contentHeight+viewportInset*2;}

// The Gallery keeps a readable details column at desktop widths and switches
// to a bounded lower pane before either side becomes unusably narrow.
[[nodiscard]] constexpr BodyMetrics CalculateBodyMetrics(int availableWidth,
    int availableHeight, int dpi) noexcept
{
    const int gap = Scale(12, dpi);
    const int minimumColumnsWidth = Scale(430, dpi);
    const int minimumDetailsWidth = Scale(280, dpi);
    if (availableWidth >= minimumColumnsWidth + minimumDetailsWidth + gap)
    {
        const int detailsWidth = (std::clamp)(availableWidth * 38 / 100,
            minimumDetailsWidth, Scale(390, dpi));
        return {{0, 0, availableWidth - detailsWidth - gap, availableHeight},
            {availableWidth - detailsWidth, 0, detailsWidth, availableHeight},
            false};
    }
    const int detailsHeight = (std::clamp)(availableHeight * 38 / 100,
        Scale(180, dpi), Scale(280, dpi));
    return {{0, 0, availableWidth, availableHeight - detailsHeight - gap},
        {0, availableHeight - detailsHeight, availableWidth, detailsHeight}, true};
}

// measuredHeights are produced by the active HDC/font through DT_CALCRECT.
// Empty optional sections use zero and consume neither a card nor spacing.
[[nodiscard]] inline DetailMetrics CalculateDetailMetrics(
    std::span<const int> measuredHeights, int padding, int sectionGap,
    std::span<DetailSection> output) noexcept
{
    int y = padding;
    int count = 0;
    for (std::size_t index = 0; index < measuredHeights.size(); ++index)
    {
        const int height = measuredHeights[index];
        if (height <= 0) continue;
        if (count != 0) y += sectionGap;
        if (index < output.size()) output[index] = {y, height};
        y += height;
        ++count;
    }
    return {y + padding, count};
}
}
