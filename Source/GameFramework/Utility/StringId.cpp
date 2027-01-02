//=========================================
/// \file    StringId.cpp
/// \brief   Interns strings in the shared framework.
//=========================================
#include "StringId.hpp"

#include <deque>
#include <limits>
#include <mutex>
#include <shared_mutex>
#include <stdexcept>
#include <string>
#include <unordered_map>

namespace GameFramework
{
namespace
{
//--------------------------------------------
//
// Synchronize all accesses to the framework pool.
//
//--------------------------------------------
std::shared_mutex & PoolMutex()
{
  static std::shared_mutex mutex;
  return mutex;
}

//--------------------------------------------
//
// Keep published text at stable addresses, including short strings.
//
//--------------------------------------------
std::deque<std::string> & Strings()
{
  static std::deque<std::string> strings;
  return strings;
}
} // namespace

//--------------------------------------------
//
// Assign one nonzero index per distinct string.
//
//--------------------------------------------
StringId::StringId(std::string_view value)
{
  if (value.empty())
  {
    return;
  }

  static std::unordered_map<std::string_view, std::uint32_t> indices;
  {
    std::shared_lock lock(PoolMutex());
    const auto found = indices.find(value);
    if (found != indices.end())
    {
      m_id = found->second;
      return;
    }
  }

  std::unique_lock lock(PoolMutex());
  // Another thread may have published the same value between locks.
  const auto found = indices.find(value);
  if (found != indices.end())
  {
    m_id = found->second;
    return;
  }

  std::deque<std::string> & strings = Strings();
  if (strings.size() == (std::numeric_limits<std::uint32_t>::max)())
  {
    throw std::length_error("StringId pool exhausted");
  }
  strings.emplace_back(value);
  m_id = static_cast<std::uint32_t>(strings.size());
  try
  {
    indices.emplace(strings.back(), m_id);
  }
  catch (...)
  {
    strings.pop_back();
    throw;
  }
}

//--------------------------------------------
//
// Look up the immutable text for this one-based index.
//
//--------------------------------------------
std::string_view StringId::GetString() const noexcept
{
  if (!m_id)
  {
    return {};
  }
  std::shared_lock lock(PoolMutex());
  return Strings()[m_id - 1];
}

//--------------------------------------------
//
// Hash the local identity.
//
//--------------------------------------------
std::size_t StringId::Hash() const noexcept
{
  return m_id;
}

//--------------------------------------------
//
// Recognize nonempty names.
//
//--------------------------------------------
StringId::operator bool() const noexcept
{
  return m_id != 0;
}
} // namespace GameFramework
