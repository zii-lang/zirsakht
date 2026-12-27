#include <Z/Zirsakht/Source/SourceBuffer.hpp>

#include <algorithm>
#include <utility>

namespace Z::Zirsakht::Source {
    SourceBuffer::SourceBuffer(std::string text) : m_text(std::move(text)) {
        m_line_starts.push_back(0);

        for (std::size_t i = 0; i < m_text.size(); ++i) {
            const bool is_crlf = m_text[i] == '\r' && i + 1 < m_text.size() &&
                                 m_text[i + 1] == '\n';
            // The `\n` of the pair ends the line.
            if (is_crlf)
                continue;

            if (m_text[i] == '\n' || m_text[i] == '\r')
                m_line_starts.push_back(i + 1);
        }
    }

    std::shared_ptr<const SourceBuffer>
    SourceBuffer::from_string(std::string text) {
        // The constructor is private, so make_shared cannot call it.
        return std::shared_ptr<const SourceBuffer>(
            new SourceBuffer(std::move(text)));
    }

    std::string_view SourceBuffer::text() const noexcept {
        return m_text;
    }

    std::size_t SourceBuffer::line_count() const noexcept {
        return m_line_starts.size();
    }

    std::optional<SourcePosition>
    SourceBuffer::position(std::size_t offset) const noexcept {
        if (offset > m_text.size())
            return std::nullopt;

        // The first line that starts after the offset. The first line starts
        // at 0, so there is always one before it.
        const auto next = std::ranges::upper_bound(m_line_starts, offset);
        const auto line =
            static_cast<std::size_t>(next - m_line_starts.begin());

        return SourcePosition{line, offset - m_line_starts[line - 1] + 1};
    }

    std::optional<std::string_view>
    SourceBuffer::line_text(std::size_t line) const noexcept {
        if (line == 0 || line > m_line_starts.size())
            return std::nullopt;

        const auto begin = m_line_starts[line - 1];
        // The last line has no line ending.
        if (line == m_line_starts.size())
            return text().substr(begin);

        auto end = m_line_starts[line] - 1;
        if (m_text[end] == '\n' && end > begin && m_text[end - 1] == '\r')
            --end;

        return text().substr(begin, end - begin);
    }
} // namespace Z::Zirsakht::Source
