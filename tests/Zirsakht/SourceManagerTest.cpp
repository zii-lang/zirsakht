#include <Z/Zirsakht/Source/SourceManager.hpp>

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <memory>
#include <string>

namespace Z::Zirsakht::Source {
    namespace fs = std::filesystem;

    /// Gives each test an empty directory of its own.
    class SourceManagerFiles : public testing::Test {
      protected:
        fs::path m_dir;

        void SetUp() override {
            const auto *test =
                testing::UnitTest::GetInstance()->current_test_info();
            m_dir = fs::path(testing::TempDir()) /
                    (std::string("zirsakht_source_") + test->name());
            fs::remove_all(m_dir);
            fs::create_directories(m_dir);
        }

        void TearDown() override {
            fs::remove_all(m_dir);
        }

        fs::path write(const std::string &name, const std::string &text) {
            const auto path = m_dir / name;
            std::ofstream(path, std::ios::binary) << text;
            return path;
        }
    };

    TEST(SourceId, DefaultIsInvalid) {
        EXPECT_FALSE(SourceId().valid());
        EXPECT_TRUE(SourceId(1).valid());
        EXPECT_NE(SourceId(1), SourceId(2));
    }

    TEST(SourceManager, AddsTextFromMemory) {
        SourceManager sources;

        const auto id = sources.add_memory("test.z", "let x = 1;");

        ASSERT_TRUE(id.valid());
        const auto contents = sources.get_contents(id);
        ASSERT_TRUE(contents.has_value());
        EXPECT_EQ((*contents)->text(), "let x = 1;");

        const auto metadata = sources.get_metadata(id);
        ASSERT_TRUE(metadata.has_value());
        EXPECT_EQ(metadata->name, "test.z");
        EXPECT_EQ(metadata->origin, SourceOrigin::Memory);
        EXPECT_EQ(metadata->size, 10);
        EXPECT_FALSE(metadata->path.has_value());
        EXPECT_FALSE(metadata->last_modified.has_value());
    }

    TEST(SourceManager, SameNameInMemoryGivesANewSource) {
        SourceManager sources;

        const auto first  = sources.add_memory("test.z", "old");
        const auto second = sources.add_memory("test.z", "new");

        EXPECT_NE(first, second);
        EXPECT_EQ((*sources.get_contents(first))->text(), "old");
        EXPECT_EQ((*sources.get_contents(second))->text(), "new");
    }

    TEST(SourceManager, RejectsUnknownIds) {
        SourceManager sources;
        const auto    id = sources.add_memory("test.z", "");

        for (const auto unknown: {SourceId(), SourceId(id.value() + 1)}) {
            const auto contents = sources.get_contents(unknown);
            ASSERT_FALSE(contents.has_value());
            EXPECT_EQ(contents.error().code, SourceErrorCode::InvalidSourceId);
            EXPECT_FALSE(sources.get_metadata(unknown).has_value());
        }
    }

    TEST(SourceManager, BufferOutlivesTheManager) {
        std::shared_ptr<const SourceBuffer> buffer;
        {
            SourceManager sources;
            buffer = *sources.get_contents(sources.add_memory("a.z", "text"));
        }
        EXPECT_EQ(buffer->text(), "text");
    }

    TEST(SourceManager, TextStaysInPlaceWhenSourcesAreAdded) {
        SourceManager sources;
        const auto    id   = sources.add_memory("a.z", "short");
        const auto    text = (*sources.get_contents(id))->text();

        for (int i = 0; i < 1000; ++i)
            (void) sources.add_memory("b.z", "other");

        EXPECT_EQ((*sources.get_contents(id))->text().data(), text.data());
        EXPECT_EQ(text, "short");
    }

    TEST_F(SourceManagerFiles, LoadsAFileByteForByte) {
        const std::string text("a\r\nb\0\xC3\xA9\n", 8);
        const auto        path = write("a.z", text);
        SourceManager     sources;

        const auto id = sources.load_file(path);

        ASSERT_TRUE(id.has_value()) << id.error().message;
        EXPECT_EQ((*sources.get_contents(*id))->text(), text);

        const auto metadata = sources.get_metadata(*id);
        ASSERT_TRUE(metadata.has_value());
        EXPECT_EQ(metadata->name, path.string());
        EXPECT_EQ(metadata->path, fs::canonical(path));
        EXPECT_EQ(metadata->origin, SourceOrigin::FileSystem);
        EXPECT_EQ(metadata->size, text.size());
        EXPECT_EQ(metadata->last_modified, fs::last_write_time(path));
    }

    TEST_F(SourceManagerFiles, LoadsAnEmptyFile) {
        SourceManager sources;

        const auto id = sources.load_file(write("empty.z", ""));

        ASSERT_TRUE(id.has_value()) << id.error().message;
        EXPECT_EQ((*sources.get_contents(*id))->text(), "");
    }

    TEST_F(SourceManagerFiles, SameFileKeepsItsIdAndContents) {
        const auto path = write("a.z", "old");
        fs::create_directory(m_dir / "sub");
        SourceManager sources;

        const auto first = sources.load_file(path);
        write("a.z", "changed");
        const auto second = sources.load_file(m_dir / "sub" / ".." / "a.z");

        ASSERT_TRUE(first.has_value());
        ASSERT_TRUE(second.has_value());
        EXPECT_EQ(*first, *second);
        EXPECT_EQ((*sources.get_contents(*second))->text(), "old");
    }

    TEST_F(SourceManagerFiles, ReportsAMissingFile) {
        const auto    path = m_dir / "missing.z";
        SourceManager sources;

        const auto id = sources.load_file(path);

        ASSERT_FALSE(id.has_value());
        EXPECT_EQ(id.error().code, SourceErrorCode::NotFound);
        EXPECT_TRUE(id.error().system_error.has_value());
        EXPECT_NE(id.error().message.find(path.string()), std::string::npos);

        // A failure is not remembered.
        write("missing.z", "now it exists");
        EXPECT_TRUE(sources.load_file(path).has_value());
    }

    TEST_F(SourceManagerFiles, ReportsADirectory) {
        SourceManager sources;

        const auto id = sources.load_file(m_dir);

        ASSERT_FALSE(id.has_value());
        EXPECT_EQ(id.error().code, SourceErrorCode::InvalidSource);
    }

    TEST_F(SourceManagerFiles, ReportsAFileItMayNotRead) {
        const auto path = write("secret.z", "text");
        fs::permissions(path, fs::perms::none);
        if (std::ifstream(path).is_open())
            GTEST_SKIP() << "This user can read every file.";
        SourceManager sources;

        const auto id = sources.load_file(path);

        ASSERT_FALSE(id.has_value());
        EXPECT_EQ(id.error().code, SourceErrorCode::PermissionDenied);
    }
} // namespace Z::Zirsakht::Source
