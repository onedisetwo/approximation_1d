#include "ui_settings.h"

#include "../states.h"

ui_settings::ui_settings ()
{
  QColor axis_pen_color;
  QColor border_pen_color; 
  QColor grid_major_pen_color;
  QColor grid_labels_pen_color;

  axis_pen_color.setNamedColor ("#4E4E5A");
  axis_pen = QPen {axis_pen_color, 2, Qt::SolidLine};
  border_pen_color.setNamedColor ("#4E4E5A");
  border_pen = QPen {border_pen_color, 1, Qt::SolidLine};
  grid_major_pen_color.setNamedColor ("#3A3A45");
  grid_major_pen = QPen {grid_major_pen_color, 1, Qt::DashLine};

  background_color.setNamedColor ("#1E1E24");
  plot_background_color.setNamedColor ("#121214");
  info_text_color.setNamedColor ("#F3F4F6"); // #94A3B8

  grid_labels_pen_color.setNamedColor ("#A0A0AA");
  grid_labels_pen.setColor (grid_labels_pen_color);
  grid_labels_font = QFont {"JetBrains Mono", 9};

  graph_margins = QMargins {60, 20, 20, 40};

  std::unordered_map<graph_type_enum_t, QColor> graph_colors;
  graph_colors[graph_type_enum_t::original_function].setNamedColor ("#F3F4F6");
  graph_colors[graph_type_enum_t::interpolation1].setNamedColor ("#38BDF8");
  graph_colors[graph_type_enum_t::interpolation2].setNamedColor ("#F59E0B");
  graph_colors[graph_type_enum_t::error_graph1].setNamedColor ("#38BDF8");
  graph_colors[graph_type_enum_t::error_graph2].setNamedColor ("#F59E0B");

  for (const auto &[graph_type, graph_color] : graph_colors)
    graph_pens[graph_type] = QPen {graph_color, 2, Qt::SolidLine};
}