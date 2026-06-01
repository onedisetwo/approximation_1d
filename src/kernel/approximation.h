#pragma once

#include <memory>
#include <vector>
#include "../common/geometry.h"

class samples;

// Interface

class approximation_result_base
{
public:
  virtual ~approximation_result_base () = default;

  virtual double operator() (double x) const = 0;
};

class approximation_method_base
{
public:
  virtual ~approximation_method_base () = default;

  virtual std::unique_ptr<approximation_result_base>
    build (const samples& curr_samples) const = 0;
};


////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// Methods and Their Results

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

/* struct bessel_part_coefs
{
  double arr[4];

  double &c1 () { return arr[0]; }
  double &c2 () { return arr[1]; }
  double &c3 () { return arr[2]; }
  double &c4 () { return arr[3]; }
}; */

struct bessel_part_coefs
{
  double c1, c2, c3, c4;

  double &operator[] (size_t idx);
  const double &operator[] (size_t idx) const;
};

class bessel_result : public approximation_result_base
{
public:
  ~bessel_result () override = default;

  double operator() (double x) const override;

private:
  int find_x_idx (double x) const;

public: // TODO: why public
  using bessel_coefs = std::vector<bessel_part_coefs>;

  bessel_coefs coefs;
  segment1d x_range; // regular grid
  int n;
};

class bessel_method : public approximation_method_base
{
public:
  ~bessel_method () override = default;

  std::unique_ptr<approximation_result_base>
    build (const samples& curr_samples) const override;

private:
  using newton_source_data_t = std::vector<std::pair<double, std::vector<double>>>;
  // ineffective work with memory etc. dont use it on large dataset
  static std::vector<double> get_newton_coeffs_helper (newton_source_data_t source_data);
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

class newton_result : public approximation_result_base
{
public:
  ~newton_result () override = default;

  double operator() (double x) const override;

private:
  int find_x_idx (double x) const;

public: // TODO: why public
  using newton_part_coefs = std::vector<double>;
  using newton_coefs = std::vector<newton_part_coefs>;

  newton_coefs coefs;
  segment1d x_range; // regular grid
  int n;
  int k;
};

class newton_method : public approximation_method_base
{
public:
  newton_method () = default;
  ~newton_method () override = default;

  std::unique_ptr<approximation_result_base>
    build (const samples& curr_samples) const override;

private:
  void build_first_layer (const samples &curr_samples, newton_result::newton_part_coefs &layer) const;
  void build_other_layer (const samples &curr_samples,
        newton_result::newton_part_coefs &curr_layer, const newton_result::newton_part_coefs &prev_layer, int num) const;

private:
  int k {4}; // parameter of algorithm
};
