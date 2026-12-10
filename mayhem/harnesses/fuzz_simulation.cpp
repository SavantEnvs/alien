// Fuzzes the .sim simulation file format: zstd stream + cereal portable binary (version string,
// attribute maps, deferred reads, statistics history, simulation parameters, content), then the
// parameter validation alien runs after every load. Reaches the code changed by upstream
// 3769b43177 ("Reject truncated files instead of aborting on failed deferred reads").
#include <cstring>

#include <Persister/Interface/SerializerService.h>

#include "fuzz_common.h"

extern "C" int LLVMFuzzerTestOneInput(uint8_t const* data, size_t size)
{
    std::string input(reinterpret_cast<char const*>(data), size);

    // In-memory load (what the MCP/network paths use)
    SimulationDesc desc;
    SerializerService::get().deserializeSimulationFromString(desc, input);

    // File loads (what "open simulation" / the local library browser use)
    TempInputFile file(data, size, ".sim");
    SimulationFileInfo info;
    SerializerService::get().deserializeSimulationInfoFromFile(info, file.path);
    SimulationDesc fileDesc;
    SerializerService::get().deserializeSimulationFromFiles(fileDesc, file.path);
    return 0;
}
