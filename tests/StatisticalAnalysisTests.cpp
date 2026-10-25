#include "DatasetStatistics.h"
#include "ExploratoryStatistics.h"
#include "StatisticalInference.h"
#include "StatisticalRegression.h"

#include <cassert>
#include <cmath>
#include <iostream>

namespace
{
bool Near(double a,double b,double tolerance=1e-9){return std::abs(a-b)<=tolerance;}
DataModel::TypedDataset Dataset()
{
 using namespace DataModel;TypedDataset d;d.sourceId="analysis";
 d.columns={{"x","X",DatasetColumnRole::IndependentVariable,DatasetValueType::Numeric},
  {"z","Z",DatasetColumnRole::IndependentVariable,DatasetValueType::Numeric},
  {"y","Y",DatasetColumnRole::DependentVariable,DatasetValueType::Numeric}};
 for(std::uint64_t i=1;i<=6;++i){const double x=static_cast<double>(i),z=i%2?1.0:0.0;
  d.rows.push_back({i,{DatasetCell::Finite(x),DatasetCell::Finite(z),
   DatasetCell::Finite(2.0+3.0*x-4.0*z)},{}});}d.originalObservationCount=d.rows.size();return d;
}
}
int main()
{
 using namespace DataModel;using namespace Statistics;const auto data=Dataset();
 const auto descriptive=ComputeDescriptiveStatistics(data,"x");assert(descriptive.IsReady());
 assert(descriptive.firstQuartile&&descriptive.thirdQuartile&&descriptive.interquartileRange);
 assert(descriptive.sampleSkewness&&Near(*descriptive.sampleSkewness,0.0));
 assert(descriptive.sampleExcessKurtosis);
 const auto covariance=ComputeCovariance(data,"x","y");assert(covariance.IsReady()&&covariance.sampleCovariance);
 const auto spearman=ComputeSpearmanCorrelation(data,"x","y");assert(spearman.IsReady());
 TypedDataset tied=data;for(std::size_t i=0;i<tied.rows.size();++i)tied.rows[i].cells[1]=DatasetCell::Finite(i/2);
 assert(ComputeSpearmanCorrelation(tied,"x","z").IsReady());
 const NumericSample first{"analysis","a",{}, {1,2,3,4},0},second{"analysis","b",{}, {2,3,4,5},0};
 assert(PooledTTest(first,second).IsReady());
 const auto gof=ChiSquareGoodnessOfFitTest({10,20,30},{20,20,20});assert(gof.IsReady()&&gof.pValue);
 const auto independent=ChiSquareIndependenceTest({{10,20},{20,10}});assert(independent.IsReady()&&independent.degreesOfFreedom==1.0);
 const auto model=FitLinearModel(data,"y",{"x","z"});assert(model.IsReady());
 assert(model.coefficients.size()==3&&Near(model.coefficients[0].estimate,2.0,1e-8)&&Near(model.coefficients[1].estimate,3.0,1e-8)&&Near(model.coefficients[2].estimate,-4.0,1e-8));
 assert(Near(model.rSquared,1.0));
 auto deficient=data;for(auto& row:deficient.rows)row.cells[1]=row.cells[0];
 assert(FitLinearModel(deficient,"y",{"x","z"}).status==RegressionStatus::RankDeficient);
 std::cout<<"Statistical analysis tests passed\n";
}
