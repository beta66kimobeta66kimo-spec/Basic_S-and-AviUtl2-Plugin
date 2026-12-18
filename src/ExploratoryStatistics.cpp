#include "AverageRanks.h"
#include "ExploratoryStatistics.h"

#include "Statistics.h"
#include "DatasetInspection.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <numeric>
#include <sstream>

namespace DataModel
{
namespace
{
std::optional<std::size_t> FindColumn(const TypedDataset& dataset,
    const std::string& id)
{
    for (std::size_t i = 0; i < dataset.columns.size(); ++i)
        if (dataset.columns[i].id == id) return i;
    return std::nullopt;
}

bool NumericColumn(const TypedDataset& dataset, std::size_t index)
{
    return index < dataset.columns.size() &&
        dataset.columns[index].valueType == DatasetValueType::Numeric;
}

bool CorrelationColumn(const TypedDataset& dataset, std::size_t index)
{
    if (!IsMeasureCandidate(dataset.columns.at(index))) return false;
    for (const auto& row : dataset.rows) {
        const auto& cell=row.cells[index];
        if(cell.status==DatasetCellStatus::Missing)continue;
        const auto projected=ExactNumericProjection(cell);
        if(!projected || !std::isfinite(*projected))return false;
    }
    return true;
}

std::string CellLabel(const DatasetColumn& column, const DatasetCell& cell,
    std::size_t ordinal)
{
    if (cell.HasCategoryValue())
    {
        const auto found = std::find_if(column.categories.begin(),
            column.categories.end(), [&](const DatasetCategory& category)
            { return category.id == cell.textValue; });
        return found != column.categories.end() && !found->displayName.empty()
            ? found->displayName : cell.textValue;
    }
    if (cell.HasTextValue()) return cell.textValue;
    if (cell.HasTemporalValue()) return std::to_string(cell.temporalValue);
    if (cell.HasFiniteValue()) return std::to_string(cell.value);
    return std::to_string(ordinal + 1);
}

std::string CellIdentity(const DatasetCell& cell, std::size_t ordinal)
{
    if (cell.HasCategoryValue() || cell.HasTextValue()) return cell.textValue;
    if (cell.HasTemporalValue()) return "time:" + std::to_string(cell.temporalValue);
    if (cell.HasFiniteValue())
    {
        std::ostringstream stream;
        stream.precision(17);
        stream << cell.value;
        return "number:" + stream.str();
    }
    return "missing:" + std::to_string(ordinal);
}

struct Products { std::size_t count; double xx,yy,xy; int exponent; };
template<class Scan>
Products CenteredProducts(Scan scan)
{
    // Independently scale each axis by a power of two before centering.
    // A translated origin preserves small differences at large offsets.
    double maxX=0, maxY=0;
    std::size_t n=0;
    scan([&](double x,double y){
        if(!std::isfinite(x)||!std::isfinite(y))return;
        maxX=(std::max)(maxX,std::abs(x));
        maxY=(std::max)(maxY,std::abs(y));
        ++n;
    });
    if(n==0)return {};
    int ex=0,ey=0;
    std::frexp(maxX,&ex);
    std::frexp(maxY,&ey);
    struct Sum {
        double value=0, correction=0;
        void add(double term){
            const double adjusted=term-correction;
            const double next=value+adjusted;
            correction=(next-value)-adjusted;
            value=next;
        }
    };
    Sum sx,sy,xx,yy,xy;
    double ox=0,oy=0;
    bool first=true;
    scan([&](double x,double y){
        if(!std::isfinite(x)||!std::isfinite(y))return;
        const double a=std::ldexp(x,-ex), b=std::ldexp(y,-ey);
        if(first){ox=a;oy=b;first=false;}
        sx.add(a-ox);
        sy.add(b-oy);
    });
    const double mx=sx.value/n,my=sy.value/n;
    scan([&](double x,double y){
        if(!std::isfinite(x)||!std::isfinite(y))return;
        const double dx=(std::ldexp(x,-ex)-ox)-mx;
        const double dy=(std::ldexp(y,-ey)-oy)-my;
        xx.add(dx*dx);
        yy.add(dy*dy);
        xy.add(dx*dy);
    });
    return {n,xx.value,yy.value,xy.value,ex+ey};
}

PearsonCorrelationResult PearsonFromPairs(const TypedDataset& dataset,
    const std::string& xId, const std::string& yId,
    std::size_t xIndex, std::size_t yIndex)
{
    std::vector<std::pair<double, double>> pairs;
    pairs.reserve(dataset.rows.size());
    for (const auto& row : dataset.rows)
    {
        const auto& x = row.cells[xIndex];
        const auto& y = row.cells[yIndex];
        const auto a=ExactNumericProjection(x), b=ExactNumericProjection(y);
        if (a && b) pairs.emplace_back(*a,*b);
    }
    auto result = ComputePearsonFromFinitePairs(pairs, dataset.rows.size());
    result.provenance.sourceDatasetId = dataset.sourceId;
    result.provenance.sourceColumnIds = {xId, yId};
    return result;
}
}

PearsonCorrelationResult ComputePearsonFromFinitePairs(
    const std::vector<std::pair<double, double>>& pairs,
    std::size_t candidateObservationCount)
{
    PearsonCorrelationResult result;
    result.provenance.method = "Pearson product-moment correlation";
    result.provenance.parameters = "pairwise-complete";
    result.provenance.sourceObservationCount = candidateObservationCount;
    const auto [n,sumXX,sumYY,sumXY,scale]=CenteredProducts([&](auto visit){
        for(const auto& [x,y]:pairs)visit(x,y);
    });
    result.provenance.validObservationCount = n;
    result.provenance.excludedObservationCount = candidateObservationCount >= n
        ? candidateObservationCount - n : 0;
    if (n < 2)
    { result.status = StatisticalStatus::InsufficientSample;
      result.diagnostic = "Pearson correlation requires at least two finite pairs.";
      return result; }
    if (!(sumXX > 0.0) || !(sumYY > 0.0))
    { result.status = StatisticalStatus::InvalidParameter;
      result.diagnostic = "Pearson correlation is undefined for a constant column.";
      return result; }
    const double r = sumXY / std::sqrt(sumXX) / std::sqrt(sumYY);
    if (!std::isfinite(r))
    { result.status = StatisticalStatus::InvalidParameter;
      result.diagnostic = "Pearson correlation produced a non-finite result.";
      return result; }
    result.coefficient = (std::clamp)(r, -1.0, 1.0);
    result.status = StatisticalStatus::Ready;
    return result;
}

DatasetKdeResult ComputeDatasetKde(const TypedDataset& dataset,
    const std::string& columnId, KernelDensityBandwidthMode mode,
    double manualBandwidth, std::size_t segments)
{
    DatasetKdeResult result;
    result.provenance = {dataset.sourceId, {columnId}, "Gaussian KDE",
        mode == KernelDensityBandwidthMode::AutomaticSilverman
            ? "Silverman robust bandwidth" : "explicit bandwidth",
        dataset.rows.size()};
    if (!dataset.IsValid())
    { result.diagnostic = "Dataset is invalid."; return result; }
    const auto index = FindColumn(dataset, columnId);
    if (!index)
    { result.status = StatisticalStatus::MissingColumn;
      result.diagnostic = "The KDE column does not exist."; return result; }
    if (!NumericColumn(dataset, *index))
    { result.status = StatisticalStatus::IncompatibleType;
      result.diagnostic = "KDE requires a numeric column."; return result; }
    std::vector<double> values;
    values.reserve(dataset.rows.size());
    for (const auto& row : dataset.rows)
        if (row.cells[*index].HasFiniteValue()) values.push_back(row.cells[*index].value);
    result.provenance.validObservationCount = values.size();
    result.provenance.excludedObservationCount = dataset.rows.size() - values.size();
    result.estimate = BuildKernelDensityEstimate(
        BuildDistributionObservationSet(values), mode, manualBandwidth);
    if (!result.estimate.valid)
    { result.status = values.size() < 2 ? StatisticalStatus::InsufficientSample :
          StatisticalStatus::InvalidParameter;
      result.diagnostic = "KDE requires non-degenerate finite observations and a positive bandwidth.";
      return result; }
    result.curve = SampleKernelDensity(result.estimate, segments);
    if (!result.curve.valid)
    { result.status = StatisticalStatus::InvalidParameter;
      result.diagnostic = "KDE evaluation domain is invalid."; return result; }
    result.status = StatisticalStatus::Ready;
    return result;
}

PearsonCorrelationResult ComputePearsonCorrelation(const TypedDataset& dataset,
    const std::string& xColumnId, const std::string& yColumnId)
{
    PearsonCorrelationResult result;
    if (!dataset.IsValid())
    { result.diagnostic = "Dataset is invalid."; return result; }
    const auto x = FindColumn(dataset, xColumnId), y = FindColumn(dataset, yColumnId);
    if (!x || !y)
    { result.status = StatisticalStatus::MissingColumn;
      result.diagnostic = "A Pearson correlation column does not exist."; return result; }
    if (!CorrelationColumn(dataset, *x) || !CorrelationColumn(dataset, *y))
    { result.status = StatisticalStatus::IncompatibleType;
      result.diagnostic = "Expected numeric measures. Check ID roles, invalid or nonfinite values and Int64 precision."; return result; }
    return PearsonFromPairs(dataset, xColumnId, yColumnId, *x, *y);
}

PearsonCorrelationResult ComputeSpearmanCorrelation(const TypedDataset& dataset,
    const std::string& xColumnId, const std::string& yColumnId)
{
    PearsonCorrelationResult result;
    if(!dataset.IsValid()){result.diagnostic="Dataset is invalid.";return result;}
    const auto x=FindColumn(dataset,xColumnId),y=FindColumn(dataset,yColumnId);
    if(!x||!y){result.status=StatisticalStatus::MissingColumn;
        result.diagnostic="A Spearman correlation column does not exist.";return result;}
    if(!CorrelationColumn(dataset,*x)||!CorrelationColumn(dataset,*y))
    {result.status=StatisticalStatus::IncompatibleType;
     result.diagnostic="Expected numeric measures. Check ID roles, invalid or nonfinite values and Int64 precision.";return result;}
    std::vector<std::pair<double,double>> pairs;
    for(const auto& row:dataset.rows)
    {
        auto a=ExactNumericProjection(row.cells[*x]), b=ExactNumericProjection(row.cells[*y]);
        if(a && b)pairs.emplace_back(*a,*b);
    }
    std::vector<double> xv,yv;for(const auto& pair:pairs){xv.push_back(pair.first);yv.push_back(pair.second);}
    const auto xr=AverageRanks(xv),yr=AverageRanks(yv);std::vector<std::pair<double,double>> ranked;
    for(std::size_t i=0;i<xr.size();++i)ranked.emplace_back(xr[i],yr[i]);
    result=ComputePearsonFromFinitePairs(ranked,dataset.rows.size());
    result.provenance.sourceDatasetId=dataset.sourceId;
    result.provenance.sourceColumnIds={xColumnId,yColumnId};
    result.provenance.method="Spearman rank correlation (average ranks for ties)";
    return result;
}

CovarianceResult ComputeCovariance(const TypedDataset& dataset,
    const std::string& xColumnId,const std::string& yColumnId)
{
    CovarianceResult result;result.provenance={dataset.sourceId,{xColumnId,yColumnId},
        "Pairwise covariance","pairwise-complete",dataset.rows.size()};
    const auto x=FindColumn(dataset,xColumnId),y=FindColumn(dataset,yColumnId);
    if(!dataset.IsValid()){result.diagnostic="Dataset is invalid.";return result;}
    if(!x||!y){result.status=StatisticalStatus::MissingColumn;result.diagnostic="A covariance column does not exist.";return result;}
    if(!CorrelationColumn(dataset,*x)||!CorrelationColumn(dataset,*y)){result.status=StatisticalStatus::IncompatibleType;result.diagnostic="Expected numeric measures. Check ID roles, invalid or nonfinite values and Int64 precision.";return result;}
    const auto moments=CenteredProducts([&](auto visit){
        for(const auto& row:dataset.rows){
            auto a=ExactNumericProjection(row.cells[*x]), b=ExactNumericProjection(row.cells[*y]);
            if(a&&b)visit(*a,*b);
        }
    });
    const auto n=moments.count;
    result.provenance.validObservationCount=n;result.provenance.excludedObservationCount=dataset.rows.size()-n;
    if(n==0){result.status=StatisticalStatus::InsufficientSample;result.diagnostic="Covariance requires at least one finite pair.";return result;}
    const double population=std::ldexp(moments.xy/n,moments.exponent);
    const double sample=n>1?std::ldexp(moments.xy/(n-1),moments.exponent):0;
    if(!std::isfinite(population)||!std::isfinite(sample)||(population==0 && moments.xy!=0)){
        result.status=StatisticalStatus::InvalidParameter;
        result.diagnostic="Covariance outside binary64 range.";
        return result;
    }
    result.populationCovariance=population;
    if(n>=2)result.sampleCovariance=sample;
    result.status=StatisticalStatus::Ready;return result;
}

const CorrelationMatrixCell* CorrelationMatrixResult::At(
    std::size_t row, std::size_t column) const noexcept
{
    if (row >= columnIds.size() || column >= columnIds.size()) return nullptr;
    return &cells[row * columnIds.size() + column];
}

CorrelationMatrixResult ComputeCorrelationMatrix(const TypedDataset& dataset,
    const std::vector<std::string>& columnIds)
{
    CorrelationMatrixResult result;
    result.provenance = {dataset.sourceId, columnIds,
        "Pearson correlation matrix", "pairwise-complete", dataset.rows.size()};
    if (!dataset.IsValid())
    { result.diagnostic = "Dataset is invalid."; return result; }
    if (columnIds.empty())
    { result.status = StatisticalStatus::EmptySelection;
      result.diagnostic = "Select at least one numeric column."; return result; }
    std::vector<std::size_t> indices;
    for (const auto& id : columnIds)
    {
        const auto index = FindColumn(dataset, id);
        if (!index) { result.status = StatisticalStatus::MissingColumn;
            result.diagnostic = "A correlation column does not exist."; return result; }
        if (!CorrelationColumn(dataset, *index)) { result.status = StatisticalStatus::IncompatibleType;
            result.diagnostic = "Expected numeric measures. Check ID roles, invalid or nonfinite values and Int64 precision."; return result; }
        indices.push_back(*index);
        result.displayNames.push_back(dataset.columns[*index].displayName);
    }
    result.columnIds = columnIds;
    result.cells.resize(columnIds.size() * columnIds.size());
    for (std::size_t row = 0; row < columnIds.size(); ++row)
        for (std::size_t column = row; column < columnIds.size(); ++column)
        {
            const auto pair = PearsonFromPairs(dataset, columnIds[row],
                columnIds[column], indices[row], indices[column]);
            CorrelationMatrixCell cell{pair.status, pair.coefficient,
                pair.provenance.validObservationCount,
                pair.provenance.excludedObservationCount, pair.diagnostic};
            result.cells[row * columnIds.size() + column] = cell;
            result.cells[column * columnIds.size() + row] = cell;
        }
    result.status = StatisticalStatus::Ready;
    return result;
}

ViolinAnalysisResult ComputeViolinAnalysis(const TypedDataset& dataset,
    const std::string& valueColumnId,
    const std::optional<std::string>& groupColumnId,
    KernelDensityBandwidthMode mode, double manualBandwidth,
    std::size_t segments)
{
    ViolinAnalysisResult result;
    result.provenance = {dataset.sourceId, {valueColumnId}, "Violin KDE",
        "per-group peak-normalized width", dataset.rows.size()};
    const auto value = FindColumn(dataset, valueColumnId);
    if (!dataset.IsValid() || !value)
    { result.status = value ? StatisticalStatus::InvalidDataset : StatisticalStatus::MissingColumn;
      result.diagnostic = "The Violin source is invalid."; return result; }
    if (!NumericColumn(dataset, *value))
    { result.status = StatisticalStatus::IncompatibleType;
      result.diagnostic = "Violin Plot requires a numeric value column."; return result; }
    std::optional<std::size_t> group;
    if (groupColumnId)
    {
        group = FindColumn(dataset, *groupColumnId);
        if (!group) { result.status = StatisticalStatus::MissingColumn;
            result.diagnostic = "The Violin group column does not exist."; return result; }
        result.provenance.sourceColumnIds.push_back(*groupColumnId);
    }
    struct Bucket { std::string id, label; std::vector<double> values;
        std::vector<std::uint64_t> rows; };
    std::vector<Bucket> buckets;
    std::map<std::string, std::size_t> lookup;
    if (group)
        for (const auto& category : dataset.columns[*group].categories)
        {
            lookup.emplace(category.id, buckets.size());
            buckets.push_back({category.id,
                category.displayName.empty() ? category.id : category.displayName,
                {}, {}});
        }
    for (std::size_t ordinal = 0; ordinal < dataset.rows.size(); ++ordinal)
    {
        const auto& row = dataset.rows[ordinal];
        if (!row.cells[*value].HasFiniteValue()) continue;
        const std::string id = group ? CellIdentity(row.cells[*group], ordinal) : "all";
        const std::string label = group ? CellLabel(dataset.columns[*group],
            row.cells[*group], ordinal) : "All";
        auto [it, inserted] = lookup.emplace(id, buckets.size());
        if (inserted) buckets.push_back({id, label, {}, {}});
        auto& bucket = buckets[it->second];
        bucket.values.push_back(row.cells[*value].value);
        bucket.rows.push_back(row.stableId);
    }
    for (const auto& bucket : buckets)
    {
        if (bucket.values.size() < 2) continue;
        DatasetKdeResult density;
        density.provenance = {dataset.sourceId, {valueColumnId},
            "Gaussian KDE", mode == KernelDensityBandwidthMode::AutomaticSilverman
                ? "Silverman robust bandwidth" : "explicit bandwidth",
            bucket.values.size(), bucket.values.size(), 0};
        density.estimate = BuildKernelDensityEstimate(
            BuildDistributionObservationSet(bucket.values), mode, manualBandwidth);
        density.curve = SampleKernelDensity(density.estimate, segments);
        density.status = density.estimate.valid && density.curve.valid
            ? StatisticalStatus::Ready : StatisticalStatus::InvalidParameter;
        if (!density.IsReady()) continue;
        ViolinGroupResult groupResult;
        groupResult.stableIdentity = bucket.id;
        groupResult.displayLabel = bucket.label;
        groupResult.sourceRowIds = bucket.rows;
        groupResult.density = std::move(density);
        groupResult.firstQuartile = *CalculateLinearQuantile(bucket.values, .25);
        groupResult.median = *CalculateLinearQuantile(bucket.values, .5);
        groupResult.thirdQuartile = *CalculateLinearQuantile(bucket.values, .75);
        result.peakDensity = (std::max)(result.peakDensity,
            groupResult.density.curve.peakDensity);
        result.groups.push_back(std::move(groupResult));
    }
    result.provenance.validObservationCount = std::accumulate(result.groups.begin(),
        result.groups.end(), std::size_t{}, [](std::size_t n, const auto& groupValue)
        { return n + groupValue.sourceRowIds.size(); });
    result.provenance.excludedObservationCount = dataset.rows.size() -
        result.provenance.validObservationCount;
    if (result.groups.empty())
    { result.status = StatisticalStatus::InsufficientSample;
      result.diagnostic = "No Violin group has two finite observations."; return result; }
    result.status = StatisticalStatus::Ready;
    return result;
}

RegressionDiagnosticsResult ComputeRegressionDiagnostics(
    const TypedDataset& dataset, const std::string& xColumnId,
    const std::string& yColumnId)
{
    RegressionDiagnosticsResult result;
    result.provenance = {dataset.sourceId, {xColumnId, yColumnId},
        "ordinary least-squares linear regression", "pairwise-complete",
        dataset.rows.size()};
    const auto x = FindColumn(dataset, xColumnId), y = FindColumn(dataset, yColumnId);
    if (!dataset.IsValid() || !x || !y)
    { result.status = dataset.IsValid() ? StatisticalStatus::MissingColumn :
          StatisticalStatus::InvalidDataset;
      result.diagnostic = "The regression source is invalid."; return result; }
    if (!NumericColumn(dataset, *x) || !NumericColumn(dataset, *y))
    { result.status = StatisticalStatus::IncompatibleType;
      result.diagnostic = "Regression requires numeric columns."; return result; }
    std::vector<double> xValues;
    std::vector<float> yValues;
    for (const auto& row : dataset.rows)
        if (row.cells[*x].HasFiniteValue() && row.cells[*y].HasFiniteValue())
        {
            xValues.push_back(row.cells[*x].value);
            yValues.push_back(static_cast<float>(row.cells[*y].value));
            result.sourceRowIds.push_back(row.stableId);
        }
    result.regression = CalculateLinearRegression(xValues, yValues);
    result.provenance.validObservationCount = result.sourceRowIds.size();
    result.provenance.excludedObservationCount = dataset.rows.size() - result.sourceRowIds.size();
    if (!result.regression.valid)
    { result.status = StatisticalStatus::InsufficientSample;
      result.diagnostic = "Linear regression requires non-degenerate paired observations.";
      return result; }
    const double n = static_cast<double>(result.regression.finiteCount);
    result.meanSquaredError = result.regression.sse / n;
    result.rootMeanSquaredError = std::sqrt(result.meanSquaredError);
    if (result.regression.finiteCount > 2)
        result.residualStandardError = std::sqrt(result.regression.sse / (n - 2.0));
    result.status = StatisticalStatus::Ready;
    return result;
}

ExplicitIntervalResult ResolveExplicitIntervals(const TypedDataset& dataset,
    const std::string& centralColumnId, const std::string& lowerColumnId,
    const std::string& upperColumnId,
    const std::optional<std::string>& categoryColumnId,
    const std::optional<std::string>& xColumnId)
{
    ExplicitIntervalResult result;
    result.provenance = {dataset.sourceId,
        {centralColumnId, lowerColumnId, upperColumnId}, "explicit interval",
        "lower <= central <= upper", dataset.rows.size()};
    const auto central = FindColumn(dataset, centralColumnId);
    const auto lower = FindColumn(dataset, lowerColumnId);
    const auto upper = FindColumn(dataset, upperColumnId);
    const auto category = categoryColumnId ? FindColumn(dataset, *categoryColumnId) : std::nullopt;
    const auto x = xColumnId ? FindColumn(dataset, *xColumnId) : std::nullopt;
    if (!dataset.IsValid() || !central || !lower || !upper ||
        (categoryColumnId && !category) || (xColumnId && !x))
    { result.status = dataset.IsValid() ? StatisticalStatus::MissingColumn : StatisticalStatus::InvalidDataset;
      result.diagnostic = "An explicit interval column does not exist."; return result; }
    if (!NumericColumn(dataset, *central) || !NumericColumn(dataset, *lower) ||
        !NumericColumn(dataset, *upper) || (x && !NumericColumn(dataset, *x)))
    { result.status = StatisticalStatus::IncompatibleType;
      result.diagnostic = "Explicit interval values and X must be numeric."; return result; }
    for (std::size_t i = 0; i < dataset.rows.size(); ++i)
    {
        const auto& row = dataset.rows[i];
        const auto& c = row.cells[*central]; const auto& l = row.cells[*lower];
        const auto& u = row.cells[*upper];
        if (!c.HasFiniteValue() || !l.HasFiniteValue() || !u.HasFiniteValue() ||
            (x && !row.cells[*x].HasFiniteValue())) continue;
        if (l.value > c.value || c.value > u.value)
        { result.status = StatisticalStatus::InvalidParameter;
          result.diagnostic = "Every interval must satisfy lower <= central <= upper.";
          return result; }
        result.observations.push_back({row.stableId,
            category ? CellLabel(dataset.columns[*category],
                row.cells[*category], i) : std::to_string(i + 1),
            x ? row.cells[*x].value : static_cast<double>(i),
            c.value, l.value, u.value});
    }
    result.provenance.validObservationCount = result.observations.size();
    result.provenance.excludedObservationCount = dataset.rows.size() - result.observations.size();
    if (result.observations.empty())
    { result.status = StatisticalStatus::EmptySelection;
      result.diagnostic = "No finite explicit intervals are available."; return result; }
    result.status = StatisticalStatus::Ready;
    return result;
}

SummaryIntervalResult ComputeSummaryInterval(const TypedDataset& dataset,
    const std::string& valueColumnId, SummaryIntervalMode mode)
{
    SummaryIntervalResult result; result.mode=mode;
    const auto statistics=ComputeDescriptiveStatistics(dataset,valueColumnId);
    if(!statistics.IsReady()||!statistics.sampleStandardDeviation)
    {result.status=StatisticalStatus::InsufficientSample;
     result.diagnostic="A summary interval requires at least two finite observations.";return result;}
    result.sampleCount=statistics.validCount;result.mean=statistics.mean;
    result.sampleStandardDeviation=*statistics.sampleStandardDeviation;
    result.standardError=result.sampleStandardDeviation/std::sqrt(
        static_cast<double>(result.sampleCount));
    double extent=result.sampleStandardDeviation;
    if(mode==SummaryIntervalMode::MeanStandardError)extent=result.standardError;
    else if(mode==SummaryIntervalMode::MeanConfidence95)
    {
        // Two-sided 95% Student-t critical values (0.975 quantile). Small
        // samples never receive the asymptotic 1.96 shortcut.
        static constexpr double t975[]={0,12.706,4.303,3.182,2.776,2.571,
            2.447,2.365,2.306,2.262,2.228,2.201,2.179,2.160,2.145,2.131,
            2.120,2.110,2.101,2.093,2.086,2.080,2.074,2.069,2.064,2.060,
            2.056,2.052,2.048,2.045,2.042};
        const auto df=result.sampleCount-1;
        result.criticalValue=df<=30?t975[df]:df<=40?2.021:df<=60?2.000:
            df<=120?1.980:1.960;
        extent=result.criticalValue*result.standardError;
    }
    else result.criticalValue=1.0;
    result.lower=result.mean-extent;result.upper=result.mean+extent;
    if(!std::isfinite(result.lower)||!std::isfinite(result.upper))
    {result.diagnostic="The summary interval is non-finite.";return result;}
    result.status=StatisticalStatus::Ready;return result;
}
}
