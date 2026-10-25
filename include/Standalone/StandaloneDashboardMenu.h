#pragma once

#include <array>

namespace Standalone::DashboardMenu
{
inline constexpr std::array<const wchar_t*,19> English{
    L"Layout: 1 x 2",L"Layout: 2 x 2",L"Add current chart",
    L"Add chart from Gallery...",L"Update selected card from current chart",
    L"Change selected chart type...",L"Remove selected card",L"Select card 1",
    L"Select card 2",L"Select card 3",L"Select card 4",
    L"Export size: current Preview",L"Export size: 1280 x 720",
    L"Export size: 1920 x 1080",L"Animation stagger: Off",
    L"Animation stagger: Forward",L"Animation stagger: Reverse",
    L"Animation stagger: Center out",L"Disable Dashboard"};
inline constexpr std::array<const wchar_t*,19> TraditionalChinese{
    L"佈局：1 × 2",L"佈局：2 × 2",L"新增目前圖表",
    L"從圖表庫新增圖表...",L"以目前圖表更新選取卡片",
    L"變更選取卡片的圖表類型...",L"移除選取卡片",
    L"選取卡片 1",L"選取卡片 2",L"選取卡片 3",L"選取卡片 4",
    L"匯出尺寸：目前預覽",L"匯出尺寸：1280 × 720",
    L"匯出尺寸：1920 × 1080",L"動畫錯開：關閉",
    L"動畫錯開：正向",L"動畫錯開：反向",
    L"動畫錯開：由中心向外",L"停用儀表板"};

[[nodiscard]] constexpr const auto& Labels(bool traditionalChinese) noexcept
{return traditionalChinese?TraditionalChinese:English;}
}
