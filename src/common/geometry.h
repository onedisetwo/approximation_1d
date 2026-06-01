#pragma once

#include <type_traits>
struct segment1d
{
  double left_end;
  double right_end;

  double length () const;
  void update_ends (double potential_new_end);
  void expand_segment (const segment1d new_segment);
  double middle () const;
  void stretch (double mult);
  void init_for_comparison ();
  double get_max_abs () const;
};

// template <typename T>
struct size2d
{
  // static_assert (std::is_same_v<T, double> || std::is_same_v<T, int>);

  int width;
  int height;

  int area ();
};

struct point2d
{
  double x;
  double y;
};
