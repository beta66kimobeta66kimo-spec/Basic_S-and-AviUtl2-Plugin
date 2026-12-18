#pragma once

#include <algorithm>
#include <compare>
#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace DataModel
{
// Legacy row adapter with bounded copy-on-write granularity. A chunk from
// which a mutable reference escaped is never shared by a later copy. This is
// necessary because legacy callers can retain Row& across Dataset copies.
template<class Row> class DatasetRowStorage
{
    static constexpr std::size_t kChunkRows=256;
    struct Chunk
    {
        std::vector<Row> rows;
        bool borrowed=false;
    };
    std::vector<std::shared_ptr<Chunk>> chunks_;
    std::size_t size_=0;
    Chunk& Writable(std::size_t index)
    {
        auto& chunk=chunks_.at(index);
        if(chunk.use_count()>1) chunk=std::make_shared<Chunk>(*chunk);
        return *chunk;
    }
public:
    using value_type=Row;
    using size_type=std::size_t;
    template<bool Const> class Iterator
    {
        using Owner=std::conditional_t<Const,const DatasetRowStorage,DatasetRowStorage>;
        Owner* owner_=nullptr;
        std::size_t index_=0;
        friend class DatasetRowStorage;
        template<bool> friend class Iterator;
        Iterator(Owner* owner,std::size_t index):owner_(owner),index_(index){}
    public:
        using iterator_category=std::random_access_iterator_tag;
        using iterator_concept=std::random_access_iterator_tag;
        using value_type=Row;
        using difference_type=std::ptrdiff_t;
        using reference=std::conditional_t<Const,const Row&,Row&>;
        using pointer=std::conditional_t<Const,const Row*,Row*>;
        Iterator()=default;
        template<bool Other> requires(Const && !Other)
        Iterator(const Iterator<Other>& other):owner_(other.owner_),index_(other.index_){}
        reference operator*() const{return (*owner_)[index_];}
        pointer operator->() const{return &**this;}
        reference operator[](difference_type offset) const{return *(*this+offset);}
        Iterator& operator++(){++index_;return *this;}
        Iterator operator++(int){auto old=*this;++*this;return old;}
        Iterator& operator--(){--index_;return *this;}
        Iterator operator--(int){auto old=*this;--*this;return old;}
        Iterator& operator+=(difference_type n){index_=static_cast<std::size_t>(static_cast<difference_type>(index_)+n);return *this;}
        Iterator& operator-=(difference_type n){return *this+=-n;}
        friend Iterator operator+(Iterator i,difference_type n){return i+=n;}
        friend Iterator operator+(difference_type n,Iterator i){return i+=n;}
        friend Iterator operator-(Iterator i,difference_type n){return i-=n;}
        friend difference_type operator-(Iterator a,Iterator b){return static_cast<difference_type>(a.index_)-static_cast<difference_type>(b.index_);}
        auto operator<=>(const Iterator&) const=default;
    };
    using iterator=Iterator<false>;
    using const_iterator=Iterator<true>;
    DatasetRowStorage()=default;
    DatasetRowStorage(std::initializer_list<Row> rows){for(const auto& row:rows)push_back(row);}
    DatasetRowStorage(std::vector<Row> rows){for(auto& row:rows)push_back(std::move(row));}
    DatasetRowStorage(const DatasetRowStorage& other):size_(other.size_)
    {
        chunks_.reserve(other.chunks_.size());
        for(const auto& chunk:other.chunks_)
        {
            if(chunk->borrowed)
            {
                auto copy=std::make_shared<Chunk>(*chunk);
                copy->borrowed=false;
                chunks_.push_back(std::move(copy));
            }
            else chunks_.push_back(chunk);
        }
    }
    DatasetRowStorage(DatasetRowStorage&& other) noexcept
        :chunks_(std::move(other.chunks_)),size_(std::exchange(other.size_,0)){}
    DatasetRowStorage& operator=(DatasetRowStorage other) noexcept
    {swap(other);return *this;}
    void swap(DatasetRowStorage& other) noexcept
    {chunks_.swap(other.chunks_);std::swap(size_,other.size_);}
    std::size_t size() const noexcept{return size_;}
    bool empty() const noexcept{return size_==0;}
    void clear() noexcept{chunks_.clear();size_=0;}
    void reserve(std::size_t count){chunks_.reserve(count/kChunkRows+(count%kChunkRows!=0));}
    const Row& operator[](std::size_t index) const
    {return chunks_[index/kChunkRows]->rows[index%kChunkRows];}
    Row& operator[](std::size_t index)
    {auto& chunk=Writable(index/kChunkRows);chunk.borrowed=true;return chunk.rows[index%kChunkRows];}
    const Row& at(std::size_t index) const
    {if(index>=size_)throw std::out_of_range("Dataset row");return (*this)[index];}
    Row& at(std::size_t index)
    {if(index>=size_)throw std::out_of_range("Dataset row");return (*this)[index];}
    const Row& front() const{return (*this)[0];}
    Row& front(){return (*this)[0];}
    const Row& back() const{return (*this)[size_-1];}
    Row& back(){return (*this)[size_-1];}
    void ReplaceRow(std::size_t index,Row row)
    {
        if(index>=size_)throw std::out_of_range("Dataset row");
        Writable(index/kChunkRows).rows[index%kChunkRows]=std::move(row);
    }
    template<class Predicate> std::size_t EraseIf(Predicate predicate)
    {
        DatasetRowStorage next;next.reserve(size_);
        for(const auto& row:std::as_const(*this))if(!predicate(row))next.push_back(row);
        const auto removed=size_-next.size();
        if(removed)swap(next);
        return removed;
    }
    void push_back(Row row)
    {
        if(size_%kChunkRows==0)
        {
            auto chunk=std::make_shared<Chunk>();
            chunk->rows.push_back(std::move(row));
            chunks_.push_back(std::move(chunk));
        }
        else Writable(chunks_.size()-1).rows.push_back(std::move(row));
        ++size_;
    }
    void resize(std::size_t count)
    {
        while(size_<count)push_back(Row{});
        if(count<size_)
        {
            if(count%kChunkRows)Writable(count/kChunkRows).rows.resize(count%kChunkRows);
            chunks_.resize(count/kChunkRows+(count%kChunkRows!=0));size_=count;
        }
    }
    iterator begin(){return {this,0};}
    iterator end(){return {this,size_};}
    const_iterator begin() const{return {this,0};}
    const_iterator end() const{return {this,size_};}
    const_iterator cbegin() const{return begin();}
    const_iterator cend() const{return end();}
    iterator erase(iterator first,iterator last)
    {
        const auto offset=static_cast<std::size_t>(first-begin());
        const auto finish=static_cast<std::size_t>(last-begin());
        if(finish<offset || finish>size_)throw std::out_of_range("Dataset erase");
        if(offset==finish)return {this,offset};
        // Structural deletion keeps a strong exception guarantee. Random edits
        // detach one chunk; compacting row deletion currently rebuilds rows.
        DatasetRowStorage next;next.reserve(size_-(finish-offset));
        const auto& source=std::as_const(*this);
        for(std::size_t i=0;i<size_;++i)if(i<offset || i>=finish)next.push_back(source[i]);
        swap(next);return {this,offset};
    }
    iterator erase(iterator position){return erase(position,position+1);}
    [[nodiscard]] std::span<const Row> ContiguousRows(std::size_t first,std::size_t count) const
    {
        if(first>=size_)return {};
        const auto& chunk=chunks_[first/kChunkRows]->rows;
        return std::span<const Row>(chunk).subspan(first%kChunkRows,
            (std::min)(count,chunk.size()-first%kChunkRows));
    }
    [[nodiscard]] std::size_t SharedChunkCount() const noexcept
    {return std::count_if(chunks_.begin(),chunks_.end(),[](const auto& c){return c.use_count()>1;});}
    [[nodiscard]] std::size_t ChunkCount() const noexcept{return chunks_.size();}
    bool operator==(const DatasetRowStorage& other) const
    {return size_==other.size_ && std::equal(begin(),end(),other.begin());}
    auto operator<=>(const DatasetRowStorage& other) const
    {return std::lexicographical_compare_three_way(begin(),end(),other.begin(),other.end());}
};
}
