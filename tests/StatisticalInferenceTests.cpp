#include "StatisticalInference.h"
#include "Standalone/StandaloneInferenceDialog.h"
#include "ExploratoryChart.h"
#include "DataImportModel.h"
#include "DelimitedTextParser.h"

#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>

namespace
{
bool Near(double actual,double expected,double tolerance)
{ return std::abs(actual-expected)<=tolerance; }

DataModel::TypedDataset PairedDataset()
{
    using namespace DataModel;TypedDataset data;data.sourceId="reference.paired";
    data.columns={{"before","Before",DatasetColumnRole::Value,DatasetValueType::Numeric},
        {"after","After",DatasetColumnRole::Value,DatasetValueType::Numeric}};
    for(std::size_t i=0;i<6;++i)data.rows.push_back({100+i,{DatasetCell::Finite(10.0+i),DatasetCell::Finite(9.0)}});
    data.rows[2].cells[1]=DatasetCell::Missing();data.originalObservationCount=6;return data;
}
}

int main()
{
    assert(StandaloneInferenceUI::FormatNumber(2.5e-12, true) != L"0");
    assert(StandaloneInferenceUI::FormatNumber(2.5e-12, true).find(L"e-") !=
        std::wstring::npos);
    assert(StandaloneInferenceUI::FormatNumber(
        std::numeric_limits<double>::quiet_NaN()) == L"Unavailable");
    using StandaloneInferenceUI::Field;
    using StandaloneInferenceUI::Method;
    for(const int dpiPercent:{100,125,150,200})
    {
        for(const auto size:{std::pair{760,660},std::pair{1100,720}})
        {
            for(int methodValue=static_cast<int>(Method::Normal);
                methodValue<=static_cast<int>(Method::ChiIndependence);
                ++methodValue)
            {
                const auto layout=StandaloneInferenceUI::CalculateWorkspaceLayout(
                    size.first*dpiPercent/100,size.second*dpiPercent/100,
                    dpiPercent,static_cast<Method>(methodValue));
                int previousBottom=0;
                for(const auto& field:layout.fields)
                {
                    if(!field.visible)continue;
                    assert(field.label.y>=previousBottom);
                    assert(field.logicalControl.y==field.label.y);
                    assert(field.logicalControl.Right()<=
                        size.first*dpiPercent/100);
                    previousBottom=field.logicalControl.Bottom();
                }
                for(const Field field:{Field::Level,Field::Value,
                    Field::ParameterA,Field::ParameterB})
                {
                    const auto& geometry=layout.fields[
                        static_cast<std::size_t>(field)];
                    if(geometry.visible)
                        assert(geometry.windowControl.height==
                            geometry.logicalControl.height);
                }
                assert(layout.run.y>=previousBottom);
                assert(layout.report.Bottom()<=layout.status.y);
                assert(layout.close.Bottom()<=size.second*dpiPercent/100);
            }
        }
    }
    const auto fisherVisibility=StandaloneInferenceUI::VisibleFields(
        Method::FisherF);
    assert(fisherVisibility[static_cast<std::size_t>(Field::Value)]&&
        fisherVisibility[static_cast<std::size_t>(Field::Operation)]&&
        fisherVisibility[static_cast<std::size_t>(Field::ParameterA)]&&
        fisherVisibility[static_cast<std::size_t>(Field::ParameterB)]);
    using namespace Statistics;
    // Reference quantiles/probabilities are from R 4.x qnorm/qt/qchisq/qf
    // and NIST distribution tables. Tolerances include double roundoff and
    // iterative inversion error, not statistical approximation error.
    DistributionParameters normal;normal.kind=DistributionKind::Normal;
    assert(Near(ProbabilityDensity(normal,0.0).value,0.3989422804014327,1e-14));
    assert(Near(CumulativeProbability(normal,1.959963984540054).value,.975,2e-14));
    assert(Near(SurvivalProbability(normal,8.0).value,6.22096057427178e-16,1e-28));
    assert(Near(Quantile(normal,.975).value,1.959963984540054,2e-12));
    assert(std::isinf(Quantile(normal,0.0).value)&&Quantile(normal,0.0).value<0.0);

    DistributionParameters student;student.kind=DistributionKind::StudentT;
    student.degreesOfFreedom=10.0;
    assert(Near(CumulativeProbability(student,2.2281388519649385).value,.975,2e-12));
    student.degreesOfFreedom=5.0;
    assert(Near(Quantile(student,.975).value,2.570581835636305,2e-10));
    assert(Near(CumulativeProbability(student,Quantile(student,.001).value).value,.001,1e-12));

    DistributionParameters chi;chi.kind=DistributionKind::ChiSquare;
    chi.degreesOfFreedom=4.0;
    assert(Near(CumulativeProbability(chi,9.487729036781154).value,.95,2e-12));
    assert(Near(Quantile(chi,.95).value,9.487729036781154,2e-10));
    DistributionParameters fisher;fisher.kind=DistributionKind::FisherF;
    fisher.numeratorDegreesOfFreedom=5.0;fisher.denominatorDegreesOfFreedom=10.0;
    assert(Near(CumulativeProbability(fisher,3.3258345304130112).value,.95,2e-11));
    assert(Near(Quantile(fisher,.95).value,3.3258345304130112,2e-9));
    assert(Near(CumulativeProbability(fisher,Quantile(fisher,.999).value).value,.999,2e-11));
    fisher.numeratorDegreesOfFreedom=0.0;
    assert(!CumulativeProbability(fisher,1.0).valid);
    student.degreesOfFreedom=0.0;assert(!ProbabilityDensity(student,0.0).valid);
    assert(!Quantile(normal,-.1).valid);

    NumericSample one{"sample.one","value",{}, {2,4,4,4,5,5,7,9},0};
    const auto interval=OneSampleMeanConfidenceInterval(one,.95);
    assert(interval.IsReady()&&interval.sampleSize==8);
    assert(Near(interval.estimates.front().value,5.0,1e-14));
    assert(Near(interval.confidenceInterval->lower,3.2125140,2e-6));
    assert(Near(interval.confidenceInterval->upper,6.7874860,2e-6));
    const auto oneTest=OneSampleTTest(one,4.0);
    assert(oneTest.IsReady());
    assert(Near(*oneTest.testStatistic,1.3228756555322954,2e-13));
    assert(Near(*oneTest.pValue,.2274535,2e-6));
    assert(*OneSampleTTest(one,4.0,AlternativeHypothesis::Greater).pValue<.12);
    assert(*OneSampleTTest(one,4.0,AlternativeHypothesis::Less).pValue>.88);

    NumericSample first{"sample.two","a",{}, {12,15,14,10,13},0};
    NumericSample second{"sample.two","b",{}, {8,9,11,7,10,6},0};
    const auto welch=WelchTTest(first,second);
    assert(welch.IsReady()&&welch.sampleSize==5&&welch.secondSampleSize==6);
    assert(Near(welch.estimates.back().value,4.3,1e-14));
    assert(Near(*welch.testStatistic,3.7379,2e-4));
    assert(*welch.pValue>.004&&*welch.pValue<.006);
    assert(welch.confidenceInterval->lower>1.6&&welch.confidenceInterval->upper<7.0);

    PairedNumericSample paired{"sample.paired","before","after",{1,2,3,4,5},
        {2,4,6,8,10},{1,2,3,4,5},1};
    const auto pairedTest=PairedTTest(paired);
    assert(pairedTest.IsReady()&&pairedTest.sampleSize==5&&pairedTest.excludedObservations==1);
    assert(Near(*pairedTest.testStatistic,4.242640687119285,2e-12));
    assert(Near(*pairedTest.pValue,.0132356,2e-6));
    const auto wilson=WilsonProportionConfidenceInterval(5,10,.95);
    assert(wilson.IsReady());
    assert(Near(wilson.confidenceInterval->lower,.23659309,2e-8));
    assert(Near(wilson.confidenceInterval->upper,.76340691,2e-8));
    const auto intervalPresentation=BuildConfidenceIntervalPresentation(
        {interval,welch,pairedTest,wilson});
    assert(intervalPresentation.IsReady()&&intervalPresentation.series.size()==3);
    assert(intervalPresentation.categories.size()==4);
    assert(BuildErrorBarPresentation(intervalPresentation).valid);

    std::string diagnostic;const auto data=PairedDataset();
    const auto extracted=ExtractPairedNumericSample(data,"before","after",diagnostic);
    assert(extracted&&extracted->rowIds==std::vector<std::uint64_t>({100,101,103,104,105}));
    assert(extracted->excludedPairs==1&&extracted->first.size()==5&&extracted->second.size()==5);
    auto nonFinite=data;
    nonFinite.rows[0].cells[0]=DataModel::DatasetCell::Finite(
        std::numeric_limits<double>::infinity());
    const auto finiteOnly=ExtractNumericSample(nonFinite,"before",diagnostic);
    assert(finiteOnly&&finiteOnly->values.size()==5&&
        finiteOnly->excludedObservations==1);
    const auto finitePairs=ExtractPairedNumericSample(nonFinite,"before","after",diagnostic);
    assert(finitePairs&&finitePairs->first.size()==4&&finitePairs->excludedPairs==2);
    assert(data==PairedDataset()); // read-only extraction/presentation never mutates canonical data
    constexpr std::string_view importedCsv =
        "ID,Group,Before,After\nP01,Treatment,150,140\n"
        "P02,Treatment,145,138\nP03,Treatment,160,148\n"
        "P04,Treatment,155,145\nP05,Treatment,148,140\n"
        "P06,Control,142,140\nP07,Control,150,149\n"
        "P08,Control,146,145\nP09,Control,155,153\n"
        "P10,Control,148,148\n";
    const auto parsed = DataImport::ParseDelimitedText(importedCsv);
    DataImport::TypedImportOptions importOptions;
    importOptions.headerMode = DataImport::HeaderMode::FirstRowHeader;
    const auto imported = DataImport::BuildTypedDataset(parsed.table, importOptions);
    assert(imported.Succeeded());
    const auto importedPairs = ExtractPairedNumericSample(imported.dataset,
        "column.3", "column.4", diagnostic);
    assert(importedPairs && importedPairs->first.size() == 10 &&
        importedPairs->second.size() == 10 && importedPairs->excludedPairs == 0);
    auto unsafeInteger=imported.dataset;
    unsafeInteger.rows[0].cells[2]=DataModel::DatasetCell::Integer(9007199254740993LL);
    assert(!ExtractNumericSample(unsafeInteger,"column.3",diagnostic));
    assert(!ExtractPairedNumericSample(unsafeInteger,"column.3","column.4",diagnostic));
    assert(unsafeInteger.rows[0].cells[2].IntegerValue()==9007199254740993LL);
    const auto importedPairedTest = PairedTTest(*importedPairs);
    assert(importedPairedTest.IsReady() && importedPairedTest.sampleSize == 10 &&
        *importedPairedTest.testStatistic > 3.0 &&
        *importedPairedTest.pValue < 0.01);
    NumericSample equal{"degenerate","x",{}, {3,3,3},0};
    assert(OneSampleTTest(equal,3).IsReady()&&*OneSampleTTest(equal,3).pValue==1.0);
    assert(OneSampleTTest(equal,2).status==StatisticalResultStatus::DegenerateSample);
    assert(!WilsonProportionConfidenceInterval(11,10).IsReady());
    std::cout<<"Statistical inference reference tests passed\n";
}
