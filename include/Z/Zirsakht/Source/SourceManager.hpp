#pragma once

#include <Z/Zirsakht/Source/SourceBuffer.hpp>
#include <Z/Zirsakht/Source/SourceError.hpp>
#include <Z/Zirsakht/Source/SourceId.hpp>
#include <Z/Zirsakht/Source/SourceMetadata.hpp>

#include <expected>
#include <filesystem>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace Z::Zirsakht::Source {
    /**
     * @brief Loads sources and gives each one an id.
     *
     * Sources are kept until the manager is destroyed. A buffer it returned
     * can outlive it.
     *
     * Adding a source while another thread uses the manager is not safe. The
     * buffers themselves can be read from any thread.
     */
    class SourceManager {
      private:
        struct Entry {
            SourceMetadata                      metadata;
            std::shared_ptr<const SourceBuffer> buffer;
        };

        /// The source with id n is at index n - 1.
        std::vector<Entry> m_entries;
        /// Loaded files by canonical path.
        std::map<std::filesystem::path, SourceId> m_files;

        SourceId     add(SourceMetadata metadata, std::string text);
        const Entry *find(SourceId id) const noexcept;

      public:
        SourceManager() = default;

        SourceManager(const SourceManager &)            = delete;
        SourceManager &operator=(const SourceManager &) = delete;

        /**
         * @brief Loads a file.
         *
         * A file that is already loaded keeps its id and its contents, even
         * when it is named by another path or has changed on disk since.
         */
        [[nodiscard]]
        std::expected<SourceId, SourceError>
        load_file(const std::filesystem::path &path);

        /**
         * @brief Adds a source whose text is already in memory.
         *
         * Used for tests, unsaved editor buffers and generated code. Every
         * call creates a new source, also when the name was used before.
         *
         * @param name The name to show to users.
         */
        [[nodiscard]]
        SourceId add_memory(std::string name, std::string text);

        [[nodiscard]]
        std::expected<std::shared_ptr<const SourceBuffer>, SourceError>
        get_contents(SourceId id) const;

        /// Empty when no source has this id.
        [[nodiscard]]
        std::optional<SourceMetadata> get_metadata(SourceId id) const;
    };
} // namespace Z::Zirsakht::Source
