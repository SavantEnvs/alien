// Fuzzes the MCP JSON-RPC message handling of alien-cli --mcp (McpServer::handleMessage): boost::json
// parse, initialize / tools/list / tools/call dispatch, McpJson serialization, and the McpArguments
// getters that every alien MCP tool uses to decode its arguments. The server is constructed once
// (its tool list is read-only state) and start() is never called, so no port is opened.
#include <boost/json.hpp>

#include <Network/McpArguments.h>
#include <Network/McpServer.h>

namespace
{
    McpToolResult argumentsTool(boost::json::object const& arguments)
    {
        McpToolResult result;
        result.text += std::to_string(McpArguments::getInt(arguments, "int", -1000, 1000));
        result.text += std::to_string(McpArguments::getOptionalFloat(arguments, "float").value_or(0.0f));
        result.text += McpArguments::getOptionalString(arguments, "string").value_or("");
        result.text += std::to_string(McpArguments::getOptionalBool(arguments, "bool").value_or(false));
        result.text += std::to_string(McpArguments::getOptionalInts(arguments, "ints", 0).value_or(std::vector<int>{}).size());
        return result;
    }

    McpToolResult objectsTool(boost::json::object const& arguments)
    {
        McpToolResult result;
        auto ids = McpArguments::getIds(arguments, "ids", 1);
        auto points = McpArguments::getPoints(arguments, "points", 1);
        auto objects = McpArguments::getObjects(arguments, "objects", 0);
        result.text = std::to_string(ids.size() + points.size() + objects.size());
        result.text += std::to_string(McpArguments::getOptionalId(arguments, "id").value_or(0));
        return result;
    }

    McpToolResult fileTool(boost::json::object const& arguments)
    {
        auto path = McpArguments::getFilePath(arguments, "path");
        return McpToolResult{.text = path.string(), .images = {{.mimeType = "image/png", .data = "abcd"}}};
    }

    McpServer& server()
    {
        static McpServer instance(
            "alien",
            "1.0",
            "Read the documentation first.",
            {McpTool{
                 .name = "arguments",
                 .group = "test",
                 .description = "Decodes scalar arguments",
                 .inputSchema = {{"type", "object"}},
                 .handler = argumentsTool,
             },
             McpTool{
                 .name = "objects",
                 .group = "test",
                 .description = "Decodes id/point/object arguments",
                 .inputSchema = {{"type", "object"}},
                 .handler = objectsTool,
             },
             McpTool{
                 .name = "file",
                 .description = "Decodes a file path argument",
                 .inputSchema = {{"type", "object"}},
                 .handler = fileTool,
             },
             McpTool{
                 .name = "deferred",
                 .description = "Completes synchronously",
                 .inputSchema = {{"type", "object"}},
                 .deferredHandler =
                     [](boost::json::object const& arguments, McpToolCompletion const& completion) {
                         completion(McpToolResult{.text = McpArguments::getString(arguments, "text")});
                     },
             }});
        return instance;
    }
}

extern "C" int LLVMFuzzerTestOneInput(uint8_t const* data, size_t size)
{
    (void)server().handleMessage(std::string(reinterpret_cast<char const*>(data), size));
    return 0;
}
