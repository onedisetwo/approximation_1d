#include <QApplication>
#include <QMessageBox>

#include "controller.h"
#include "gui/main_window.h"
#include "gui/info_widget.h"
#include "gui/plot_widget.h"
#include "logging.h"

#define FPE_ON

#ifdef FPE_ON
#include <fenv.h>
int feenableexcept (int excepts);
int fedisableexcept (int excepts);
int fegetexcept (void);
#endif  // FPE_ON

namespace
{
void show_parsing_error (const app_context &curr_app_arguments)
{
  QString message_box_text;
  message_box_text += "Incorrect command line arguments!\n";
  message_box_text += "Error message: " + curr_app_arguments.err_msg () + "\n";
  message_box_text += "Usage: " + curr_app_arguments.usage_msg () + "\n";

  QMessageBox::critical (nullptr, "Usage error", message_box_text);
}

void setup_connections (const AppController &curr_app_controller, const MainWindow &curr_main_window)
{
  QObject::connect (curr_main_window.get_action_dispatcher_ptr (), &ActionDispatcher::request_command_execution,
                    &curr_app_controller, &AppController::execute_command);
  QObject::connect (&curr_app_controller, &AppController::info_state_changed,
                    curr_main_window.get_info_widget_ptr (), &InfoWidget::set_info_state);

  // AppController -> PlotWidget
  QObject::connect (&curr_app_controller, &AppController::graph_infos_full_changed,
                    curr_main_window.get_plot_widget_ptr (), &PlotWidget::set_graph_infos_full);
  QObject::connect (&curr_app_controller, &AppController::graphs_visibility_changed,
                    curr_main_window.get_plot_widget_ptr (), &PlotWidget::set_graphs_visibility);
  QObject::connect (&curr_app_controller, &AppController::graph_samples_changed,
                    curr_main_window.get_plot_widget_ptr (), &PlotWidget::set_graph_samples);
  QObject::connect (&curr_app_controller, &AppController::ranges_changed,
                    curr_main_window.get_plot_widget_ptr (), &PlotWidget::set_ranges);
  QObject::connect (&curr_app_controller, &AppController::request_update,
                    curr_main_window.get_plot_widget_ptr (), &PlotWidget::custom_update);
  QObject::connect (&curr_app_controller, &AppController::log_update_msg_changed,
                    curr_main_window.get_plot_widget_ptr (), &PlotWidget::set_log_update_msg);

  // PlotWidget -> AppController
  QObject::connect (curr_main_window.get_plot_widget_ptr (), &PlotWidget::plot_widget_size_changed,
                    &curr_app_controller, &AppController::set_plot_widget_size);
}
}

int main (int argc, char *argv[])
{
#ifdef FPE_ON
  feenableexcept (FE_DIVBYZERO | FE_INVALID | FE_OVERFLOW | FE_UNDERFLOW);
#endif  // FPE_ON

  QApplication app (argc, argv);

  QLoggingCategory::setFilterRules(
      "app.debug=true"
  );

  qCDebug (appLog, "test debug msg from main");

  app_context curr_app_arguments (argc, argv);
  if (!curr_app_arguments.is_valid ())
    {
      show_parsing_error (curr_app_arguments);
      return -1;
    }

  MainWindow main_window {curr_app_arguments.metainfo ().app_name};
  AppController app_controller {curr_app_arguments.metainfo (), curr_app_arguments.input_data (), main_window.get_plot_widget_ptr ()->get_plot_size ()};

  setup_connections (app_controller, main_window);
  app_controller.emit_initial_data ();

  main_window.show ();
  app.exec ();
  return 0;
}
