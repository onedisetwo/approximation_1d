#include "geometry.h"

#include <limits>
#include <cmath>

double segment1d::length () const
{
  return right_end - left_end;
}

void segment1d::update_ends (double potential_new_end)
{
  if (potential_new_end < left_end)
    left_end = potential_new_end;
  if (potential_new_end > right_end)
    right_end = potential_new_end;
}

void segment1d::expand_segment (const segment1d new_segment)
{
  if (new_segment.left_end < left_end)
    left_end = new_segment.left_end;
  if (new_segment.right_end > right_end)
    right_end = new_segment.right_end;
}

double segment1d::middle () const
{
  return (left_end + right_end) / 2.;
}

void segment1d::stretch (double mult)
{
  double mid = middle ();
  double rad = std::fabs (right_end - mid);
  rad *= mult;
  left_end = mid - rad;
  right_end = mid + rad;
}

void segment1d::init_for_comparison ()
{
  left_end = std::numeric_limits<double>::max ();
  right_end = std::numeric_limits<double>::lowest ();
}

double segment1d::get_max_abs () const
{
  return std::max (std::fabs (left_end), std::fabs (right_end));
}

int size2d::area ()
{
  return width * height;
}
