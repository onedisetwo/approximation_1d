#pragma once

#include <cmath>
#include <limits>
#include <vector>

#include "../common/geometry.h"

struct sample_data
{
  double x;
  double fx;
};

struct samples
{
  std::vector<sample_data> m_samples;
  segment1d m_x_range;
  segment1d m_f_range;

  double get_max_f_abs () const { return m_f_range.get_max_abs (); }
  void clear ();
  [[nodiscard]] bool empty () { return m_samples.empty (); }
  sample_data &operator[] (int k) { return m_samples[k]; }
  const sample_data &operator[] (int k) const { return m_samples[k]; }
  size_t size () const { return m_samples.size (); }
};

namespace functions
{
template<typename Func>
samples get_regular_samples_on_segment (const Func &f, segment1d res_x_range, int samples_num, int err_weight = 0)
{
  std::vector<sample_data> res_samples;
  segment1d res_f_range {};
  res_f_range.init_for_comparison ();
  res_samples.reserve (samples_num);
  if (samples_num < 2)
    return {res_samples, res_x_range, res_f_range};
  double step = res_x_range.length () / ((double) samples_num - 1);
  for (int i = 0; i < samples_num; i++)
    {
      double x = res_x_range.left_end + i * step;
      double fx = f (x);
      res_samples.push_back ({x, fx});
      res_f_range.update_ends (fx);
    }
  res_samples[samples_num / 2].fx += err_weight * 0.1 * res_f_range.get_max_abs ();
  return {res_samples, res_x_range, res_f_range};
}
}  // namespace functions

enum class function_composition_mode_enum_t
{
  abs_diff,
  COUNT,
};

template<typename Func1, typename Func2>
class function_composition
{
public:
  function_composition () = delete;
  function_composition (Func1 *func1, Func2 *func2, function_composition_mode_enum_t mode)
    : m_func1 (func1), m_func2 (func2), m_mode (mode) {}
  ~function_composition () = default;

  double operator() (double x) const;

private:
  double eval_abs_diff (double x) const;

private:
  const Func1 * const m_func1;
  const Func2 * const m_func2;
  function_composition_mode_enum_t m_mode;
};

template<typename Func1, typename Func2>
double function_composition<Func1, Func2>::operator() (double x) const
{
  switch (m_mode)
    {
      case function_composition_mode_enum_t::abs_diff:
        return eval_abs_diff (x);
      case function_composition_mode_enum_t::COUNT:
        break;
    }
  // error
  return 0.;
}

template<typename Func1, typename Func2>
double function_composition<Func1, Func2>::eval_abs_diff (double x) const
{
  return std::fabs ((*m_func1) (x) - (*m_func2) (x));
}
