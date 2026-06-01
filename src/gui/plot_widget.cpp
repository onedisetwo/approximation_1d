#include "plot_widget.h"

#include <QPainter>

#include <algorithm>
#include <cmath>


void math_bounds::set (segment1d x_range, segment1d y_range)
{
  x_range_ = x_range;
  y_range_ = y_range;
}

void math_bounds::fix_zeros ()
{
  if (my_eq (x_len (), 0.))
    {
      x_min () -= 1.0;
      x_max () += 1.0;
    }

  if (my_eq (y_len (), 0.))
    {
      if (my_eq (y_min (), 0.))
        {
          y_min () -= 1.0;
          y_max () += 1.0;
        }
      else
        {
          double delta_y = 0.01 * std::fabs (y_min ());
          y_min () -= delta_y;
          y_max () += delta_y;
        }
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

QPointF convert_coords_math_to_view (const math_bounds& curr_math_bounds, point2d math_point, size2d plot_size)
{
  QPointF view_point;
  view_point.setX ((math_point.x - curr_math_bounds.x_min ()) /
                   curr_math_bounds.x_len () * plot_size.width);
  view_point.setY ((curr_math_bounds.y_max () - math_point.y) /
                   curr_math_bounds.y_len () * plot_size.height);
  return view_point;
}

double calc_grid_step (double range_len, int max_ticks)
{
  double raw_step = range_len / max_ticks;
  double power = std::floor (std::log10 (raw_step));
  double magnitude = std::pow (10, power);
  double residual = raw_step / magnitude;

  double clean_step;
  if (residual < 1.5) clean_step = 1.0;
  else if (residual < 3.5) clean_step = 2.0;
  else if (residual < 3.5) clean_step = 5.0;
  else clean_step = 10.0;

  return clean_step * magnitude;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

PlotWidget::PlotWidget (QWidget *parent, const ui_settings &new_ui_settings)
    : QWidget (parent), m_plot_style (new_ui_settings)
{
  setMinimumSize ({180, 160});
}

QSize PlotWidget::minimumSizeHint () const { return QSize (100, 100); }

QSize PlotWidget::sizeHint () const { return QSize (1000, 1000); }

void PlotWidget::resizeEvent (QResizeEvent *event)
{
  // for (auto &[key, value] : m_graph_infos)
  //   value.clear_samples ();

  emit plot_widget_size_changed (get_size (this));

  QWidget::resizeEvent (event);
}

void PlotWidget::paintEvent (QPaintEvent *)
{
  QPainter painter (this);

  math_bounds visual_bounds = math_bounds_;
  visual_bounds.fix_zeros ();

  QRect graph_rect = rect ().marginsRemoved (m_plot_style.graph_margins);

  painter.setRenderHint (QPainter::Antialiasing, true);
  painter.fillRect (rect (), m_plot_style.background_color);
  painter.fillRect (graph_rect, m_plot_style.plot_background_color);

  painter.setClipRect (graph_rect);
  draw_grid (painter, visual_bounds, graph_rect);
  draw_axes (painter, visual_bounds, graph_rect);
  draw_graphs (painter, visual_bounds, graph_rect);

  painter.setClipping (false);
  painter.setPen (m_plot_style.border_pen);
  painter.drawRect (graph_rect);
}

void PlotWidget::set_graph_infos_full (const std::unordered_map<graph_type_enum_t, graph_info> &new_graph_infos, bool do_update /* = true */)
{
  m_graph_infos = new_graph_infos;
  apply_ui_graph_setting ();

  if (do_update)
    custom_update ();
}

void PlotWidget::set_graphs_visibility (std::unordered_map<graph_type_enum_t, bool> visibility_map, bool do_update /* = true */)
{
  for (auto &[curr_graph_type, curr_graph_info] : m_graph_infos)
    curr_graph_info.m_is_visible = visibility_map[curr_graph_type];

  if (do_update)
    custom_update ();
}

void PlotWidget::set_graph_samples (graph_type_enum_t graph_type, const samples &new_samples, bool do_update /* = true */)
{
  m_graph_infos[graph_type].m_samples = new_samples;

  if (do_update)
    custom_update ();
}

void PlotWidget::set_ranges (segment1d new_x_range, segment1d new_y_range, bool do_update /* = true */)
{
  math_bounds_.set (new_x_range, new_y_range);

  if (do_update)
    custom_update ();
}

void PlotWidget::set_log_update_msg (const QString &new_msg, bool do_update /* = true */)
{
  log_update_msg = new_msg;

  if (do_update)
    custom_update ();
}

void PlotWidget::custom_update ()
{
  fprintf (stdout, "%s\n", log_update_msg.toUtf8 ().constData ());
  update ();
}


void PlotWidget::draw_grid (QPainter &painter, math_bounds visual_bounds, const QRect &graph_rect) const
{
  double x_major_step = calc_grid_step (visual_bounds.x_len (), 10);
  double x_first_major = std::ceil (visual_bounds.x_min () / x_major_step) * x_major_step;
  double y_major_step = calc_grid_step (visual_bounds.y_len (), 10);
  double y_first_major = std::ceil (visual_bounds.y_min () / y_major_step) * y_major_step;

  painter.setFont (m_plot_style.grid_labels_font);
  painter.setClipping (false);

  for (double x = x_first_major; x <= visual_bounds.x_max (); x += x_major_step)
    {
      painter.setPen (m_plot_style.grid_major_pen);
      QPointF y_top = math_to_view ({x, visual_bounds.y_min ()}, visual_bounds, graph_rect);
      QPointF y_bottom = math_to_view ({x, visual_bounds.y_max ()}, visual_bounds, graph_rect);
      painter.drawLine (y_top, y_bottom);

      QString label_str = QString::number (x, 'g', 4);

      int label_width = painter.fontMetrics ().horizontalAdvance (label_str);
      int label_x = y_bottom.x () - label_width / 2;
      int label_y = graph_rect.bottom () + m_plot_style.graph_margins.bottom () / 2;

      painter.setPen (m_plot_style.grid_labels_pen);
      if (label_x >= 0 && label_x + label_width <= rect ().right ())
        painter.drawText (label_x, label_y, label_str);
    }
  for (double y = y_first_major; y <= visual_bounds.y_max (); y += y_major_step)
    {
      painter.setPen (m_plot_style.grid_major_pen);
      QPointF y_left = math_to_view ({visual_bounds.x_min (), y}, visual_bounds, graph_rect);
      QPointF y_right = math_to_view ({visual_bounds.x_max (), y}, visual_bounds, graph_rect);
      painter.drawLine (y_left, y_right);

      QString label_str = QString::number (y, 'g', 4);

      int label_width = painter.fontMetrics ().horizontalAdvance (label_str);
      int label_height = painter.fontMetrics ().height ();
      int label_x = graph_rect.left () - label_width - 8;
      int label_y = y_left.y () + label_height / 3;

      painter.setPen (m_plot_style.grid_labels_pen);
      if (label_y - label_height >= 0 && label_y <= rect ().bottom ())
        painter.drawText (label_x, label_y, label_str);
    }

  // Minor Grid
  // painter.setClipping (true);
}

void PlotWidget::draw_axes (QPainter& painter, math_bounds visual_bounds, const QRect &graph_rect) const
{
  painter.setPen (m_plot_style.axis_pen);
  painter.setClipping (true);

  double x_axis = std::clamp (0.0, visual_bounds.x_min (), visual_bounds.x_max ());
  double y_axis = std::clamp (0.0, visual_bounds.y_min (), visual_bounds.y_max ());

  painter.drawLine ( math_to_view ({visual_bounds.x_min (), y_axis}, visual_bounds, graph_rect),
                     math_to_view ({visual_bounds.x_max (), y_axis}, visual_bounds, graph_rect) );
  painter.drawLine ( math_to_view ({x_axis, visual_bounds.y_min ()}, visual_bounds, graph_rect),
                     math_to_view ({x_axis, visual_bounds.y_max ()}, visual_bounds, graph_rect) );
}

void PlotWidget::draw_graph (QPainter& painter, const graph_info &curr_graph_info, math_bounds visual_bounds, const QRect &graph_rect) const
{
  // qCDebug (appLog, "PlotWidget::draw_graph %s", curr_graph_info.m_gui_name.toStdString().c_str());
  if (!curr_graph_info.m_is_visible)
    return ;

  painter.setPen (curr_graph_info.m_pen);
  painter.setClipping (true);

  sample_data prev_sample = curr_graph_info.m_samples.m_samples[0];
  for (const auto &curr_sample : curr_graph_info.m_samples.m_samples)
    {
      painter.drawLine (math_to_view ({prev_sample.x, prev_sample.fx}, visual_bounds, graph_rect),
                        math_to_view ({curr_sample.x, curr_sample.fx}, visual_bounds, graph_rect));
      prev_sample = curr_sample;
    }
}

void PlotWidget::draw_graphs (QPainter &painter, math_bounds visual_bounds, const QRect &graph_rect) const
{
  for (const auto &[curr_graph_type, curr_graph_info] : m_graph_infos)
    {
      draw_graph (painter, curr_graph_info, visual_bounds, graph_rect);
    }
}

void PlotWidget::apply_ui_graph_setting ()
{
  for (const auto &[graph_type, graph_pen] : m_plot_style.graph_pens)
    m_graph_infos[graph_type].m_pen = graph_pen;
}
