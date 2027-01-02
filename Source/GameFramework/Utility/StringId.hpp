//=========================================
/// \file    StringId.hpp
/// \brief   Declares a process-local interned string identifier.
//=========================================
#pragma once

#include <GameFramework_def.h>

#include <cstddef>
#include <cstdint>
#include <string_view>

#include <Utility/Hash.hpp>

namespace GameFramework
{
/// Identifies immutable text shared by all modules using the framework.
class GAME_FRAMEWORK_API StringId final
{
public:
  /// Creates an empty identifier.
  constexpr StringId() noexcept = default;
  /// Interns a copy of the exact string on first use.
  explicit StringId(std::string_view value);
  /// Borrows the text for the remaining lifetime of GameFramework.
  std::string_view GetString() const noexcept;
  /// Returns a process-local hash. Persist the text instead.
  std::size_t Hash() const noexcept;
  /// Returns whether the string is nonempty.
  explicit operator bool() const noexcept;
  /// Compares the interned identities.
  bool operator==(const StringId &) const noexcept = default;

private:
  std::uint32_t m_id = 0;
};

static_assert(Hashable<StringId>);
static_assert(sizeof(StringId) == sizeof(std::uint32_t));
} // namespace GameFramework
