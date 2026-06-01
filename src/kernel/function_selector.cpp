#include "function_selector.h"

#include <cmath>

QString function_registry::get_func_expr (const int id)
{
  switch (id)
    {
      case 0:
        return "1";
      case 1:
        return "x";
      case 2:
        return "x^2";
      case 3:
        return "x^3";
      case 4:
        return "x^4";
      case 5:
        return "exp(x)";
      case 6:
        return "1/(25*x^2+1)";
    }
  return "";
}

double function_registry::eval_func (const int id, double x)
{
  switch (id)
    {
      case 0:
        return 1;
      case 1:
        return x;
      case 2:
        return x * x;
      case 3:
        return x * x * x;
      case 4:
        return x * x * x * x;
      case 5:
        return exp (x);
      case 6:
        return 1 / (25 * x * x + 1);
    }
  return 0.;
}
