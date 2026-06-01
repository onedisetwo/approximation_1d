#pragma once

#include <sys/resource.h>
#include <sys/sysinfo.h>
#include <sys/time.h>

namespace mtime
{
// Returns current global time in sec
double get_global_time ();

// Returns current thread cpu time in sec
double get_process_cpu_time ();
}  // namespace mtime

class stopwatch_iface
{
public:
  virtual ~stopwatch_iface () = default;

  virtual void reset () = 0;
  virtual void reset (double new_start) = 0;
  virtual double get_sec () = 0;
};

class stopwatch_cpu : public stopwatch_iface
{
public:
  stopwatch_cpu ();
  ~stopwatch_cpu () = default;

  void reset () override;
  void reset (double new_start) override;
  double get_sec () override;

private:
  double start;
};

class stopwatch_global : public stopwatch_iface
{
public:
  stopwatch_global ();
  ~stopwatch_global () = default;

  void reset () override;
  void reset (double new_start) override;
  double get_sec () override;

private:
  double start;
};
