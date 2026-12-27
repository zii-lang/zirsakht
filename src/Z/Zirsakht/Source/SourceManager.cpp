#include <Z/Zirsakht/Source/SourceManager.hpp>

#include <cerrno>
#include <fstream>
#include <ios>
#include <utility>

namespace Z::Zirsakht::Source {
    static SourceError system_failure(const std::filesystem::path &path,
                                      std::error_code              error) {
        auto code = SourceErrorCode::LoadingFailed;
        if (error == std::errc::no_such_file_or_directory ||
            error == std::errc::not_a_directory) {
            code = SourceErrorCode::NotFound;
        } else if (error == std::errc::permission_denied) {
            code = SourceErrorCode::PermissionDenied;
        }

        return {code,
                "Cannot load '" + path.string() + "': " + error.message() + ".",
                error};
    }

    static std::expected<std::string, SourceError>
    read_file(const std::filesystem::path &path) {
        std::error_code error;
        const auto      size = std::filesystem::file_size(path, error);
        if (error)
            return std::unexpected(system_failure(path, error));

        errno = 0;
        std::ifstream file(path, std::ios::binary);
        if (!file) {
            const int open_error = errno != 0 ? errno : EIO;
            return std::unexpected(system_failure(
                path, std::error_code(open_error, std::generic_category())));
        }

        std::string text(static_cast<std::size_t>(size), '\0');
        file.read(text.data(), static_cast<std::streamsize>(text.size()));
        // A file that shrank since its size was read gives less text, and one
        // that grew has more left. Either way the text may be half written.
        const bool is_complete =
            static_cast<std::size_t>(file.gcount()) == text.size() &&
            file.peek() == std::ifstream::traits_type::eof() && !file.bad();
        if (!is_complete) {
            return std::unexpected(
                SourceError{SourceErrorCode::LoadingFailed,
                            "Cannot load '" + path.string() +
                                "': it could not be read completely."});
        }

        return text;
    }

    SourceId SourceManager::add(SourceMetadata metadata, std::string text) {
        metadata.size = text.size();
        m_entries.push_back(
            {std::move(metadata), SourceBuffer::from_string(std::move(text))});
        return SourceId(static_cast<SourceId::ValueType>(m_entries.size()));
    }

    const SourceManager::Entry *
    SourceManager::find(SourceId id) const noexcept {
        if (!id.valid() || id.value() > m_entries.size())
            return nullptr;
        return &m_entries[id.value() - 1];
    }

    std::expected<SourceId, SourceError>
    SourceManager::load_file(const std::filesystem::path &path) {
        std::error_code error;
        auto            canonical = std::filesystem::canonical(path, error);
        if (error)
            return std::unexpected(system_failure(path, error));

        if (const auto it = m_files.find(canonical); it != m_files.end())
            return it->second;

        const bool is_regular =
            std::filesystem::is_regular_file(canonical, error);
        if (error)
            return std::unexpected(system_failure(path, error));
        if (!is_regular) {
            return std::unexpected(SourceError{SourceErrorCode::InvalidSource,
                                               "Cannot load '" + path.string() +
                                                   "': it is not a file."});
        }

        SourceMetadata metadata{.name          = path.string(),
                                .path          = canonical,
                                .origin        = SourceOrigin::FileSystem,
                                .size          = 0,
                                .last_modified = std::nullopt};
        // Taken before reading, so that a later write is seen as a change.
        const auto modified =
            std::filesystem::last_write_time(canonical, error);
        if (!error)
            metadata.last_modified = modified;

        auto text = read_file(canonical);
        if (!text)
            return std::unexpected(std::move(text.error()));

        const auto id = add(std::move(metadata), std::move(*text));
        m_files.emplace(std::move(canonical), id);
        return id;
    }

    SourceId SourceManager::add_memory(std::string name, std::string text) {
        return add({.name          = std::move(name),
                    .path          = std::nullopt,
                    .origin        = SourceOrigin::Memory,
                    .size          = 0,
                    .last_modified = std::nullopt},
                   std::move(text));
    }

    std::expected<std::shared_ptr<const SourceBuffer>, SourceError>
    SourceManager::get_contents(SourceId id) const {
        const auto *entry = find(id);
        if (entry == nullptr) {
            return std::unexpected(SourceError{
                SourceErrorCode::InvalidSourceId,
                "No source has the id " + std::to_string(id.value()) + "."});
        }
        return entry->buffer;
    }

    std::optional<SourceMetadata>
    SourceManager::get_metadata(SourceId id) const {
        const auto *entry = find(id);
        if (entry == nullptr)
            return std::nullopt;
        return entry->metadata;
    }
} // namespace Z::Zirsakht::Source
