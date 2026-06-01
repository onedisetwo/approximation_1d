#pragma once

#include <memory>

#include "common.h"

template<typename T>
class m_array
{
public:
  m_array () = default;
  m_array (size_t size)
  {
    obj = new T[size];
    size_ = size;
  }
  ~m_array ()
  {
    if (obj != nullptr)
      delete[] obj;
  }

  m_array (const m_array &) = delete;
  m_array &operator= (const m_array &) = delete;

  m_array (m_array &&val) { val = std::move (*this); }
  m_array &operator= (m_array &&val)
  {
    val.obj = obj;
    val.size_ = size_;
    obj = nullptr;
    size_ = 0;
  }

  // возвращает указатель на элемент с индексом idx
  T *at (int idx) { return obj + idx; }

  // возвращает ссылку на элемент с индексом idx
  // doesn't check status of array
  T &operator[] (int idx) { return obj[idx]; }
  const T &operator[] (int idx) const  { return obj[idx]; }

  bool status () { return obj != nullptr; }

  bool allocate (int size)
  {
    if (obj == nullptr)
      {
        obj = new T[size];
        size_ = size;
        if (!obj)
          {
            size_ = 0;
            return false;
          }
        else
          return true;
      }
    return false;
  }

  bool reallocate (int size)
  {
    if (!obj)
      {
        delete[] obj;
        size_ = 0;
      }
    return allocate (size);
  }

  size_t size () const { return size_; }

  T *ptr () { return obj; }

  bool is_empty () const { return size_ == 0; }

public:
  void fill (const T &filler)
  {
    for (size_t i = 0; i < size_; i++)
      obj[i] = filler;
  }

private:
  T *obj = nullptr;
  size_t size_ = 0;
};


template<size_t N>
class ring_counter
{
public:
  ring_counter () = default;
  ring_counter (int id) { set_value (id); }

  void next () { m_id = (m_id + 1) % N; }
  void prev () { m_id = (m_id - 1 + N) % N; }
  void set_value (int id) { m_id = (id % N + N) % N; }

  int value () const { return m_id; }

private:
  int m_id = 0;
};
