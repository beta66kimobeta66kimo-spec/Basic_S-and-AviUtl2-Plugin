#include "Application/EditorApplicationServices.h"
#include "Application/ProjectSerializer.h"
#include "DataImportModel.h"
#include "DatasetPipelineWorkspace.h"
#include "DatasetStatistics.h"
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace {
void Require(bool condition,const char* message)
{if(!condition)throw std::runtime_error(message);}
}
int main(int argc,char** argv)
{
    try {
        Require(argc==2,"Fixture directory required");
        Application::DatasetRegistry registry;
        const char* files[]={"slowscript.csv","nurse.csv","selfpay.csv"};
        const std::size_t counts[]={204,66,3267};
        // Independent 60-digit Decimal two-pass oracle; reproduce with
        // benchmarks/phase_g/public_numeric_reference.py.
        const std::size_t validCounts[]={199,66,3267};
        const double sums[]={6550.0,11223.0,154147303.0};
        const double means[]={32.91457286432160804,170.04545454545454545,47183.1352923171105};
        const double variances[]={172.2704431247144815,306612.8748251748252,1271494148.843294794};
        for(std::size_t index=0;index<3;++index) {
            std::ifstream input(std::filesystem::path(argv[1])/files[index],std::ios::binary);
            Require(bool(input),"Public fixture unavailable");
            const std::string bytes((std::istreambuf_iterator<char>(input)),{});
            const auto parsed=DataImport::ParseDelimitedText(bytes);
            Require(parsed.Succeeded(),"Public UTF-8 parsing failed");
            DataImport::TypedImportOptions options;
            options.headerMode=DataImport::HeaderMode::FirstRowHeader;
            // These Phase F extracts contain original numeric lexemes and status
            // sidecars. Retain them verbatim rather than silently guessing types.
            options.columnTypes.assign(parsed.table.columnCount,DataImport::ImportColumnType::Textual);
            const auto imported=DataImport::BuildTypedDataset(parsed.table,options);
            Require(imported.Succeeded(),"Public typed import failed");
            Require(imported.dataset.rows.size()==counts[index],"Public row count changed");
            auto numericOptions=options;
            const std::size_t numericColumn=index==2?3:2;
            numericOptions.columnTypes[numericColumn]=DataImport::ImportColumnType::Numeric;
            const auto numeric=DataImport::BuildTypedDataset(parsed.table,numericOptions);
            Require(numeric.Succeeded(),"Public explicit numeric import failed");
            const auto statistics=DataModel::ComputeDescriptiveStatistics(numeric.dataset,
                numeric.dataset.columns[numericColumn].id);
            const auto near=[](double actual,double expected)
                {return std::abs(actual-expected)<=2e-12*(std::max)(1.0,std::abs(expected));};
            Require(statistics.IsReady() && statistics.validCount==validCounts[index] &&
                statistics.missingCount==counts[index]-validCounts[index] &&
                statistics.invalidCount==0 && statistics.nonFiniteCount==0 &&
                near(statistics.sum,sums[index]) && near(statistics.mean,means[index]) &&
                statistics.sampleVariance && near(*statistics.sampleVariance,variances[index]),
                "Public statistics differ from Decimal oracle");
            if(index==0)Require(!DataModel::ComputeDescriptiveStatistics(numeric.dataset,
                numeric.dataset.columns[numericColumn].id,{},DataModel::MissingValuePolicy::Fail).IsReady(),
                "Public missing policy must fail closed");
            if(index>0) {
                auto integerOptions=options;integerOptions.columnTypes[numericColumn]=DataImport::ImportColumnType::Int64;
                const auto integer=DataImport::BuildTypedDataset(parsed.table,integerOptions);
                Require(integer.Succeeded(),"Public Int64 import failed");
                const auto integerStats=DataModel::ComputeDescriptiveStatistics(integer.dataset,integer.dataset.columns[numericColumn].id);
                Require(integerStats.IsReady() && near(integerStats.mean,means[index]) &&
                    integerStats.sampleVariance && near(*integerStats.sampleVariance,variances[index]),
                    "Public exact-range Int64 statistics differ from Decimal oracle");
                for(std::size_t row=0;row<counts[index];++row)
                    Require(integer.dataset.rows[row].cells[numericColumn].IntegerValue()==
                        std::stoll(parsed.table.rows[row+1][numericColumn]),"Public exact integer changed");
            }
            DataModel::DatasetDelimitedExportOptions numericExport;numericExport.missingToken="NA";
            std::string numericBytes;
            Require(DataModel::SerializeDatasetDelimited(numeric.dataset,numericExport,numericBytes).IsSuccess(),"Numeric export failed");
            const auto numericReimport=DataImport::BuildTypedDataset(DataImport::ParseDelimitedText(numericBytes).table,numericOptions);
            Require(numericReimport.Succeeded() && numericReimport.dataset==numeric.dataset,"Numeric CSV full value round trip failed");
            Application::DatasetRegistry numericRegistry;
            const Application::DatasetId numericId{"public.numeric"};
            Require(numericRegistry.Create({numericId,L"Numeric public data",1,numeric.dataset,{}}).Succeeded(),"Numeric Registry failed");
            Application::EditorStateSession numericSession;
            Require(numericSession.CommitDatasetRegistry(numericRegistry,{}).Applied(),"Numeric commit failed");
            Application::WorkflowDocumentController numericWorkflow{Workflow::WorkflowId{"public.numeric.workflow"}};
            std::vector<std::byte> numericProject;
            Require(Application::ProjectSerializer::Encode(Application::CaptureBasicSDocument(numericSession,numericWorkflow),numericProject).IsSuccess(),"Numeric save failed");
            Application::BasicSDocumentSnapshot numericRestored;
            Require(Application::ProjectSerializer::Decode(numericProject,numericRestored).IsSuccess() &&
                numericRestored.datasets.Resolve(numericId)->dataset==numeric.dataset,"Numeric project round trip failed");
            std::cout<<files[index]<<": numeric/Int64 policies, missing counts and Decimal statistics oracle verified\n";
            for(const auto format:{DataModel::DatasetDelimitedFormat::Csv,DataModel::DatasetDelimitedFormat::Tsv}) {
                DataModel::DatasetDelimitedExportOptions exportOptions;
                exportOptions.format=format;exportOptions.missingToken="NA";
                std::string exported;
                Require(DataModel::SerializeDatasetDelimited(imported.dataset,exportOptions,exported).IsSuccess(),"Public export failed");
                const auto reparsed=DataImport::ParseDelimitedText(exported);
                Require(reparsed.Succeeded(),"Export parse failed");
                const auto restored=DataImport::BuildTypedDataset(reparsed.table,options);
                Require(restored.Succeeded() && restored.dataset==imported.dataset,"Public typed CSV/TSV round trip changed values");
            }
            Require(registry.Create({Application::DatasetId{files[index]},L"Public fixture",1,imported.dataset,{}}).Succeeded(),"Registry creation failed");
            std::cout<<files[index]<<": "<<counts[index]<<" rows; CSV/TSV complete value equality\n";
        }
        Application::EditorStateSession session;
        Require(session.CommitDatasetRegistry(registry,{}).Applied(),"Chart-free commit failed");
        Require(session.Undo() && session.Datasets().Size()==0,"Public Undo failed");
        Require(session.Redo(),"Public Redo failed");
        Application::WorkflowDocumentController workflow{Workflow::WorkflowId{"public.phase.g"}};
        std::vector<std::byte> encoded;
        Require(Application::ProjectSerializer::Encode(Application::CaptureBasicSDocument(session,workflow),encoded).IsSuccess(),"Public project save failed");
        Application::BasicSDocumentSnapshot decoded;
        Require(Application::ProjectSerializer::Decode(encoded,decoded).IsSuccess(),"Public project reopen failed");
        Require(!decoded.singleChartDataset && !decoded.datasetBindings.mainChart && decoded.datasets.Size()==3,"Chart-free authority changed");
        for(const auto* file:files) {
            const Application::DatasetId id{file};
            Require(decoded.datasets.Resolve(id) && decoded.datasets.Resolve(id)->dataset==registry.Resolve(id)->dataset,"Public project complete value comparison failed");
        }
        std::cout<<"Three datasets: chart-free history and project round trip verified\n";
    } catch(const std::exception& error) {std::cerr<<error.what()<<'\n';return 1;}
}
