#pragma once

#include <unordered_map>

#include <QPen>
#include <QFont>

enum class graph_type_enum_t;

struct ui_settings
{
public:
  ui_settings ();

public:
  QPen axis_pen;
  QPen border_pen;
  QPen grid_major_pen;
  // QPen grid_minor_pen;

  QColor background_color;
  QColor plot_background_color;
  QColor info_text_color;

  QPen grid_labels_pen;
  QFont grid_labels_font;

  QMargins graph_margins;

  std::unordered_map<graph_type_enum_t, QPen> graph_pens;
};