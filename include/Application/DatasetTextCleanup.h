#pragma once
#include "TypedDataset.h"
#include "GridSelection.h"
#include "DatasetRegistry.h"
#include <cmath>
#include <limits>
#include <functional>
#include <stop_token>

namespace Application
{
struct DatasetTextCleanupResult
{
    DataModel::TypedDataset dataset;
    std::size_t modifiedCells=0;
    bool cancelled=false;
    std::string diagnostic;
};

enum class SelectionEdit { Trim, Clear, FillFromTopLeft, ReplaceExact, Absolute };
// Pure candidate operation. Only finite Textual cells are trimmed. Status,
// category IDs, numeric values and metadata remain unchanged. Publication is
// an owner-thread snapshot-aware Registry transaction, never this function.
inline DatasetTextCleanupResult TrimDatasetText(const DataModel::TypedDataset& input,
    const std::function<bool()>& cancelled={},
    const std::function<void(std::size_t,std::size_t)>& progress={},
    std::size_t byteBudget=64u*1024*1024,
    const std::vector<std::size_t>* selection=nullptr,
    const GridSelection* cells=nullptr, SelectionEdit action=SelectionEdit::Trim,
    std::string_view find={},std::string_view replacement={})
{
    DatasetTextCleanupResult result;
    const auto stopped=[&]{return cancelled && cancelled();};
    if(stopped()){result.cancelled=true;return result;}
    const auto count=selection?selection->size():input.rows.size();
    if(selection && (!count||selection->back()>=input.rows.size()||
       std::adjacent_find(selection->begin(),selection->end(),std::greater_equal<>())!=selection->end()))
    {result.diagnostic="Select valid distinct rows in ascending order.";return result;}
    if((!cells && action!=SelectionEdit::Trim)||(cells&&(cells->empty()||selection))){
        result.diagnostic="Invalid selection.";return result;
    }
    if(!input.IsValid()){result.diagnostic="Invalid Dataset.";return result;}
    using Type=DataModel::DatasetValueType;
    using Cell=DataModel::DatasetCell;
    std::optional<Type> kind;
    Cell from,to;
    if(cells)for(auto rect:cells->parts()){
        if(size_t(rect.bottom)>count||size_t(rect.right)>input.columns.size()){
            result.diagnostic="Selection outside snapshot.";return result;
        }
        if(action==SelectionEdit::ReplaceExact || action==SelectionEdit::Absolute){
            for(int j=rect.left;j<rect.right;++j){
                const auto& definition=input.columns[j];
                const auto type=definition.valueType;
                if(action==SelectionEdit::Absolute){
                    if(type!=Type::Numeric && type!=Type::Int64){
                        result.diagnostic="Absolute value requires Int64 or Float64 columns.";return result;
                    }
                }else if((kind && *kind!=type) || type==Type::Categorical || type==Type::Ordinal ||
                    type==Type::Temporal || !ParseDatasetCellText(definition,find,false,from).Succeeded() ||
                    !ParseDatasetCellText(definition,replacement,false,to).Succeeded()){
                    result.diagnostic="Use one matching Text, Int64, Float64 or Boolean type and valid values.";return result;
                }
                kind=type;
            }
        }
        if(action==SelectionEdit::FillFromTopLeft){
            const auto& seed=input.rows[rect.top].cells.at(rect.left);
            if(seed.status!=DataModel::DatasetCellStatus::Finite ||
               input.columns[rect.left].valueType==DataModel::DatasetValueType::Categorical ||
               input.columns[rect.left].valueType==DataModel::DatasetValueType::Ordinal ||
               seed.textValue.size()>byteBudget/cells->count()){
                result.diagnostic="Fill requires a valid non-category seed within budget.";return result;
            }
            for(int j=rect.left;j<rect.right;++j)
                if(input.columns[j].valueType!=input.columns[rect.left].valueType){
                    result.diagnostic="Fill requires matching column types.";return result;
                }
        }
    }
    std::size_t estimated=0,next=0;
    // Charge whole COW chunks intersecting the selection, once each.
    for(std::size_t first=0;first<input.rows.size();){
        const auto block=input.rows.ContiguousRows(first,input.rows.size()-first);
        first+=block.size();
        if(cells&&std::none_of(cells->parts().begin(),cells->parts().end(),[&](auto rect){
            return size_t(rect.top)<first&&size_t(rect.bottom)>first-block.size();}))continue;
        if(selection){
            if(next==count)break;
            if((*selection)[next]>=first)continue;
            while(next<count&&(*selection)[next]<first)++next;
        }
        for(const auto& row:block)
        {
        if(stopped()){result.cancelled=true;return result;}
        const auto reserve=[&](std::size_t bytes)
        {if(bytes>byteBudget-estimated)return false;estimated+=bytes;return true;};
        if(!reserve(sizeof(row)+64) || row.cells.size()>(byteBudget-estimated)/sizeof(DataModel::DatasetCell))
        {result.diagnostic="Text cleanup exceeds its memory budget.";return result;}
        estimated+=row.cells.size()*sizeof(DataModel::DatasetCell);
        for(const auto& cell:row.cells)if(!reserve(cell.textValue.size()))
        {result.diagnostic="Text cleanup exceeds its memory budget.";return result;}
    }
    }
    result.dataset=input;
    const auto whitespace=[](char c){return c==' ' || c=='\t' || c=='\r' || c=='\n' || c=='\v' || c=='\f';};
    for(std::size_t i=0;i<count;++i)
    {
        const auto row=selection?(*selection)[i]:i;
        if(stopped()){result.dataset={};result.cancelled=true;return result;}
        const auto& source=input.rows[row];
        std::optional<DataModel::DatasetRow> changed;
        for(std::size_t column=0;column<input.columns.size();++column)
        {
            if(cells&&!cells->contains(int(row),int(column)))continue;
            const auto& cell=source.cells[column];
            if(action!=SelectionEdit::Trim){
                auto value=DataModel::DatasetCell::Missing();
                if(action==SelectionEdit::ReplaceExact){
                    if(cell.status!=DataModel::DatasetCellStatus::Finite || cell!=from)continue;
                    if(to.textValue.size()>byteBudget-estimated){
                        result.dataset={};result.diagnostic="Replacement exceeds memory budget.";return result;
                    }
                    estimated+=to.textValue.size();value=to;
                }else if(action==SelectionEdit::Absolute){
                    if(cell.status!=DataModel::DatasetCellStatus::Finite)continue;
                    if(input.columns[column].valueType==Type::Int64){
                        const auto n=cell.IntegerValue();
                        if(!n || *n==(std::numeric_limits<std::int64_t>::min)()){
                            result.dataset={};result.diagnostic="Absolute value exceeds Int64.";return result;
                        }
                        value=Cell::Integer(*n<0?-*n:*n);
                    }else value=Cell::Finite(std::abs(cell.value));
                }else if(action==SelectionEdit::FillFromTopLeft){
                    for(auto rect:cells->parts())if(rect.contains(int(row),int(column))){
                        value=input.rows[rect.top].cells[rect.left];break;
                    }
                    if(value.textValue.size()>byteBudget-estimated){
                        result.dataset={};result.diagnostic="Fill exceeds memory budget.";return result;
                    }
                    estimated+=value.textValue.size();
                }
                if(cell==value)continue;
                if(!changed)changed=source;
                changed->cells[column]=std::move(value);
                ++result.modifiedCells;
                continue;
            }
            if(input.columns[column].valueType!=DataModel::DatasetValueType::Textual ||
                cell.status!=DataModel::DatasetCellStatus::Finite)continue;
            std::size_t first=0,last=cell.textValue.size();
            while(first<last && whitespace(cell.textValue[first]))++first;
            while(last>first && whitespace(cell.textValue[last-1]))--last;
            if(first==0 && last==cell.textValue.size())continue;
            if(!changed)changed=source;
            changed->cells[column]=DataModel::DatasetCell::Text(cell.textValue.substr(first,last-first));
            ++result.modifiedCells;
        }
        if(changed)result.dataset.rows.ReplaceRow(row,std::move(*changed));
        if(progress && (i%256==0 || i+1==count))progress(i+1,count);
    }
    if(stopped()){result.dataset={};result.cancelled=true;}
    return result;
}
}
