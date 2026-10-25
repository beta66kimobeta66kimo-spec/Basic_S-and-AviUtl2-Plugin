#include "StatisticalRegression.h"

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
 LinearModelResult out;out.sourceDatasetId=dataset.sourceId;out.responseColumnId=responseColumnId;
 out.predictorColumnIds=predictorColumnIds;out.candidateObservationCount=dataset.rows.size();out.confidenceLevel=confidenceLevel;
 if(!dataset.IsValid()){out.diagnostics.push_back("Dataset is invalid.");return out;}
 if(predictorColumnIds.empty()||!std::isfinite(confidenceLevel)||confidenceLevel<=0.0||confidenceLevel>=1.0)
 {out.diagnostics.push_back("Select predictors and a confidence level strictly between 0 and 1.");return out;}
 const auto response=Column(dataset,responseColumnId);if(!response){out.status=RegressionStatus::MissingColumn;out.diagnostics.push_back("Response column does not exist.");return out;}
 if(dataset.columns[*response].valueType!=DataModel::DatasetValueType::Numeric){out.status=RegressionStatus::IncompatibleType;out.diagnostics.push_back("Response must be numeric.");return out;}
 std::vector<std::size_t> predictors;for(const auto& id:predictorColumnIds){const auto index=Column(dataset,id);if(!index){out.status=RegressionStatus::MissingColumn;out.diagnostics.push_back("A predictor column does not exist.");return out;}if(*index==*response||dataset.columns[*index].valueType!=DataModel::DatasetValueType::Numeric){out.status=RegressionStatus::IncompatibleType;out.diagnostics.push_back("Predictors must be distinct numeric columns.");return out;}if(std::find(predictors.begin(),predictors.end(),*index)!=predictors.end()){out.diagnostics.push_back("Predictor identities must be unique.");return out;}predictors.push_back(*index);}
 const std::size_t p=predictors.size()+1;std::vector<std::vector<double>> a;std::vector<double> y;
 for(const auto& row:dataset.rows){if(!row.cells[*response].HasFiniteValue())continue;bool valid=true;for(auto index:predictors)if(!row.cells[index].HasFiniteValue()){valid=false;break;}if(!valid)continue;std::vector<double> line(p,1.0);for(std::size_t j=1;j<p;++j)line[j]=row.cells[predictors[j-1]].value;a.push_back(std::move(line));y.push_back(row.cells[*response].value);out.rowIds.push_back(row.stableId);}
 const std::size_t n=a.size();out.observationCount=n;out.excludedObservationCount=dataset.rows.size()-n;
 if(n<=p){out.status=RegressionStatus::InsufficientSample;out.diagnostics.push_back("Regression requires more complete observations than coefficients.");return out;}
 std::vector<std::vector<double>> original=a;std::vector<double> transformed=y;
 const double scale=(std::max)(1.0,std::sqrt(static_cast<double>(n)));const double tolerance=1e-12*scale;
 for(std::size_t k=0;k<p;++k){double norm=0.0;for(std::size_t i=k;i<n;++i)norm=std::hypot(norm,a[i][k]);if(norm<=tolerance){out.status=RegressionStatus::RankDeficient;out.rank=k;out.diagnostics.push_back("The design matrix is rank deficient; remove redundant or constant predictors.");return out;}const double alpha=a[k][k]>=0.0?-norm:norm;std::vector<double> v(n-k);v[0]=a[k][k]-alpha;for(std::size_t i=k+1;i<n;++i)v[i-k]=a[i][k];double vv=0.0;for(double value:v)vv+=value*value;if(vv<=0.0){out.status=RegressionStatus::RankDeficient;out.rank=k;out.diagnostics.push_back("The design matrix is rank deficient.");return out;}const double beta=2.0/vv;for(std::size_t j=k;j<p;++j){double projection=0.0;for(std::size_t i=k;i<n;++i)projection+=v[i-k]*a[i][j];projection*=beta;for(std::size_t i=k;i<n;++i)a[i][j]-=projection*v[i-k];}double projection=0.0;for(std::size_t i=k;i<n;++i)projection+=v[i-k]*transformed[i];projection*=beta;for(std::size_t i=k;i<n;++i)transformed[i]-=projection*v[i-k];a[k][k]=alpha;}
 out.rank=p;std::vector<double> coefficients(p);for(std::size_t ii=p;ii-->0;){double value=transformed[ii];for(std::size_t j=ii+1;j<p;++j)value-=a[ii][j]*coefficients[j];coefficients[ii]=value/a[ii][ii];}
 double mean=0.0;for(double value:y)mean+=value;mean/=n;out.fittedValues.resize(n);out.residuals.resize(n);
 for(std::size_t i=0;i<n;++i){double fitted=0.0;for(std::size_t j=0;j<p;++j)fitted+=original[i][j]*coefficients[j];out.fittedValues[i]=fitted;out.residuals[i]=y[i]-fitted;out.residualSumOfSquares+=out.residuals[i]*out.residuals[i];const double centered=y[i]-mean;out.totalSumOfSquares+=centered*centered;}
 out.degreesOfFreedom=static_cast<double>(n-p);out.residualStandardError=std::sqrt(out.residualSumOfSquares/out.degreesOfFreedom);
 out.rSquared=out.totalSumOfSquares>0.0?1.0-out.residualSumOfSquares/out.totalSumOfSquares:1.0;
 out.adjustedRSquared=1.0-(1.0-out.rSquared)*static_cast<double>(n-1)/out.degreesOfFreedom;
 DistributionParameters distribution;distribution.kind=DistributionKind::StudentT;distribution.degreesOfFreedom=out.degreesOfFreedom;
 const double critical=Quantile(distribution,0.5+confidenceLevel/2.0).value;
 // R^-1 R^-T diagonal gives diag((X'X)^-1) without forming or inverting X'X.
 for(std::size_t j=0;j<p;++j){std::vector<double> z(p);for(std::size_t i=0;i<p;++i){double rhs=i==j?1.0:0.0;for(std::size_t k=0;k<i;++k)rhs-=a[k][i]*z[k];z[i]=rhs/a[i][i];}double diagonal=0.0;for(double value:z)diagonal+=value*value;const double se=out.residualStandardError*std::sqrt(diagonal);const double t=se>0.0?coefficients[j]/se:0.0;const double pv=se>0.0?2.0*SurvivalProbability(distribution,std::abs(t)).value:(coefficients[j]==0.0?1.0:0.0);out.coefficients.push_back({j==0?"(intercept)":predictorColumnIds[j-1],coefficients[j],se,t,pv,{confidenceLevel,coefficients[j]-critical*se,coefficients[j]+critical*se}});}
 out.assumptions={"The conditional mean is linear in the predictors.","Residuals are independent with constant variance.","t intervals additionally assume approximately normal errors."};
 out.status=RegressionStatus::Ready;return out;
}
}
