// Fuzzes the JSON <-> description decoding (JsonSerializationScope) that the MCP genome and inspection
// tools apply to client-supplied JSON (set genome, patch object / creature / gene / node).
// Byte 0 selects the description type and the patch flag; the rest is the JSON document.
#include <exception>

#include <boost/json.hpp>

#include <Persister/Interface/SerializerService.h>

extern "C" int LLVMFuzzerTestOneInput(uint8_t const* data, size_t size)
{
    if (size < 1) {
        return -1;
    }
    auto selector = data[0];
    bool patch = (selector & 0x80) != 0;
    boost::system::error_code ec;
    auto json = boost::json::parse(std::string_view(reinterpret_cast<char const*>(data + 1), size - 1), ec);
    if (ec) {
        return -1;
    }
    auto& serializer = SerializerService::get();
    try {
        switch (selector % 6) {
        case 0: {
            GenomeDesc d;
            serializer.deserializeFromJson(d, json, patch);
            (void)serializer.serializeToJson(d);
        } break;
        case 1: {
            ObjectDesc d;
            serializer.deserializeFromJson(d, json, patch);
            (void)serializer.serializeToJson(d);
        } break;
        case 2: {
            CreatureDesc d;
            serializer.deserializeFromJson(d, json, patch);
            (void)serializer.serializeToJson(d);
        } break;
        case 3: {
            GeneDesc d;
            serializer.deserializeFromJson(d, json, patch);
            (void)serializer.serializeToJson(d);
        } break;
        case 4: {
            NodeDesc d;
            serializer.deserializeFromJson(d, json, patch);
            (void)serializer.serializeToJson(d);
        } break;
        default: {
            EnergyDesc d;
            serializer.deserializeFromJson(d, json, patch);
            (void)serializer.serializeToJson(d);
        } break;
        }
    } catch (std::exception const&) {
        // Invalid JSON for the description type is reported to the MCP client as an error.
    }
    return 0;
}
