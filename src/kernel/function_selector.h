#pragma once

#include <QString>

#include "../common/tools.h"

namespace function_registry
{
  constexpr int COUNT = 7;

  QString get_func_expr (const int id);
  double eval_func (const int id, double x);
}

class function_selector
{
public:
  function_selector () = default;
  ~function_selector () = default;

  int id () const { return m_counter.value (); }
  QString expr () const { return function_registry::get_func_expr (id ()); }
  double operator() (double x) const { return function_registry::eval_func (id (), x); }
  // double eval (double x) const { return function_registry::eval_func (id (), x); }

  void next () { m_counter.next (); }
  void prev () { m_counter.prev (); }
  void set_id (int id) { m_counter.set_value (id); }

private:
  ring_counter<function_registry::COUNT> m_counter{};
};