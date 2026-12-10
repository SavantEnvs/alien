// Fuzzes the decoding of alien-server JSON responses (simulation/genome resource list, user list),
// as NetworkService does: property_tree read_json, then NetworkResourceParserService.
#include <exception>
#include <sstream>

#include <boost/property_tree/json_parser.hpp>

#include <Network/NetworkResourceParserService.h>
#include <Network/NetworkResourceRawTO.h>

extern "C" int LLVMFuzzerTestOneInput(uint8_t const* data, size_t size)
{
    std::stringstream stream(std::string(reinterpret_cast<char const*>(data), size));
    boost::property_tree::ptree tree;
    try {
        boost::property_tree::read_json(stream, tree);
    } catch (std::exception const&) {
        return -1;
    }
    // NetworkService wraps both decoders in try/catch and reports a failed request.
    try {
        (void)NetworkResourceParserService::get().decodeRemoteSimulationData(tree);
    } catch (std::exception const&) {
    }
    try {
        (void)NetworkResourceParserService::get().decodeUserData(tree);
    } catch (std::exception const&) {
    }
    return 0;
}
