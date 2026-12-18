#pragma once
#include "Application/DatasetRegistry.h"
#include <atomic>
#include <map>
#include <functional>
#include <memory>
#include <variant>
#include <stop_token>

namespace Statistics {
using Input = Application::DatasetReadSnapshot;
enum class Update { Live, Fixed };
enum class Missing { Fail, Exclude };
struct ModelTerms {
    std::string factor,reference,offset;
    bool sumCoding=false,interaction=false,quadratic=false,exposure=false;
    std::string event;
    bool breslow=false;
};
struct ClusterOptions {
    unsigned k=2,starts=4,limit=100;
    double tolerance=1e-6;
    bool standardize=false;
};
struct Descriptive {
    std::vector<std::string> measures;
    std::string group;
    double probability = .5;
    // Association algorithm v2 only. Missing::Exclude otherwise defaults to pairwise.
    bool listwise=false;
    unsigned tail=0; // 0 two-sided, 1 less, 2 greater
    ModelTerms terms;
    ClusterOptions clusters;
    unsigned components=0; // PCA only, zero retains the numerical rank
    unsigned linkage=0; // cluster.tree, zero-based Multivariate::Linkage
    std::optional<double> cutHeight;
};
enum class Basis { Probability, Survivors, Deaths };
struct Life {
    Basis basis = Basis::Probability;
    std::string age, width, end, value, ax;
    double radix = 100000;
    bool uniform = false, closed = false;
};
struct InferenceParameters {
    std::string column;
    double nullValue=0,knownSigma=0,level=.95;
    unsigned tail=0; // 0 two-sided, 1 lower, 2 upper
};
struct Specification {
    std::string id, method;
    DataModel::DatasetId source;
    std::uint64_t revision{}, documentEpoch{};
    std::variant<Descriptive,Life,InferenceParameters> parameters;
    Missing missing = Missing::Fail;
    Update update = Update::Live;
    unsigned methodVersion = 1, algorithmVersion = 1;
    std::optional<std::uint64_t> seed;
};
struct Matrix { size_t rows, columns; std::vector<double> values; };
using Value = std::variant<double,std::vector<double>,Matrix,DataModel::TypedDataset>;
struct Result {
    Specification provenance;
    DataModel::TypedDataset table;
    std::map<std::string,Value> outputs;
    std::vector<std::string> warnings;
    std::string error;
    bool cancelled = false;
    bool Ok() const { return error.empty() && !cancelled; }
    bool Current(const Application::DatasetRegistry&,std::uint64_t epoch) const;
    Application::DatasetRegistryResult Export(Application::DatasetRegistry&,std::uint64_t epoch,
        DataModel::DatasetId target,std::wstring name) const;
};
struct Method {
    std::string id, name, category, contract;
    void (*run)(Result&,const Input&,const std::function<void(double)>&);
};
const std::vector<Method>& Methods();
// Risk immediately before t, including events and withdrawals tied at t.
std::map<std::string,size_t> AtRisk(const Result&, double t);
// Normal approximations. effect is a mean difference, or p1-p0.
// For paired data sigma is the SD of within-pair differences.
enum class PlanningDesign { Mean,Paired,TwoMeans,Proportion,TwoProportions };
struct StudyPlan {
    PlanningDesign design;
    double effect, sigma=1, baseline=.5, alpha=.05, power=.8, allocation=1, dropout=0;
    int alternative=0; // -1 lower, 0 two-sided, +1 upper
};
struct StudySize { size_t first,second,recruitFirst,recruitSecond; double approximatePower; };
std::optional<StudySize> PlanStudy(const StudyPlan&);
struct Prediction {
    double estimate=0,meanLower=0,meanUpper=0,individualLower=0,individualUpper=0;
};
std::optional<Prediction> Predict(const Result& result,const std::vector<double>& orderedValues);
std::optional<Prediction> PredictCase(const Result&,const std::vector<double>& numeric,const std::string& level);
// Expanded design values, no intercept. Refuse extrapolation beyond observed follow-up.
std::optional<double> CoxSurvival(const Result&,double time,const std::vector<double>& design);
struct Job {
    std::stop_source stop;
    std::atomic<int> progress{0};
    std::atomic<std::shared_ptr<const Result>> completed{};
    void Cancel(){ stop.request_stop(); }
    // Owner thread only. A finished task may be cancelled before its UI poll.
    bool CanPublish(const Result& r,const std::string& expected,
                    const Application::DatasetRegistry& registry,std::uint64_t epoch) const {
        return completed.load().get()==&r && !stop.stop_requested() &&
               r.provenance.id==expected && r.Current(registry,epoch);
    }
};
Result Run(Specification,const Input&,Job* job=nullptr,std::stop_token shutdown={});
std::shared_ptr<Job> Submit(Specification,Input);
Application::DatasetRegistryResult Publish(Application::DatasetRegistry&,const Result&,std::uint64_t epoch);
Result Restore(const Application::DatasetRecord&);
}
