#include "DatasetRowPredicate.h"
#include "DataTransformationPipeline.h"
#include "DatasetInspection.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <functional>
#include <map>
#include <numeric>
#include <set>
#include <sstream>
#include <unordered_map>

namespace DataModel
{
namespace
{
std::optional<std::size_t> ColumnIndex(const TypedDataset& dataset,
    const std::string& id)
{
    const auto found=std::find_if(dataset.columns.begin(),dataset.columns.end(),
        [&](const auto& column){return column.id==id;});
    if(found==dataset.columns.end())return std::nullopt;
    return static_cast<std::size_t>(found-dataset.columns.begin());
}

bool Missing(const DatasetCell& cell) noexcept
{ return cell.status!=DatasetCellStatus::Finite; }

// Category columns cannot carry numeric NaN/infinity payload states. Keep a
// diagnostic in the derived cell rather than creating an invalid Dataset or
// confusing an unclassifiable observation with an ordinary missing value.
DatasetCell CategoryDiagnostic(const DatasetCell& cell)
{
    if(cell.status==DatasetCellStatus::Undefined ||
        cell.status==DatasetCellStatus::PositiveInfinity ||
        cell.status==DatasetCellStatus::NegativeInfinity)
        return DatasetCell::Invalid(FormatDatasetCell(DatasetColumn{},cell));
    return cell;
}

std::string StableCellKey(const DatasetCell& cell)
{
    if(cell.status==DatasetCellStatus::Invalid)return "invalid:"+cell.textValue;
    if(const auto value=cell.IntegerValue())return "i:"+std::to_string(*value);
    if(const auto value=cell.BooleanValue())return *value?"b:true":"b:false";
    if(Missing(cell))return "missing:"+std::to_string(static_cast<int>(cell.status));
    if(cell.HasFiniteValue())
    {char buffer[64]{};const auto result=std::to_chars(buffer,buffer+sizeof(buffer),
        cell.value,std::chars_format::general,17);return "n:"+
        std::string(buffer,result.ptr);}
    if(cell.HasTemporalValue())return "t:"+std::to_string(cell.temporalValue);
    return (cell.HasCategoryValue()?"c:":"s:")+cell.textValue;
}

bool AppendColumn(TypedDataset& dataset,const TransformationStep& step,
    DatasetValueType type,DatasetColumnRole role=DatasetColumnRole::Value)
{
    if(step.outputColumnId.empty()||step.outputDisplayName.empty()||
        ColumnIndex(dataset,step.outputColumnId))return false;
    DatasetColumn column{step.outputColumnId,step.outputDisplayName,role,type,
        step.outputUnit};
    if(type==DatasetValueType::Categorical)
        column.categories={{"false","False"},{"true","True"}};
    dataset.columns.push_back(std::move(column));return true;
}

std::optional<double> NumericValue(const TypedDataset& dataset,
    const DatasetRow& row,const std::string& columnId)
{
    const auto index=ColumnIndex(dataset,columnId);
    if(!index||*index>=row.cells.size()||
        !ExactNumericProjection(row.cells[*index]))return std::nullopt;
    return ExactNumericProjection(row.cells[*index]);
}

int CompareForSort(const DatasetCell& left,const DatasetCell& right,
    const DatasetColumn& column)
{
    if(column.valueType==DatasetValueType::Numeric)
        return left.value<right.value?-1:left.value>right.value?1:0;
    if(column.valueType==DatasetValueType::Temporal || column.valueType==DatasetValueType::Int64 ||
        column.valueType==DatasetValueType::Boolean)
        return left.temporalValue<right.temporalValue?-1:
            left.temporalValue>right.temporalValue?1:0;
    if(column.valueType==DatasetValueType::Ordinal)
    {
        const auto rank=[&](const std::string& id)
        {const auto found=std::find_if(column.categories.begin(),column.categories.end(),
            [&](const auto& category){return category.id==id;});
         return static_cast<std::size_t>(found-column.categories.begin());};
        const auto a=rank(left.textValue),b=rank(right.textValue);
        return a<b?-1:a>b?1:0;
    }
    return left.textValue<right.textValue?-1:
        left.textValue>right.textValue?1:0;
}

class ExpressionParser
{
public:
    ExpressionParser(std::string_view text,const TypedDataset& dataset,
        const DatasetRow& row):text_(text),dataset_(dataset),row_(row){}
    std::optional<double> Parse()
    {auto value=Expression();Skip();return value&&position_==text_.size()?value:std::nullopt;}
private:
    void Skip(){while(position_<text_.size()&&
        (text_[position_]==' '||text_[position_]=='\t'))++position_;}
    std::optional<double> Expression()
    {auto value=Term();if(!value)return{};for(;;){Skip();if(position_>=text_.size()||
        (text_[position_]!='+'&&text_[position_]!='-'))return value;
        const char op=text_[position_++];auto rhs=Term();if(!rhs)return{};
        *value=op=='+'?*value+*rhs:*value-*rhs;if(!std::isfinite(*value))return{};}}
    std::optional<double> Term()
    {auto value=Factor();if(!value)return{};for(;;){Skip();if(position_>=text_.size()||
        (text_[position_]!='*'&&text_[position_]!='/'))return value;
        const char op=text_[position_++];auto rhs=Factor();if(!rhs||
        (op=='/'&&*rhs==0.0))return{};*value=op=='*'?*value**rhs:*value/ *rhs;
        if(!std::isfinite(*value))return{};}}
    std::optional<double> Factor()
    {Skip();if(position_>=text_.size())return{};if(text_[position_]=='(')
      {++position_;auto value=Expression();Skip();if(!value||position_>=text_.size()||
       text_[position_++]!=')')return{};return value;}
     const char* begin=text_.data()+position_;double number=0.0;
     const auto parsed=std::from_chars(begin,text_.data()+text_.size(),number);
     if(parsed.ec==std::errc{}&&parsed.ptr!=begin){position_=parsed.ptr-text_.data();
       return std::isfinite(number)?std::optional<double>{number}:std::nullopt;}
     const std::size_t start=position_;while(position_<text_.size()&&
       (std::isalnum(static_cast<unsigned char>(text_[position_]))||
        text_[position_]=='_'||text_[position_]=='.'))++position_;
     if(start==position_)return{};return NumericValue(dataset_,row_,
       std::string(text_.substr(start,position_-start)));}
    std::string_view text_;const TypedDataset& dataset_;const DatasetRow& row_;
    std::size_t position_=0;
};

TransformationStepResult Failure(const TransformationStep& step,
    TransformationStatus status,std::string diagnostic,const TypedDataset& data)
{return {step.stableId,status,std::move(diagnostic),data.rows.size(),data.rows.size(),0,0};}

TransformationStepResult ApplyStep(TypedDataset& data,
    const TypedDataset* secondary, const TransformationStep& step,
    const TransformationPipeline& pipeline)
{
    TransformationStepResult result{step.stableId,TransformationStatus::Ready,{},
        data.rows.size(),data.rows.size(),0,0};
    if(!step.enabled)return result;
    const auto requireColumns=[&]()->bool
    {return !step.columnIds.empty()&&std::all_of(step.columnIds.begin(),step.columnIds.end(),
        [&](const auto& id){return ColumnIndex(data,id).has_value();});};
    if(!requireColumns()&&step.kind!=TransformationStepKind::FilterRows&&
        step.kind!=TransformationStepKind::SortRows&&
        step.kind!=TransformationStepKind::CalculatedColumn&&
        step.kind!=TransformationStepKind::JoinDatasets&&
        step.kind!=TransformationStepKind::GroupAggregate&&
        step.kind!=TransformationStepKind::ParseTemporal)
        return Failure(step,TransformationStatus::MissingColumn,
            "A selected column is missing.",data);
    switch(step.kind)
    {
    case TransformationStepKind::CumulativeSum:
    case TransformationStepKind::CumulativeProduct:
    case TransformationStepKind::ReverseCumulativeSum:
    {
        if(step.columnIds.size()!=1)return Failure(step,TransformationStatus::InvalidParameter,
            "Cumulative operations require one input column.",data);
        const auto index=*ColumnIndex(data,step.columnIds.front());
        const auto type=data.columns[index].valueType;
        if(type!=DatasetValueType::Numeric && type!=DatasetValueType::Int64)
            return Failure(step,TransformationStatus::IncompatibleType,"Cumulative input must be Float64 or Int64.",data);
        const bool product=step.kind==TransformationStepKind::CumulativeProduct;
        const bool reverse=step.kind==TransformationStepKind::ReverseCumulativeSum;
        double total=product?1.0:0.0,correction=0.0;
        std::int64_t integer=product?1:0;
        std::vector<DatasetCell> output(data.rows.size());
        for(std::size_t offset=0;offset<data.rows.size();++offset)
        {
            const auto row=reverse?data.rows.size()-1-offset:offset;
            const auto& cell=std::as_const(data.rows)[row].cells[index];
            if(cell.status!=DatasetCellStatus::Finite)
                return Failure(step,TransformationStatus::EvaluationFailed,
                    "Cumulative input contains missing, invalid or non-finite values; clean or filter first.",data);
            if(type==DatasetValueType::Int64)
            {
                const auto value=*cell.IntegerValue();
                const auto low=(std::numeric_limits<std::int64_t>::min)();
                const auto high=(std::numeric_limits<std::int64_t>::max)();
                const bool overflow=product?
                    ((integer>0 && ((value>0 && integer>high/value)||(value<0 && value<low/integer))) ||
                     (integer<0 && ((value>0 && integer<low/value)||(value<0 && integer<high/value)))):
                    ((value>0 && integer>high-value)||(value<0 && integer<low-value));
                if(overflow)return Failure(step,TransformationStatus::EvaluationFailed,"Int64 cumulative overflow.",data);
                integer=product?integer*value:integer+value;
                output[row]=DatasetCell::Integer(integer);
            }
            else
            {
                if(product)total*=cell.value;
                else {const double adjusted=cell.value-correction;const double next=total+adjusted;
                    correction=(next-total)-adjusted;total=next;}
                if(!std::isfinite(total))return Failure(step,TransformationStatus::EvaluationFailed,
                    "Float64 cumulative overflow.",data);
                output[row]=DatasetCell::Finite(total);
            }
        }
        if(!AppendColumn(data,step,type))return Failure(step,TransformationStatus::InvalidParameter,
            "Cumulative output column identity is missing or already exists.",data);
        for(std::size_t row=0;row<output.size();++row)data.rows[row].cells.push_back(std::move(output[row]));
        result.modifiedCells=output.size();return result;
    }
    case TransformationStepKind::MissingValues:
    {
        if(step.missingMethod==MissingValueMethod::Keep)return result;
        std::vector<std::size_t> indices;for(const auto& id:step.columnIds)
            indices.push_back(*ColumnIndex(data,id));
        if(step.missingMethod==MissingValueMethod::DropRows)
        {const auto before=data.rows.size();data.rows.EraseIf([&](const auto& row)
          {return std::any_of(indices.begin(),indices.end(),[&](auto index)
            {return row.cells[index].status==DatasetCellStatus::Missing;});});
         result.outputRows=data.rows.size();result.modifiedCells=before-data.rows.size();return result;}
        std::map<std::size_t,double> replacements;
        for(const auto index:indices)
        {
            if(data.columns[index].valueType!=DatasetValueType::Numeric)
                return Failure(step,TransformationStatus::IncompatibleType,
                    "Imputation requires numeric columns.",data);
            if(step.missingMethod==MissingValueMethod::ReplaceConstant)
            {if(!std::isfinite(step.constant))return Failure(step,
                TransformationStatus::InvalidParameter,"The replacement must be finite.",data);
             replacements[index]=step.constant;continue;}
            std::vector<double> values;for(const auto& row:data.rows)
                if(row.cells[index].HasFiniteValue())values.push_back(row.cells[index].value);
            if(values.empty())return Failure(step,TransformationStatus::InvalidParameter,
                "An entirely missing column cannot be imputed.",data);
            if(step.missingMethod==MissingValueMethod::ReplaceMean)
                replacements[index]=std::accumulate(values.begin(),values.end(),0.0)/values.size();
            else {std::sort(values.begin(),values.end());const auto middle=values.size()/2;
                replacements[index]=values.size()%2?values[middle]:
                    (values[middle-1]+values[middle])/2.0;}
        }
        for(auto& row:data.rows)for(const auto [index,value]:replacements)
            if(row.cells[index].status==DatasetCellStatus::Missing){row.cells[index]=DatasetCell::Finite(value);
                ++result.modifiedCells;}
        return result;
    }
    case TransformationStepKind::FilterRows:
    {
        if(step.filters.empty())return Failure(step,TransformationStatus::InvalidParameter,
            "At least one filter predicate is required.",data);
        std::vector<detail::RowPredicate> predicates;
        for(const auto& filter:step.filters){
            auto index=ColumnIndex(data,filter.columnId);
            if(!index)return Failure(step,TransformationStatus::MissingColumn,"A filter column is missing.",data);
            predicates.emplace_back(data,*index,filter);
            if(!predicates.back().Valid())return Failure(step,TransformationStatus::InvalidParameter,
                "Invalid operand or comparison for column. Nominal categories support equality only.",data);
        }
        data.rows.EraseIf([&](const auto& row)
        {bool aggregate=step.filterCombination==FilterCombination::All;
         for(const auto& predicate:predicates){
          const bool match=predicate.Matches(row.cells[predicate.index]);
          if(step.filterCombination==FilterCombination::All)aggregate&=match;else aggregate|=match;}
         return !aggregate;});result.outputRows=data.rows.size();return result;
    }
    case TransformationStepKind::SortRows:
    {
        if(step.sortKeys.empty())return Failure(step,TransformationStatus::InvalidParameter,
            "At least one sort key is required.",data);
        for(const auto& key:step.sortKeys)if(!ColumnIndex(data,key.columnId))
            return Failure(step,TransformationStatus::MissingColumn,"A sort column is missing.",data);
        std::stable_sort(data.rows.begin(),data.rows.end(),[&](const auto& left,const auto& right)
        {for(const auto& key:step.sortKeys){const auto index=*ColumnIndex(data,key.columnId);
          const auto& a=left.cells[index];const auto& b=right.cells[index];
          if(Missing(a)||Missing(b)){if(Missing(a)&&Missing(b))continue;
            return Missing(a)==(key.missingOrder==MissingSortOrder::First);}
          const int order=CompareForSort(a,b,data.columns[index]);if(order==0)continue;
          return key.direction==SortDirection::Ascending?order<0:order>0;}return false;});
        return result;
    }
    case TransformationStepKind::RemoveDuplicates:
    {
        if(step.duplicateKeep==DuplicateKeep::All)return result;
        std::vector<std::size_t> indices;for(const auto& id:step.columnIds)
            indices.push_back(*ColumnIndex(data,id));
        std::map<std::string,std::size_t> selected;
        for(std::size_t index=0;index<data.rows.size();++index)
        {std::string key;for(auto column:indices)key+=StableCellKey(data.rows[index].cells[column])+"\x1f";
         if(step.duplicateKeep==DuplicateKeep::First)selected.try_emplace(key,index);
         else selected[key]=index;}
        std::set<std::size_t> keep;for(const auto& [_,index]:selected)keep.insert(index);
        std::vector<DatasetRow> rows;for(std::size_t i=0;i<data.rows.size();++i)
            if(keep.contains(i))rows.push_back(std::move(data.rows[i]));
        result.modifiedCells=data.rows.size()-rows.size();data.rows=std::move(rows);
        result.outputRows=data.rows.size();return result;
    }
    case TransformationStepKind::ConvertType:
    {
        if(step.columnIds.size()!=1)return Failure(step,TransformationStatus::InvalidParameter,
            "Type conversion requires one column.",data);
        const auto index=*ColumnIndex(data,step.columnIds.front());auto& column=data.columns[index];
        if(column.valueType==step.targetType)return result;
        for(auto& row:data.rows)
        {
            auto& cell=row.cells[index];if(Missing(cell))continue;DatasetCell converted;
            if(step.targetType==DatasetValueType::Textual)
            {if(cell.HasFiniteValue()){char buffer[64]{};const auto parsed=std::to_chars(
                buffer,buffer+sizeof(buffer),cell.value,std::chars_format::general,17);
                converted=DatasetCell::Text(std::string(buffer,parsed.ptr));}
             else if(cell.IntegerValue())converted=DatasetCell::Text(std::to_string(*cell.IntegerValue()));
             else if(cell.BooleanValue().has_value())converted=DatasetCell::Text(*cell.BooleanValue()?"true":"false");
             else if(cell.HasTemporalValue())converted=DatasetCell::Text(std::to_string(cell.temporalValue));
             else converted=DatasetCell::Text(cell.textValue);}
            else if(column.valueType==DatasetValueType::Textual&&cell.HasTextValue()&&
                step.targetType==DatasetValueType::Numeric)
            {std::int64_t exact=0;const auto integer=std::from_chars(cell.textValue.data(),
                cell.textValue.data()+cell.textValue.size(),exact);
             if(integer.ptr==cell.textValue.data()+cell.textValue.size() &&
                (integer.ec==std::errc::result_out_of_range || exact>9007199254740992LL || exact<-9007199254740992LL))
                return Failure(step,TransformationStatus::EvaluationFailed,
                    "Use Int64 or retain text: conversion to Float64 may lose integer precision.",data);
             double value=0.0;const auto parsed=std::from_chars(cell.textValue.data(),
                cell.textValue.data()+cell.textValue.size(),value);
             if(parsed.ec!=std::errc{}||parsed.ptr!=cell.textValue.data()+cell.textValue.size()||
                !std::isfinite(value))return Failure(step,TransformationStatus::EvaluationFailed,
                    "A textual value cannot be converted to a finite number.",data);
             converted=DatasetCell::Finite(value);}
            else if(column.valueType==DatasetValueType::Textual&&cell.HasTextValue()&&
                step.targetType==DatasetValueType::Temporal)
            {std::int64_t value=0;const auto parsed=std::from_chars(cell.textValue.data(),
                cell.textValue.data()+cell.textValue.size(),value);
             if(parsed.ec!=std::errc{}||parsed.ptr!=cell.textValue.data()+cell.textValue.size())
                return Failure(step,TransformationStatus::EvaluationFailed,
                    "A textual value cannot be converted to temporal storage.",data);
             converted=DatasetCell::Temporal(value);}
            else return Failure(step,TransformationStatus::IncompatibleType,
                "The requested conversion is not lossless and supported.",data);
            cell=std::move(converted);++result.modifiedCells;
        }
        column.valueType=step.targetType;column.categories.clear();return result;
    }
    case TransformationStepKind::FlagOutliers:
    {
        if(step.columnIds.size()!=1||!AppendColumn(data,step,DatasetValueType::Categorical))
            return Failure(step,TransformationStatus::InvalidParameter,
                "Outlier flagging needs one numeric input and a unique output column.",data);
        const auto index=*ColumnIndex(data,step.columnIds.front());
        if(!IsAnalyticalNumeric(data.columns[index].valueType)||
            !std::isfinite(step.threshold)||step.threshold<=0.0)return Failure(step,
                TransformationStatus::InvalidParameter,"The outlier rule is invalid.",data);
        std::vector<double> values;for(const auto& row:data.rows){const auto& cell=row.cells[index];
            if(cell.status==DatasetCellStatus::Finite){const auto value=ExactNumericProjection(cell);
                if(!value)return Failure(step,TransformationStatus::IncompatibleType,"Integer exceeds exact Float64 analytical range.",data);values.push_back(*value);}}
        if(values.size()<2)return Failure(step,TransformationStatus::InvalidParameter,
            "Outlier diagnostics require at least two finite values.",data);
        std::sort(values.begin(),values.end());double low=0,high=0;
        if(step.outlierRule==OutlierRule::ZScore)
        {const double mean=std::accumulate(values.begin(),values.end(),0.0)/values.size();
         if(step.standardDeviation==StandardDeviationConvention::Sample&&
            values.size()<2)return Failure(step,TransformationStatus::InvalidParameter,
                "Sample Z-score outlier detection needs at least two values.",data);
         double sum=0;for(double value:values)sum+=(value-mean)*(value-mean);
         const double sd=std::sqrt(sum/static_cast<double>(
            step.standardDeviation==StandardDeviationConvention::Sample?
                values.size()-1:values.size()));
         if(sd==0.0){low=-INFINITY;high=INFINITY;}else{low=mean-step.threshold*sd;
             high=mean+step.threshold*sd;}}
        else {const auto q=[&](double p){const double h=(values.size()-1)*p;
          const auto l=static_cast<std::size_t>(std::floor(h)),u=static_cast<std::size_t>(std::ceil(h));
          return values[l]+(h-l)*(values[u]-values[l]);};const double q1=q(.25),q3=q(.75);
          const double iqr=q3-q1;low=q1-step.threshold*iqr;high=q3+step.threshold*iqr;}
        for(auto& row:data.rows){const auto& cell=row.cells[index];
            const auto projected=ExactNumericProjection(cell);
            row.cells.push_back(projected?DatasetCell::Category(*projected<low||*projected>high?"true":"false"):CategoryDiagnostic(cell));}
        result.addedColumns=1;return result;
    }
    case TransformationStepKind::ZScore:
    case TransformationStepKind::MinMax:
    case TransformationStepKind::Logarithm:
    case TransformationStepKind::ScaleOffset:
    {
        if(step.columnIds.size()!=1||!AppendColumn(data,step,DatasetValueType::Numeric))
            return Failure(step,TransformationStatus::InvalidParameter,
                "The numeric transformation needs one input and a unique output.",data);
        const auto index=*ColumnIndex(data,step.columnIds.front());
        if(!IsAnalyticalNumeric(data.columns[index].valueType))return Failure(step,
            TransformationStatus::IncompatibleType,"The input column must be numeric.",data);
        std::vector<double> values;for(const auto& row:data.rows){const auto& cell=row.cells[index];
            if(cell.status==DatasetCellStatus::Finite){const auto value=ExactNumericProjection(cell);
                if(!value)return Failure(step,TransformationStatus::IncompatibleType,"Integer exceeds exact Float64 analytical range.",data);
                values.push_back(*value);}}
        double mean=0,sd=0,min=0,max=0;
        if(values.empty())return Failure(step,TransformationStatus::InvalidParameter,
            "No finite observations are available.",data);
        min=*std::min_element(values.begin(),values.end());max=*std::max_element(values.begin(),values.end());
        if(step.kind==TransformationStepKind::ZScore)
        {mean=std::accumulate(values.begin(),values.end(),0.0)/values.size();
         if(step.standardDeviation==StandardDeviationConvention::Sample&&values.size()<2)
            return Failure(step,TransformationStatus::InvalidParameter,
                "Sample standard deviation needs at least two values.",data);
         double sum=0;for(double value:values)sum+=(value-mean)*(value-mean);
         sd=std::sqrt(sum/(step.standardDeviation==StandardDeviationConvention::Sample?
            values.size()-1:values.size()));if(sd==0.0)return Failure(step,
                TransformationStatus::InvalidParameter,"A constant column cannot be standardized.",data);}
        if(step.kind==TransformationStepKind::MinMax&&
            (!std::isfinite(step.outputMinimum)||!std::isfinite(step.outputMaximum)||
             step.outputMinimum>=step.outputMaximum||min==max))return Failure(step,
                TransformationStatus::InvalidParameter,"The normalization range or column range is invalid.",data);
        if(step.kind==TransformationStepKind::ScaleOffset&&
            (!std::isfinite(step.scale)||!std::isfinite(step.offset)))return Failure(step,
                TransformationStatus::InvalidParameter,"Scale and offset must be finite.",data);
        for(auto& row:data.rows){const auto& cell=row.cells[index];DatasetCell output=cell.status==DatasetCellStatus::Finite?DatasetCell::Missing():cell;
          if(const auto projected=ExactNumericProjection(cell)){double value=*projected;
            if(step.kind==TransformationStepKind::ZScore)value=(value-mean)/sd;
            else if(step.kind==TransformationStepKind::MinMax)value=step.outputMinimum+
                (value-min)/(max-min)*(step.outputMaximum-step.outputMinimum);
            else if(step.kind==TransformationStepKind::Logarithm)
            {if(value<=0.0)return Failure(step,TransformationStatus::EvaluationFailed,
                "Logarithms require strictly positive values.",data);
             value=step.logarithmBase==LogarithmBase::Natural?std::log(value):std::log10(value);}
            else value=value*step.scale+step.offset;
            if(!std::isfinite(value))return Failure(step,TransformationStatus::EvaluationFailed,
                "A numeric transformation produced a non-finite value.",data);
            output=DatasetCell::Finite(value);++result.modifiedCells;}
          row.cells.push_back(std::move(output));}
        result.addedColumns=1;return result;
    }
    case TransformationStepKind::CalculatedColumn:
    {
        if(step.expression.empty()||!AppendColumn(data,step,DatasetValueType::Numeric))
            return Failure(step,TransformationStatus::InvalidParameter,
                "A calculated column needs an expression and unique output.",data);
        for(auto& row:data.rows){const auto value=ExpressionParser(step.expression,data,row).Parse();
          if(!value||!std::isfinite(*value))return Failure(step,
            TransformationStatus::EvaluationFailed,
            "The calculated expression is invalid, missing, or divides by zero.",data);
          row.cells.push_back(DatasetCell::Finite(*value));++result.modifiedCells;}
        result.addedColumns=1;return result;
    }
    case TransformationStepKind::BinNumeric:
    {
        if(step.columnIds.size()!=1||step.binEdges.size()<2||
            !std::is_sorted(step.binEdges.begin(),step.binEdges.end())||
            std::adjacent_find(step.binEdges.begin(),step.binEdges.end())!=step.binEdges.end()||
            !AppendColumn(data,step,DatasetValueType::Categorical))return Failure(step,
                TransformationStatus::InvalidParameter,"Binning needs strictly increasing edges.",data);
        const auto index=*ColumnIndex(data,step.columnIds.front());
        if(!IsAnalyticalNumeric(data.columns[index].valueType))return Failure(step,
            TransformationStatus::IncompatibleType,"Binning requires a numeric column.",data);
        auto& output=data.columns.back();output.categories.clear();
        for(std::size_t i=0;i+1<step.binEdges.size();++i)output.categories.push_back({
            "bin."+std::to_string(i),std::to_string(step.binEdges[i])+" - "+
                std::to_string(step.binEdges[i+1])});
        for(auto& row:data.rows){const auto& cell=row.cells[index];DatasetCell binned=cell.status==DatasetCellStatus::Finite?DatasetCell::Missing():CategoryDiagnostic(cell);
          if(cell.status==DatasetCellStatus::Finite&&!ExactNumericProjection(cell))return Failure(step,TransformationStatus::IncompatibleType,"Integer exceeds exact Float64 analytical range.",data);
          if(const auto projected=ExactNumericProjection(cell)){const auto found=std::upper_bound(step.binEdges.begin(),
             step.binEdges.end(),*projected);if(*projected>=step.binEdges.front()&&
             *projected<=step.binEdges.back()){std::size_t bin=found==step.binEdges.end()?
             step.binEdges.size()-2:static_cast<std::size_t>(found-step.binEdges.begin()-1);
             binned=DatasetCell::Category("bin."+std::to_string(bin));++result.modifiedCells;}}
          row.cells.push_back(std::move(binned));}result.addedColumns=1;return result;
    }
    case TransformationStepKind::JoinDatasets:
    {
        if(!secondary)return Failure(step,TransformationStatus::MissingSource,
            "The Join step requires a second Dataset input.",data);
        auto joined=JoinDatasets(data,*secondary,step.join,
            pipeline.outputDatasetId.value+"."+step.stableId,step.stableId);
        if(!joined.IsReady())return Failure(step,
            joined.status==DatasetRelationalStatus::MissingColumn?
                TransformationStatus::MissingColumn:
            joined.status==DatasetRelationalStatus::IncompatibleType?
                TransformationStatus::IncompatibleType:
                TransformationStatus::EvaluationFailed,
            joined.diagnostic,data);
        result.outputRows=joined.dataset.rows.size();
        result.addedColumns=joined.dataset.columns.size()>data.columns.size()?
            joined.dataset.columns.size()-data.columns.size():0;
        data=std::move(joined.dataset);return result;
    }
    case TransformationStepKind::GroupAggregate:
    {
        auto grouped=AggregateDatasetGroups(data,step.grouping,
            pipeline.outputDatasetId.value+"."+step.stableId,step.stableId);
        if(!grouped.IsReady())return Failure(step,
            grouped.status==DatasetRelationalStatus::MissingColumn?
                TransformationStatus::MissingColumn:
            grouped.status==DatasetRelationalStatus::IncompatibleType?
                TransformationStatus::IncompatibleType:
                TransformationStatus::EvaluationFailed,
            grouped.diagnostic,data);
        result.outputRows=grouped.dataset.rows.size();
        result.addedColumns=grouped.dataset.columns.size();
        data=std::move(grouped.dataset);return result;
    }
    case TransformationStepKind::ParseTemporal:
    {
        auto temporal=ParseDatasetTemporalColumn(data,step.temporal,
            pipeline.outputDatasetId.value+"."+step.stableId,step.stableId);
        if(!temporal.IsReady())return Failure(step,
            temporal.status==DatasetRelationalStatus::MissingColumn?
                TransformationStatus::MissingColumn:
            temporal.status==DatasetRelationalStatus::IncompatibleType?
                TransformationStatus::IncompatibleType:
                TransformationStatus::EvaluationFailed,
            temporal.diagnostic,data);
        result.outputRows=temporal.dataset.rows.size();result.addedColumns=1;
        data=std::move(temporal.dataset);return result;
    }
    }
    return Failure(step,TransformationStatus::InvalidParameter,
        "Unknown transformation step.",data);
}
}

bool ValidateTransformationPipeline(const TransformationPipeline& pipeline,
    std::string& diagnostic)
{
    if(pipeline.stableId.empty()||!pipeline.sourceDatasetId.IsValid()||
        !pipeline.outputDatasetId.IsValid()||pipeline.outputDisplayName.empty())
    {diagnostic="Pipeline, source, output, and display identities are required.";return false;}
    if(pipeline.sourceDatasetId==pipeline.outputDatasetId)
    {diagnostic="A pipeline cannot overwrite its source Dataset.";return false;}
    std::set<std::string> ids;for(const auto& step:pipeline.steps)
        if(step.stableId.empty()||!ids.insert(step.stableId).second)
        {diagnostic="Transformation step identities must be non-empty and unique.";return false;}
    return true;
}

TransformationResult EvaluateTransformationPipeline(const TypedDataset& source,
    const TransformationPipeline& pipeline)
{
    return EvaluateTransformationPipeline(source,nullptr,pipeline);
}

TransformationResult EvaluateTransformationPipeline(const TypedDataset& source,
    const TypedDataset* secondary,const TransformationPipeline& pipeline)
{
    TransformationResult result;result.inputRows=source.rows.size();
    result.inputColumns=source.columns.size();std::string diagnostic;
    if(!source.IsValid()){result.status=TransformationStatus::MissingSource;
        result.diagnostics.push_back("The source Dataset is invalid.");return result;}
    if(!ValidateTransformationPipeline(pipeline,diagnostic))
    {result.status=TransformationStatus::InvalidPipeline;
        result.diagnostics.push_back(std::move(diagnostic));return result;}
    result.dataset=source;
    for(const auto& step:pipeline.steps)
    {auto stepResult=ApplyStep(result.dataset,secondary,step,pipeline);result.steps.push_back(stepResult);
     if(stepResult.status!=TransformationStatus::Ready)
     {result.status=stepResult.status;result.diagnostics.push_back(stepResult.diagnostic);
      result.dataset={};return result;}}
    result.dataset.schemaVersion=kTypedDatasetSchemaVersion;
    result.dataset.origin=DatasetOrigin::Derived;
    result.dataset.sourceId=pipeline.outputDatasetId.value;
    for(const auto& entry:source.lineage)
        if(std::find(result.dataset.lineage.begin(),result.dataset.lineage.end(),entry)==
            result.dataset.lineage.end())result.dataset.lineage.push_back(entry);
    const DatasetLineageEntry direct{pipeline.sourceDatasetId.value,pipeline.stableId};
    if(std::find(result.dataset.lineage.begin(),result.dataset.lineage.end(),direct)==
        result.dataset.lineage.end())result.dataset.lineage.push_back(direct);
    result.dataset.originalObservationCount=source.originalObservationCount;
    if(!result.dataset.IsValid()){result.status=TransformationStatus::EvaluationFailed;
        result.diagnostics.push_back("The transformed Dataset failed validation.");
        result.dataset={};return result;}
    result.outputRows=result.dataset.rows.size();result.outputColumns=result.dataset.columns.size();
    result.status=TransformationStatus::Ready;return result;
}

TransformationResult EvaluateTransformationPipelinePrefix(
    const TypedDataset& source,const TypedDataset* secondary,
    const TransformationPipeline& pipeline,std::size_t stepCount)
{
    if(stepCount>pipeline.steps.size())
    {
        TransformationResult result;
        result.status=TransformationStatus::InvalidPipeline;
        result.diagnostics.push_back(
            "The requested transformation prefix exceeds the pipeline length.");
        return result;
    }
    auto prefix=pipeline;
    prefix.steps.resize(stepCount);
    return EvaluateTransformationPipeline(source,secondary,prefix);
}

bool HasTransformationDependencyCycle(
    const std::vector<TransformationPipeline>& pipelines,std::string* diagnostic)
{
    std::map<DatasetId,std::size_t> producers;
    for(std::size_t i=0;i<pipelines.size();++i)
        if(!producers.emplace(pipelines[i].outputDatasetId,i).second)
        {if(diagnostic)*diagnostic="Multiple pipelines produce the same Dataset.";return true;}
    enum class Mark{None,Visiting,Done};std::vector<Mark> marks(pipelines.size());
    std::function<bool(std::size_t)> visit=[&](std::size_t index)
    {if(marks[index]==Mark::Visiting)return true;if(marks[index]==Mark::Done)return false;
     marks[index]=Mark::Visiting;const auto upstream=producers.find(pipelines[index].sourceDatasetId);
     if(upstream!=producers.end()&&visit(upstream->second))return true;
     if(pipelines[index].secondarySourceDatasetId)
     {const auto secondary=producers.find(*pipelines[index].secondarySourceDatasetId);
      if(secondary!=producers.end()&&visit(secondary->second))return true;}
     marks[index]=Mark::Done;return false;};
    for(std::size_t i=0;i<pipelines.size();++i)if(visit(i))
    {if(diagnostic)*diagnostic="Transformation pipeline dependencies contain a cycle.";return true;}
    return false;
}
}
