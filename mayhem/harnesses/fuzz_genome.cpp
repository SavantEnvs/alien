// Fuzzes the .genome file format: zstd + cereal load of a ContentDesc (objects, creatures, genomes,
// genes, nodes), then unwrapGenome; and the same bytes as a content file (deserializeContentFromFile).
#include <cstring>

#include <Persister/Interface/SerializerService.h>

#include "fuzz_common.h"

extern "C" int LLVMFuzzerTestOneInput(uint8_t const* data, size_t size)
{
    std::string input(reinterpret_cast<char const*>(data), size);

    GenomeDesc genome;
    SerializerService::get().deserializeGenomeFromString(genome, input);

    TempInputFile file(data, size, ".genome");
    ContentDesc content;
    SerializerService::get().deserializeContentFromFile(content, file.path);
    return 0;
}
