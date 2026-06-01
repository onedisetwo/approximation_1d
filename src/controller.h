#pragma once

#include <memory>
#include <optional>
#include <unordered_map>

#include "common/enum_iterator.h"
#include "common/geometry.h"
#include "common/m_time.h"
#include "kernel/approximation.h"
#include "kernel/function_selector.h"
#include "kernel/functions.h"
#include "states.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

struct app_metainfo
{
  const char *exec_name = nullptr;
  const QString app_name = "Approximation of 1D functions";
  const QString app_author = "onedisetwo";

  const int method1_num = 2;
  const int method2_num = 21;
};

struct app_args
{
  double min_x{}; // left border
  double max_x{}; // right border
  int n{}; // interpolation points
  int function_id{}; // function id
};

class app_context
{
public:
  app_context (int argc, char* argv[]) { parse (argc, argv); }

  const app_metainfo &metainfo () const { return m_metainfo; }
  const app_args &input_data () const { return m_input_data; }
  [[nodiscard]] bool is_valid () const { return m_parsing_ok; }
  QString err_msg () const { return m_err_msg; }
  QString usage_msg () const;

private:
  void parse (int argc, char *argv[]);
  void set_success () { m_parsing_ok = true; }
  void set_err (QString err_msg);

private:
  app_metainfo m_metainfo;
  app_args m_input_data;

  bool m_parsing_ok = false;
  QString m_err_msg;
  const char *m_usage_msg = "<min_x> <max_x> <interpolate_n> <func_id>";
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

enum class graph_view_mode_enum_t
{
  ORIG_APPR1,
  ORIG_APPR2,
  ORIG_APPR1_APPR2,
  APPR_ERRORS,

  COUNT,
};

QString enum_to_qstring (graph_view_mode_enum_t enum_val);

struct app_state
{
  // user dependent parameters
  segment1d x_segment; // initialized at start
  int interpolate_n; // initialized at start
  int err_weight {0}; // not required in initialization
  function_selector func_selector; // initialized at start
  enum_iterator<graph_view_mode_enum_t> graph_mode_iter {graph_view_mode_enum_t::ORIG_APPR1}; // not required in initialization

  size2d plot_size; // updated from gui

  // inner parameters
  double visible_f_abs_max; // calculated
  int x_scale {0};
};

class AppController : public QObject
{
  Q_OBJECT

  using graph_visibility_map_t = std::unordered_map<graph_type_enum_t, bool>;
  using graph_info_map_t = std::unordered_map<graph_type_enum_t, graph_info>;

public:
  AppController () = delete;
  AppController (const app_metainfo &metainfo, const app_args &init_data, const size2d &plot_size, QObject *parent = nullptr);

  info_state get_info_state () const { return create_info_state (); }

signals:
  // InfoWidget signals
  void info_state_changed (const info_state& new_info_state);

  // GraphWidget signals
  void graph_infos_full_changed (const graph_info_map_t &new_graph_infos, bool do_update = true);

  void graphs_visibility_changed (graph_visibility_map_t visibility_map, bool do_update = true);
  void graph_samples_changed (graph_type_enum_t graph_type, const samples &new_samples, bool do_update = true);
  void ranges_changed (segment1d new_x_range, segment1d new_y_range, bool do_update = true);

  void log_update_msg_changed (const QString &new_msg, bool do_update = true);
  void request_update ();

public: // Custom pseudo-signals
  void emit_initial_data ();
  void visible_graphs_samples_changed (bool do_update);

public slots:
  void execute_command (command_data command);
  void set_plot_widget_size (size2d new_size);

private:
  void init (const app_args &init_data, const size2d &plot_size);
  void init_graph_infos ();

  // helpers for recomputing
  void apply_visibility_map (const graph_visibility_map_t &visibility_map);
  samples build_approx_samples ();
  void recompute_approximations_impl (std::optional<std::reference_wrapper<samples>> approx_samples, int method_num);
  void recompute_graph_samples_impl (graph_type_enum_t graph_type);

  void recompute_approximations (); // dependent on current graph_mode
  void recompute_visibility_map ();
  void recompute_graph_samples ();

  void recompute_general (bool changed_approximations, bool changed_visibility, bool changed_size);

  void clear_approximations ();
  void clear_graph_visibility ();
  void clear_graph_samples ();
  void clear_data_graph ();
  void clear_data_full ();

  segment1d collect_y_range_from_visible_graphs () const;
  double get_visible_f_abs_max () const;
  graph_visibility_map_t create_visibility_map (graph_view_mode_enum_t graph_view_mode) const;
  info_state create_info_state () const;
  QString create_log_update_msg (double elapsed) const;

  static bool do_draw_interpolation1 (int interpolate_n);

private:
  const app_metainfo m_metainfo;
  app_state m_params;

  stopwatch_global m_stopwatch;

  graph_info_map_t m_graph_infos;
  graph_visibility_map_t m_graph_visibility;

  bessel_method m_bessel_method;
  newton_method m_newton_method;

  std::unique_ptr<approximation_result_base> approx1;
  std::unique_ptr<approximation_result_base> approx2;
};