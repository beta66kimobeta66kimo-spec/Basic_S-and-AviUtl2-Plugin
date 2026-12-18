#pragma once
#include "DatasetPipelineWorkspace.h"
#include <span>

namespace DataModel {
// Half-open snapshot coordinates. Caller confirms destination replacement.
DatasetDelimitedExportResult WriteSelectedDelimitedFile(const TypedDataset&,
    const DatasetDelimitedExportOptions&,const std::filesystem::path&,
    size_t first,size_t end,size_t left,size_t right);
// Ordered physical indices from the owner-data view. Empty byte string on failure.
DatasetDelimitedExportResult SerializeClipboardRows(const TypedDataset&,
    std::span<const size_t> rows,std::string& utf8,size_t firstColumn=0,size_t columnCount=SIZE_MAX);
}
