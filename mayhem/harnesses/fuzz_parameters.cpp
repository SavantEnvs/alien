// Fuzzes the simulation-parameters JSON file (.parameters): boost property_tree read_json, then
// SettingsParserService::decodeSimulationParameters over the SimulationParameters specification.
#include <cstring>

#include <Persister/Interface/SerializerService.h>

#include "fuzz_common.h"

extern "C" int LLVMFuzzerTestOneInput(uint8_t const* data, size_t size)
{
    TempInputFile file(data, size, ".parameters");
    SimulationParameters parameters;
    SerializerService::get().deserializeSimulationParametersFromFile(parameters, file.path);
    return 0;
}
