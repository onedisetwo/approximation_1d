#include "approximation.h"

#include <algorithm>
#include <memory>

#include "functions.h"
#include "../common/common.h"
#include "../logging.h"

namespace
{
int find_x_idx (double x, segment1d x_range, int num)
{
  int res = (x - x_range.left_end) / (x_range.length () / ((double) num));
  if (res < 0)
    res = 0;
  if (res >= num)
    res = num - 1;
  return res;
}
} // namesoace

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

double &bessel_part_coefs::operator[] (size_t idx)
{
  return *(&c1 + idx);
}

const double &bessel_part_coefs::operator[] (size_t idx) const
{
  return *(&c1 + idx);
}

double bessel_result::operator() (double x) const
{
  int idx = find_x_idx (x);
  // qCDebug (appLog, "%lf %d", x, idx);
  double step = x_range.length () / ((double) n - 1);
  auto x_reg = [this, step] (int num) -> double {
    return x_range.left_end + num * step;
  };
  if (idx >= 2 && idx <= n - 4)
    {
      double tmp1 = x - (x_range.left_end + step * idx);
      const bessel_part_coefs &c = coefs[idx];
      return c[0] + c[1] * tmp1 + c[2] * m_pow (tmp1, 2) + c[3] * m_pow (tmp1, 3);
    }
  else
    {
      if (idx <= 1)
        {
          const bessel_part_coefs &c = coefs[0];
          return c[0] +
                 c[1] * (x - x_reg (0)) +
                 c[2] * (x - x_reg (0)) * (x - x_reg (1)) +
                 c[3] * (x - x_reg (0)) * (x - x_reg (1)) * (x - x_reg (2));
        }
      else
        {
          if (idx >= n - 3)
            {
              const bessel_part_coefs &c = coefs[1];
              double res = c[0] +
                     c[1] * (x - x_reg (n - 3)) +
                     c[2] * (x - x_reg (n - 3)) * (x - x_reg (n - 3)) +
                     c[3] * (x - x_reg (n - 3)) * (x - x_reg (n - 3)) * (x - x_reg (n - 2));
              // qCDebug (appLog, "Af(%lf) = %lf, %d, %lf %lf %lf %lf", x, res, idx, c[0], c[1], c[2], c[3]);
              return res;
            }
          else
            return 0;
        }
    }
}

int bessel_result::find_x_idx (double x) const
{
  return ::find_x_idx (x, x_range, n - 1);
}

std::vector<double> bessel_method::get_newton_coeffs_helper (newton_source_data_t source_data)
{
  size_t m = 0;
  for (const auto &node : source_data)
    m += node.second.size ();

  std::vector<double> x_val;
  std::vector<double> res_coefs;

  x_val.reserve (m);
  res_coefs.reserve (m);

  for (const auto &node : source_data)
    for (size_t i = 0; i < node.second.size (); i++)
      {
        x_val.push_back (node.first);
        res_coefs.push_back (node.second[0]);
      }

  double tmp1, tmp2;
  for (size_t i = 1; i < m; i++)
    {
      tmp1 = res_coefs[i - 1];
      for (size_t j = i; j < m; j++)
        {
          if (my_eq (x_val[j], x_val[j - i]))
            tmp2 = std::find_if (source_data.begin (), source_data.end (),
                                         [&x_val, j](const auto& val) { return my_eq (val.first, x_val[j]); })
                     ->second[i] / factorial (i);
          else
            tmp2 = (res_coefs[j] - tmp1) / (x_val[j] - x_val[j - i]);
          tmp1 = res_coefs[j];
          res_coefs[j] = tmp2;
        }
    }

  return res_coefs;
}

std::unique_ptr<approximation_result_base>
  bessel_method::build (const samples& curr_samples) const
{
  auto res_ptr = std::make_unique<bessel_result> ();
  bessel_result &res = *res_ptr;
  res.n = curr_samples.size ();
  res.coefs.resize (res.n - 2);
  auto x = [&curr_samples] (int k) -> double { return curr_samples[k].x; };
  auto fx = [&curr_samples] (int k) -> double { return curr_samples[k].fx; };
  res.x_range = {x (0), x (res.n - 1)};
  // [2 .. res.n - 4] by bessel formula
  // P_0 == P_1 (coefs in [0]) and P_(n-3) == P_(n-2) (coefs in [1]) by Newton formula
  // TODO: res.n == 3
  if (res.n <= 3)
    return res_ptr;
  auto calc_f_xi_xip = [&] (int i) -> double{ // calculate f (x_i; x_(i + 1))
    return (fx (i + 1) - fx (i)) / (x (i + 1) - x (i));
  };
  auto calc_d_i = [&] (int i, double prev_f_xi_xip, double f_xi_xip) -> double {
    return ((x (i + 1) - x (i)) * prev_f_xi_xip +
              (x (i) - x (i - 1)) * f_xi_xip) /
            (x (i + 1) - x (i - 1));
  };
  auto d = [&res] (int k) -> double { return res.coefs[k].c2; };
  double prev_f_xi_xip = calc_f_xi_xip (1);
  double f_xi_xip = calc_f_xi_xip (2);
  res.coefs[2].c1 = fx (2);
  res.coefs[2].c2 = calc_d_i (2, prev_f_xi_xip, f_xi_xip);
  for (int i = 3; i <= res.n - 3; i++)
    {
      prev_f_xi_xip = f_xi_xip;
      f_xi_xip = calc_f_xi_xip (i);
      res.coefs[i].c1 = fx (i);
      res.coefs[i].c2 = calc_d_i (i, prev_f_xi_xip, f_xi_xip);
      res.coefs[i - 1].c3 = (3 * prev_f_xi_xip - 2 * d (i - 1) - d (i)) / (x (i) - x (i - 1));
      res.coefs[i - 1].c4 = (d (i - 1) + d (i) - 2 * prev_f_xi_xip) / ((x (i) - x (i - 1)) * (x (i) - x (i - 1)));
    }

  std::vector<double> polynom_coeffs = get_newton_coeffs_helper (
                                                 {{x (0), {fx (0)}},
                                                  {x (1), {fx (1)}},
                                                  {x (2), {fx (2), d (2)}}});
  for (int i = 0; i < 4; i++)
    res.coefs[0][i] = polynom_coeffs[i];

  polynom_coeffs = get_newton_coeffs_helper (
                      {{x (res.n - 3), {fx (res.n - 3), d (res.n - 3)}},
                       {x (res.n - 2), {fx (res.n - 2)}},
                       {x (res.n - 1), {fx (res.n - 1)}}});
  for (int i = 0; i < 4; i++)
    res.coefs[1][i] = polynom_coeffs[i];

  qCDebug (appLog, "Bessel coefficients was built");
  return res_ptr;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

double newton_result::operator() (double x) const
{
  int idx = find_x_idx (x);
  double step = x_range.length () / ((double) n - 1);
  auto x_reg = [this, step] (int num) -> double {
    return x_range.left_end + num * step;
  };
  if (idx > n - k - 1)
    idx = n - k - 1;

  const newton_part_coefs &c = coefs[idx];

  double res = c[k];
  for (int i = k - 1; i >= 0; i--)
    {
      res = c[i] + (x - x_reg (idx + i)) * res;
    }

  return res;
}

int newton_result::find_x_idx (double x) const
{
  return ::find_x_idx (x, x_range, n - 1);
}

std::unique_ptr<approximation_result_base>
  newton_method::build (const samples& curr_samples) const
{
  auto res_ptr = std::make_unique<newton_result> ();
  newton_result &res = *res_ptr;
  res.n = curr_samples.size ();
  res.k = k;
  auto x = [&curr_samples] (int k) -> double { return curr_samples[k].x; };
  // auto fx = [&curr_samples] (int k) -> double { return curr_samples[k].fx; };
  res.x_range = {x (0), x (res.n - 1)};

  // samples are [0 .. (n - 1)]
  // res.coefs sync with samples in [0 .. (n - k - 1)]
  res.coefs.resize (res.n - k);
  for (auto &elem : res.coefs)
    elem.resize (k + 1);

  // this is layer (n - k - 1)
  build_first_layer (curr_samples, res.coefs[res.n - k - 1]);
  for (int i = res.n - k - 2; i >= 0; i--)
    build_other_layer (curr_samples, res.coefs[i], res.coefs[i + 1], i);

  qCDebug (appLog, "Newton coefficients was built");
  return res_ptr;
}

void newton_method::build_first_layer (const samples& curr_samples, newton_result::newton_part_coefs &layer) const
{
  auto x = [&curr_samples, this] (int i) {
    return curr_samples.m_samples[curr_samples.size () - k - 1 + i].x;
  };
  auto fx = [&curr_samples, this] (int i) {
    return curr_samples.m_samples[curr_samples.size () - k - 1 + i].fx;
  };
  for (int i = 0; i < k + 1; i++)
    layer[i] = fx (i);
  double tmp1, tmp2;
  for (int i = 1; i < k + 1; i++)
    {
      tmp1 = layer[i - 1];
      for (int j = i; j < k + 1; j++)
        {
          tmp2 = (layer[j] - tmp1) / (x (j) - x (j - i));
          tmp1 = layer[j];
          layer[j] = tmp2;
        }
    }
}

void newton_method::build_other_layer (const samples& curr_samples,
      newton_result::newton_part_coefs &curr_layer, const newton_result::newton_part_coefs &prev_layer, int num) const
{
  auto x = [&curr_samples, num] (int i) {
    return curr_samples.m_samples[num + i].x;
  };
  curr_layer[0] = curr_samples.m_samples[num].fx;;

  for (int j = 1; j < k + 1; j++)
    {
      curr_layer [j] = (prev_layer [j - 1] - curr_layer [j - 1]) / (x (j) - x (0));
    }
}
