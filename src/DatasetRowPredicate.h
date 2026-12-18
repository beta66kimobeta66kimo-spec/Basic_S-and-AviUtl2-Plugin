#pragma once
#include "DatasetStatistics.h"
#include <map>
#include <string_view>

namespace DataModel::detail {
// Borrow a validated column and predicate only for the duration of the scan.
class RowPredicate {
    using Op = DatasetFilterComparison;
    using Type = DatasetValueType;
    const DatasetFilterSpecification& filter;
    std::map<std::string_view,size_t> ranks;
    bool valid = false;
public:
    const size_t index;
    RowPredicate(const TypedDataset& data,size_t i,const DatasetFilterSpecification& f)
        : filter(f), index(i)
    {
        const auto& col=data.columns[i];
        const auto op=f.comparison;
        if(op==Op::IsMissing || op==Op::IsNotMissing){valid=true;return;}
        if(op>Op::GreaterOrEqual || f.operand.status!=DatasetCellStatus::Finite)return;
        const auto& x=f.operand;
        switch(col.valueType){
        case Type::Categorical:
        case Type::Ordinal:
            if(!x.HasCategoryValue())return;
            if(col.valueType==Type::Categorical && op!=Op::Equal && op!=Op::NotEqual)return;
            for(size_t j=0;j<col.categories.size();++j)ranks.emplace(col.categories[j].id,j);
            valid=ranks.contains(x.textValue);
            break;
        case Type::Textual: valid=x.HasTextValue();break;
        case Type::Numeric: valid=x.HasFiniteValue();break;
        case Type::Boolean: valid=x.BooleanValue().has_value();break;
        case Type::Temporal: valid=x.HasTemporalValue();break;
        case Type::Int64: valid=x.IntegerValue().has_value();break;
        }
    }
    bool Valid() const noexcept {return valid;}
    bool Matches(const DatasetCell& cell) const {
        const auto op=filter.comparison;
        if(op==Op::IsMissing)return cell.status!=DatasetCellStatus::Finite && cell.status!=DatasetCellStatus::Invalid;
        if(op==Op::IsNotMissing)return cell.status==DatasetCellStatus::Finite;
        if(!valid || cell.status!=DatasetCellStatus::Finite)return false;
        const auto& x=filter.operand;
        auto compare=[op](const auto& a,const auto& b){
            switch(op){
            case Op::Equal:return a==b;
            case Op::NotEqual:return a!=b;
            case Op::Less:return a<b;
            case Op::LessOrEqual:return a<=b;
            case Op::Greater:return a>b;
            case Op::GreaterOrEqual:return a>=b;
            default:return false;
            }
        };
        if(cell.HasCategoryValue())return compare(ranks.at(cell.textValue),ranks.at(x.textValue));
        if(cell.HasTextValue())return compare(cell.textValue,x.textValue);
        if(cell.HasFiniteValue())return compare(cell.value,x.value);
        return compare(cell.temporalValue,x.temporalValue);
    }
};
}
