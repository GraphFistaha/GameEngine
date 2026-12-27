//=========================================
/// \file    Uuid.cpp
/// \brief   Implements UUID comparison, conversion and binary storage.
//=========================================
#include "Uuid.hpp"

#include <algorithm>
#include <array>
#include <cassert>
#include <functional>
#include <new>

#include <Utility/Random.hpp>
#include <uuid.h>

namespace GameFramework
{

//--------------------------------------------
//
// Creates a null identifier.
//
//--------------------------------------------
Uuid::Uuid()
{
  static_assert(sizeof(GameFramework::Uuid::m_bytes) == sizeof(uuids::uuid));
  new (m_bytes) uuids::uuid();
}

//--------------------------------------------
//
// Copies the sixteen character bytes.
//
//--------------------------------------------
Uuid::Uuid(std::span<const char, 16> bytes16)
{
  for (size_t i = 0; i < 16; ++i)
  {
    m_bytes[i] = static_cast<std::byte>(bytes16[i]);
  }
}

//--------------------------------------------
//
// Copies the sixteen unsigned bytes.
//
//--------------------------------------------
Uuid::Uuid(std::span<const unsigned char, 16> bytes16)
{
  for (size_t i = 0; i < 16; ++i)
  {
    m_bytes[i] = static_cast<std::byte>(bytes16[i]);
  }
}

//--------------------------------------------
//
// Copies the sixteen raw bytes.
//
//--------------------------------------------
Uuid::Uuid(std::span<const std::byte, 16> bytes16)
{
  for (size_t i = 0; i < 16; ++i)
  {
    m_bytes[i] = bytes16[i];
  }
}

//--------------------------------------------
//
// Releases the identifier.
//
//--------------------------------------------
Uuid::~Uuid() = default;

//--------------------------------------------
//
// Checks whether two identifiers match.
//
//--------------------------------------------
bool Uuid::operator==(const Uuid & rhs) const noexcept
{
  const uuids::uuid * l = reinterpret_cast<const uuids::uuid *>(m_bytes);
  const uuids::uuid * r = reinterpret_cast<const uuids::uuid *>(rhs.m_bytes);
  return *l == *r;
}

//--------------------------------------------
//
// Checks whether two identifiers differ.
//
//--------------------------------------------
bool Uuid::operator!=(const Uuid & rhs) const noexcept
{
  const uuids::uuid * l = reinterpret_cast<const uuids::uuid *>(m_bytes);
  const uuids::uuid * r = reinterpret_cast<const uuids::uuid *>(rhs.m_bytes);
  return *l != *r;
}

//--------------------------------------------
//
// Orders identifiers by their bytes.
//
//--------------------------------------------
bool Uuid::operator<(const Uuid & rhs) const noexcept
{
  const uuids::uuid * l = reinterpret_cast<const uuids::uuid *>(m_bytes);
  const uuids::uuid * r = reinterpret_cast<const uuids::uuid *>(rhs.m_bytes);
  return *l < *r;
}


//--------------------------------------------
//
// Checks for an all-zero identifier.
//
//--------------------------------------------
bool Uuid::IsNull() const noexcept
{
  return reinterpret_cast<const uuids::uuid *>(m_bytes)->is_nil();
}

//--------------------------------------------
//
// Hashes the identifier bytes.
//
//--------------------------------------------
size_t Uuid::Hash() const noexcept
{
  return std::hash<uuids::uuid>{}(*reinterpret_cast<const uuids::uuid *>(m_bytes));
}

//--------------------------------------------
//
// Formats the identifier as text.
//
//--------------------------------------------
std::string Uuid::ToString() const noexcept
{
  return uuids::to_string(*reinterpret_cast<const uuids::uuid *>(m_bytes));
}

//--------------------------------------------
//
// Parses a narrow UUID string.
//
//--------------------------------------------
std::optional<Uuid> Uuid::MakeFromString(const std::string_view & str)
{
  auto id = uuids::uuid::from_string(str);
  if (!id.has_value())
  {
    return std::nullopt;
  }
  auto span = id->as_bytes();
  return Uuid(span);
}

//--------------------------------------------
//
// Parses a wide UUID string.
//
//--------------------------------------------
std::optional<Uuid> Uuid::MakeFromString(const std::wstring_view & str)
{
  auto id = uuids::uuid::from_string(str);
  if (!id.has_value())
  {
    return std::nullopt;
  }
  auto span = id->as_bytes();
  return Uuid(span);
}

//--------------------------------------------
//
// Generates a random identifier.
//
//--------------------------------------------
Uuid Uuid::MakeRandomUuid()
{
  static Random random;
  auto id = uuids::uuid_random_generator{random.GetEngine()}();
  auto span = id.as_bytes();
  return Uuid(span);
}

//--------------------------------------------
//
// Reads the sixteen serialized bytes.
//
//--------------------------------------------
size_t Uuid::ReadBinary(IBinaryFileReader & stream, Uuid & uuid)
{
  std::array<std::byte, 16> src;
  size_t read = stream.Read(src);
  assert(read == 16);
  std::span<std::byte> dst(uuid.m_bytes, 16);
  std::copy(dst.begin(), dst.end(), src.begin());
  return read;
}

//--------------------------------------------
//
// Writes the sixteen identifier bytes.
//
//--------------------------------------------
void Uuid::WriteBinary(IBinaryFileWriter & stream, const Uuid & uuid)
{
  std::span<const std::byte> buf(uuid.m_bytes, 16);
  stream.Write(buf);
}

} // namespace GameFramework
