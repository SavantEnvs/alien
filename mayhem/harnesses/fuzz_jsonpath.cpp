// Fuzzes the JSON path / condition mini-language of the MCP genome mass-edit tool
// (source/McpTools/Impl/JsonPath.cpp). Input: path text, a newline, then a JSON document.
#include <exception>
#include <string>

#include <boost/json.hpp>

#include <McpTools/Impl/JsonPath.h>
#include <Persister/Interface/SerializerService.h>

extern "C" int LLVMFuzzerTestOneInput(uint8_t const* data, size_t size)
{
    std::string input(reinterpret_cast<char const*>(data), size);
    auto newline = input.find('\n');
    std::string pathText = input.substr(0, newline);
    std::string jsonText = newline == std::string::npos ? std::string() : input.substr(newline + 1);

    JsonPath path;
    try {
        path = JsonPath(pathText);
    } catch (std::exception const&) {
        return 0;  // the tool rejects an invalid path with an error message
    }
    static auto const genomeFormat = SerializerService::get().getJsonFormatOfGenome();
    try {
        (void)path.resolveFormat(genomeFormat);
    } catch (std::exception const&) {
    }

    boost::system::error_code ec;
    auto json = boost::json::parse(jsonText, ec);
    if (ec) {
        return 0;
    }
    try {
        (void)path.find(json);
        boost::json::value const& constJson = json;
        (void)path.find(constJson);
        for (auto op : {JsonConditionOperator::Equal,
                        JsonConditionOperator::NotEqual,
                        JsonConditionOperator::Less,
                        JsonConditionOperator::GreaterEqual,
                        JsonConditionOperator::In,
                        JsonConditionOperator::Exists}) {
            JsonCondition condition{.path = path, .op = op, .value = json};
            (void)condition.isFulfilled(json);
        }
    } catch (std::exception const&) {
    }
    return 0;
}
