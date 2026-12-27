#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>

namespace Z::Zirsakht::Source {
    enum class SourceOrigin {
        FileSystem,
        Memory,
    };

    struct SourceMetadata {
        /// The name to show to users. For a file, the path it was loaded by.
        std::string name;
        /// The canonical path of a file. Empty for a source in memory.
        std::optional<std::filesystem::path> path;
        SourceOrigin                         origin;
        /// Size of the contents in bytes.
        std::uint64_t size;
        /// When the file was last written, as seen when it was loaded.
        std::optional<std::filesystem::file_time_type> last_modified;
    };
} // namespace Z::Zirsakht::Source
