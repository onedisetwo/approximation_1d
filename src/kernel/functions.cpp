#include "functions.h"

void samples::clear ()
{
  m_samples.clear ();
  m_x_range.init_for_comparison ();
  m_f_range.init_for_comparison ();
}
