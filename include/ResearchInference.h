#pragma once
#include "ProbabilityModel.h"
#include "DatasetInspection.h"
#include <cmath>
#include <stdexcept>

namespace Research {
enum class Test { KnownSigmaMean, ProportionScore, NormalVariance };
struct Hypothesis {
    Test method;
    DataModel::DatasetId source;
    uint64_t revision;
    std::string column;
    double nullValue,level=.95,knownSigma=0;
    Statistics::AlternativeHypothesis direction=Statistics::AlternativeHypothesis::TwoSided;
    Statistics::Missing missing=Statistics::Missing::Fail;
    Probability::Weight weight=Probability::Weight::Equal;
};
struct TestResult {
    Hypothesis spec;
    std::string methodId,assumption;
    size_t count=0,excluded=0;
    double estimate=0,statistic=0,p=0;
    std::optional<double> standardError,df,leftCritical,rightCritical;
    Statistics::ConfidenceInterval central;
};
inline TestResult Evaluate(const Statistics::Input& input,Hypothesis h,std::stop_token stop={},
    const std::function<void(double)>& progress={}){
    using Side=Statistics::AlternativeHypothesis;
    if(input.Id()!=h.source||input.Revision()!=h.revision||h.weight!=Probability::Weight::Equal||
       !std::isfinite(h.nullValue)||!(h.level>0&&h.level<1)||h.direction>Side::Greater||
       h.missing>Statistics::Missing::Exclude)
        throw std::invalid_argument("Unsupported or stale inference specification");
    const auto& d=input.Dataset();
    size_t j=0;
    while(j<d.columns.size()&&d.columns[j].id!=h.column)++j;
    if(j==d.columns.size()||!DataModel::IsMeasureCandidate(d.columns[j]))
        throw std::invalid_argument("Expected numeric observations");
    TestResult r{h};
    double mean=0,m2=0;
    size_t successes=0;
    for(auto& row:d.rows){
        if(progress&&(r.count+r.excluded)%1024==0)progress(double(r.count+r.excluded)/d.rows.size());
        if(stop.stop_requested())throw std::runtime_error("Test cancelled");
        const auto& cell=row.cells.at(j);
        if(h.missing==Statistics::Missing::Exclude&&cell.status==DataModel::DatasetCellStatus::Missing){
            ++r.excluded;continue;
        }
        auto x=DataModel::ExactNumericProjection(cell);
        if(!x||!std::isfinite(*x))throw std::invalid_argument("Invalid observation");
        if(h.method==Test::ProportionScore&&*x!=0&&*x!=1)throw std::invalid_argument("Expected 0 or 1");
        successes+=*x==1;
        double delta=*x-mean;
        mean+=delta/++r.count;
        m2+=delta*(*x-mean);
    }
    if(!r.count)throw std::invalid_argument("Empty sample");
    double n=double(r.count),alpha=1-h.level,t=alpha/2;
    Statistics::DistributionParameters distribution;
    if(h.method==Test::NormalVariance){
        if(n<2||!(m2>0)||h.nullValue<=0)throw std::invalid_argument("Variance test requires positive variance and at least two observations");
        distribution.kind=Statistics::DistributionKind::ChiSquare;
        distribution.degreesOfFreedom=n-1;
        r.methodId="variance.chi2.v1";r.assumption="Independent normal observations";
        r.df=n-1;r.estimate=m2/(n-1);r.statistic=m2/h.nullValue;
    }else if(h.method==Test::KnownSigmaMean){
        if(!(h.knownSigma>0&&std::isfinite(h.knownSigma)))throw std::invalid_argument("Known positive sigma required");
        r.methodId="mean.z.v1";r.assumption="Independent normal observations, known population SD";
        r.estimate=mean;r.standardError=h.knownSigma/std::sqrt(n);
        r.statistic=(mean-h.nullValue)/ *r.standardError;
    }else if(h.method==Test::ProportionScore){
        if(n*h.nullValue<10||n*(1-h.nullValue)<10)throw std::invalid_argument("Insufficient expected counts");
        r.methodId="proportion.score.v1";r.assumption="Independent Bernoulli trials, normal approximation";
        r.estimate=successes/n;r.standardError=std::sqrt(h.nullValue*(1-h.nullValue)/n);
        r.statistic=(r.estimate-h.nullValue)/ *r.standardError;
    }else throw std::invalid_argument("Unknown method");
    Probability::Model law(distribution);
    if(!std::isfinite(r.statistic)||1-t==1||t<=0)throw std::domain_error("Unrepresentable statistic or level");
    double lower=law.cdf(r.statistic),upper=law.survival(r.statistic);
    r.p=h.direction==Side::Less?lower:h.direction==Side::Greater?upper:
        (std::min)(1.,2*(std::min)(lower,upper));
    if(h.direction!=Side::Greater)r.leftCritical=law.quantile(h.direction==Side::Less?alpha:t);
    if(h.direction!=Side::Less)r.rightCritical=law.quantile(h.direction==Side::Greater?h.level:1-t);
    if(h.method==Test::NormalVariance)
        r.central={h.level,m2/law.quantile(1-t),m2/law.quantile(t)};
    else if(h.method==Test::KnownSigmaMean){
        double margin=law.quantile(1-t)* *r.standardError;
        r.central={h.level,mean-margin,mean+margin};
    }else r.central=Statistics::WilsonProportionConfidenceInterval(successes,r.count,h.level).confidenceInterval.value();
    if(!(r.p>=0&&r.p<=1&&std::isfinite(r.central.lower)&&std::isfinite(r.central.upper)))
        throw std::domain_error("Numerical failure");
    return r;
}
struct Sampling {
    Probability::Law law;
    size_t n,repetitions;
    uint64_t seed;
};
struct SamplingResult {
    Sampling source;
    std::string method="iid.mean.inverse.mt19937_64.v1";
    double theoreticalMean=0,theoreticalSE=0;
    std::vector<double> simulatedMeans;
};
inline SamplingResult SampleMeans(Sampling s,std::stop_token stop={}){
    if(!s.n||!s.repetitions||s.repetitions>1000000||s.n>10000000/s.repetitions)
        throw std::invalid_argument("Sampling budget");
    Probability::Model m(s.law);
    auto moments=m.moments();
    if(!moments.mean||!moments.variance)throw std::invalid_argument("Requires finite variance");
    SamplingResult r{s};
    r.theoreticalMean=*moments.mean;r.theoreticalSE=std::sqrt(*moments.variance/s.n);
    std::mt19937_64 random(s.seed);
    r.simulatedMeans.reserve(s.repetitions);
    for(size_t k=0;k<s.repetitions;++k){
        double mean=0;
        for(size_t i=0;i<s.n;++i){
            if(stop.stop_requested())throw std::runtime_error("Sampling cancelled");
            mean+=(m.sample(random)-mean)/(i+1);
        }
        if(!std::isfinite(mean))throw std::overflow_error("Sample mean overflow");
        r.simulatedMeans.push_back(mean);
    }
    return r;
}
}
