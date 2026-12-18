#pragma once
#include "StatisticalEngine.h"
#include "StatisticalInference.h"
#include <random>

namespace Probability {
enum class Role { Unknown, Quantitative, Nominal, Ordinal, Identifier };
enum class Nature { Unknown, Discrete, Continuous, Mixed, NotApplicable };
enum class Scale { Unknown, Nominal, Ordinal, Interval, Ratio };
enum class Observation { Raw, Discretized, Grouped, Truncated, Censored };
enum class Entity { Field, ObservationVariable, RandomVariable, Parameter, Constant };
struct Variable {
    std::string id;
    Role role = Role::Unknown;
    Nature nature = Nature::Unknown;
    Scale scale = Scale::Unknown;
    Observation observation = Observation::Raw;
    Entity entity = Entity::RandomVariable;
    std::optional<double> lower, upper;
};
enum class Weight { Equal, Frequency, Probability, Sampling, Precision, Time, Custom, Integration };
struct Summary {
    double mean;
    std::optional<double> probabilityVariance;
    double totalWeight;
    bool normalized;
};
Summary Weighted(const std::vector<double>& x, Weight kind,
                 const std::vector<double>& weights={}, bool normalize=false);

struct Bernoulli { double p; };
struct Binomial { unsigned trials; double p; };
struct Hypergeometric { unsigned population, successes, draws; };
struct Geometric { double p; }; // failures before first success
struct Poisson { double rate; };
struct Uniform { double low, high; };
struct Exponential { double rate; };
using Law = std::variant<Statistics::DistributionParameters,Bernoulli,Binomial,
                         Hypergeometric,Geometric,Poisson,Uniform,Exponential>;
struct Moments { std::optional<double> mean, variance; };
class Model {
    Law law;
    std::vector<double> mass, prefix, suffix;
    unsigned offset=0;
public:
    explicit Model(Law spec);
    const Law& parameters() const { return law; }
    bool discrete() const;
    double pmf(double x) const;
    double pdf(double x) const;
    double tail(double x,bool upper) const;
    double cdf(double x) const { return tail(x,false); }
    double survival(double x) const { return tail(x,true); }
    double quantile(double p) const;
    double sample(std::mt19937_64& generator) const;
    Moments moments() const;
};
enum class Mode { Empirical, Frequency, Explicit, Theoretical, FitNormal };
struct Binding {
    Variable variable;
    DataModel::DatasetId dataset;
    uint64_t revision;
    std::string column, weightColumn;
    Mode mode = Mode::Empirical;
    Statistics::Missing missing = Statistics::Missing::Fail;
    Statistics::Update update = Statistics::Update::Fixed;
    bool normalize=false;
    std::optional<Law> specified;
    std::string assumptions;
};
struct Bound {
    Binding source;
    std::optional<Model> model;
    std::map<double,double> atoms;
    size_t excluded=0;
    double originalWeight=0;
    double expectation(const std::function<double(double)>& g) const;
};
Bound Bind(const Statistics::Input&,const Binding&,std::stop_token stop={});
struct Integral { double value, estimatedError; size_t panels; };
Integral Integrate(const Model&,const std::function<double(double)>& g,
                   double low,double high,double absoluteTolerance);
}
