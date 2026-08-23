#pragma once

#include <array>
#include <cstddef>

namespace InspectorControlIds
{
inline constexpr int kFixedInspectorControlIdCeiling = 6000;
inline constexpr int kDataRowControlBaseId = 10000;
inline constexpr int kDataRowControlStride = 4;
inline constexpr int kDataRowCapacity = 100;
inline constexpr int kDataXRowControlBaseId = 11000;
inline constexpr int kDataXRowCapacity = 100;

inline constexpr int kCurveEnabledId = 2050;
inline constexpr int kCurveModelLabelId = 2051;
inline constexpr int kCurveModelComboId = 2052;
inline constexpr int kPolynomialDegreeLabelId = 2053;
inline constexpr int kPolynomialDegreeComboId = 2054;
inline constexpr int kMovingAverageWindowLabelId = 2055;
inline constexpr int kMovingAverageWindowEditId = 2056;
inline constexpr int kCurveSectionLabelId = 2057;
inline constexpr int kCurveColorLabelId = 2060;
inline constexpr int kCurveColorButtonId = 2061;
inline constexpr int kCurveWidthLabelId = 2062;
inline constexpr int kCurveWidthEditId = 2063;
inline constexpr int kCurveOpacityLabelId = 2064;
inline constexpr int kCurveOpacityEditId = 2065;
inline constexpr int kShowCurveEquationId = 2066;
inline constexpr int kShowCurveRSquaredId = 2067;
inline constexpr int kShowAdjustedCurveRSquaredId = 2068;
inline constexpr int kCurveInfoPositionLabelId = 2069;
inline constexpr int kCurveInfoPositionComboId = 2070;
inline constexpr int kCurveInfoSizeLabelId = 2071;
inline constexpr int kCurveInfoSizeEditId = 2072;
inline constexpr int kCurveBasisLabelId = 2080;
inline constexpr int kCurveBasisDescriptionId = 2081;
inline constexpr int kCurveFitModeLabelId = 2082;
inline constexpr int kCurveFitModeComboId = 2083;
inline constexpr int kManualCoefficientLabelBaseId = 2084;
inline constexpr int kManualCoefficientEditBaseId = 2090;
inline constexpr int kUseFittedParametersId = 2096;
inline constexpr int kFunctionSectionLabelId = 2100;
inline constexpr int kFunctionEnabledId = 2101;
inline constexpr int kFunctionExpressionLabelId = 2102;
inline constexpr int kFunctionExpressionEditId = 2103;
inline constexpr int kFunctionXMinLabelId = 2104;
inline constexpr int kFunctionXMinEditId = 2105;
inline constexpr int kFunctionXMaxLabelId = 2106;
inline constexpr int kFunctionXMaxEditId = 2107;
inline constexpr int kFunctionStatusId = 2108;
inline constexpr int kFunctionEditorButtonId = 2109;
inline constexpr int kFunctionColorLabelId = 2110;
inline constexpr int kFunctionColorButtonId = 2111;
inline constexpr int kFunctionWidthLabelId = 2112;
inline constexpr int kFunctionWidthEditId = 2113;
inline constexpr int kFunctionOpacityLabelId = 2114;
inline constexpr int kFunctionOpacityEditId = 2115;
inline constexpr int kShowAsymptotesId = 2116;
inline constexpr int kAsymptoteColorLabelId = 2117;
inline constexpr int kAsymptoteColorButtonId = 2118;
inline constexpr int kAsymptoteWidthLabelId = 2119;
inline constexpr int kAsymptoteWidthEditId = 2120;
inline constexpr int kAsymptoteOpacityLabelId = 2121;
inline constexpr int kAsymptoteOpacityEditId = 2122;
inline constexpr int kFunctionViewportModeLabelId = 2123;
inline constexpr int kFunctionViewportModeComboId = 2124;
inline constexpr int kFunctionViewportYMinLabelId = 2125;
inline constexpr int kFunctionViewportYMinEditId = 2126;
inline constexpr int kFunctionViewportYMaxLabelId = 2127;
inline constexpr int kFunctionViewportYMaxEditId = 2128;
inline constexpr int kBackgroundImageSectionId = 2130;
inline constexpr int kBackgroundImageEnabledId = 2131;
inline constexpr int kBackgroundImagePathLabelId = 2132;
inline constexpr int kBackgroundImagePathEditId = 2133;
inline constexpr int kBackgroundImageBrowseId = 2134;
inline constexpr int kBackgroundImageFitLabelId = 2135;
inline constexpr int kBackgroundImageFitComboId = 2136;
inline constexpr int kBackgroundImageOpacityLabelId = 2137;
inline constexpr int kBackgroundImageOpacityEditId = 2138;
inline constexpr int kBackgroundImageScaleLabelId = 2139;
inline constexpr int kBackgroundImageScaleEditId = 2140;
inline constexpr int kBackgroundImageExplanationId = 2141;
inline constexpr int kBackgroundImageStatusId = 2142;

inline constexpr std::array kFunctionControlIds{
    kFunctionSectionLabelId, kFunctionEnabledId, kFunctionExpressionLabelId,
    kFunctionExpressionEditId, kFunctionXMinLabelId, kFunctionXMinEditId,
    kFunctionXMaxLabelId, kFunctionXMaxEditId, kFunctionStatusId,
    kFunctionEditorButtonId,
    kFunctionColorLabelId, kFunctionColorButtonId, kFunctionWidthLabelId,
    kFunctionWidthEditId, kFunctionOpacityLabelId, kFunctionOpacityEditId,
    kShowAsymptotesId, kAsymptoteColorLabelId, kAsymptoteColorButtonId,
    kAsymptoteWidthLabelId, kAsymptoteWidthEditId,
    kAsymptoteOpacityLabelId, kAsymptoteOpacityEditId,
    kFunctionViewportModeLabelId, kFunctionViewportModeComboId,
    kFunctionViewportYMinLabelId, kFunctionViewportYMinEditId,
    kFunctionViewportYMaxLabelId, kFunctionViewportYMaxEditId};

inline constexpr std::array kCurveControlIds{
    kCurveEnabledId, kCurveModelLabelId, kCurveModelComboId,
    kPolynomialDegreeLabelId, kPolynomialDegreeComboId,
    kMovingAverageWindowLabelId, kMovingAverageWindowEditId,
    kCurveSectionLabelId, kCurveColorLabelId, kCurveColorButtonId,
    kCurveWidthLabelId, kCurveWidthEditId, kCurveOpacityLabelId,
    kCurveOpacityEditId, kShowCurveEquationId, kShowCurveRSquaredId,
    kShowAdjustedCurveRSquaredId, kCurveInfoPositionLabelId,
    kCurveInfoPositionComboId, kCurveInfoSizeLabelId, kCurveInfoSizeEditId,
    kCurveBasisLabelId, kCurveBasisDescriptionId, kCurveFitModeLabelId,
    kCurveFitModeComboId,
    kManualCoefficientLabelBaseId, kManualCoefficientLabelBaseId + 1,
    kManualCoefficientLabelBaseId + 2, kManualCoefficientLabelBaseId + 3,
    kManualCoefficientLabelBaseId + 4, kManualCoefficientLabelBaseId + 5,
    kManualCoefficientEditBaseId, kManualCoefficientEditBaseId + 1,
    kManualCoefficientEditBaseId + 2, kManualCoefficientEditBaseId + 3,
    kManualCoefficientEditBaseId + 4, kManualCoefficientEditBaseId + 5,
    kUseFittedParametersId
};

template <std::size_t Size>
consteval bool AreUnique(const std::array<int, Size>& ids)
{
    for (std::size_t left = 0; left < Size; ++left)
        for (std::size_t right = left + 1; right < Size; ++right)
            if (ids[left] == ids[right]) return false;
    return true;
}

constexpr bool IsDataRowControlId(int id) noexcept
{
    return id >= kDataRowControlBaseId &&
        id < kDataRowControlBaseId + kDataRowCapacity * kDataRowControlStride;
}

constexpr bool IsExplicitXRowControlId(int id) noexcept
{
    return id >= kDataXRowControlBaseId &&
        id < kDataXRowControlBaseId + kDataXRowCapacity;
}

static_assert(AreUnique(kCurveControlIds));
static_assert(AreUnique(kFunctionControlIds));
static_assert([] { for (int left : kCurveControlIds) for (int right : kFunctionControlIds)
    if (left == right) return false; return true; }());
static_assert(kDataRowControlBaseId > kFixedInspectorControlIdCeiling);
static_assert(kDataRowControlBaseId + kDataRowCapacity * kDataRowControlStride <=
    kDataXRowControlBaseId);
static_assert([]
{
    for (const int id : kCurveControlIds)
        if (id > kFixedInspectorControlIdCeiling || IsDataRowControlId(id) ||
            IsExplicitXRowControlId(id)) return false;
    return true;
}());
static_assert([]
{
    for (const int id : kFunctionControlIds)
        if (id > kFixedInspectorControlIdCeiling || IsDataRowControlId(id) ||
            IsExplicitXRowControlId(id)) return false;
    return true;
}());
}
