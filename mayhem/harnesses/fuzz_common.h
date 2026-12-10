// Shared helpers for the alien fuzz harnesses.
#pragma once

#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <string>
#include <unistd.h>

// Writes the input to a fresh file in $TMPDIR (fallback /tmp) for the file-path entry points.
// The file is removed by the TempInputFile destructor, so nothing is kept across inputs.
struct TempInputFile
{
    std::filesystem::path path;

    TempInputFile(uint8_t const* data, size_t size, char const* suffix)
    {
        char const* tmp = getenv("TMPDIR");
        std::string tmpl = std::string(tmp && *tmp ? tmp : "/tmp") + "/alien-fuzz-XXXXXX" + suffix;
        int fd = mkstemps(tmpl.data(), static_cast<int>(strlen(suffix)));
        if (fd < 0) {
            abort();
        }
        size_t written = 0;
        while (written < size) {
            auto n = write(fd, data + written, size - written);
            if (n <= 0) {
                abort();
            }
            written += static_cast<size_t>(n);
        }
        close(fd);
        path = tmpl;
    }
    ~TempInputFile()
    {
        std::error_code ec;
        std::filesystem::remove(path, ec);
    }
};
