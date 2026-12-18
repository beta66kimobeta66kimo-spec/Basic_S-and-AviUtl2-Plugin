#pragma once

#include "Application/DatasetRegistry.h"

#include <variant>

namespace Application
{
// Read-only analytical projection of one version/column. Registry remains the
// authority. Construction cost is explicit; repeated scans use contiguous
// payload/status spans without row/chunk index calculations per observation.
class DatasetColumnSnapshot
{
public:
    using Payload=std::variant<std::vector<double>,std::vector<std::int64_t>,
        std::vector<std::string>>;
    [[nodiscard]] static std::optional<DatasetColumnSnapshot> Capture(
        const DatasetReadSnapshot& source,std::string_view columnId)
    {
        const auto column=source.ColumnIndex(columnId);
        if(!column)return std::nullopt;
        DatasetColumnSnapshot result(source.Id(),source.Revision(),source.Dataset().columns[*column]);
        const auto count=source.Dataset().rows.size();
        result.statuses_.reserve(count);
        const auto type=result.column_.valueType;
        if(type==DataModel::DatasetValueType::Numeric)result.payload_=std::vector<double>{};
        else if(type==DataModel::DatasetValueType::Int64 || type==DataModel::DatasetValueType::Boolean ||
            type==DataModel::DatasetValueType::Temporal)result.payload_=std::vector<std::int64_t>{};
        else result.payload_=std::vector<std::string>{};
        std::visit([&](auto& values){values.reserve(count);},result.payload_);
        for(std::size_t first=0;first<count;)
        {
            const auto batch=source.Rows(first,count-first);
            for(const auto& row:batch)
            {
                const auto& cell=row.cells[*column];
                result.statuses_.push_back(cell.status);
                if(auto* values=std::get_if<std::vector<double>>(&result.payload_))values->push_back(cell.value);
                else if(auto* values=std::get_if<std::vector<std::int64_t>>(&result.payload_))values->push_back(cell.temporalValue);
                else std::get<std::vector<std::string>>(result.payload_).push_back(cell.textValue);
            }
            first+=batch.size();
        }
        return result;
    }
    [[nodiscard]] const DatasetId& Id() const noexcept{return id_;}
    [[nodiscard]] std::uint64_t Revision() const noexcept{return revision_;}
    [[nodiscard]] const DataModel::DatasetColumn& Column() const noexcept{return column_;}
    [[nodiscard]] std::span<const DataModel::DatasetCellStatus> Statuses() const noexcept{return statuses_;}
    template<class T> [[nodiscard]] std::optional<std::span<const T>> Values() const noexcept
    {
        const auto* values=std::get_if<std::vector<T>>(&payload_);
        if(!values)return std::nullopt;
        return std::span<const T>(*values);
    }
private:
    DatasetColumnSnapshot(DatasetId id,std::uint64_t revision,DataModel::DatasetColumn column)
        :id_(std::move(id)),revision_(revision),column_(std::move(column)){}
    DatasetId id_;
    std::uint64_t revision_;
    DataModel::DatasetColumn column_;
    std::vector<DataModel::DatasetCellStatus> statuses_;
    Payload payload_;
};
}
