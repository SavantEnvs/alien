// Fuzzes alien's Markdown parser (md4c callbacks -> MarkdownDocument), used for the documentation and
// release notes shown in the GUI and returned by the MCP documentation tools.
#include <cstdint>
#include <string>
#include <variant>

#include <Base/MarkdownParser.h>

extern "C" int LLVMFuzzerTestOneInput(uint8_t const* data, size_t size)
{
    std::string text(reinterpret_cast<char const*>(data), size);
    auto document = MarkdownParser::parse(text);
    for (auto const& block : document.blocks) {
        std::visit(
            [](auto const& b) {
                using T = std::decay_t<decltype(b)>;
                if constexpr (std::is_same_v<T, MarkdownHeading>) {
                    (void)MarkdownParser::toAnchor(MarkdownParser::toPlainText(b.spans));
                } else if constexpr (std::is_same_v<T, MarkdownParagraph> || std::is_same_v<T, MarkdownListItem>) {
                    (void)MarkdownParser::toPlainText(b.spans);
                }
            },
            block);
    }
    return 0;
}
