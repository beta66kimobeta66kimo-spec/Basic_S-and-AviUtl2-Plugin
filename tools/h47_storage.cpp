// Standalone ABI probe. This is object payload, not heap or process usage.
#include "TypedDataset.h"
#include <cstdio>
int main() {
    using namespace DataModel;
    const size_t n = 100000, p = 32;
    std::printf("rows,columns,cell_bytes,row_bytes,row_and_cell_payload,ordered_triples_payload\n"
                "%zu,%zu,%zu,%zu,%zu,%zu\n",
                n,p,sizeof(DatasetCell),sizeof(DatasetRow),
                n*(sizeof(DatasetRow)+p*sizeof(DatasetCell)),n*p*3*sizeof(double));
}
