#include <windows.h>

#include "CompositeBoundedTransport.h"
#include "FilterItems.h"

#include <cmath>
#include <cctype>
#include <cstdlib>
#include <cwchar>
#include <iostream>
#include <limits>
#include <memory>
#include <string_view>
#include <string>

void OpenDataVisualizationEditor(EDIT_SECTION*) {}

namespace
{
void Require(bool condition, const char* message)
{
    if (condition) return;
    std::cerr << "FAILED: " << message << '\n';
    std::exit(1);
}

CompositeTransport::Snapshot MakeSnapshot(std::uint32_t count = 1)
{
    CompositeTransport::Snapshot result;
    result.canvasWidth = 640;
    result.canvasHeight = 360;
    result.elementCount = count;
    for (std::uint32_t index = 0; index < count &&
         index < CompositeTransport::kMaximumElements; ++index)
    {
        auto& element = result.elements[index];
        element.stableId = 100 + index;
        element.x = 10.0 + index * 150.0;
        element.y = 20.0;
        element.width = 140.0;
        element.height = 120.0;
        element.zOrder = static_cast<int>(index);
        element.visual.chartType = static_cast<int>(ChartType::Bar);
        element.visual.width = 600;
        element.visual.height = 400;
        element.visual.valueCount = 3;
        element.visual.values[0] = {1.0f, 0x00112233u};
        element.visual.values[1] = {2.0f, 0x00445566u};
        element.visual.values[2] = {3.0f, 0x00778899u};
        element.visual.xMode = 1;
        element.visual.xData.count = 3;
        element.visual.xData.values[0] = -2.0;
        element.visual.xData.values[1] = 0.5;
        element.visual.xData.values[2] = 8.0;
    }
    return result;
}

CompositeBoundedTransport::ValidationError DecodeError(
    const CompositeBoundedTransport::TransportSet& value)
{
    return CompositeBoundedTransport::Decode(value).error;
}

CompositeBoundedTransport::ValidationError EncodeFixture(
    std::uint64_t generation,
    CompositeBoundedTransport::TransportSet& output)
{
    const auto source = MakeSnapshot();
    return CompositeBoundedTransport::Encode(source, generation, output);
}

void TestDescriptorCapacityAndInventory()
{
    using namespace CompositeBoundedTransport;
    Require(sizeof(CompositeHeader) <= kHostDataPayloadLimit, "header <= 1024");
    Require(sizeof(CompositePlacement) <= kHostDataPayloadLimit,
        "placement <= 1024");
    Require(sizeof(CompositeData) <= kHostDataPayloadLimit, "data <= 1024");
    Require(sizeof(CompositeXData) <= kHostDataPayloadLimit, "x data <= 1024");
    Require(sizeof(CompositePresentation) <= kHostDataPayloadLimit,
        "presentation <= 1024");
    Require(sizeof(CompositeAnimation) <= kHostDataPayloadLimit,
        "animation <= 1024");
    Require(sizeof(CompositeHeatmap) <= kHostDataPayloadLimit,
        "heatmap <= 1024");

    struct GenericItem { LPCWSTR type; LPCWSTR name; };
    struct GenericDataItem { LPCWSTR type; LPCWSTR name; void* value; int size; };
    std::size_t compositeDescriptorCount = 0;
    std::size_t registeredItemCount = 0;
    bool legacySnapshotRegistered = false;
    for (std::size_t index = 0; FilterItems::ItemList[index] != nullptr; ++index)
    {
        ++registeredItemCount;
        const auto* item = reinterpret_cast<const GenericItem*>(
            FilterItems::ItemList[index]);
        if (std::wcscmp(item->type, L"data") != 0) continue;
        const auto* data = reinterpret_cast<const GenericDataItem*>(item);
        Require(data->size > 0 && data->size <=
            static_cast<int>(kHostDataPayloadLimit),
            "every registered FILTER_ITEM_DATA obeys SDK payload limit");
        const std::wstring_view name = item->name;
        if (name == L"Composite Snapshot") legacySnapshotRegistered = true;
        if (name.starts_with(L"Composite ")) ++compositeDescriptorCount;
    }
    Require(!legacySnapshotRegistered,
        "legacy oversized Composite Snapshot is not registered");
    Require(compositeDescriptorCount == 25,
        "exactly 25 bounded Composite descriptors are registered");
    std::cout << "Registered ItemList slots: " << registeredItemCount + 1
        << " (including nullptr)\n";
    Require(registeredItemCount == 288,
        "registered ItemList inventory contains 288 items");
    Require(registeredItemCount >= 2,
        "registered ItemList has Host range tail slots");
    const auto* hostStart = reinterpret_cast<const GenericItem*>(
        FilterItems::ItemList[registeredItemCount - 2]);
    const auto* hostEnd = reinterpret_cast<const GenericItem*>(
        FilterItems::ItemList[registeredItemCount - 1]);
    Require(std::wcscmp(hostStart->name, L"Animation Host Start") == 0,
        "Animation Host Start is the penultimate append-only descriptor");
    Require(std::wcscmp(hostEnd->name, L"Animation Host End") == 0,
        "Animation Host End is the final append-only descriptor");
}

void TestHostDataReadbackContract()
{
    using namespace CompositeBoundedTransport;
    CompositePlacement placement;
    placement.metadata = MakeMetadata(kPlacementMagic, 42, 1,
        static_cast<std::uint32_t>(ChartType::Line), true);
    placement.stableId = 0x123456789abcdef0ull;
    placement.x = 12.5;
    placement.y = -3.25;

    const std::string encoded = EncodeHostDataHex(placement);
    Require(HostDataReadbackMatches(encoded, placement),
        "typed Host DATA readback matches exact serialization");

    std::string normalized = encoded;
    for (char& value : normalized)
        value = static_cast<char>(std::tolower(static_cast<unsigned char>(value)));
    Require(normalized != encoded &&
        HostDataReadbackMatches(normalized, placement),
        "typed Host DATA readback accepts Host hex normalization");

    normalized.pop_back();
    Require(!HostDataReadbackMatches(normalized, placement),
        "short Host DATA readback is rejected");
    normalized = encoded;
    normalized[0] = 'Z';
    Require(!HostDataReadbackMatches(normalized, placement),
        "malformed Host DATA readback is rejected");
}

void TestRoundTripAndMixedVisualKinds()
{
    using namespace CompositeBoundedTransport;
    auto source = MakeSnapshot(2);
    source.elements[1].visual.chartType = static_cast<int>(ChartType::Heatmap);
    source.elements[1].visual.valueCount = 4;
    source.elements[1].visual.heatmapRows = 2;
    source.elements[1].visual.heatmapColumns = 2;
    source.elements[1].visual.animationEnabled = 1;
    source.elements[1].visual.animationEasing = 2;
    source.elements[1].visual.seriesColor = 0x00ABCDEFu;
    source.elements[0].visual.backgroundOpacity = 0.0;
    source.elements[0].visual.backgroundImage.opacity = 70.0;
    const auto sourceSeriesColor = source.elements[0].visual.seriesColor;
    const auto sourceUnifiedOpacity = source.elements[0].visual.unifiedOpacity;
    TransportSet encoded;
    Require(Encode(source, 77, encoded) == ValidationError::None,
        "mixed Chart/Heatmap encode succeeds");
    Require(encoded.header.generation == 77 && encoded.header.elementCount == 2 &&
        encoded.header.commitMarker == kCommitMarker,
        "header carries committed generation and count");
    const auto decoded = Decode(encoded);
    Require(decoded.IsAvailable() && decoded.snapshot.elementCount == 2,
        "committed transport decodes");
    Require(decoded.snapshot.elements[0].visual.values[2].value == 3.0f &&
        decoded.snapshot.elements[0].visual.xData.values[2] == 8.0,
        "Chart data and explicit X round-trip");
    Require(decoded.snapshot.elements[1].visual.chartType ==
            static_cast<int>(ChartType::Heatmap) &&
        decoded.snapshot.elements[1].visual.heatmapRows == 2 &&
        decoded.snapshot.elements[1].visual.animationEnabled == 1 &&
        decoded.snapshot.elements[1].visual.seriesColor == 0x00ABCDEFu,
        "Heatmap, animation, and presentation round-trip");
    Require(decoded.snapshot.elements[0].zOrder == 0 &&
        decoded.snapshot.elements[1].zOrder == 1,
        "deterministic z-order metadata round-trips");
    Require(decoded.snapshot.elements[0].visual.backgroundOpacity == 0.0 &&
        decoded.snapshot.elements[0].visual.backgroundImage.opacity == 70.0 &&
        decoded.snapshot.elements[0].visual.seriesColor == sourceSeriesColor &&
        decoded.snapshot.elements[0].visual.unifiedOpacity == sourceUnifiedOpacity,
        "background-fill override round-trips without changing image or data opacity");
}

void TestAtomicAndFailClosedValidation()
{
    using namespace CompositeBoundedTransport;
    TransportSet transport;
    Require(EncodeFixture(91, transport) == ValidationError::None,
        "valid fixture encodes");

    transport.data[0].metadata.generation = 90;
    const auto decodeError = DecodeError(transport);
    Require(decodeError == ValidationError::GenerationMismatch,
        "mixed generations reject incomplete transaction");
    transport.data[0].metadata.generation = 91;
    auto malformed = std::make_unique<TransportSet>();
    Require(EncodeFixture(91, *malformed) == ValidationError::None,
        "fixture re-encodes");
    malformed->animation[0].metadata.valid = 0;
    Require(DecodeError(*malformed) != ValidationError::None, "missing descriptor fails closed");
    *malformed = transport;
    malformed->header.magic = 0;
    Require(DecodeError(*malformed) == ValidationError::InvalidHeader,
        "invalid magic fails closed");
    *malformed = transport;
    malformed->header.schemaVersion = 99;
    Require(DecodeError(*malformed) == ValidationError::UnsupportedVersion,
        "unsupported version fails closed");
    *malformed = transport;
    malformed->placements[0].width =
        std::numeric_limits<double>::quiet_NaN();
    Require(DecodeError(*malformed) == ValidationError::InvalidPlacement,
        "NaN placement fails closed");
    *malformed = transport;
    malformed->data[0].values[0].value =
        std::numeric_limits<float>::infinity();
    Require(DecodeError(*malformed) == ValidationError::InvalidData,
        "infinite data fails closed");
    *malformed = transport;
    malformed->data[0].visualWidth = 0;
    Require(DecodeError(*malformed) == ValidationError::InvalidData,
        "invalid dimensions fail closed");
    *malformed = transport;
    malformed->data[0].count = 101;
    Require(DecodeError(*malformed) == ValidationError::InvalidData,
        "data count above 100 fails closed");

    auto tooMany = MakeSnapshot(5);
    Require(Encode(tooMany, 92, *malformed) ==
        ValidationError::ExcessiveElementCount,
        "more than four elements are rejected without truncation");
    CompositeTransport::Snapshot empty;
    Require(Encode(empty, 93, *malformed) == ValidationError::None &&
        DecodeError(*malformed) == ValidationError::None,
        "committed empty Composite remains authoritative");
    const auto unavailable = MakeUnavailable(94);
    Require(DecodeError(unavailable) == ValidationError::Unavailable,
        "disconnect marker clears availability without stale fallback");
}

void TestBoundedUtf8CodecAndLimits()
{
    using namespace CompositeSemanticState;
    BoundedUtf8<kFunctionDefinitionUtf8Budget> text;
    const std::string exact(kFunctionDefinitionUtf8Budget, 'x');
    Require(EncodeBoundedUtf8(exact, text) == TextError::None,
        "function exact byte budget accepted");
    std::string decoded;
    Require(DecodeValidatedUtf8(text, decoded) == TextError::None &&
        decoded == exact, "function exact byte budget round-trips");
    Require(EncodeBoundedUtf8(exact + "x", text) == TextError::TooLong,
        "function one byte over rejected without truncation");

    BoundedUtf8Pair<kAxisTitleUtf8Budget> pair;
    Require(EncodeBoundedUtf8(std::string(208, 'a'), std::string(208, 'b'),
        pair) == TextError::None, "axis combined exact budget accepted");
    Require(EncodeBoundedUtf8(std::string(208, 'a'), std::string(209, 'b'),
        pair) == TextError::TooLong, "axis combined one byte over rejected");
    Require(EncodeBoundedUtf8("\xe7\xb9\x81\xe4\xb8\xad",
        "\xe6\x97\xa5\xe6\x9c\xac\xe8\xaa\x9e", pair) == TextError::None,
        "Traditional Chinese and Japanese UTF-8 accepted");
    std::string first, second;
    Require(DecodeValidatedUtf8(pair, first, second) == TextError::None &&
        first == "\xe7\xb9\x81\xe4\xb8\xad" &&
        second == "\xe6\x97\xa5\xe6\x9c\xac\xe8\xaa\x9e",
        "multilingual pair round-trips exactly");
    Require(EncodeBoundedUtf8(std::string_view("a\0b", 3), text) ==
        TextError::EmbeddedNull, "embedded NUL rejected");
    Require(EncodeBoundedUtf8(std::string_view("\xe4\xb8", 2), text) ==
        TextError::InvalidBoundary, "split multibyte code point rejected");
    Require(EncodeBoundedUtf8(std::string_view("\xc0\x80", 2), text) ==
        TextError::InvalidUtf8, "overlong UTF-8 rejected");

    BoundedUtf8Pair<kHeatmapLabelUtf8Budget> labels;
    Require(EncodeBoundedUtf8(std::string(192, 'r'), std::string(192, 'c'),
        labels) == TextError::None, "heatmap labels exact budget accepted");
    Require(EncodeBoundedUtf8(std::string(192, 'r'), std::string(193, 'c'),
        labels) == TextError::TooLong, "heatmap labels one byte over rejected");
    BoundedUtf8<kBackgroundPathUtf8Budget> path;
    Require(EncodeBoundedUtf8(std::string(kBackgroundPathUtf8Budget, 'p'),
        path) == TextError::None, "background path exact budget accepted");
    Require(EncodeBoundedUtf8(std::string(kBackgroundPathUtf8Budget + 1, 'p'),
        path) == TextError::TooLong, "background path one byte over rejected");
}

void TestSemanticRoundTripAndIsolation()
{
    using namespace CompositeBoundedTransport;
    auto source = MakeSnapshot(4);
    source.elements[0].visual.chartType = static_cast<int>(ChartType::Polar);
    source.elements[0].visual.chartState.polar.style = 0;
    source.elements[0].visual.chartState.polar.startAngle = 17.0;
    source.elements[0].visual.axis.showXAxis = 0;
    source.elements[0].visual.seriesColor = 0x00ff0000u;
    Require(CompositeSemanticState::EncodeBoundedUtf8("Pie X", "Pie Y",
        source.elements[0].visual.axisTitles) ==
        CompositeSemanticState::TextError::None, "element A titles encode");

    source.elements[1].visual.chartType = static_cast<int>(ChartType::Polar);
    source.elements[1].visual.chartState.polar.style = 1;
    source.elements[1].visual.chartState.polar.innerRadius = 42;
    source.elements[1].visual.axis.showXAxis = 1;
    source.elements[1].visual.seriesColor = 0x000000ffu;
    Require(CompositeSemanticState::EncodeBoundedUtf8("Rose X", "Rose Y",
        source.elements[1].visual.axisTitles) ==
        CompositeSemanticState::TextError::None, "element B titles encode");

    source.elements[2].visual.chartType = static_cast<int>(ChartType::Line);
    source.elements[2].visual.chartState.line.mean.enabled = 1;
    source.elements[2].visual.chartState.line.mean.color = 0x00123456u;
    source.elements[2].visual.chartState.line.sdEnabled = 1;
    source.elements[2].visual.chartState.line.curve.coefficients[5] = 9.25;
    source.elements[2].visual.function.enabled = 1;
    source.elements[2].visual.function.outputRangeEnabled = 1;
    source.elements[2].visual.function.outputMin = -3.0;
    Require(CompositeSemanticState::EncodeBoundedUtf8("sin(x)",
        source.elements[2].visual.functionDefinition) ==
        CompositeSemanticState::TextError::None, "function encodes");

    source.elements[3].visual.chartType = static_cast<int>(ChartType::Heatmap);
    source.elements[3].visual.valueCount = 4;
    source.elements[3].visual.heatmapRows = 2;
    source.elements[3].visual.heatmapColumns = 2;
    source.elements[3].visual.backgroundImage.enabled = 1;
    source.elements[3].visual.backgroundImage.fitMode = 2;
    Require(CompositeSemanticState::EncodeBoundedUtf8("C:/image.png",
        source.elements[3].visual.backgroundPath) ==
        CompositeSemanticState::TextError::None, "background path encodes");
    Require(CompositeSemanticState::EncodeBoundedUtf8("R1\nR2", "C1\nC2",
        source.elements[3].visual.heatmapLabels) ==
        CompositeSemanticState::TextError::None, "heatmap labels encode");

    TransportSet encoded;
    Require(Encode(source, 501, encoded) == ValidationError::None,
        "four mixed semantic elements encode");
    const auto roundTrip = Decode(encoded);
    Require(roundTrip.IsAvailable(), "four mixed semantic elements decode");
    const auto& a = roundTrip.snapshot.elements[0].visual;
    const auto& b = roundTrip.snapshot.elements[1].visual;
    Require(a.chartState.polar.style == 0 && b.chartState.polar.style == 1 &&
        a.seriesColor == 0x00ff0000u && b.seriesColor == 0x000000ffu &&
        a.axis.showXAxis == 0 && b.axis.showXAxis == 1,
        "Pie/Rose style, color, and axis state remain per-element");
    Require(roundTrip.snapshot.elements[2].visual.chartState.line.mean.color ==
        0x00123456u &&
        roundTrip.snapshot.elements[2].visual.chartState.line.curve.coefficients[5] == 9.25 &&
        roundTrip.snapshot.elements[2].visual.function.outputMin == -3.0,
        "Line statistics, curve, and function fixed state round-trip");
    std::string row, column;
    Require(CompositeSemanticState::DecodeValidatedUtf8(
        roundTrip.snapshot.elements[3].visual.heatmapLabels, row, column) ==
        CompositeSemanticState::TextError::None && row == "R1\nR2" &&
        column == "C1\nC2", "Heatmap row/column labels remain isolated");

    auto malformed = encoded;
    malformed.presentation[0].axisTitles.firstBytes =
        static_cast<std::uint32_t>(CompositeSemanticState::kAxisTitleUtf8Budget + 1);
    Require(Decode(malformed).error == ValidationError::InvalidUtf8,
        "malformed bounded text fails closed");
    malformed = encoded;
    malformed.header.schemaVersion = 1;
    Require(Decode(malformed).error == ValidationError::UnsupportedVersion,
        "schema v1 is not reinterpreted as v2");
}

void TestEveryTypedChartStateAndNoGlobalFallback()
{
    using namespace CompositeBoundedTransport;
    const std::array<ChartType, 6> types{ChartType::Bar, ChartType::Line,
        ChartType::Scatter, ChartType::Polar, ChartType::BoxPlot,
        ChartType::NormalDistribution};
    for (ChartType type : types)
    {
        auto source = MakeSnapshot();
        auto& visual = source.elements[0].visual;
        visual.chartType = static_cast<int>(type);
        switch (type)
        {
        case ChartType::Bar:
            visual.chartState.bar.baselineMode = 3;
            visual.chartState.bar.customBaseline = -12.5;
            visual.chartState.bar.mean.enabled = 1;
            break;
        case ChartType::Line:
            visual.chartState.line.lineStyle = 2;
            visual.chartState.line.sdMultiplier = 2.75;
            visual.chartState.line.curve.polynomialDegree = 5;
            break;
        case ChartType::Scatter:
            visual.chartState.scatter.regressionEnabled = 1;
            visual.chartState.scatter.residualThreshold = 3.25;
            visual.chartState.scatter.outlierColor = 0x00010203u;
            break;
        case ChartType::Polar:
            visual.chartState.polar.style = 1;
            visual.chartState.polar.innerRadius = 51;
            break;
        case ChartType::BoxPlot:
            visual.chartState.boxPlot.orientation = 1;
            visual.chartState.boxPlot.capSize = .37;
            break;
        case ChartType::NormalDistribution:
            visual.chartState.distribution.fitMode = 2;
            visual.chartState.distribution.kdeBandwidth = 1.75;
            visual.chartState.distribution.standardDeviationMode = 1;
            break;
        default: break;
        }
        TransportSet encoded;
        Require(Encode(source, 700 + static_cast<unsigned>(type), encoded) ==
            ValidationError::None, "typed chart state encodes");

        // A different Host-global/single-visual state must not be consulted by
        // Decode. Only the already encoded element descriptor is authoritative.
        auto unrelatedHostState = MakeSnapshot();
        unrelatedHostState.elements[0].visual.chartType =
            static_cast<int>(ChartType::Bar);
        unrelatedHostState.elements[0].visual.chartState.bar.customBaseline = 999.0;
        (void)unrelatedHostState;

        const auto decoded = Decode(encoded);
        Require(decoded.IsAvailable() && decoded.snapshot.elements[0].visual.chartType ==
            static_cast<int>(type), "typed chart tag round-trips without Host fallback");
        const auto& value = decoded.snapshot.elements[0].visual.chartState;
        switch (type)
        {
        case ChartType::Bar:
            Require(value.bar.customBaseline == -12.5 && value.bar.mean.enabled == 1,
                "Bar typed state round-trips"); break;
        case ChartType::Line:
            Require(value.line.sdMultiplier == 2.75 &&
                value.line.curve.polynomialDegree == 5,
                "Line typed state round-trips"); break;
        case ChartType::Scatter:
            Require(value.scatter.residualThreshold == 3.25 &&
                value.scatter.outlierColor == 0x00010203u,
                "Scatter typed state round-trips"); break;
        case ChartType::Polar:
            Require(value.polar.style == 1 && value.polar.innerRadius == 51,
                "Polar Pie/Rose typed state round-trips"); break;
        case ChartType::BoxPlot:
            Require(value.boxPlot.orientation == 1 && value.boxPlot.capSize == .37,
                "Box Plot typed state round-trips"); break;
        case ChartType::NormalDistribution:
            Require(value.distribution.fitMode == 2 &&
                value.distribution.kdeBandwidth == 1.75 &&
                value.distribution.standardDeviationMode == 1,
                "Distribution typed state round-trips"); break;
        default: break;
        }
    }
}

void TestProjectionRejectionReasons()
{
    using namespace CompositeBoundedTransport;
    auto source = MakeSnapshot();
    TransportSet output;
    source.elements[0].visual.axisTitles.firstBytes =
        static_cast<std::uint32_t>(CompositeSemanticState::kAxisTitleUtf8Budget + 1);
    Require(Encode(source, 801, output) == ValidationError::AxisTitleTooLong,
        "axis over-budget has a distinct projection error");
    source = MakeSnapshot();
    source.elements[0].visual.functionDefinition.byteLength =
        static_cast<std::uint32_t>(CompositeSemanticState::kFunctionDefinitionUtf8Budget + 1);
    Require(Encode(source, 802, output) == ValidationError::FunctionDefinitionTooLong,
        "function over-budget has a distinct projection error");
    source = MakeSnapshot();
    source.elements[0].visual.heatmapLabels.firstBytes =
        static_cast<std::uint32_t>(CompositeSemanticState::kHeatmapLabelUtf8Budget + 1);
    Require(Encode(source, 803, output) == ValidationError::HeatmapLabelsTooLong,
        "heatmap labels over-budget have a distinct projection error");
    source = MakeSnapshot();
    source.elements[0].visual.backgroundPath.byteLength =
        static_cast<std::uint32_t>(CompositeSemanticState::kBackgroundPathUtf8Budget + 1);
    Require(Encode(source, 804, output) == ValidationError::BackgroundPathTooLong,
        "background path over-budget has a distinct projection error");
    source = MakeSnapshot();
    source.elements[0].visual.functionDefinition.byteLength = 2;
    source.elements[0].visual.functionDefinition.bytes[0] =
        static_cast<char>(0xc0);
    source.elements[0].visual.functionDefinition.bytes[1] =
        static_cast<char>(0x80);
    Require(Encode(source, 805, output) == ValidationError::InvalidUtf8,
        "malformed UTF-8 has a distinct projection error");
}
}

int main()
{
    TestDescriptorCapacityAndInventory();
    TestHostDataReadbackContract();
    TestAtomicAndFailClosedValidation();
    TestRoundTripAndMixedVisualKinds();
    TestBoundedUtf8CodecAndLimits();
    TestSemanticRoundTripAndIsolation();
    TestEveryTypedChartStateAndNoGlobalFallback();
    TestProjectionRejectionReasons();
    std::cout << "Composite descriptor sizes: header="
        << sizeof(CompositeBoundedTransport::CompositeHeader)
        << " placement=" << sizeof(CompositeBoundedTransport::CompositePlacement)
        << " data=" << sizeof(CompositeBoundedTransport::CompositeData)
        << " xData=" << sizeof(CompositeBoundedTransport::CompositeXData)
        << " presentation=" << sizeof(CompositeBoundedTransport::CompositePresentation)
        << " animation=" << sizeof(CompositeBoundedTransport::CompositeAnimation)
        << " heatmap=" << sizeof(CompositeBoundedTransport::CompositeHeatmap)
        << '\n';
    std::cout << "CompositeBoundedTransportTests PASS\n";
}
