// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "DataImportModel.h"
#include <cstdint>

namespace DataImport {
// One immutable UTF-8 arena. Bit 31 on an end offset records a quoted
// empty field. The parser's 128 MiB byte limit keeps that bit available.
struct PackedImport {
    static constexpr uint32_t quoted=1u<<31;
    struct Rows {
        std::string data;
        std::vector<uint32_t> ends{0},starts{0};
        struct Row {
            const Rows& parent;
            size_t index;
            size_t size()const{return parent.starts[index+1]-parent.starts[index];}
            std::string_view operator[](size_t c)const{
                auto j=parent.starts[index]+c;
                auto a=parent.ends[j]&~quoted,b=parent.ends[j+1]&~quoted;
                return {parent.data.data()+a,b-a};
            }
        };
        size_t size()const{return starts.size()-1;}
        Row operator[](size_t i)const{return {*this,i};}
        Row front()const{return (*this)[0];}
    } rows;
    size_t columnCount{},externalBytes{};
    bool ExplicitEmpty(size_t i,size_t j)const{
        return j<rows[i].size()&&(rows.ends[rows.starts[i]+j+1]&quoted);
    }
    size_t storage()const{
        return rows.data.capacity()+4*(rows.ends.capacity()+rows.starts.capacity());
    }
    uint64_t persistent()const{
        return uint64_t(rows.size())*(sizeof(DataModel::DatasetRow)+48)+
            uint64_t(rows.ends.size()-1)*sizeof(DataModel::DatasetCell)+externalBytes;
    }
};
ParseResult ParsePacked(std::istream&,size_t,DelimiterMode,PackedImport&,const ParseControl* =nullptr,StreamProfile* =nullptr);
TypedImportResult BuildPacked(const PackedImport&,const TypedImportOptions&);
}
