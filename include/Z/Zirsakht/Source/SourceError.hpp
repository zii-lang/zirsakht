#pragma once

#include <optional>
#include <string>
#include <system_error>

namespace Z::Zirsakht::Source {
    enum class SourceErrorCode {
        /// The file does not exist.
        NotFound,
        PermissionDenied,
        /// The path names something that is not a regular file.
        InvalidSource,
        /// The file exists but could not be read.
        LoadingFailed,
        /// No source has this id.
        InvalidSourceId,
    };

    struct SourceError {
        SourceErrorCode code;
        std::string     message;
        /// The operating system's error, when there is one.
        std::optional<std::error_code> system_error = std::nullopt;
    };
} // namespace Z::Zirsakht::Source
