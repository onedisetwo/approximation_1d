#include "m_time.h"

double mtime::get_global_time ()
{
  struct timeval t;
  gettimeofday (&t, 0);
  return t.tv_sec + t.tv_usec / 1e6;
}

double mtime::get_process_cpu_time ()
{
  struct rusage t;
  getrusage (RUSAGE_THREAD, &t);
  return t.ru_utime.tv_sec + t.ru_utime.tv_usec / 1e6;
}


stopwatch_cpu::stopwatch_cpu ()
{
  reset ();
}

void stopwatch_cpu::reset ()
{
  start = mtime::get_process_cpu_time ();
}

void stopwatch_cpu::reset (double new_start)
{
  start = new_start;
}

double stopwatch_cpu::get_sec ()
{
  return mtime::get_process_cpu_time () - start;
}


stopwatch_global::stopwatch_global ()
{
  reset ();
}

void stopwatch_global::reset ()
{
  start = mtime::get_process_cpu_time ();
}

void stopwatch_global::reset (double new_start)
{
  start = new_start;
}

double stopwatch_global::get_sec ()
{
  return mtime::get_process_cpu_time () - start;
}
