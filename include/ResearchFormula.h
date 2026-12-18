#pragma once
#include "ProbabilityModel.h"
#include "FunctionExpression.h"
#include <future>

namespace Research {
enum class Operation { Row, Mean, PopulationSD, SampleSD, Constant };
struct Argument {
    std::string column;
    Operation operation=Operation::Row;
    double constant=0;
    std::optional<std::string> expectedUnit;
};
struct Formula {
    DataModel::DatasetId dataset;
    uint64_t revision;
    std::wstring expression;
    std::array<Argument,4> arguments;
    Statistics::Missing missing=Statistics::Missing::Fail;
};
struct ColumnResult {
    Formula source;
    std::vector<uint64_t> rowIds;
    std::vector<std::optional<double>> values;
    size_t aggregateColumns=0;
    bool unitsUnchecked=false;
};
class Plan {
    Formula spec;
    std::shared_ptr<const FunctionExpression::ExpressionAst> ast;
    std::vector<FunctionExpression::VariableIdentifier> variables;
public:
    explicit Plan(Formula);
    const auto& inputs() const noexcept { return variables; }
    ColumnResult evaluate(const Statistics::Input&,std::stop_token stop={}) const;
    std::future<ColumnResult> submit(Statistics::Input,std::stop_token stop={}) const;
};
using Matrix=std::vector<std::vector<double>>;
Matrix Multiply(const Matrix& x,const Matrix& w);
Probability::Moments Affine(Probability::Moments x,double a,double b);
Probability::Moments Combine(Probability::Moments x,Probability::Moments y,
                             double a,double b,double c,double covariance);
}
