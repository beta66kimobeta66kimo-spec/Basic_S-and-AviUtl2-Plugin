#include "Workflow/StudyJob.h"
#include "Workflow/DataWorkflowNode.h"
#include "Application/DataTaskExecutor.h"
#include <set>
#include "DesignQR.h"
#include "StatisticalInference.h"
#include "DatasetInspection.h"
#include "Workflow/DatasetAnalysisWorkflowNode.h"

#include "Statistics.h"
#include "Application/PairAnalysis.h"

#include <algorithm>
#include <cmath>

namespace Workflow
{
namespace
{
class DatasetTransformationEvaluator final : public INodeEvaluator
{
public:
    explicit DatasetTransformationEvaluator(
        std::shared_ptr<DatasetTransformationNodeState> state)
        : state_(std::move(state)) {}

    NodeEvaluationResult Evaluate(const NodeEvaluationContext& context) const override
    {
        const auto found = context.inputs.find(kDatasetTransformInputPortId);
        const auto* input = found == context.inputs.end() ||
            found->second.size() != 1 ? nullptr : found->second.front().AsDataset();
        if (!input || !state_)
            return NodeEvaluationResult::Failure(EvaluationError::EvaluatorRejected,
                "Transform Dataset requires one valid TypedDataset input.");
        if(state_->research.method!=ResearchOperation::None){
            using namespace ScientificData::Models;
            const auto& binding=state_->research;
            const auto other=context.inputs.find(kDatasetTransformSecondaryInputPortId);
            if(!binding.valid()||!state_->revision||!state_->pipeline.steps.empty()||
               (other!=context.inputs.end()&&!other->second.empty())||input->sourceId.empty())
                return NodeEvaluationResult::Failure(EvaluationError::EvaluatorRejected,
                    "Research requires one identified input and distinct numeric columns.");
            Application::DatasetRecord record;
            // Connected values have no Registry revision. This is a workflow
            // execution snapshot and must not alias an application dataset.
            record.id.value="workflow.port."+context.node.Id().Value()+"."+input->sourceId;
            record.revision=context.generation;
            record.dataset=*input;
            const PairTool tool=binding.method==ResearchOperation::Compare?PairTool::CompareResponse:
                binding.method==ResearchOperation::Grid?PairTool::ErrorGrid:
                binding.method==ResearchOperation::Derivative?PairTool::Derivative:
                binding.method==ResearchOperation::Integral?PairTool::Integral:
                binding.method==ResearchOperation::Agreement?PairTool::Agreement:
                binding.method==ResearchOperation::Spectrum?PairTool::Spectrum:PairTool::RawExponential;
            DataModel::TypedDataset data;
            try {
                data=pairSnapshot(record,{tool,binding.time,binding.response},
                    "workflow.result."+context.node.Id().Value(),context.stop);
            } catch(const std::invalid_argument& error) {
                return NodeEvaluationResult::Failure(EvaluationError::EvaluatorRejected,error.what());
            } catch(const std::overflow_error& error) {
                return NodeEvaluationResult::Failure(EvaluationError::InvalidOutput,error.what());
            }
            data.lineage.insert(data.lineage.begin(),input->lineage.begin(),input->lineage.end());
            data.lineage.push_back({input->sourceId,"Workflow.Input.v1@"+std::to_string(state_->revision)});
            auto output=RuntimeValue::Dataset(std::move(data));
            if(!output)return NodeEvaluationResult::Failure(EvaluationError::InvalidOutput,"Invalid model output.");
            NodeOutputs results;
            results.emplace(kDatasetTransformOutputPortId,std::move(*output));
            return NodeEvaluationResult::Success(std::move(results));
        }
        auto pipeline = state_->pipeline;
        if (pipeline.stableId.empty()) pipeline.stableId = "workflow.transform";
        pipeline.sourceDatasetId = DataModel::DatasetId{
            input->sourceId.empty() ? "workflow.input" : input->sourceId};
        if (!pipeline.outputDatasetId.IsValid())
            pipeline.outputDatasetId = DataModel::DatasetId{
                pipeline.sourceDatasetId.value + ".transformed"};
        if (pipeline.outputDisplayName.empty())
            pipeline.outputDisplayName = L"Transformed Dataset";
        const auto secondaryFound=context.inputs.find(
            kDatasetTransformSecondaryInputPortId);
        const auto* secondary=secondaryFound==context.inputs.end()||
            secondaryFound->second.empty()?nullptr:
            secondaryFound->second.front().AsDataset();
        if(secondary)
            pipeline.secondarySourceDatasetId=DataModel::DatasetId{
                secondary->sourceId.empty()?"workflow.secondary":secondary->sourceId};
        const auto evaluated = DataModel::EvaluateTransformationPipeline(
            *input,secondary,pipeline);
        if (!evaluated.IsReady())
            return NodeEvaluationResult::Failure(EvaluationError::EvaluatorRejected,
                evaluated.diagnostics.empty() ? "Dataset transformation failed."
                    : evaluated.diagnostics.front());
        auto output = RuntimeValue::Dataset(evaluated.dataset);
        if (!output)
            return NodeEvaluationResult::Failure(EvaluationError::InvalidOutput,
                "Dataset transformation produced an invalid TypedDataset.");
        NodeOutputs outputs;
        outputs.emplace(kDatasetTransformOutputPortId, std::move(*output));
        return NodeEvaluationResult::Success(std::move(outputs));
    }
private:
    std::shared_ptr<DatasetTransformationNodeState> state_;
};

class DatasetStatisticsEvaluator final : public INodeEvaluator
{
public:
    explicit DatasetStatisticsEvaluator(
        std::shared_ptr<DatasetStatisticsNodeState> state)
        : state_(std::move(state)) {}

    NodeEvaluationResult Evaluate(const NodeEvaluationContext& context) const override
    {
        const auto found = context.inputs.find(kDatasetStatisticsInputPortId);
        const auto* input = found == context.inputs.end() ||
            found->second.size() != 1 ? nullptr : found->second.front().AsDataset();
        if (!input || !state_)
            return NodeEvaluationResult::Failure(EvaluationError::EvaluatorRejected,
                "Descriptive Statistics requires one valid TypedDataset input.");
        std::string columnId = state_->columnId;
        if (columnId.empty())
        {
            const auto numeric = std::find_if(input->columns.begin(), input->columns.end(),
                [](const auto& column)
                { return DataModel::IsAnalyticalNumeric(column.valueType); });
            if (numeric == input->columns.end())
                return NodeEvaluationResult::Failure(EvaluationError::EvaluatorRejected,
                    "Descriptive Statistics requires a numeric column.");
            columnId = numeric->id;
        }
        const auto result = DataModel::ComputeDescriptiveStatistics(*input,
            columnId, state_->percentiles, state_->missingPolicy);
        if (!result.IsReady() || result.validCount == 0 ||
            !std::isfinite(result.mean) || !std::isfinite(result.median))
            return NodeEvaluationResult::Failure(EvaluationError::EvaluatorRejected,
                result.diagnostic.empty() ? "Descriptive statistics failed."
                    : result.diagnostic);
        StatisticsSummary summary;
        summary.count = result.validCount;
        summary.mean = result.mean;
        summary.median = result.median;
        summary.variance = result.populationVariance.value_or(0.0);
        summary.standardDeviation =
            result.populationStandardDeviation.value_or(0.0);
        auto output = RuntimeValue::Statistics(summary);
        if (!output)
            return NodeEvaluationResult::Failure(EvaluationError::InvalidOutput,
                "Descriptive Statistics produced an invalid result.");
        NodeOutputs outputs;
        outputs.emplace(kDatasetStatisticsOutputPortId, std::move(*output));
        return NodeEvaluationResult::Success(std::move(outputs));
    }
private:
    std::shared_ptr<DatasetStatisticsNodeState> state_;
};
}

bool RegisterDatasetTransformationWorkflowNode(WorkflowRuntime& runtime,
    NodeId nodeId, std::shared_ptr<DatasetTransformationNodeState> state,
    std::string label, std::string name)
{
    if (!state) return false;
    const NodeId stable = nodeId;
    WorkflowNode node(std::move(nodeId), "dataset-transform",
        std::move(label), std::move(name));
    if (!node.AddPort({kDatasetTransformInputPortId, node.Id(),
            PortDirection::Input, ValueType::Dataset, true,
            ConnectionCardinality::Single}) ||
        !node.AddPort({kDatasetTransformSecondaryInputPortId, node.Id(),
            PortDirection::Input, ValueType::Dataset, false,
            ConnectionCardinality::Single}) ||
        !node.AddPort({kDatasetTransformOutputPortId, node.Id(),
            PortDirection::Output, ValueType::Dataset, false,
            ConnectionCardinality::Multiple}) ||
        runtime.AddNode(std::move(node)) != NodeAddError::None) return false;
    if (!runtime.RegisterEvaluator(stable,
        std::make_shared<DatasetTransformationEvaluator>(std::move(state))))
    { (void)runtime.RemoveNode(stable); return false; }
    return true;
}

bool RegisterDatasetStatisticsWorkflowNode(WorkflowRuntime& runtime,
    NodeId nodeId, std::shared_ptr<DatasetStatisticsNodeState> state,
    std::string label, std::string name)
{
    if (!state) return false;
    const NodeId stable = nodeId;
    WorkflowNode node(std::move(nodeId), "dataset-statistics",
        std::move(label), std::move(name));
    if (!node.AddPort({kDatasetStatisticsInputPortId, node.Id(),
            PortDirection::Input, ValueType::Dataset, true,
            ConnectionCardinality::Single}) ||
        !node.AddPort({kDatasetStatisticsOutputPortId, node.Id(),
            PortDirection::Output, ValueType::StatisticsResult, false,
            ConnectionCardinality::Multiple}) ||
        runtime.AddNode(std::move(node)) != NodeAddError::None) return false;
    if (!runtime.RegisterEvaluator(stable,
        std::make_shared<DatasetStatisticsEvaluator>(std::move(state))))
    { (void)runtime.RemoveNode(stable); return false; }
    return true;
}

namespace {
// Local unweighted response-scale approximation for a selected exponential
// fit. Never append replicated fit-level statistics to observation rows.
std::optional<FitPrecision> FitUncertainty(const DataModel::TypedDataset& d,std::stop_token stop)
{
    const auto n=d.rows.size();
    if(n<3||d.columns.size()!=8||d.columns[5].id!="sens")return {};
    const double amplitude=d.rows[0].cells[2].value;
    if(!(amplitude>0))return {};
    Statistics::Design::Columns jac(2);
    for(auto& col:jac)col.reserve(n);
    double norm=0;
    for(const auto& row:d.rows){
        if(stop.stop_requested())return {};
        jac[0].push_back(row.cells[2].value/amplitude);
        jac[1].push_back(row.cells[5].value);
        norm=std::hypot(norm,row.cells[3].value);
    }
    try{
        Statistics::Design::PivotQR qr(std::move(jac),[&]{
            if(stop.stop_requested())throw std::invalid_argument("cancel");
        });
        if(!(qr.conditionR1()<1/std::sqrt(std::numeric_limits<double>::epsilon())))return {};
        auto a=qr.coordinates({1.,0.}),b=qr.coordinates({0.,1.});
        double sigma=norm/std::sqrt(double(n-2));
        for(auto& v:a)v*=sigma;
        for(auto& v:b)v*=sigma;
        auto dot=[](auto& x,auto& y){return std::inner_product(x.begin(),x.end(),y.begin(),0.);};
        FitPrecision p{dot(a,a),dot(a,b),dot(b,b),qr.conditionR1()};
        if(!(p.varA>0&&p.varRate>0)||!std::isfinite(p.varA)||!std::isfinite(p.varRate)||
           !std::isfinite(p.covAR))return {};
        // Marginal linearized intervals (not joint or prediction intervals).
        Statistics::DistributionParameters student;
        student.kind=Statistics::DistributionKind::StudentT;
        student.degreesOfFreedom=double(n-2);
        auto critical=Statistics::Quantile(student,.975);
        if(critical.valid&&critical.value>0){
            const double rate=d.rows[0].cells[4].value;
            const double da=critical.value*std::sqrt(p.varA),dr=critical.value*std::sqrt(p.varRate);
            if(amplitude>da&&std::isfinite(amplitude+da)&&std::isfinite(rate-dr)&&std::isfinite(rate+dr))
                p.local95=FitPrecision::Interval{amplitude-da,amplitude+da,rate-dr,rate+dr};
        }
        return p;
    }catch(const std::invalid_argument&){return {};}
}
class FrozenInput final : public INodeEvaluator {
    DataModel::TypedDataset data_;
public:
    FrozenInput(const DataModel::TypedDataset& d,const DataResourceState& res,std::uint64_t rev):data_(d){
        if(res.datasetId)data_.sourceId="workflow.live."+res.datasetId->value+"@"+std::to_string(rev);
    }
    NodeEvaluationResult Evaluate(const NodeEvaluationContext&) const override {
        auto value=RuntimeValue::Dataset(data_);
        if(!value)return NodeEvaluationResult::Failure(EvaluationError::InvalidOutput,"Invalid input snapshot");
        NodeOutputs outputs;
        outputs.emplace(kDataDatasetOutputPortId,std::move(*value));
        return NodeEvaluationResult::Success(std::move(outputs));
    }
};
}

std::shared_ptr<StudyJob> StudyJob::Start(WorkflowCanvasModel& m,std::optional<NodeId> target,bool downstream)
{
    auto& r=m.Runtime();
    r.Supersede();
    auto j=std::make_shared<StudyJob>();
    auto& store=m.InstanceStore();
    auto& w=j->worker_;
    w.graph_=r.graph_;
    w.generation_=r.generation_;
    j->plan_=BuildExecutionPlan(r.Graph(),target);
    if(!j->plan_.IsValid()) {
        j->result_=r.Execute(target);
        r.pending_=j->ticket_;
        j->done_=true;
        return j;
    }
    if(downstream&&target){
        auto all=BuildExecutionPlan(r.Graph());
        if(!all.IsValid())return {};
        // Forward closure, then include prerequisites of every reachable join.
        std::set<NodeId> needed{*target};
        for(auto& id:all.order)if(needed.contains(id))
            for(auto& [key,e]:r.Graph().Connections())
                if(e.sourceNodeId==id)needed.insert(e.targetNodeId);
        for(auto it=all.order.rbegin();it!=all.order.rend();++it)if(needed.contains(*it))
            for(auto& [key,e]:r.Graph().Connections())
                if(e.targetNodeId==*it)needed.insert(e.sourceNodeId);
        std::erase_if(all.order,[&](auto& id){return !needed.contains(id);});
        j->plan_=std::move(all);
    }
    std::set<NodeId> frozen;
    std::vector<NodeId> order;
    std::uint64_t budget=1048576,rows=0;
    for(const auto& id:j->plan_.order){
        bool safe=true;
        for(const auto& [key,edge]:r.Graph().Connections())
            if(edge.targetNodeId==id&&!frozen.contains(edge.sourceNodeId))safe=false;
        if(!safe)continue;
        if(auto res=store.FindDataForNode(id);res&&res->RuntimeType()==ValueType::Dataset){
            auto d=store.ResolveDataset(*res);
            if(res->datasetId){
                auto rev=store.RegisteredRevision(*res->datasetId);
                const auto* cached=r.Output(id,kDataDatasetOutputPortId);
                const auto* snapshot=cached?cached->AsDataset():nullptr;
                if(!rev||!d||!snapshot||snapshot->sourceId!="workflow.live."+res->datasetId->value+"@"+std::to_string(rev))
                    (void)r.MarkNodeDirty(id);
                if(!rev)return {};
                j->revisions_.emplace_back(*res->datasetId,rev);
            }
            if(!d)return {};
            rows=(std::max)(rows,std::uint64_t(d->rows.size()));
            budget+=d->rows.size()*(64ull+8ull*d->columns.size());
            w.evaluators_[id]=std::make_shared<FrozenInput>(*d,*res,res->datasetId?j->revisions_.back().second:0);
        }else if(auto t=store.FindDatasetTransformation(id)){
            w.evaluators_[id]=std::make_shared<DatasetTransformationEvaluator>(
                std::make_shared<DatasetTransformationNodeState>(*t));
            if(!r.Status(id)||r.Status(id)->state!=NodeExecutionState::Succeeded)
                budget+=rows*1024ull;
        }else if(auto a=store.FindDatasetStatistics(id)){
            w.evaluators_[id]=std::make_shared<DatasetStatisticsEvaluator>(
                std::make_shared<DatasetStatisticsNodeState>(*a));
            budget+=rows*64ull;
        }else continue;
        order.push_back(id);
        frozen.insert(id);
    }
    if(order.size()!=j->plan_.order.size())j->ownerTail_=j->plan_;
    j->plan_.order.swap(order);
    w.cache_=r.cache_;
    auto selected=target?store.FindDatasetTransformation(*target):nullptr;
    bool fit=selected&&selected->research.method==ResearchOperation::Fit;
    if(!Application::SharedDataTaskExecutor().Submit([j,target,fit](std::stop_token shutdown){
        std::stop_callback cancel(shutdown,[&]{j->Cancel();});
        try{
            j->result_=j->worker_.ExecutePlan(j->plan_,j->ticket_->get_token(),&j->progress_);
            if(fit&&j->result_->IsSuccess()&&!j->ticket_->stop_requested()){
                auto output=j->worker_.Output(*target,kDatasetTransformOutputPortId);
                if(output&&output->AsDataset())
                    j->precision_=FitUncertainty(*output->AsDataset(),j->ticket_->get_token());
            }
            if(!j->ticket_->stop_requested())j->progress_=j->Total();
        }catch(...){j->result_.reset();}
        j->done_=true;
    },budget,Application::DataTaskExecutor::Priority::Interactive))return {};
    r.pending_=j->ticket_;
    return j;
}

std::optional<ExecutionResult> StudyJob::Publish(WorkflowCanvasModel& m)
{
    auto& r=m.Runtime();
    if(!Ready()||r.pending_.lock()!=ticket_||ticket_->stop_requested()||!result_)return {};
    r.pending_.reset();
    for(auto& [id,rev]:revisions_)
        if(m.InstanceStore().RegisteredRevision(id)!=rev)return {};
    if(!plan_.IsValid())return result_;
    r.cache_.swap(worker_.cache_);
    r.generation_=worker_.generation_;
    if(ownerTail_&&result_->IsSuccess())return r.ExecutePlan(*ownerTail_,{},nullptr);
    published_=true;
    return std::move(result_);
}
}
