#pragma once

#include <compare>
#include <cstdint>

namespace Z::Zirsakht::Source {
    /**
     * @brief Identifies a source within the SourceManager that created it.
     *
     * A default constructed id is invalid.
     */
    class SourceId {
      public:
        using ValueType = std::uint32_t;

        static constexpr ValueType invalid_value = 0;

      private:
        ValueType m_value = invalid_value;

      public:
        constexpr SourceId() noexcept = default;
        explicit constexpr SourceId(ValueType value) noexcept : m_value(value) {
        }

        [[nodiscard]]
        constexpr ValueType value() const noexcept {
            return m_value;
        }

        [[nodiscard]]
        constexpr bool valid() const noexcept {
            return m_value != invalid_value;
        }

        constexpr auto operator<=>(const SourceId &) const noexcept = default;
    };
} // namespace Z::Zirsakht::Source
