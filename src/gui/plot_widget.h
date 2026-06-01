#pragma once

#include <QWidget>

#include "../states.h"
#include "ui_settings.h"

enum class graph_type_enum_t;

class math_bounds
{
public:
  math_bounds () = default;
  ~math_bounds () = default;

  double &x_min () { return x_range_.left_end; }
  const double &x_min () const { return x_range_.left_end; }
  double &x_max () { return x_range_.right_end; }
  const double &x_max () const { return x_range_.right_end; }
  double &y_min () { return y_range_.left_end; }
  const double &y_min () const { return y_range_.left_end; }
  double &y_max () { return y_range_.right_end; }
  const double &y_max () const { return y_range_.right_end; }

  double x_len () const { return x_range_.length (); }
  double y_len () const { return y_range_.length (); }

  void set (segment1d x_range, segment1d y_range);

  void fix_zeros ();

private:
  segment1d x_range_;
  segment1d y_range_;
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

QPointF convert_coords_math_to_view (const math_bounds& curr_math_bounds, point2d math_point, size2d plot_size);
double calc_grid_step (double range_len, int max_ticks);

template<typename T>
size2d get_size (const T &obj) { return {obj->width (), obj->height ()}; }
template<typename T>
size2d get_size (T *obj) { return {obj->width (), obj->height ()}; }

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

class PlotWidget : public QWidget
{
  Q_OBJECT

  using graph_visibility_map_t = std::unordered_map<graph_type_enum_t, bool>;
  using graph_info_map_t = std::unordered_map<graph_type_enum_t, graph_info>;

public:
  explicit PlotWidget (QWidget *parent, const ui_settings &new_ui_settings);

  QSize minimumSizeHint () const;
  QSize sizeHint () const;

signals:
  void plot_widget_size_changed (size2d new_size);

public slots:
  void set_graph_infos_full (const std::unordered_map<graph_type_enum_t, graph_info> &new_graph_infos, bool do_update = true);
  void set_graphs_visibility (graph_visibility_map_t visibility_map, bool do_update = true);
  void set_graph_samples (graph_type_enum_t graph_type, const samples &new_samples, bool do_update = true);
  void set_ranges (segment1d new_x_range, segment1d new_y_range, bool do_update = true);
  void set_log_update_msg (const QString &new_msg, bool do_update = true);
  void custom_update ();

protected:
  void resizeEvent (QResizeEvent *);
  void paintEvent (QPaintEvent *);

public:
  // QPointF convert_coords_mtov (point2d math_point, math_bounds curr_math_bounds) const { return convert_coords_math_to_view (curr_math_bounds, math_point, get_plot_size ()); }
  static QPointF math_to_view (const point2d &math_p, const math_bounds &curr_bounds, const QRect &graph_rect)
  {
    QPointF view_point;
    view_point.setX (graph_rect.left () +
                      (math_p.x - curr_bounds.x_min ()) /
                      curr_bounds.x_len () * graph_rect.width ());
    view_point.setY (graph_rect.top () -
                      (math_p.y - curr_bounds.y_max ()) /
                      curr_bounds.y_len () * graph_rect.height ());
    return view_point;
  }
  size2d get_plot_size () const { return get_size (this); }

private:
  // Drawers for paintEvent
  void draw_grid  (QPainter &painter, math_bounds visual_bounds, const QRect &graph_rect) const;
  void draw_axes  (QPainter &painter, math_bounds visual_bounds, const QRect &graph_rect) const;
  void draw_graph (QPainter &painter, const graph_info &curr_graph_info, math_bounds visual_bounds, const QRect &graph_rect) const;
  void draw_graphs (QPainter &painter, math_bounds visual_bounds, const QRect &graph_rect) const;

  void apply_ui_graph_setting ();

private:
  graph_info_map_t m_graph_infos;
  math_bounds math_bounds_;

  QString log_update_msg;

  const ui_settings &m_plot_style;
};
