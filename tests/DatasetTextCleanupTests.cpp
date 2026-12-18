#include "Application/DatasetTextCleanup.h"
#include "Application/DatasetRegistry.h"
#include <iostream>
#include "DatasetClipboard.h"
#include <chrono>
#include <stdexcept>
void Require(bool condition){if(!condition)throw std::runtime_error("Text cleanup contract failed");}
int main(int argc,char** argv)
{
    using namespace Application;
    using namespace DataModel;
    GridSelection cells;
    Require(cells.select({0,0,100000,12}));
    Require(cells.select({10,2,20,6},true)&&cells.count()==1199960);
    Require(!cells.contains(12,2)&&cells.contains(12,6));
    Require(cells.select({10,2,20,6},true)&&cells.count()==1200000);
    Require(cells.select({0,0,100000,12},true)&&cells.empty());
    for(int n:{1000,10000,100000}){
        if(argc!=2&&n>1000)break;
        TypedDataset grid;
        for(int c=0;c<12;++c){
            auto name="v"+std::to_string(c);
            grid.columns.push_back({name,name,DatasetColumnRole::Value,DatasetValueType::Int64});
        }
        // Reverse order and noncontiguous IDs represent a materialized sorted subset.
        for(int i=0;i<n;++i)
            grid.rows.push_back({uint64_t(2*(n-i)),std::vector<DatasetCell>(12,DatasetCell::Integer(9007199254740993LL+i))});
        const auto& before=std::as_const(grid);
        auto start=std::chrono::steady_clock::now();
        Require(cells.select({1,1,n-1,4})&&cells.select({200,8,302,12},true));
        Require(cells.parts().size()==2&&cells.count()==uint64_t(3*(n-2)+408));
        auto selected=std::chrono::steady_clock::now();
        auto clear=TrimDatasetText(before,{}, {},256u<<20,nullptr,&cells,SelectionEdit::Clear);
        auto finished=std::chrono::steady_clock::now();
        Require(clear.modifiedCells==cells.count());
        const auto& after=std::as_const(clear.dataset);
        for(int i=0;i<n;++i){
            Require(after.rows[i].stableId==before.rows[i].stableId);
            for(int c=0;c<12;++c){
                const bool targeted=(i>0&&i<n-1&&c>=1&&c<4)||(i>=200&&i<302&&c>=8);
                Require(before.rows[i].cells[c].IntegerValue()==9007199254740993LL+i);
                Require(after.rows[i].cells[c]==(targeted?DatasetCell::Missing():before.rows[i].cells[c]));
            }
        }
        bool stopNow=false;
        auto partial=TrimDatasetText(before,[&]{return stopNow;},[&](auto i,auto){stopNow=i>255;},
            256u<<20,nullptr,&cells,SelectionEdit::Clear);
        Require(partial.cancelled&&partial.dataset.rows.empty());
        Require(cells.select({255,1,258,4}));
        const auto fill=TrimDatasetText(before,{}, {},256u<<20,nullptr,&cells,SelectionEdit::FillFromTopLeft);
        Require(fill.modifiedCells==6&&fill.dataset.rows[257].cells[3]==before.rows[255].cells[1]);
        std::string tsv;
        const std::vector<size_t> indices{0,1};
        Require(SerializeClipboardRows(before,indices,tsv,2,2).IsSuccess());
        Require(tsv=="9007199254740993\t9007199254740993\r\n9007199254740994\t9007199254740994\r\n");
        Require(!SerializeClipboardRows(before,indices,tsv,11,2).IsSuccess()&&tsv.empty());
        Require(cells.select({0,0,n+1,2}));
        Require(!TrimDatasetText(before,{}, {},256u<<20,nullptr,&cells,SelectionEdit::Clear).diagnostic.empty());
        std::cout<<n<<","<<sizeof(GridRect)*2<<","<<std::chrono::duration<double,std::micro>(selected-start).count()
            <<","<<std::chrono::duration<double,std::milli>(finished-selected).count()<<"\n";
    }
    using namespace DataModel;
    TypedDataset source;
    source.columns={{"text","Text",DatasetColumnRole::Value,DatasetValueType::Textual},
        {"id","ID",DatasetColumnRole::Value,DatasetValueType::Int64}};
    for(std::uint64_t row=1;row<=600;++row)
        source.rows.push_back({row,{DatasetCell::Text("clean"),DatasetCell::Integer(9007199254740993LL)}});
    source.rows[255].cells[0]=DatasetCell::Text(" \tcontent\r\n");
    source.rows[256].cells[0]=DatasetCell::Text(" \xE4\xB8\xAD\xE6\x96\x87 ");
    source.rows[2].cells[0]=DatasetCell::Missing();
    source.rows[3].cells[0]=DatasetCell::Invalid(" raw invalid ");
    Application::DatasetRegistry registry;
    const Application::DatasetId id{"cleanup"};
    Require(registry.Create({id,L"Cleanup",1,source,{}}).Succeeded());
    const auto snapshot=*registry.Capture(id);
    std::vector<std::size_t> rows{256};
    auto subset=Application::TrimDatasetText(snapshot.Dataset(),{}, {},1024*1024,&rows);
    const auto& picked=std::as_const(subset.dataset);
    Require(subset.modifiedCells==1 && picked.rows[255]==source.rows[255] &&
        picked.rows[256].cells[0].textValue=="\xE4\xB8\xAD\xE6\x96\x87");
    Require(&picked.rows[255]==&snapshot.Dataset().rows[255]);
    for(auto bad:std::vector<std::vector<std::size_t>>{{},{256,255},{255,255},{600}})
        Require(!Application::TrimDatasetText(snapshot.Dataset(),{}, {},1024*1024,&bad).diagnostic.empty());
    rows={255,256};
    bool halt=false;
    auto aborted=Application::TrimDatasetText(snapshot.Dataset(),[&]{return halt;},
        [&](auto,auto){halt=true;},1024*1024,&rows);
    Require(aborted.cancelled && aborted.dataset.rows.empty());
    {
        using namespace Application;
        GridSelection group;
        Require(group.select({0,1,5,2})&&group.select({3,1,8,2},true)&&group.count()==6);
        auto change=[&](const TypedDataset& data,SelectionEdit op,std::string_view value=""){
            return TrimDatasetText(data,{}, {},1u<<20,nullptr,&group,op,"9007199254740993",value);
        };
        auto replaced=change(snapshot.Dataset(),SelectionEdit::ReplaceExact,"-9007199254740993");
        Require(replaced.modifiedCells==6 && replaced.dataset.rows[3]==source.rows[3]);
        auto magnitude=change(replaced.dataset,SelectionEdit::Absolute);
        Require(magnitude.modifiedCells==6 && magnitude.dataset==source);
        auto min=change(source,SelectionEdit::ReplaceExact,"-9223372036854775808");
        auto overflow=change(min.dataset,SelectionEdit::Absolute);
        Require(!overflow.diagnostic.empty()&&overflow.dataset.rows.empty());
        Require(!change(source,SelectionEdit::ReplaceExact,"0.1").diagnostic.empty());
        Require(group.select({0,0,5,1},true));
        Require(!change(source,SelectionEdit::Absolute).diagnostic.empty());
        Require(!change(source,SelectionEdit::ReplaceExact,"1").diagnostic.empty());
        Require(group.select({0,0,8,1}));
        auto text=TrimDatasetText(source,{}, {},1u<<20,nullptr,&group,SelectionEdit::ReplaceExact,"clean","\xE4\xB8\xAD\xE6\x96\x87");
        Require(text.modifiedCells==6 && text.dataset.rows[3]==source.rows[3] &&
            text.dataset.rows[2]==source.rows[2] && text.dataset.rows[8]==source.rows[8]);
    }
    auto cleaned=Application::TrimDatasetText(snapshot.Dataset());
    Require(cleaned.diagnostic.empty() && !cleaned.cancelled && cleaned.modifiedCells==2);
    Require(cleaned.dataset.rows[255].cells[0].textValue=="content");
    Require(cleaned.dataset.rows[256].cells[0].textValue=="\xE4\xB8\xAD\xE6\x96\x87");
    const auto& output=std::as_const(cleaned.dataset);
    Require(&output.rows[599]==&snapshot.Dataset().rows[599]);
    Require(output.rows[2].cells[0].status==DatasetCellStatus::Missing &&
        output.rows[3].cells[0]==snapshot.Dataset().rows[3].cells[0] &&
        output.rows[255].cells[1].IntegerValue()==9007199254740993LL);
    Require(snapshot.Dataset()==source);
    Require(registry.Replace(snapshot,cleaned.dataset).Succeeded());
    Require(registry.Replace(snapshot,cleaned.dataset).status==Application::DatasetRegistryStatus::RevisionConflict);
    bool stop=false;
    const auto cancelled=Application::TrimDatasetText(source,[&]{return stop;},
        [&](std::size_t,std::size_t){stop=true;});
    Require(cancelled.cancelled && cancelled.dataset.rows.empty());
    const auto denied=Application::TrimDatasetText(source,{}, {},1);
    Require(!denied.diagnostic.empty() && denied.dataset.rows.empty());
    std::cout<<"Text cleanup: COW, UTF-8, states, exact integers, budget, cancellation and stale publication passed\n";
}
