#include "controller.h"

#include <functional>
#include <limits>
#include <optional>
#include <unordered_map>

#include "common/enum_iterator.h"
#include "kernel/approximation.h"
#include "kernel/function_selector.h"
#include "kernel/functions.h"
#include "logging.h"
#include "states.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

void app_context::parse (int argc, char *argv[])
{
  m_metainfo.exec_name = argv[0];

  if (argc != 5)
    return set_err ("Number of arguments must be 4!");

  if (sscanf (argv[1], "%lf", &m_input_data.min_x) != 1 ||
      sscanf (argv[2], "%lf", &m_input_data.max_x) != 1 ||
      sscanf (argv[3], "%d" , &m_input_data.n) != 1 ||
      sscanf (argv[4], "%d" , &m_input_data.function_id) != 1)
    return set_err ("Incorrect format of arguments!");

  if (m_input_data.min_x > m_input_data.max_x)
    std::swap (m_input_data.min_x, m_input_data.max_x);

  if (m_input_data.max_x - m_input_data.min_x < 1.e-6)
    return set_err ("Length of interval less then 1e-6!");
  if (m_input_data.n <= 0)
    return set_err ("Number of interpolation points can't be negative!");
  if (m_input_data.function_id < 0 || m_input_data.function_id >= function_registry::COUNT)
    return set_err ("Impossible function id!");

  return set_success ();
}

QString app_context::usage_msg () const
{
  return QString ("app %1").arg (m_usage_msg);
}

void app_context::set_err (QString err_msg)
{
  m_err_msg = err_msg;
  m_parsing_ok = false;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

QString enum_to_qstring (graph_view_mode_enum_t enum_val)
{
  switch (enum_val)
    {
      case graph_view_mode_enum_t::ORIG_APPR1: return QString ("F + I1");
      case graph_view_mode_enum_t::ORIG_APPR2: return QString ("F + I2");
      case graph_view_mode_enum_t::ORIG_APPR1_APPR2: return QString ("F + I1 + I2");
      case graph_view_mode_enum_t::APPR_ERRORS: return QString ("Errors");
      case graph_view_mode_enum_t::COUNT: return QString ();
    }
  // error
  return QString ();
}

AppController::AppController (const app_metainfo &metainfo, const app_args &init_data, const size2d &plot_size, QObject *parent /* = nullptr */)
  : QObject (parent), m_metainfo (metainfo), m_stopwatch ()
{
  init (init_data, plot_size);
}

void AppController::emit_initial_data ()
{
  Q_OBJECT_CHECK

  emit graph_infos_full_changed (m_graph_infos);
  recompute_general (true, true, true);
}

void AppController::visible_graphs_samples_changed (bool do_update)
{
  Q_OBJECT_CHECK

  for (auto &[curr_graph_type, curr_graph_info] : m_graph_infos)
    if (curr_graph_info.m_is_visible)
      emit graph_samples_changed (curr_graph_type, curr_graph_info.m_samples, false);
  if (do_update)
    emit request_update ();
}

void AppController::execute_command (command_data command)
{
  switch (command.type)
    {
      case command_data::type_t::change_zoom:
        m_params.x_segment.stretch (command.zoom_multiplier);
        if (command.zoom_multiplier > 1)
          m_params.x_scale++;
        else
          m_params.x_scale--;
        return recompute_general (true, false, false);
      case command_data::type_t::change_function:
        if (command.id_step > 0)
          m_params.func_selector.next ();
        if (command.id_step < 0)
          m_params.func_selector.prev ();
        return recompute_general (true, false, false);
      case command_data::type_t::change_n:
        {
          int prev_interpolate_n = m_params.interpolate_n;
          m_params.interpolate_n *= command.n_multiplier;
          if (m_params.interpolate_n < 5)
            m_params.interpolate_n = 5;
          if (do_draw_interpolation1 (prev_interpolate_n) ==
              do_draw_interpolation1 (m_params.interpolate_n))
            return recompute_general (true, false, false);
          else
            return recompute_general (true, true, false);
          return ;
        }
      case command_data::type_t::change_error:
        m_params.err_weight += command.err_diff;
        return recompute_general (true, false, false);
      case command_data::type_t::change_graph_mode:
        if (command.graph_mode_step > 0)
          m_params.graph_mode_iter.next ();
        if (command.graph_mode_step < 0)
          m_params.graph_mode_iter.prev ();
        return recompute_general (false, true, false);
      case command_data::type_t::COUNT:
        break;
    }
  // error
  return ;
}

void AppController::set_plot_widget_size (size2d new_size)
{
  m_params.plot_size = new_size;
  return recompute_general (false, false, true);
}

void AppController::init (const app_args &init_data, const size2d &plot_size)
{
  m_params.x_segment = {init_data.min_x, init_data.max_x};
  m_params.interpolate_n = (init_data.n < 5 ? 5 : init_data.n);
  m_params.func_selector.set_id (init_data.function_id);
  m_params.plot_size = plot_size;

  init_graph_infos ();

  emit graph_infos_full_changed (m_graph_infos);
}

void AppController::init_graph_infos ()
{
  m_graph_infos[graph_type_enum_t::original_function].m_gui_name = "f(x) = " + m_params.func_selector.expr ();
  m_graph_infos[graph_type_enum_t::interpolation1].m_gui_name = "Approximation 1";
  m_graph_infos[graph_type_enum_t::interpolation2].m_gui_name = "Approximation 2";
  m_graph_infos[graph_type_enum_t::error_graph1].m_gui_name = "Diff with Approximation 1";
  m_graph_infos[graph_type_enum_t::error_graph2].m_gui_name = "Diff with Approximation 2";
}

void AppController::apply_visibility_map (const graph_visibility_map_t &visibility_map)
{
  for (auto &[curr_graph_type, curr_graph_info] : m_graph_infos)
    curr_graph_info.m_is_visible = visibility_map.at (curr_graph_type);
}

samples AppController::build_approx_samples ()
{
  return functions::get_regular_samples_on_segment (m_params.func_selector, m_params.x_segment, m_params.interpolate_n, m_params.err_weight);
}

// method_num = 1, 2 for approx1 and approx2. Or 0 for both
void AppController::recompute_approximations_impl (std::optional<std::reference_wrapper<samples>> approx_samples, int method_num)
{
  if (method_num < 0 || method_num > 2)
    return ;
  samples tmp_samples;
  if (!approx_samples)
    {
      // TODO: wtf with references
      tmp_samples = build_approx_samples ();
      approx_samples = tmp_samples;
    }
  if ((method_num == 0 || method_num == 1) && do_draw_interpolation1 (m_params.interpolate_n))
    approx1 = m_newton_method.build (approx_samples->get ());
  if (method_num == 0 || method_num == 2)
    approx2 = m_bessel_method.build (approx_samples->get ());
}

void AppController::recompute_graph_samples_impl (graph_type_enum_t graph_type)
{
  switch (graph_type)
    {
      case graph_type_enum_t::original_function:
        m_graph_infos[graph_type_enum_t::original_function].m_gui_name = "f(x) = " + m_params.func_selector.expr ();
        m_graph_infos[graph_type_enum_t::original_function].m_samples = //TODO: display weight in the same point as in interpolation
            functions::get_regular_samples_on_segment (m_params.func_selector, m_params.x_segment, m_params.plot_size.width + 1, m_params.err_weight);
        return ;
      case graph_type_enum_t::interpolation1:
        m_graph_infos[graph_type_enum_t::interpolation1].m_samples =
            functions::get_regular_samples_on_segment (*approx1, m_params.x_segment, m_params.plot_size.width + 1, m_params.err_weight);
        return ;
      case graph_type_enum_t::interpolation2:
        m_graph_infos[graph_type_enum_t::interpolation2].m_samples =
            functions::get_regular_samples_on_segment (*approx2, m_params.x_segment, m_params.plot_size.width + 1, m_params.err_weight);
        return ;
      case graph_type_enum_t::error_graph1:
        {
          function_composition err_evaluator1 {approx1.get (), &m_params.func_selector, function_composition_mode_enum_t::abs_diff};
          m_graph_infos[graph_type_enum_t::error_graph1].m_samples =
              functions::get_regular_samples_on_segment (err_evaluator1, m_params.x_segment, m_params.plot_size.width + 1);
          return ;
        }
      case graph_type_enum_t::error_graph2:
        {
          function_composition err_evaluator2 {approx2.get (), &m_params.func_selector, function_composition_mode_enum_t::abs_diff};
          m_graph_infos[graph_type_enum_t::error_graph2].m_samples =
              functions::get_regular_samples_on_segment (err_evaluator2, m_params.x_segment, m_params.plot_size.width + 1);
          return ;
        }
      case graph_type_enum_t::COUNT:
        break;
    }
  // error
  return ;
}

void AppController::recompute_approximations ()
{
  auto recompute_both_approximations = [this] () -> void {
    if (approx1 && approx2)
      return ;
    samples approx_samples = build_approx_samples ();
    if (!approx1)
      recompute_approximations_impl (approx_samples, 1);
    if (!approx2)
      recompute_approximations_impl (approx_samples, 2);
    return ;
  };

  switch (m_params.graph_mode_iter.get_enum ())
    {
      case graph_view_mode_enum_t::ORIG_APPR1:
        return !approx1 ? recompute_approximations_impl (std::nullopt, 1) : VOID;
      case graph_view_mode_enum_t::ORIG_APPR2:
        return !approx2 ? recompute_approximations_impl (std::nullopt, 2) : VOID;
      case graph_view_mode_enum_t::ORIG_APPR1_APPR2:
        return recompute_both_approximations ();
      case graph_view_mode_enum_t::APPR_ERRORS:
        return recompute_both_approximations ();
      case graph_view_mode_enum_t::COUNT:
        break;
    }
  // error
  return ;
}

void AppController::recompute_visibility_map ()
{
  m_graph_visibility = create_visibility_map (m_params.graph_mode_iter.get_enum ());
  apply_visibility_map (m_graph_visibility);
}

void AppController::recompute_graph_samples ()
{
  for (auto &[curr_graph_type, curr_graph_info] : m_graph_infos)
    if (curr_graph_info.m_is_visible && curr_graph_info.empty ())
      recompute_graph_samples_impl (curr_graph_type);
}

void AppController::recompute_general (bool changed_approximations, bool changed_visibility, bool changed_size)
{
  if (!changed_approximations && !changed_visibility && !changed_size)
    return ;
  if (changed_approximations)
    {
      clear_approximations ();
    }
  if (changed_visibility)
    {
      clear_graph_visibility ();
      recompute_visibility_map ();
    }
  if (changed_approximations || changed_size)
    clear_graph_samples ();

  stopwatch_cpu curr_stopwatch {};
  if (changed_approximations || changed_visibility)
    recompute_approximations ();
  recompute_graph_samples ();
  double elapsed = curr_stopwatch.get_sec ();

  segment1d new_y_range = collect_y_range_from_visible_graphs ();
  m_params.visible_f_abs_max = new_y_range.get_max_abs ();

  emit ranges_changed (m_params.x_segment, new_y_range, false);
  if (changed_visibility)
    emit graphs_visibility_changed (m_graph_visibility, false);
  emit visible_graphs_samples_changed (false);
  emit log_update_msg_changed (create_log_update_msg (elapsed), true);
  emit info_state_changed (create_info_state ());
}

void AppController::clear_approximations ()
{
  if (approx1)
    {
      approx1.reset ();
      qCDebug (appLog, "Cleared approx1");
    }
  if (approx2)
    {
      approx2.reset ();
      qCDebug (appLog, "Cleared approx2");
    }
}

void AppController::clear_graph_visibility ()
{
  for (auto &[curr_graph_type, curr_graph_info] : m_graph_infos)
    curr_graph_info.m_is_visible = false;
}

void AppController::clear_graph_samples ()
{
  for (auto &[curr_graph_type, curr_graph_info] : m_graph_infos)
    curr_graph_info.clear_samples ();
}

void AppController::clear_data_graph ()
{
  for (auto &[curr_graph_type, curr_graph_info] : m_graph_infos)
    curr_graph_info.clear_data ();
}

void AppController::clear_data_full ()
{
  clear_data_graph ();
  clear_approximations ();
}

segment1d AppController::collect_y_range_from_visible_graphs () const
{
  segment1d res_y_range;
  res_y_range.init_for_comparison ();
  for (auto &[curr_graph_type, curr_graph_info] : m_graph_infos)
    if (curr_graph_info.m_is_visible)
      res_y_range.expand_segment (curr_graph_info.m_samples.m_f_range);
  return res_y_range;
}

double AppController::get_visible_f_abs_max () const
{
  double res = std::numeric_limits<double>::min ();
  for (const auto &[curr_graph_type, curr_graph_info] : m_graph_infos)
    if (curr_graph_info.m_is_visible)
      res = std::max (res, curr_graph_info.m_samples.get_max_f_abs ());
  return res;
}

std::unordered_map<graph_type_enum_t, bool> AppController::create_visibility_map (graph_view_mode_enum_t graph_view_mode) const
{
  std::unordered_map<graph_type_enum_t, bool> visibility_map;
  for (enum_iterator<graph_type_enum_t> view_mode_it = view_mode_it.begin(); view_mode_it != view_mode_it.end(); ++view_mode_it)
    visibility_map[view_mode_it.get_enum ()] = false;
  bool do_draw_interpolation1_val = do_draw_interpolation1 (m_params.interpolate_n);
  switch (graph_view_mode)
    {
      case graph_view_mode_enum_t::ORIG_APPR1:
        visibility_map[graph_type_enum_t::original_function] = true;
        visibility_map[graph_type_enum_t::interpolation1] = do_draw_interpolation1_val;
        return visibility_map;
      case graph_view_mode_enum_t::ORIG_APPR2:
        visibility_map[graph_type_enum_t::original_function] = true;
        visibility_map[graph_type_enum_t::interpolation2] = true;
        return visibility_map;
      case graph_view_mode_enum_t::ORIG_APPR1_APPR2:
        visibility_map[graph_type_enum_t::original_function] = true;
        visibility_map[graph_type_enum_t::interpolation1] = do_draw_interpolation1_val;
        visibility_map[graph_type_enum_t::interpolation2] = true;
        return visibility_map;
      case graph_view_mode_enum_t::APPR_ERRORS:
        visibility_map[graph_type_enum_t::error_graph1] = do_draw_interpolation1_val;
        visibility_map[graph_type_enum_t::error_graph2] = true;
        return visibility_map;
      case graph_view_mode_enum_t::COUNT:
        return visibility_map;
    }
  // error
  return visibility_map;
}

info_state AppController::create_info_state () const
{
  info_state new_info_state;
  new_info_state.function_formula = m_params.func_selector.expr ();
  new_info_state.min_x = m_params.x_segment.left_end;
  new_info_state.max_x = m_params.x_segment.right_end;
  new_info_state.f_abs_max = m_params.visible_f_abs_max; // need to be calculated outside of the functions
  new_info_state.interpolate_n = m_params.interpolate_n;
  new_info_state.err_weight = m_params.err_weight;
  new_info_state.graph_mode = enum_to_qstring (m_params.graph_mode_iter.get_enum ());
  return new_info_state;
}

QString AppController::create_log_update_msg (double elapsed) const
{
  return QString::asprintf (
      "%s : Task1 = %d Task2 = %d : k = %d; m = %d; s = %d; n = %d; p = %d; max = %e; elapsed = %.2f",
      m_metainfo.exec_name, m_metainfo.method1_num, m_metainfo.method2_num, m_params.func_selector.id (),
      m_params.graph_mode_iter.get_value (), m_params.x_scale, m_params.interpolate_n, m_params.err_weight,
      m_params.visible_f_abs_max, elapsed);
}

bool AppController::do_draw_interpolation1 (int interpolate_n)
{
  return interpolate_n <= 50;
}
