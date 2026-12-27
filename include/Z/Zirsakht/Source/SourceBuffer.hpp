#pragma once

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace Z::Zirsakht::Source {
    /// A place in a source, for people to read. Both fields start at 1.
    struct SourcePosition {
        std::size_t line;
        /// Counted in bytes, not characters.
        std::size_t column;

        bool operator==(const SourcePosition &) const = default;
    };

    /**
     * @brief The contents of one source.
     *
     * The contents never change, so views into the text stay valid for as long
     * as the buffer is alive, and several threads can read it without a lock.
     *
     * `\n`, `\r\n` and a `\r` alone each end a line, as in Zaban's lexer. The
     * characters of a line ending belong to the line they end. After a line
     * ending at the end of the text comes one last, empty line.
     */
    class SourceBuffer {
      private:
        std::string m_text;
        /// Offset of the first byte of every line. Never empty.
        std::vector<std::size_t> m_line_starts;

        explicit SourceBuffer(std::string text);

      public:
        [[nodiscard]]
        static std::shared_ptr<const SourceBuffer>
        from_string(std::string text);

        SourceBuffer(const SourceBuffer &)            = delete;
        SourceBuffer &operator=(const SourceBuffer &) = delete;

        [[nodiscard]]
        std::string_view text() const noexcept;

        [[nodiscard]]
        std::size_t line_count() const noexcept;

        /**
         * @brief Converts a byte offset to a line and a column.
         *
         * The offset at the end of the text is valid.
         *
         * @return Empty when the offset is greater than the size of the text.
         */
        [[nodiscard]]
        std::optional<SourcePosition>
        position(std::size_t offset) const noexcept;

        /**
         * @brief The text of a line, without its line ending.
         *
         * @param line Line number, starting at 1.
         * @return Empty when there is no such line.
         */
        [[nodiscard]]
        std::optional<std::string_view>
        line_text(std::size_t line) const noexcept;
    };
} // namespace Z::Zirsakht::Source
