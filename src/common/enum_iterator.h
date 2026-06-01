#pragma once

#include <type_traits>

namespace enum_iterator_helpers
{
template<typename T, typename = void>
struct has_count : std::false_type
{
};

template<typename T>
struct has_count<T, std::void_t<decltype(T::COUNT)>>
  : std::true_type
{
};
}

template<typename Enum>
class enum_iterator
{
  static_assert (std::is_enum_v<Enum>, "Must be enum!");
  static_assert (enum_iterator_helpers::has_count<Enum>::value, "Must have ::COUNT!");

public:
  enum_iterator () = default;
  enum_iterator (Enum m_enum) : m_enum (m_enum) {}
  ~enum_iterator () = default;

  int count () const { return static_cast<int> (Enum::COUNT); }
  Enum get_enum () const { return m_enum; }
  void set_enum (Enum new_enum) { m_enum = new_enum; }
  int get_value () const { return static_cast<int> (m_enum); }

  void next () { set_value ((get_value () + 1) % count ()); }
  void prev () { set_value ((get_value () - 1 + count ()) % count ()); }

  static enum_iterator begin () { return {}; }
  static enum_iterator end () { return {Enum::COUNT}; }

  enum_iterator &operator++ ()
  {
    set_value ((get_value () + 1) % (count () + 1));
    return *this;
  }

  bool operator!= (const enum_iterator &other)
  {
    return m_enum != other.m_enum;
  }

private:
  void set_value (int val) { m_enum = static_cast<Enum> (val); }

private:
  Enum m_enum = static_cast<Enum>(0);
};