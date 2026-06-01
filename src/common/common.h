#pragma once

#include <cmath>
#include <limits>

typedef unsigned int uint;

#define OK(X) ((X) >= 0)
#define CHECKED_OP(X) if (!OK(X)) return -1
#define VOID ((void)0)

// constexpr double MACHINE_EPS = 1e-16;

inline bool my_eq (double a, double b)
{
  return fabs (a - b) < std::numeric_limits<double>::epsilon();
}

inline double m_pow (double a, int n)
{
  double res = 1;
  for (int i = 1; i <= n; i++)
    res *= a;
  return res;
}

inline int factorial (int a)
{
  int res = 1;
  for (int i = 2; i <= a; i++)
    res *= i;
  return res;
}
