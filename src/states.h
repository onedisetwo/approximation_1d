#pragma once

#include <QString>
#include <QPen>

#include "kernel/function_selector.h"
#include "kernel/functions.h"

struct info_state
{
  QString function_formula;
  double min_x;
  double max_x;
  double f_abs_max;
  int interpolate_n;
  int err_weight;
  QString graph_mode;
};

struct graph_info
{
  // vector of samples with metadata
  samples m_samples;

  // gui params
  bool m_is_visible {false};
  QString m_gui_name {"Unnamed graph"};
  QPen m_pen {Qt::white, 2, Qt::SolidLine}; // white pen by default

  void set_gui_info (QString gui_name, QPen pen)
  {
    m_gui_name = gui_name;
    m_pen = pen;
  }

  void clear_data ()
  {
    m_samples.clear ();
    m_is_visible = false;
  }

  void clear_samples ()
  {
    m_samples.clear ();
  }

  [[nodiscard]] bool empty () { return m_samples.empty (); }
};

enum class graph_type_enum_t
{
  original_function,
  interpolation1,
  interpolation2,
  error_graph1,
  error_graph2,
  COUNT,
};

struct command_data
{
  enum class type_t
  {
    change_zoom,
    change_function,
    change_n,
    change_error,
    change_graph_mode,
    COUNT,
  };

  type_t type;
  double zoom_multiplier; // change_zoom
  int id_step; // change_function
  double n_multiplier; // change_n
  int err_diff; // change_error
  int graph_mode_step; // change_graph_mode
};
