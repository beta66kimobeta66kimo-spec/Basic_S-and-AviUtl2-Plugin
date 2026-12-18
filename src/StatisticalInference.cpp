#include "StatisticalInference.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <numeric>

namespace Statistics
{
namespace
{
constexpr double kEpsilon = 3.0e-14;
constexpr double kFloor = 1.0e-300;
constexpr int kMaximumIterations = 8192;

ProbabilityResult Invalid(std::string diagnostic)
{ return {false, std::numeric_limits<double>::quiet_NaN(), std::move(diagnostic)}; }
ProbabilityResult Ready(double value)
{ return {!std::isnan(value), value, !std::isnan(value) ? "" : "Numerical evaluation failed."}; }

double BetaContinuedFraction(double a, double b, double x)
{
    const double qab=a+b,qap=a+1.0,qam=a-1.0;
    double c=1.0,d=1.0-qab*x/qap;if(std::abs(d)<kFloor)d=kFloor;
    d=1.0/d;double h=d;
    for(int m=1;m<=kMaximumIterations;++m)
    {
        const int m2=2*m;
        double aa=m*(b-m)*x/((qam+m2)*(a+m2));
        d=1.0+aa*d;if(std::abs(d)<kFloor)d=kFloor;
        c=1.0+aa/c;if(std::abs(c)<kFloor)c=kFloor;
        d=1.0/d;h*=d*c;
        aa=-(a+m)*(qab+m)*x/((a+m2)*(qap+m2));
        d=1.0+aa*d;if(std::abs(d)<kFloor)d=kFloor;
        c=1.0+aa/c;if(std::abs(c)<kFloor)c=kFloor;
        d=1.0/d;const double delta=d*c;h*=delta;
        if(std::abs(delta-1.0)<=kEpsilon)return h;
    }
    return std::numeric_limits<double>::quiet_NaN();
}

double RegularizedBeta(double x,double a,double b)
{
    if(x<=0.0)return 0.0;if(x>=1.0)return 1.0;
    const double factor=std::exp(std::lgamma(a+b)-std::lgamma(a)-std::lgamma(b)+
        a*std::log(x)+b*std::log1p(-x));
    if(x<(a+1.0)/(a+b+2.0))return factor*BetaContinuedFraction(a,b,x)/a;
    return 1.0-factor*BetaContinuedFraction(b,a,1.0-x)/b;
}

double RegularizedBetaComplement(double x,double a,double b)
{
    if(x<=0.0)return 1.0;if(x>=1.0)return 0.0;
    if(x<(a+1.0)/(a+b+2.0))
        return 1.0-std::exp(std::lgamma(a+b)-std::lgamma(a)-std::lgamma(b)+
            a*std::log(x)+b*std::log1p(-x))*BetaContinuedFraction(a,b,x)/a;
    return std::exp(std::lgamma(a+b)-std::lgamma(a)-std::lgamma(b)+
        a*std::log(x)+b*std::log1p(-x))*BetaContinuedFraction(b,a,1.0-x)/b;
}

// H34-GAMMA. Form the log prefactor around the mode without subtracting
// terms of order a log(a). Stirling remainder after a^-9 is < 6e-20 at 32.
double LogGammaFactor(double a,double x)
{
    if(a<32 || x<a*.5 || x>1.5*a)return a*std::log(x)-x-std::lgamma(a);
    double u=(x-a)/a;
    double delta=std::log1p(u)-u;
    if(std::abs(u)<.125){
        double sum=0;
        for(int j=22;j>=2;--j)sum=-1.0/j-u*sum;
        delta=u*u*sum;
    }
    const double t=1/(a*a);
    double correction=(1./12+t*(-1./360+t*(1./1260+t*(-1./1680+t/1188))))/a;
    return a*delta+.5*std::log(a/(2*std::numbers::pi))-correction;
}

constexpr int gammaLimit=100000;
double GammaSeries(double a,double x)
{
    double sum=1,term=1,carry=0;
    for(int n=1;n<=gammaLimit;++n){
        double ratio=x/(a+n);
        term*=ratio;
        double y=term-carry,next=sum+y;
        carry=(next-sum)-y;sum=next;
        if(term<=sum*1e-15*(1-ratio))
            return std::exp(LogGammaFactor(a,x)+std::log(sum/a));
    }
    return std::numeric_limits<double>::quiet_NaN();
}

double GammaContinuedFractionQ(double a,double x)
{
    if(std::isinf(x))return 0;
    double b=x+1-a,c=1/kFloor,d=1/b,h=d;
    for(int i=1;i<=gammaLimit;++i){
        double an=i*(a-i);b+=2;
        d=an*d+b;if(std::abs(d)<kFloor)d=kFloor;
        c=b+an/c;if(std::abs(c)<kFloor)c=kFloor;
        d=1/d;
        double delta=d*c;h*=delta;
        if(std::abs(delta-1)<=2e-15 && h>0)
            return std::exp(LogGammaFactor(a,x)+std::log(h));
    }
    return std::numeric_limits<double>::quiet_NaN();
}
double RegularizedGammaP(double a,double x)
{ if(x<=0.0)return 0.0;return x<a+1.0?GammaSeries(a,x):1.0-GammaContinuedFractionQ(a,x); }
double RegularizedGammaQ(double a,double x)
{ if(x<=0.0)return 1.0;return x<a+1.0?1.0-GammaSeries(a,x):GammaContinuedFractionQ(a,x); }

double StandardNormalQuantile(double p)
{
    // Peter J. Acklam's inverse-normal rational approximation, followed by
    // one Halley correction. Coefficients are the published double-precision
    // values; tests compare central and extreme tails with R/Boost references.
    static constexpr double a[]{-3.969683028665376e+01,2.209460984245205e+02,
        -2.759285104469687e+02,1.383577518672690e+02,-3.066479806614716e+01,2.506628277459239e+00};
    static constexpr double b[]{-5.447609879822406e+01,1.615858368580409e+02,
        -1.556989798598866e+02,6.680131188771972e+01,-1.328068155288572e+01};
    static constexpr double c[]{-7.784894002430293e-03,-3.223964580411365e-01,
        -2.400758277161838e+00,-2.549732539343734e+00,4.374664141464968e+00,2.938163982698783e+00};
    static constexpr double d[]{7.784695709041462e-03,3.224671290700398e-01,
        2.445134137142996e+00,3.754408661907416e+00};
    constexpr double low=.02425,high=1.0-low;double x=0.0;
    if(p<low){const double q=std::sqrt(-2.0*std::log(p));x=(((((c[0]*q+c[1])*q+c[2])*q+c[3])*q+c[4])*q+c[5])/((((d[0]*q+d[1])*q+d[2])*q+d[3])*q+1.0);}
    else if(p<=high){const double q=p-.5,r=q*q;x=(((((a[0]*r+a[1])*r+a[2])*r+a[3])*r+a[4])*r+a[5])*q/(((((b[0]*r+b[1])*r+b[2])*r+b[3])*r+b[4])*r+1.0);}
    else {const double q=std::sqrt(-2.0*std::log1p(-p));x=-(((((c[0]*q+c[1])*q+c[2])*q+c[3])*q+c[4])*q+c[5])/((((d[0]*q+d[1])*q+d[2])*q+d[3])*q+1.0);}
    const double error=.5*std::erfc(-x/std::sqrt(2.0))-p;
    const double u=error*std::sqrt(2.0*std::numbers::pi)*std::exp(x*x/2.0);
    return x-u/(1.0+x*u/2.0);
}

double StudentCdf(double x,double df)
{
    if(x==0.0)return .5;const double beta=RegularizedBeta(df/(df+x*x),df/2.0,.5);
    return x>0.0?1.0-.5*beta:.5*beta;
}
double StudentSurvival(double x,double df)
{
    if(x==0.0)return .5;const double beta=RegularizedBeta(df/(df+x*x),df/2.0,.5);
    return x>0.0?.5*beta:1.0-.5*beta;
}

ProbabilityResult BisectQuantile(const DistributionParameters& p,double probability)
{
    if(probability==0.0)return Ready(p.kind==DistributionKind::Normal||p.kind==DistributionKind::StudentT?
        -std::numeric_limits<double>::infinity():0.0);
    if(probability==1.0)return Ready(std::numeric_limits<double>::infinity());
    double low=p.kind==DistributionKind::Normal||p.kind==DistributionKind::StudentT?-1.0:0.0,high=1.0;
    if(p.kind==DistributionKind::Normal){low=p.location-p.scale;high=p.location+p.scale;}
    const bool upper=probability>.5;const double target=upper?1.0-probability:probability;
    for(int i=0;i<128;++i){const auto value=upper?SurvivalProbability(p,high):CumulativeProbability(p,high);if(!value.valid)return value;if((!upper&&value.value>=target)||(upper&&value.value<=target))break;high=high*2.0+(p.kind==DistributionKind::Normal?p.scale:1.0);}
    if(p.kind==DistributionKind::Normal||p.kind==DistributionKind::StudentT)
        for(int i=0;i<128;++i){const auto value=upper?SurvivalProbability(p,low):CumulativeProbability(p,low);if(!value.valid)return value;if((!upper&&value.value<=target)||(upper&&value.value>=target))break;low=low*2.0-(p.kind==DistributionKind::Normal?p.scale:1.0);}
    for(int i=0;i<1100;++i){const double mid=std::midpoint(low,high);if(mid==low||mid==high)break;const auto value=upper?SurvivalProbability(p,mid):CumulativeProbability(p,mid);if(!value.valid)return value;if((!upper&&value.value<target)||(upper&&value.value>target))low=mid;else high=mid;}
    const auto x=std::midpoint(low,high);
    if(p.kind==DistributionKind::ChiSquare && (!std::isnormal(x)||x<=0))
        return Invalid("Chi-square quantile outside representable range.");
    return Ready(x);
}

struct Moments{std::size_t n{};double mean{},variance{},sd{};};
std::optional<Moments> SampleMoments(const std::vector<double>& values)
{
    if(values.empty()||std::any_of(values.begin(),values.end(),[](double v){return !std::isfinite(v);}))return std::nullopt;
    double mean=0.0,m2=0.0;std::size_t n=0;for(double value:values){++n;const double delta=value-mean;mean+=delta/static_cast<double>(n);m2+=delta*(value-mean);}
    Moments result{n,mean,0.0,0.0};if(n>1){result.variance=m2/static_cast<double>(n-1);result.sd=std::sqrt((std::max)(0.0,result.variance));}return result;
}

bool ValidLevel(double level) noexcept
{ return std::isfinite(level)&&level>0.0&&level<1.0; }
double TPValue(double statistic,double df,AlternativeHypothesis alternative)
{
    if(alternative==AlternativeHypothesis::Less)return StudentCdf(statistic,df);
    if(alternative==AlternativeHypothesis::Greater)return StudentSurvival(statistic,df);
    return 2.0*(std::min)(StudentCdf(statistic,df),StudentSurvival(statistic,df));
}
double CriticalT(double level,double df)
{ DistributionParameters p; p.kind=DistributionKind::StudentT;p.degreesOfFreedom=df;return Quantile(p,.5+level/2.0).value; }
void BaseResult(StatisticalResult& result,InferenceMethod method,const NumericSample& first,const NumericSample* second=nullptr)
{
    result.method=method;result.sourceDatasetId=first.sourceDatasetId;result.sourceColumnIds.push_back(first.sourceColumnId);result.sampleSize=first.values.size();result.excludedObservations=first.excludedObservations;
    if(second){result.sourceColumnIds.push_back(second->sourceColumnId);result.secondSampleSize=second->values.size();result.excludedObservations+=second->excludedObservations;}
    result.assumptions={"Observations are independent within each independent sample.","The sampling distribution of the mean is adequately represented by Student's t distribution."};
}
StatisticalResult MeanInterval(const NumericSample& sample,InferenceMethod method,double level)
{
    StatisticalResult result;BaseResult(result,method,sample);if(!ValidLevel(level)){result.diagnostics.push_back("Confidence level must be strictly between 0 and 1.");return result;}const auto m=SampleMoments(sample.values);if(!m||m->n<2){result.status=StatisticalResultStatus::InsufficientSample;result.diagnostics.push_back("At least two finite observations are required.");return result;}const double se=m->sd/std::sqrt(static_cast<double>(m->n));result.estimates={{"mean",m->mean}};result.standardError=se;result.degreesOfFreedom=static_cast<double>(m->n-1);const double margin=CriticalT(level,*result.degreesOfFreedom)*se;result.confidenceInterval=ConfidenceInterval{level,m->mean-margin,m->mean+margin};if(se==0.0)result.warnings.push_back("The sample has zero variance; the interval collapses to the sample mean.");result.status=StatisticalResultStatus::Ready;return result;
}
}

bool ValidateDistribution(const DistributionParameters& p,std::string& diagnostic) noexcept
{
    const auto finite=[](double value){return std::isfinite(value);};
    bool valid=false;switch(p.kind){case DistributionKind::Normal:valid=finite(p.location)&&finite(p.scale)&&p.scale>0.0;break;case DistributionKind::StudentT:valid=finite(p.degreesOfFreedom)&&p.degreesOfFreedom>0.0;break;case DistributionKind::ChiSquare:valid=finite(p.degreesOfFreedom)&&p.degreesOfFreedom>0.0;break;case DistributionKind::FisherF:valid=finite(p.numeratorDegreesOfFreedom)&&p.numeratorDegreesOfFreedom>0.0&&finite(p.denominatorDegreesOfFreedom)&&p.denominatorDegreesOfFreedom>0.0;break;}diagnostic=valid?"":"Distribution parameters are outside their mathematical domain.";return valid;
}

ProbabilityResult ProbabilityDensity(const DistributionParameters& p,double x) noexcept
{
    std::string diagnostic;if(!ValidateDistribution(p,diagnostic))return Invalid(diagnostic);if(std::isnan(x))return Invalid("x must not be NaN.");
    switch(p.kind){case DistributionKind::Normal:{const double z=(x-p.location)/p.scale;return Ready(std::exp(-.5*z*z)/(p.scale*std::sqrt(2.0*std::numbers::pi)));}case DistributionKind::StudentT:{const double v=p.degreesOfFreedom;return Ready(std::exp(std::lgamma((v+1.0)/2.0)-std::lgamma(v/2.0))/(std::sqrt(v*std::numbers::pi)*std::pow(1.0+x*x/v,(v+1.0)/2.0)));}case DistributionKind::ChiSquare:{if(x<0.0)return Ready(0.0);const double k=p.degreesOfFreedom/2.0;if(x==0.0)return Ready(k<1.0?std::numeric_limits<double>::infinity():k==1.0?.5:0.0);return Ready(std::exp((k-1.0)*std::log(x/2.0)-x/2.0-std::lgamma(k))/2.0);}case DistributionKind::FisherF:{if(x<0.0)return Ready(0.0);const double a=p.numeratorDegreesOfFreedom/2.0,b=p.denominatorDegreesOfFreedom/2.0;if(x==0.0)return Ready(a<1.0?std::numeric_limits<double>::infinity():a==1.0?std::exp(a*std::log(p.numeratorDegreesOfFreedom/p.denominatorDegreesOfFreedom)-std::lgamma(a)-std::lgamma(b)+std::lgamma(a+b)):0.0);return Ready(std::exp(a*std::log(p.numeratorDegreesOfFreedom/p.denominatorDegreesOfFreedom)+(a-1.0)*std::log(x)-(a+b)*std::log1p(p.numeratorDegreesOfFreedom*x/p.denominatorDegreesOfFreedom)-std::lgamma(a)-std::lgamma(b)+std::lgamma(a+b)));}}return Invalid("Unsupported distribution.");
}

ProbabilityResult CumulativeProbability(const DistributionParameters& p,double x) noexcept
{
    std::string diagnostic;if(!ValidateDistribution(p,diagnostic))return Invalid(diagnostic);if(std::isnan(x))return Invalid("x must not be NaN.");switch(p.kind){case DistributionKind::Normal:return Ready(.5*std::erfc(-(x-p.location)/(p.scale*std::sqrt(2.0))));case DistributionKind::StudentT:return Ready(StudentCdf(x,p.degreesOfFreedom));case DistributionKind::ChiSquare:return Ready(x<=0.0?0.0:RegularizedGammaP(p.degreesOfFreedom/2.0,x/2.0));case DistributionKind::FisherF:return Ready(x<=0.0?0.0:RegularizedBeta(p.numeratorDegreesOfFreedom*x/(p.numeratorDegreesOfFreedom*x+p.denominatorDegreesOfFreedom),p.numeratorDegreesOfFreedom/2.0,p.denominatorDegreesOfFreedom/2.0));}return Invalid("Unsupported distribution.");
}
ProbabilityResult SurvivalProbability(const DistributionParameters& p,double x) noexcept
{
    std::string diagnostic;if(!ValidateDistribution(p,diagnostic))return Invalid(diagnostic);if(std::isnan(x))return Invalid("x must not be NaN.");switch(p.kind){case DistributionKind::Normal:return Ready(.5*std::erfc((x-p.location)/(p.scale*std::sqrt(2.0))));case DistributionKind::StudentT:return Ready(StudentSurvival(x,p.degreesOfFreedom));case DistributionKind::ChiSquare:return Ready(x<=0.0?1.0:RegularizedGammaQ(p.degreesOfFreedom/2.0,x/2.0));case DistributionKind::FisherF:{if(x<=0.0)return Ready(1.0);const double y=p.denominatorDegreesOfFreedom/(p.denominatorDegreesOfFreedom+p.numeratorDegreesOfFreedom*x);return Ready(RegularizedBeta(y,p.denominatorDegreesOfFreedom/2.0,p.numeratorDegreesOfFreedom/2.0));}}return Invalid("Unsupported distribution.");
}
ProbabilityResult Quantile(const DistributionParameters& p,double probability) noexcept
{
    std::string diagnostic;if(!ValidateDistribution(p,diagnostic))return Invalid(diagnostic);if(std::isnan(probability)||probability<0.0||probability>1.0)return Invalid("Probability must be from 0 to 1.");if(p.kind==DistributionKind::Normal&&probability>0.0&&probability<1.0)return Ready(p.location+p.scale*StandardNormalQuantile(probability));return BisectQuantile(p,probability);
}

namespace {
std::optional<double> ExactObservation(const DataModel::DatasetCell& cell)
{
    if(cell.HasFiniteValue())return cell.value;
    const auto integer=cell.IntegerValue();
    if(integer && *integer>=-9007199254740992LL && *integer<=9007199254740992LL)return static_cast<double>(*integer);
    return std::nullopt;
}
}
std::optional<NumericSample> ExtractNumericSample(const DataModel::TypedDataset& dataset,const std::string& columnId,std::string& diagnostic)
{
    if(!dataset.IsValid()){diagnostic="Dataset is invalid.";return std::nullopt;}
    const auto column=std::find_if(dataset.columns.begin(),dataset.columns.end(),[&](const auto& c){return c.id==columnId;});
    if(column==dataset.columns.end()){diagnostic="The selected column does not exist.";return std::nullopt;}
    if(column->valueType!=DataModel::DatasetValueType::Numeric && column->valueType!=DataModel::DatasetValueType::Int64)
    {diagnostic="Inference requires a numeric column.";return std::nullopt;}
    const auto index=std::size_t(column-dataset.columns.begin());NumericSample result{dataset.sourceId,columnId};
    for(const auto& row:dataset.rows) {
        const auto& cell=row.cells[index];const auto value=ExactObservation(cell);
        if(value){result.rowIds.push_back(row.stableId);result.values.push_back(*value);}
        else if(cell.IntegerValue()){diagnostic="Int64 observations exceed the exact Float64 analytical range; source integers are unchanged.";return std::nullopt;}
        else ++result.excludedObservations;
    }
    diagnostic.clear();return result;
}
std::optional<PairedNumericSample> ExtractPairedNumericSample(const DataModel::TypedDataset& dataset,const std::string& firstColumnId,const std::string& secondColumnId,std::string& diagnostic)
{
    if(firstColumnId==secondColumnId){diagnostic="Paired inference requires two distinct columns.";return std::nullopt;}
    const auto first=ExtractNumericSample(dataset,firstColumnId,diagnostic);if(!first)return std::nullopt;
    const auto second=ExtractNumericSample(dataset,secondColumnId,diagnostic);if(!second)return std::nullopt;
    const auto a=std::find_if(dataset.columns.begin(),dataset.columns.end(),[&](const auto& c){return c.id==firstColumnId;});
    const auto b=std::find_if(dataset.columns.begin(),dataset.columns.end(),[&](const auto& c){return c.id==secondColumnId;});
    const auto ai=std::size_t(a-dataset.columns.begin()),bi=std::size_t(b-dataset.columns.begin());
    PairedNumericSample result{dataset.sourceId,firstColumnId,secondColumnId};
    for(const auto& row:dataset.rows) {
        const auto av=ExactObservation(row.cells[ai]),bv=ExactObservation(row.cells[bi]);
        if(av && bv){result.rowIds.push_back(row.stableId);result.first.push_back(*av);result.second.push_back(*bv);}else ++result.excludedPairs;
    }
    diagnostic.clear();return result;
}

StatisticalResult OneSampleMeanConfidenceInterval(const NumericSample& sample,double level)
{return MeanInterval(sample,InferenceMethod::OneSampleMeanInterval,level);}

StatisticalResult WelchMeanDifferenceConfidenceInterval(const NumericSample& first,const NumericSample& second,double level)
{
    StatisticalResult result;BaseResult(result,InferenceMethod::WelchMeanDifferenceInterval,first,&second);if(!ValidLevel(level)){result.diagnostics.push_back("Confidence level must be strictly between 0 and 1.");return result;}const auto a=SampleMoments(first.values),b=SampleMoments(second.values);if(!a||!b||a->n<2||b->n<2){result.status=StatisticalResultStatus::InsufficientSample;result.diagnostics.push_back("Each sample requires at least two finite observations.");return result;}const double va=a->variance/a->n,vb=b->variance/b->n,se=std::sqrt(va+vb),estimate=a->mean-b->mean,denominator=va*va/(a->n-1)+vb*vb/(b->n-1);const double df=denominator>0.0?(va+vb)*(va+vb)/denominator:static_cast<double>(a->n+b->n-2);result.estimates={{"first_mean",a->mean},{"second_mean",b->mean},{"mean_difference",estimate}};result.standardError=se;result.degreesOfFreedom=df;const double margin=se==0.0?0.0:CriticalT(level,df)*se;result.confidenceInterval=ConfidenceInterval{level,estimate-margin,estimate+margin};if(se==0.0)result.warnings.push_back("Both samples have zero sampling variance; the interval collapses to the observed difference.");result.status=StatisticalResultStatus::Ready;return result;
}

StatisticalResult PairedMeanDifferenceConfidenceInterval(const PairedNumericSample& sample,double level)
{
    NumericSample difference{sample.sourceDatasetId,sample.firstColumnId+"-"+sample.secondColumnId,{}, {},sample.excludedPairs};difference.rowIds=sample.rowIds;for(std::size_t i=0;i<sample.first.size()&&i<sample.second.size();++i)difference.values.push_back(sample.first[i]-sample.second[i]);auto result=MeanInterval(difference,InferenceMethod::PairedMeanDifferenceInterval,level);result.sourceColumnIds={sample.firstColumnId,sample.secondColumnId};result.assumptions={"Pairs are aligned by the same stable Dataset row identity.","Paired differences are adequately represented by Student's t distribution."};return result;
}

StatisticalResult WilsonProportionConfidenceInterval(std::size_t successes,std::size_t n,double level)
{
    StatisticalResult result;result.method=InferenceMethod::WilsonProportionInterval;result.sampleSize=n;if(!ValidLevel(level)||n==0||successes>n){result.diagnostics.push_back("Wilson intervals require 0 <= successes <= sample size and a confidence level strictly between 0 and 1.");return result;}const double phat=static_cast<double>(successes)/n,z=StandardNormalQuantile(.5+level/2.0),z2=z*z,den=1.0+z2/n,center=(phat+z2/(2.0*n))/den,half=z*std::sqrt(phat*(1.0-phat)/n+z2/(4.0*n*n))/den;result.estimates={{"successes",static_cast<double>(successes)},{"proportion",phat}};result.standardError=std::sqrt(phat*(1.0-phat)/n);result.confidenceInterval=ConfidenceInterval{level,(std::max)(0.0,center-half),(std::min)(1.0,center+half)};result.assumptions={"Observations are independent Bernoulli trials.","The reported interval is the Wilson score interval without continuity correction."};result.status=StatisticalResultStatus::Ready;return result;
}

StatisticalResult OneSampleTTest(const NumericSample& sample,double nullMean,AlternativeHypothesis alternative,double level)
{
    auto result=MeanInterval(sample,InferenceMethod::OneSampleTTest,level);result.alternative=alternative;result.nullValue=nullMean;if(!result.IsReady())return result;const double estimate=result.estimates.front().value,se=*result.standardError;if(se==0.0){if(estimate==nullMean){result.testStatistic=0.0;result.pValue=1.0;result.warnings.push_back("The sample has zero variance and equals the null value exactly.");return result;}result.status=StatisticalResultStatus::DegenerateSample;result.confidenceInterval.reset();result.diagnostics.push_back("A nonzero difference with zero standard error has no finite Student t statistic.");return result;}result.testStatistic=(estimate-nullMean)/se;result.pValue=TPValue(*result.testStatistic,*result.degreesOfFreedom,alternative);result.effectSize=result.sampleSize>1?(estimate-nullMean)/(se*std::sqrt(static_cast<double>(result.sampleSize))):std::optional<double>{};return result;
}

StatisticalResult WelchTTest(const NumericSample& first,const NumericSample& second,double nullDifference,AlternativeHypothesis alternative,double level)
{
    auto result=WelchMeanDifferenceConfidenceInterval(first,second,level);result.method=InferenceMethod::WelchTTest;result.alternative=alternative;result.nullValue=nullDifference;if(!result.IsReady())return result;const double estimate=result.estimates.back().value,se=*result.standardError;if(se==0.0){if(estimate==nullDifference){result.testStatistic=0.0;result.pValue=1.0;result.warnings.push_back("Both samples are constant and their difference equals the null value.");return result;}result.status=StatisticalResultStatus::DegenerateSample;result.confidenceInterval.reset();result.diagnostics.push_back("A nonzero difference with zero standard error has no finite Welch t statistic.");return result;}result.testStatistic=(estimate-nullDifference)/se;result.pValue=TPValue(*result.testStatistic,*result.degreesOfFreedom,alternative);const auto a=SampleMoments(first.values),b=SampleMoments(second.values);const double pooled=std::sqrt(((a->n-1)*a->variance+(b->n-1)*b->variance)/(a->n+b->n-2));if(pooled>0.0)result.effectSize=(estimate-nullDifference)/pooled;return result;
}

StatisticalResult PairedTTest(const PairedNumericSample& sample,double nullDifference,AlternativeHypothesis alternative,double level)
{
    NumericSample difference{sample.sourceDatasetId,sample.firstColumnId+"-"+sample.secondColumnId,sample.rowIds,{},sample.excludedPairs};for(std::size_t i=0;i<sample.first.size()&&i<sample.second.size();++i)difference.values.push_back(sample.first[i]-sample.second[i]);auto result=OneSampleTTest(difference,nullDifference,alternative,level);result.method=InferenceMethod::PairedTTest;result.sourceColumnIds={sample.firstColumnId,sample.secondColumnId};result.assumptions={"Pairs are aligned by the same stable Dataset row identity.","Paired differences are adequately represented by Student's t distribution."};return result;
}

StatisticalResult PooledTTest(const NumericSample& first,const NumericSample& second,
    double nullDifference,AlternativeHypothesis alternative,double level)
{
    StatisticalResult result;BaseResult(result,InferenceMethod::PooledTTest,first,&second);
    result.alternative=alternative;result.nullValue=nullDifference;
    if(!ValidLevel(level)){result.diagnostics.push_back("Confidence level must be strictly between 0 and 1.");return result;}
    const auto a=SampleMoments(first.values),b=SampleMoments(second.values);
    if(!a||!b||a->n<2||b->n<2){result.status=StatisticalResultStatus::InsufficientSample;
      result.diagnostics.push_back("Each sample requires at least two finite observations.");return result;}
    const double df=static_cast<double>(a->n+b->n-2);
    const double pooledVariance=((a->n-1)*a->variance+(b->n-1)*b->variance)/df;
    const double se=std::sqrt(pooledVariance*(1.0/a->n+1.0/b->n));
    const double estimate=a->mean-b->mean;result.estimates={{"first_mean",a->mean},
      {"second_mean",b->mean},{"mean_difference",estimate}};result.standardError=se;
    result.degreesOfFreedom=df;result.assumptions.push_back("The two population variances are equal.");
    if(se==0.0){if(estimate==nullDifference){result.testStatistic=0.0;result.pValue=1.0;result.status=StatisticalResultStatus::Ready;return result;}
      result.status=StatisticalResultStatus::DegenerateSample;result.diagnostics.push_back("The pooled standard error is zero.");return result;}
    result.testStatistic=(estimate-nullDifference)/se;result.pValue=TPValue(*result.testStatistic,df,alternative);
    const double margin=CriticalT(level,df)*se;result.confidenceInterval=ConfidenceInterval{level,estimate-margin,estimate+margin};
    if(pooledVariance>0.0)result.effectSize=(estimate-nullDifference)/std::sqrt(pooledVariance);
    result.status=StatisticalResultStatus::Ready;return result;
}

StatisticalResult ChiSquareGoodnessOfFitTest(const std::vector<double>& observed,
    const std::vector<double>& expected)
{
    StatisticalResult result;result.method=InferenceMethod::ChiSquareGoodnessOfFit;
    if(observed.size()<2||observed.size()!=expected.size()){result.diagnostics.push_back("Goodness-of-fit requires matching observed and expected vectors with at least two cells.");return result;}
    double statistic=0.0,totalObserved=0.0,totalExpected=0.0;
    for(std::size_t i=0;i<observed.size();++i){if(!std::isfinite(observed[i])||observed[i]<0.0||!std::isfinite(expected[i])||expected[i]<=0.0){result.diagnostics.push_back("Observed counts must be nonnegative and expected counts positive.");return result;}totalObserved+=observed[i];totalExpected+=expected[i];}
    if(totalObserved<=0.0||std::abs(totalObserved-totalExpected)>1e-9*(std::max)(1.0,totalObserved)){result.diagnostics.push_back("Observed and expected totals must be positive and equal.");return result;}
    for(std::size_t i=0;i<observed.size();++i){const double d=observed[i]-expected[i];statistic+=d*d/expected[i];if(expected[i]<5.0)result.warnings.push_back("An expected cell count is below 5; the chi-square approximation may be inaccurate.");}
    result.sampleSize=static_cast<std::size_t>(totalObserved);result.testStatistic=statistic;
    result.degreesOfFreedom=static_cast<double>(observed.size()-1);DistributionParameters p;
    p.kind=DistributionKind::ChiSquare;p.degreesOfFreedom=*result.degreesOfFreedom;
    result.pValue=SurvivalProbability(p,statistic).value;result.estimates={{"chi_square",statistic}};
    result.assumptions={"Categories are mutually exclusive.","Observations are independent."};
    result.status=StatisticalResultStatus::Ready;return result;
}

StatisticalResult ChiSquareIndependenceTest(const std::vector<std::vector<double>>& observed)
{
    StatisticalResult result;result.method=InferenceMethod::ChiSquareIndependence;
    if(observed.size()<2||observed.front().size()<2){result.diagnostics.push_back("Independence testing requires at least a 2 x 2 table.");return result;}
    const std::size_t rows=observed.size(),columns=observed.front().size();
    std::vector<double> rowTotals(rows),columnTotals(columns);double total=0.0;
    for(std::size_t r=0;r<rows;++r){if(observed[r].size()!=columns){result.diagnostics.push_back("The contingency table is ragged.");return result;}for(std::size_t c=0;c<columns;++c){const double v=observed[r][c];if(!std::isfinite(v)||v<0.0){result.diagnostics.push_back("Contingency counts must be finite and nonnegative.");return result;}rowTotals[r]+=v;columnTotals[c]+=v;total+=v;}}
    if(total<=0.0||std::any_of(rowTotals.begin(),rowTotals.end(),[](double v){return v<=0.0;})||std::any_of(columnTotals.begin(),columnTotals.end(),[](double v){return v<=0.0;})){result.diagnostics.push_back("Every contingency row and column must have a positive total.");return result;}
    double statistic=0.0;for(std::size_t r=0;r<rows;++r)for(std::size_t c=0;c<columns;++c){const double expected=rowTotals[r]*columnTotals[c]/total;const double d=observed[r][c]-expected;statistic+=d*d/expected;if(expected<5.0)result.warnings.push_back("An expected cell count is below 5; the chi-square approximation may be inaccurate.");}
    result.sampleSize=static_cast<std::size_t>(total);result.testStatistic=statistic;
    result.degreesOfFreedom=static_cast<double>((rows-1)*(columns-1));DistributionParameters p;
    p.kind=DistributionKind::ChiSquare;p.degreesOfFreedom=*result.degreesOfFreedom;
    result.pValue=SurvivalProbability(p,statistic).value;result.estimates={{"chi_square",statistic}};
    result.assumptions={"Observations are independent.","Each observation belongs to exactly one cell."};
    result.status=StatisticalResultStatus::Ready;return result;
}

DataModel::ResolvedChartPresentation BuildConfidenceIntervalPresentation(
    const std::vector<StatisticalResult>& results)
{
    using namespace DataModel;
    ResolvedChartPresentation output;
    output.status=ResolvedChartPresentationStatus::InvalidMapping;
    output.xAxisDisplayName="Inference result";
    output.yAxisDisplayName="Estimate and confidence interval";
    ChartSeriesPresentation central{"inference.central",std::nullopt,
        "estimate","Estimate"};
    ChartSeriesPresentation lower{"inference.lower",std::nullopt,
        "lower","Lower confidence bound"};
    ChartSeriesPresentation upper{"inference.upper",std::nullopt,
        "upper","Upper confidence bound"};
    for(std::size_t index=0;index<results.size();++index)
    {
        const auto& result=results[index];
        if(!result.IsReady()||!result.confidenceInterval||result.estimates.empty())
            continue;
        const auto estimate=result.estimates.back().value;
        const auto& interval=*result.confidenceInterval;
        if(!std::isfinite(estimate)||!std::isfinite(interval.lower)||
            !std::isfinite(interval.upper)||interval.lower>estimate||
            estimate>interval.upper)continue;
        const std::string identity="inference."+std::to_string(index);
        const std::string label=result.sourceColumnIds.empty()?identity:
            result.sourceColumnIds.front();
        output.categories.push_back({identity,"",label,index,
            static_cast<double>(index)});
        const auto value=[](double input){return ResolvedChartValue{
            ResolvedChartValueStatus::Finite,input,std::nullopt,{}};};
        central.alignedValues.push_back(value(estimate));
        lower.alignedValues.push_back(value(interval.lower));
        upper.alignedValues.push_back(value(interval.upper));
    }
    if(output.categories.empty())
    {output.diagnostic="No ready finite confidence intervals are available.";return output;}
    output.series={std::move(central),std::move(lower),std::move(upper)};
    output.status=ResolvedChartPresentationStatus::Ready;return output;
}
}
