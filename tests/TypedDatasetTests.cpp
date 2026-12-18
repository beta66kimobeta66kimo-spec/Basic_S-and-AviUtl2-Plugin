#include "DatasetChartAdapter.h"
#include "TypedDataset.h"

#include <cstdlib>
#include <iostream>
#include <limits>
#include <future>

namespace
{
void Require(bool condition, const char* message)
{
    if (condition) return;
    std::cerr << "FAILED: " << message << '\n';
    std::exit(1);
}

DataModel::TypedDataset NumericDataset(std::uint32_t version)
{
    using namespace DataModel;
    TypedDataset result;
    result.schemaVersion = version;
    result.columns = {
        {"x", "Time", DatasetColumnRole::IndependentVariable},
        {"y", "Value", DatasetColumnRole::DependentVariable}};
    result.rows = {
        {10, {DatasetCell::Finite(1.0), DatasetCell::Finite(4.0)},
            {"source.raw", {}, {}}},
        {11, {DatasetCell::Finite(2.0), DatasetCell::Finite(5.0)},
            {"source.raw", {}, {}}}};
    result.sourceId = "dataset.numeric";
    return result;
}

void TestNumericV1Compatibility()
{
    using namespace DataModel;
    auto dataset = NumericDataset(kTypedDatasetSchemaVersionV1);
    Require(dataset.IsValid(), "numeric v1 dataset remains valid");
    const DatasetCell aggregate{DatasetCellStatus::Finite, 42.0};
    Require(aggregate.HasFiniteValue() && aggregate.value == 42.0,
        "legacy numeric cell aggregate remains source compatible");
    const auto adapted = AdaptDatasetForChart(dataset, {});
    Require(adapted.IsReady() && adapted.data->finitePointCount == 2 &&
        adapted.data->segments.size() == 1 &&
        adapted.data->segments.front().sourceRowIds ==
            std::vector<std::uint64_t>({10, 11}),
        "numeric DatasetChartAdapter projection remains stable");
}

void TestAllPhysicalTypesAndMetadata()
{
    using namespace DataModel;
    TypedDataset dataset;
    dataset.sourceId = "survey.2026";
    dataset.origin = DatasetOrigin::Raw;
    dataset.originalObservationCount = 1;
    dataset.columns = {
        {"measure", "Temperature", DatasetColumnRole::Value,
            DatasetValueType::Numeric, std::string("degC")},
        {"group", "Group", DatasetColumnRole::Value,
            DatasetValueType::Categorical, std::nullopt,
            {{"control", "Control"}, {"test", "Test"}}},
        {"rating", "Rating", DatasetColumnRole::Value,
            DatasetValueType::Ordinal, std::nullopt,
            {{"low", "Low"}, {"medium", "Medium"}, {"high", "High"}}},
        {"captured", "Captured", DatasetColumnRole::Value,
            DatasetValueType::Temporal, std::string("ns"), {},
            DatasetTemporalKind::InstantUnixNanoseconds},
        {"note", "Note", DatasetColumnRole::Value,
            DatasetValueType::Textual}};
    dataset.rows = {{77, {DatasetCell::Finite(21.5),
        DatasetCell::Category("control"), DatasetCell::Category("medium"),
        DatasetCell::Temporal(1'700'000'000'000'000'000LL),
        DatasetCell::Text("calibrated")}, {"file.csv", {}, {}}}};
    Require(dataset.IsValid(), "all schema v2 physical types validate");
    Require(dataset.columns[0].unit == "degC" &&
        dataset.columns[2].categories[0].id == "low" &&
        dataset.columns[2].categories[2].id == "high",
        "unit and explicit ordinal category order are preserved");
    Require(dataset.rows[0].stableId == 77 &&
        dataset.columns[0].id == "measure",
        "stable row and column identities are preserved");

    for (const DatasetTemporalKind kind : {
            DatasetTemporalKind::InstantUnixNanoseconds,
            DatasetTemporalKind::DateDaysSinceUnixEpoch,
            DatasetTemporalKind::DurationNanoseconds})
    {
        dataset.columns[3].temporalKind = kind;
        Require(dataset.IsValid(), "each declared temporal subtype validates");
    }
}

void TestMissingUndefinedAndNonFinite()
{
    using namespace DataModel;
    auto dataset = NumericDataset(kTypedDatasetSchemaVersion);
    dataset.rows[0].cells[1] = DatasetCell::Missing();
    dataset.rows[1].cells[1] = DatasetCell::Finite(
        (std::numeric_limits<double>::quiet_NaN)());
    Require(dataset.IsValid(),
        "missing and normalized undefined numeric states remain valid");
    Require(!dataset.rows[0].cells[1].HasFiniteValue() &&
        !dataset.rows[1].cells[1].HasFiniteValue(),
        "missing/undefined never masquerade as finite numeric values");
    dataset.rows[1].cells[1].value =
        (std::numeric_limits<double>::infinity)();
    Require(!dataset.IsValid(), "raw non-finite payload is rejected");
}

void TestProvenanceAndCardinality()
{
    using namespace DataModel;
    auto raw = NumericDataset(kTypedDatasetSchemaVersion);
    raw.originalObservationCount = 12;
    const auto rawCount = raw.Cardinality();
    Require(raw.IsValid() && rawCount && rawCount->recordCount == 2 &&
        rawCount->originalObservationCount == 12 &&
        !rawCount->derivedRecordCount,
        "raw observation and current record counts remain distinct");
    raw.originalObservationCount =
        (std::numeric_limits<std::uint64_t>::max)();
    Require(raw.IsValid() && raw.Cardinality()->originalObservationCount ==
        (std::numeric_limits<std::uint64_t>::max)(),
        "maximum representable observation count does not overflow");

    auto derived = NumericDataset(kTypedDatasetSchemaVersion);
    derived.origin = DatasetOrigin::Derived;
    derived.originalObservationCount.reset();
    derived.lineage = {{"dataset.raw", "filter.valid-values"}};
    const auto derivedCount = derived.Cardinality();
    Require(derived.IsValid() && derivedCount &&
        !derivedCount->originalObservationCount &&
        derivedCount->derivedRecordCount == derived.rows.size(),
        "derived cardinality preserves unknown original observation count");
    Require(derivedCount->recordCount <=
        (std::numeric_limits<std::uint64_t>::max)(),
        "record cardinality conversion is bounded by uint64");
}

void TestInvalidContracts()
{
    using namespace DataModel;
    auto duplicateColumn = NumericDataset(kTypedDatasetSchemaVersion);
    duplicateColumn.columns[1].id = duplicateColumn.columns[0].id;
    Require(!duplicateColumn.IsValid(), "duplicate column identity rejected");

    auto duplicateRow = NumericDataset(kTypedDatasetSchemaVersion);
    duplicateRow.rows[1].stableId = duplicateRow.rows[0].stableId;
    Require(!duplicateRow.IsValid(), "duplicate stable row identity rejected");

    TypedDataset category;
    category.columns = {{"c", "Category", DatasetColumnRole::Value,
        DatasetValueType::Categorical, std::nullopt,
        {{"a", "A"}, {"b", "B"}}}};
    category.rows = {{1, {DatasetCell::Category("missing-id")}, {}}};
    Require(!category.IsValid(), "unknown stable category identity rejected");
    category.rows[0].cells[0] = DatasetCell::Category("a");
    Require(category.IsValid(), "known stable category identity accepted");
    category.columns[0].categories.push_back({"a", "Duplicate"});
    Require(!category.IsValid(), "duplicate category identity rejected");

    auto wrongPayload = NumericDataset(kTypedDatasetSchemaVersion);
    wrongPayload.rows[0].cells[0] = DatasetCell::Text("1.0");
    Require(!wrongPayload.IsValid(), "text payload cannot enter numeric column");

    auto legacyTyped = category;
    legacyTyped.schemaVersion = kTypedDatasetSchemaVersionV1;
    Require(!legacyTyped.IsValid(), "v1 schema rejects v2 physical types");

    auto rawWithLineage = NumericDataset(kTypedDatasetSchemaVersion);
    rawWithLineage.lineage = {{"upstream", "aggregate"}};
    Require(!rawWithLineage.IsValid(), "raw dataset cannot claim derived lineage");

    auto badUnit = NumericDataset(kTypedDatasetSchemaVersion);
    badUnit.columns[0].unit = std::string{};
    Require(!badUnit.IsValid(), "empty optional unit rejected");
}

void TestExtendedChartMappingContract()
{
    using namespace DataModel;
    TypedDataset dataset;
    dataset.columns = {
        {"x", "X", DatasetColumnRole::IndependentVariable,
            DatasetValueType::Numeric},
        {"y", "Y", DatasetColumnRole::DependentVariable,
            DatasetValueType::Numeric},
        {"z", "Z", DatasetColumnRole::Value, DatasetValueType::Numeric},
        {"category", "Category", DatasetColumnRole::Value,
            DatasetValueType::Categorical, std::nullopt,
            {{"a", "Alpha"}, {"b", "Beta"}}},
        {"time", "Time", DatasetColumnRole::Parameter,
            DatasetValueType::Temporal},
        {"label", "Label", DatasetColumnRole::Value,
            DatasetValueType::Textual}};
    dataset.rows = {{1, {DatasetCell::Finite(1), DatasetCell::Finite(2),
        DatasetCell::Finite(3), DatasetCell::Category("a"),
        DatasetCell::Temporal(10), DatasetCell::Text("first")}}};
    Require(dataset.IsValid(), "mapping fixture valid");

    DatasetChartMapping mapping;
    mapping.mode = DatasetChartMappingMode::Explicit;
    mapping.xColumnId = "x";
    mapping.yColumnId = "y";
    mapping.additionalValueColumnIds = {"z"};
    mapping.categoryColumnId = "category";
    mapping.seriesColumnId = "category";
    mapping.timeColumnId = "time";
    mapping.labelColumnId = "label";
    mapping.facetColumnId = "category";
    const auto validated = ValidateDatasetChartMapping(dataset, mapping);
    Require(validated.IsValid() && validated.resolvedBindings.size() == 8,
        "all typed mapping roles validate without physical coercion");

    const auto adapted = AdaptDatasetForChart(dataset, mapping);
    Require(adapted.status ==
            DatasetChartAdaptationStatus::UnsupportedMultipleValueColumns,
        "legacy single-series adapter rejects rather than drops extra values");
    mapping.additionalValueColumnIds = {"y"};
    Require(ValidateDatasetChartMapping(dataset, mapping).status ==
            DatasetChartMappingValidationStatus::DuplicateColumnSelection,
        "duplicate primary/additional value identity rejected");
    mapping.additionalValueColumnIds.clear();
    mapping.timeColumnId = "category";
    Require(ValidateDatasetChartMapping(dataset, mapping).status ==
            DatasetChartMappingValidationStatus::IncompatibleColumn,
        "category cannot masquerade as typed time");
}
}

int main()
{
    {
        using namespace DataModel;
        TypedDataset live;
        live.columns={{"value","Value",DatasetColumnRole::Value,DatasetValueType::Numeric}};
        for(std::uint64_t i=0;i<1024;++i)live.rows.push_back({i+1,{DatasetCell::Finite(double(i))}});
        std::vector<TypedDataset> history;
        auto firstReader=std::async(std::launch::async,[snapshot=live]
        {
            double sum=0;for(const auto& row:snapshot.rows)sum+=row.cells[0].value;
            return sum;
        });
        auto secondReader=std::async(std::launch::async,[snapshot=live]
        {
            std::uint64_t sum=0;for(const auto& row:snapshot.rows)sum+=row.stableId;
            return sum;
        });
        for(std::size_t revision=0;revision<64;++revision)
        {
            history.push_back(live);
            for(const auto index:{std::size_t{255},std::size_t{256},std::size_t{700}})
            {
                auto row=std::as_const(live).rows[index];
                row.cells[0]=DatasetCell::Finite(-double(revision+1));
                live.rows.ReplaceRow(index,std::move(row));
            }
            Require(std::as_const(history.back()).rows[255].cells[0].value==
                (revision?-double(revision):255.0),"retained history version unchanged");
            Require(&std::as_const(live).rows[900]==&std::as_const(history.front()).rows[900],
                "untouched chunk shared across history");
        }
        Require(firstReader.get()==523776.0,"background numeric snapshot isolated");
        Require(secondReader.get()==524800,"background identity snapshot isolated");
        live.rows.push_back({1025,{DatasetCell::Finite(1024)}});
        Require(history.back().rows.size()==1024,"append leaves old history size unchanged");
        live.rows.erase(live.rows.begin()+255,live.rows.begin()+257);
        Require(std::as_const(live).rows[255].stableId==258,"cross-chunk erase preserves identity");
        Require(std::as_const(history.front()).rows[255].stableId==256,"erase leaves old version intact");
        history.clear();
        Require(live.rows.size()==1023,"history release leaves live data valid");
    }
    {
        using namespace DataModel;
        TypedDataset original;
        original.columns={{"value","Value",DatasetColumnRole::Value,DatasetValueType::Numeric}};
        for(std::uint64_t i=0;i<1000;++i)
            original.rows.push_back({i+1,{DatasetCell::Finite(static_cast<double>(i))}});
        auto version=original;
        Require(original.rows.SharedChunkCount()==4,"initial row buffers actually shared");
        const auto& before=std::as_const(original);
        const auto& after=std::as_const(version);
        const auto* unchanged=&before.rows[700];
        version.rows[20].cells[0]=DatasetCell::Finite(-1);
        Require(before.rows[20].cells[0].value==20,"old version isolated");
        Require(&after.rows[700]==unchanged,"untouched chunk remains shared");
        Require(&after.rows[20]!=&before.rows[20],"edited chunk detached");
        Require(original.rows.SharedChunkCount()==3,"exactly one of four chunks detached");
        auto& escaped=version.rows[700];
        auto frozen=version;
        escaped.cells[0]=DatasetCell::Finite(-2);
        Require(std::as_const(frozen).rows[700].cells[0].value==700,
            "reference acquired before snapshot cannot mutate snapshot");
        Require(before.rows.ContiguousRows(250,30).size()==6,"row batch stops at physical boundary");
        version.rows.erase(version.rows.begin()+10,version.rows.begin()+12);
        Require(version.rows.size()==998 && before.rows.size()==1000,"structural edit isolated");
        Require(std::as_const(version).rows[10].stableId==13,"erase preserves survivor identities");
    }
    {
        using namespace DataModel;
        auto dataset=NumericDataset(kTypedDatasetSchemaVersion);
        dataset.rows[0].cells[0]=DatasetCell::Invalid("not a number");
        Require(dataset.IsValid(),"invalid lexeme retained as explicit status");
        Require(dataset.rows[0].cells[0].status!=DatasetCell::Finite(
            std::numeric_limits<double>::quiet_NaN()).status,"invalid is distinct from NaN");
        Require(dataset.rows[0].cells[0].status!=DatasetCell::Missing().status,
            "invalid is distinct from missing");
        dataset.schemaVersion=kTypedDatasetSchemaVersionV2;
        Require(!dataset.IsValid(),"schema 2 rejects new invalid status");
        dataset=NumericDataset(kTypedDatasetSchemaVersionV2);
        Require(dataset.IsValid(),"schema 2 still accepted");
    }
    TestNumericV1Compatibility();
    TestAllPhysicalTypesAndMetadata();
    TestMissingUndefinedAndNonFinite();
    TestProvenanceAndCardinality();
    TestInvalidContracts();
    TestExtendedChartMappingContract();
    std::cout << "TypedDatasetTests passed\n";
    return 0;
}
