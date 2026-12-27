#include <Z/Zirsakht/Source/SourceBuffer.hpp>

#include <gtest/gtest.h>

#include <string>

namespace Z::Zirsakht::Source {
    static void expect_position(const SourceBuffer &buffer, std::size_t offset,
                                std::size_t line, std::size_t column) {
        const auto position = buffer.position(offset);
        ASSERT_TRUE(position.has_value()) << "offset " << offset;
        EXPECT_EQ(position->line, line) << "offset " << offset;
        EXPECT_EQ(position->column, column) << "offset " << offset;
    }

    TEST(SourceBuffer, KeepsTheTextUnchanged) {
        const std::string text("a\r\nb\0c\n", 7);

        EXPECT_EQ(SourceBuffer::from_string(text)->text(), text);
    }

    TEST(SourceBuffer, EmptyTextHasOneLine) {
        const auto buffer = SourceBuffer::from_string("");

        EXPECT_EQ(buffer->line_count(), 1);
        EXPECT_EQ(buffer->line_text(1), "");
        expect_position(*buffer, 0, 1, 1);
        EXPECT_FALSE(buffer->position(1).has_value());
    }

    TEST(SourceBuffer, PositionsOnEveryLine) {
        const auto buffer = SourceBuffer::from_string("ab\n\ncd");

        expect_position(*buffer, 0, 1, 1);
        expect_position(*buffer, 1, 1, 2);
        expect_position(*buffer, 2, 1, 3); // the first '\n'
        expect_position(*buffer, 3, 2, 1); // the empty line
        expect_position(*buffer, 4, 3, 1);
        expect_position(*buffer, 5, 3, 2);
        expect_position(*buffer, 6, 3, 3); // the end of the text
        EXPECT_FALSE(buffer->position(7).has_value());
    }

    TEST(SourceBuffer, EveryLineEndingEndsOneLine) {
        // LF, CRLF, CR alone, then CR directly before a CRLF.
        const auto buffer = SourceBuffer::from_string("a\nb\r\nc\rd\r\r\ne");

        ASSERT_EQ(buffer->line_count(), 6);
        EXPECT_EQ(buffer->line_text(1), "a");
        EXPECT_EQ(buffer->line_text(2), "b");
        EXPECT_EQ(buffer->line_text(3), "c");
        EXPECT_EQ(buffer->line_text(4), "d");
        EXPECT_EQ(buffer->line_text(5), "");
        EXPECT_EQ(buffer->line_text(6), "e");

        expect_position(*buffer, 3, 2, 2); // '\r' of the CRLF
        expect_position(*buffer, 4, 2, 3); // '\n' of the CRLF
        expect_position(*buffer, 5, 3, 1);
        expect_position(*buffer, 7, 4, 1);
    }

    TEST(SourceBuffer, LineEndingAtTheEndStartsAnEmptyLine) {
        for (const std::string ending: {"\n", "\r\n", "\r"}) {
            const auto buffer = SourceBuffer::from_string("a" + ending);

            EXPECT_EQ(buffer->line_count(), 2);
            EXPECT_EQ(buffer->line_text(1), "a");
            EXPECT_EQ(buffer->line_text(2), "");
            expect_position(*buffer, 1 + ending.size(), 2, 1);
        }
    }

    TEST(SourceBuffer, ColumnsCountBytes) {
        // U+00E9 is two bytes in UTF-8.
        const auto buffer = SourceBuffer::from_string("\xC3\xA9x");

        expect_position(*buffer, 2, 1, 3);
    }

    TEST(SourceBuffer, NoTextForLinesThatDoNotExist) {
        const auto buffer = SourceBuffer::from_string("a\nb");

        EXPECT_FALSE(buffer->line_text(0).has_value());
        EXPECT_FALSE(buffer->line_text(3).has_value());
    }
} // namespace Z::Zirsakht::Source
