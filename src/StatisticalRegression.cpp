#include "StatisticalRegression.h"
#include "DesignQR.h"
#include "DatasetInspection.h"

#include <algorithm>
#include <cmath>

namespace Statistics
{
namespace
{
std::optional<std::size_t> Column(const DataModel::TypedDataset& d,const std::string& id)
{for(std::size_t i=0;i<d.columns.size();++i)if(d.columns[i].id==id)return i;return {};}
}

LinearModelResult FitLinearModel(const DataModel::TypedDataset& dataset,
    const std::string& responseColumnId,const std::vector<std::string>& predictorColumnIds,
    double confidenceLevel)
{
 return FitLinearModelChecked(dataset,responseColumnId,predictorColumnIds,confidenceLevel,true,[]{});
}

std::optional<double> PredictLinear(const LinearModelResult& model,
    const std::vector<std::pair<std::string,double>>& named){
    if(!model.IsReady()||named.size()!=model.predictorColumnIds.size()||model.coefficients.size()!=named.size()+1)return {};
    double result=model.coefficients.front().estimate;
    for(size_t j=0;j<named.size();++j){
        auto it=std::find_if(named.begin(),named.end(),[&](const auto& v){return v.first==model.predictorColumnIds[j];});
        if(it==named.end()||!std::isfinite(it->second))return {};
        result=std::fma(model.coefficients[j+1].estimate,it->second,result);
    }
    if(!std::isfinite(result))return {};
    return result;
}

LinearModelResult FitLinearModelChecked(const DataModel::TypedDataset& dataset,
    const std::string& responseColumnId,const std::vector<std::string>& predictorColumnIds,
    double confidenceLevel,bool excludeMissing,const std::function<void()>& poll)
{
 LinearModelResult out;out.sourceDatasetId=dataset.sourceId;out.responseColumnId=responseColumnId;
 out.predictorColumnIds=predictorColumnIds;out.candidateObservationCount=dataset.rows.size();out.confidenceLevel=confidenceLevel;
 if(!dataset.IsValid()){out.diagnostics.push_back("Dataset is invalid.");return out;}
 if(predictorColumnIds.empty()||!std::isfinite(confidenceLevel)||confidenceLevel<=0.0||confidenceLevel>=1.0)
 {out.diagnostics.push_back("Select predictors and a confidence level strictly between 0 and 1.");return out;}
 const auto response=Column(dataset,responseColumnId);if(!response){out.status=RegressionStatus::MissingColumn;out.diagnostics.push_back("Response column does not exist.");return out;}
 if(!DataModel::IsAnalyticalNumeric(dataset.columns[*response].valueType)){out.status=RegressionStatus::IncompatibleType;out.diagnostics.push_back("Response must be numeric.");return out;}
 std::vector<std::size_t> predictors;for(const auto& id:predictorColumnIds){const auto index=Column(dataset,id);if(!index){out.status=RegressionStatus::MissingColumn;out.diagnostics.push_back("A predictor column does not exist.");return out;}if(*index==*response||!DataModel::IsAnalyticalNumeric(dataset.columns[*index].valueType)){out.status=RegressionStatus::IncompatibleType;out.diagnostics.push_back("Predictors must be distinct numeric columns.");return out;}if(std::find(predictors.begin(),predictors.end(),*index)!=predictors.end()){out.diagnostics.push_back("Predictor identities must be unique.");return out;}predictors.push_back(*index);}
 const std::size_t p=predictors.size()+1;Design::Columns design(p);
 std::vector<double> y;
 std::vector<size_t> retained;size_t scanned=0;
 for(const auto& row:dataset.rows){
     if(scanned++%1024==0)poll();
     bool omit=false;
     auto valid=[&](size_t j){
         const auto& cell=row.cells.at(j);
         if(excludeMissing&&cell.status==DataModel::DatasetCellStatus::Missing){omit=true;return true;}
         auto v=DataModel::ExactNumericProjection(cell);
         return v.has_value()&&std::isfinite(*v);
     };
     if(!valid(*response)||!std::all_of(predictors.begin(),predictors.end(),valid)){
         out.status=RegressionStatus::IncompatibleType;
         out.diagnostics.push_back("Invalid, unsafe integer, nonfinite or disallowed missing observation.");
         out.rowIds.clear();return out;
     }
     if(omit)continue;
     retained.push_back(scanned-1);design[0].push_back(1);
     for(size_t j=1;j<p;++j)design[j].push_back(*DataModel::ExactNumericProjection(row.cells[predictors[j-1]]));
     y.push_back(*DataModel::ExactNumericProjection(row.cells[*response]));
     out.rowIds.push_back(row.stableId);
 }
 const size_t n=y.size();
 out.observationCount=n;out.excludedObservationCount=dataset.rows.size()-n;
 if(n<=p){out.status=RegressionStatus::InsufficientSample;out.diagnostics.push_back("Insufficient residual degrees of freedom.");return out;}
 out.centers.assign(p,0.);
 std::vector<double> length(p);
 for(size_t j=1;j<p;++j){
     poll();
     double base=design[j].front(),delta=0;
     for(double value:design[j])delta+=(value-base)/n;
     out.centers[j]=base+delta;
     for(double& v:design[j]){v-=out.centers[j];length[j]=std::hypot(length[j],v);}
 }
 std::optional<Design::PivotQR> qr;
 try{qr.emplace(std::move(design),poll);}
 catch(const std::invalid_argument& e){out.status=RegressionStatus::RankDeficient;out.diagnostics.push_back(e.what());return out;}
 out.rank=qr->rank();out.scaledConditionR1=qr->conditionR1();
 auto failed=[&](){
     out.status=RegressionStatus::NumericalFailure;
     out.diagnostics.push_back("Unresolved variation or coefficients outside numeric range.");
     return out;
 };
 double offset=y.front(),mean=0;
 for(size_t i=0;i<n;++i){y[i]-=offset;mean+=(y[i]-mean)/(i+1);}
 auto beta=qr->coefficients(y);
 auto factors=qr->standardFactors();
 const double fitOrigin=beta[0];
 out.centeredBeta=beta;out.centeredBeta[0]+=offset;
 for(size_t j=0;j<p;++j){
     Design::Column unit(p);unit[j]=1;
     auto coords=qr->coordinates(unit);
     out.coordinateMap.insert(out.coordinateMap.end(),coords.begin(),coords.end());
     if(j){
         double ratio=length[j]*factors[j];
         out.vif.push_back((std::max)(1.,ratio*ratio));
         beta[0]=std::fma(-out.centers[j],beta[j],beta[0]);
     }
 }
 auto intercept=out.centers;
 for(double& v:intercept)v=-v;
 intercept[0]=1;
 factors[0]=0;
 for(double v:qr->coordinates(intercept))factors[0]=std::hypot(factors[0],v);
 if(out.scaledConditionR1>1e5)out.warnings.push_back("Near collinearity: inspect scaled condition and VIF.");
 const auto rawIntercept=qr->coordinates(intercept);
 out.robustSE.assign(4*p,0.);
 Design::Column point(p,1.);
 double rss=0,tss=0;
 for(size_t i=0;i<n;++i){
     if(i%1024==0)poll();
     const auto& row=dataset.rows[retained[i]];
     double fit=fitOrigin;
     for(size_t j=1;j<p;++j){
         point[j]=*DataModel::ExactNumericProjection(row.cells[predictors[j-1]])-out.centers[j];
         fit=std::fma(beta[j],point[j],fit);
     }
     auto q=qr->coordinates(point);
     double h=std::inner_product(q.begin(),q.end(),q.begin(),0.);
     if(!(h>=0&&h<=1+1e-7))return failed();
     out.leverage.push_back((std::min)(1.,h));
     double residual=y[i]-fit;
     if(!std::isfinite(fit+offset))return failed();
     // Columns of X+ from the current QR row. Keep four scaled norms, never materialize X+.
     if(1-h<=1e-10)out.robustSE.clear();
     if(!out.robustSE.empty()){
         for(size_t j=0;j<p;++j){
             const double* v=j?out.coordinateMap.data()+p*j:rawIntercept.data();
             double a=residual*std::inner_product(q.begin(),q.end(),v,0.);
             auto add=[&](size_t k,double x){auto& norm=out.robustSE[k*p+j];norm=std::hypot(norm,x);};
             add(0,a);add(2,a/std::sqrt(1-h));add(3,a/(1-h));
         }
     }
     out.residuals.push_back(residual);out.fittedValues.push_back(fit+offset);
     rss=std::hypot(rss,residual);tss=std::hypot(tss,y[i]-mean);
 }
 beta[0]+=offset;
 out.residualSumOfSquares=rss*rss;out.totalSumOfSquares=tss*tss;
 if(!(out.totalSumOfSquares>0)||!std::isfinite(out.totalSumOfSquares)||!std::isfinite(out.residualSumOfSquares))return failed();
 out.degreesOfFreedom=double(n-p);
 out.residualStandardError=rss/std::sqrt(out.degreesOfFreedom);
 out.rSquared=1-out.residualSumOfSquares/out.totalSumOfSquares;
 out.adjustedRSquared=1-(1-out.rSquared)*double(n-1)/out.degreesOfFreedom;
 DistributionParameters distribution;distribution.kind=DistributionKind::StudentT;distribution.degreesOfFreedom=out.degreesOfFreedom;
 const auto critical=Quantile(distribution,0.5+confidenceLevel/2.0);
 if(!critical.valid||!std::isfinite(critical.value))return failed();
 const bool exact=rss<=64*std::numeric_limits<double>::epsilon()*tss;
 if(!out.robustSE.empty()){
     for(size_t j=0;j<p;++j)out.robustSE[p+j]=out.robustSE[j]*std::sqrt(double(n)/(n-p));
     if(exact||!std::all_of(out.robustSE.begin(),out.robustSE.end(),[](double v){return std::isfinite(v);}))
         out.robustSE.clear();
 }
 if(out.robustSE.empty())out.warnings.push_back("Robust SE withheld: leverage, exact fit or numeric range.");
 if(exact)out.warnings.push_back("Numerically exact fit. Coefficient inference unavailable.");
 for(size_t j=0;j<p;++j){
     double se=out.residualStandardError*factors[j];
     if(!std::isfinite(beta[j])||!std::isfinite(se)||(!exact&&!(se>0)))return failed();
     double t=exact?std::numeric_limits<double>::quiet_NaN():beta[j]/se;
     double pv=std::numeric_limits<double>::quiet_NaN();
     if(!exact){
         auto prob=SurvivalProbability(distribution,std::abs(t));
         if(!prob.valid||!std::isfinite(t))return failed();
         if(prob.value>0)pv=2*prob.value;
         else out.warnings.push_back("Coefficient tail below range.");
     }
     double h=critical.value*se;
     if(!std::isfinite(std::abs(beta[j])+h))return failed();
     out.coefficients.push_back({j==0?"(intercept)":predictorColumnIds[j-1],beta[j],se,t,pv,{confidenceLevel,beta[j]-h,beta[j]+h}});
 }
 out.assumptions={"The conditional mean is linear in the predictors.","Residuals are independent with constant variance.","t intervals additionally assume approximately normal errors."};
 out.status=RegressionStatus::Ready;return out;
}
}
