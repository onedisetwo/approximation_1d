#include "main_window.h"

#include <QApplication>
#include <QHBoxLayout>

#include "plot_widget.h"
#include "info_widget.h"


ActionRegistry::ActionRegistry (QObject *parent) : QObject (parent)
{
  m_next_function = new QAction ("Next Function", this);
  m_next_function->setShortcut (QKeySequence (Qt::Key_0));

  m_prev_function = new QAction ("Previous Function", this);

  m_next_graph_mode = new QAction ("Next Graph Mode", this);
  m_next_graph_mode->setShortcut (QKeySequence (Qt::Key_1));

  m_prev_graph_mode = new QAction ("Previous Graph Mode", this);

  m_zoom_in = new QAction ("Zoom In", this);
  m_zoom_in->setShortcut (QKeySequence (Qt::Key_2));

  m_zoom_out = new QAction ("Zoom Out", this);
  m_zoom_out->setShortcut (QKeySequence (Qt::Key_3));

  m_n_mult_2 = new QAction ("Mult. n by 2", this);
  m_n_mult_2->setShortcut (QKeySequence (Qt::Key_4));

  m_n_divide_2 = new QAction ("Div. n by 2", this);
  m_n_divide_2->setShortcut (QKeySequence (Qt::Key_5));

  m_add_error = new QAction ("Add Error", this);
  m_add_error->setShortcut (QKeySequence (Qt::Key_6));

  m_subtract_error = new QAction ("Subtract Error", this);
  m_subtract_error->setShortcut (QKeySequence (Qt::Key_7));

  m_quit = new QAction ("Quit", this);
  m_quit->setShortcut (QKeySequence::Quit);
}


void ActionDispatcher::next_function ()
{
  command_data curr_command;
  curr_command.type = command_data::type_t::change_function;
  curr_command.id_step = 1;
  emit request_command_execution (curr_command);
}

void ActionDispatcher::prev_function ()
{
  command_data curr_command;
  curr_command.type = command_data::type_t::change_function;
  curr_command.id_step = -1;
  emit request_command_execution (curr_command);
}

void ActionDispatcher::zoom_in ()
{
  command_data curr_command;
  curr_command.type = command_data::type_t::change_zoom;
  curr_command.zoom_multiplier = 0.5;
  emit request_command_execution (curr_command);
}

void ActionDispatcher::zoom_out ()
{
  command_data curr_command;
  curr_command.type = command_data::type_t::change_zoom;
  curr_command.zoom_multiplier = 2.;
  emit request_command_execution (curr_command);
}

void ActionDispatcher::next_graph_mode ()
{
  command_data curr_command;
  curr_command.type = command_data::type_t::change_graph_mode;
  curr_command.graph_mode_step = 1;
  emit request_command_execution (curr_command);
}

void ActionDispatcher::prev_graph_mode ()
{
  command_data curr_command;
  curr_command.type = command_data::type_t::change_graph_mode;
  curr_command.graph_mode_step = -1;
  emit request_command_execution (curr_command);
}

void ActionDispatcher::n_mult_2 ()
{
  command_data curr_command;
  curr_command.type = command_data::type_t::change_n;
  curr_command.n_multiplier = 2.;
  emit request_command_execution (curr_command);
}

void ActionDispatcher::n_divide_2 ()
{
  command_data curr_command;
  curr_command.type = command_data::type_t::change_n;
  curr_command.n_multiplier = 0.5;
  emit request_command_execution (curr_command);
}

void ActionDispatcher::add_error ()
{
  command_data curr_command;
  curr_command.type = command_data::type_t::change_error;
  curr_command.err_diff = 1;
  emit request_command_execution (curr_command);
}

void ActionDispatcher::subtract_error ()
{
  command_data curr_command;
  curr_command.type = command_data::type_t::change_error;
  curr_command.err_diff = -1;
  emit request_command_execution (curr_command);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

MainWindow::MainWindow (const QString &title, QWidget *parent)
  : QMainWindow (parent), m_actions (this), m_action_dispatcher (this), m_ui_settings ()
{
  setup_ui ();
  setWindowTitle (title);
  setup_connections ();
}

QSize MainWindow::minimumSizeHint () const { return QSize (100, 100); }

QSize MainWindow::sizeHint () const { return QSize (1000, 1000); }

void MainWindow::set_initial_state (info_state init_info_state)
{
  m_info_widget->set_info_state (init_info_state);
}

void MainWindow::setup_ui ()
{
  m_central_widget = new QWidget (this);
  setCentralWidget (m_central_widget);

  QHBoxLayout *central_layout = new QHBoxLayout (m_central_widget);
  central_layout->setContentsMargins ({0, 0, 0, 0});
  central_layout->setSpacing (0);

  m_info_widget = new InfoWidget (m_central_widget, m_ui_settings);
  m_plot_widget = new PlotWidget (m_central_widget, m_ui_settings);
  central_layout->addWidget (m_info_widget);
  central_layout->addWidget (m_plot_widget);
  central_layout->setStretchFactor (m_info_widget, 0);
  central_layout->setStretchFactor (m_plot_widget, 1);

  m_tool_bar = new QMenuBar (this);
  m_tool_bar->setMaximumHeight (30);
  setMenuBar (m_tool_bar);
  setup_ui_toolbar ();
}

void MainWindow::setup_ui_toolbar ()
{
  QMenu *choose_func_menu = m_tool_bar->addMenu ("Choose Function");
  choose_func_menu->addAction (m_actions.next_function ());
  choose_func_menu->addAction (m_actions.prev_function ());

  QMenu *choose_graph_mode_menu = m_tool_bar->addMenu ("Choose Graph Mode");
  choose_graph_mode_menu->addAction (m_actions.next_graph_mode ());
  choose_graph_mode_menu->addAction (m_actions.prev_graph_mode ());

  QMenu *zoom_menu = m_tool_bar->addMenu ("Zoom");
  zoom_menu->addAction (m_actions.zoom_in ());
  zoom_menu->addAction (m_actions.zoom_out ());

  QMenu *change_n_menu = m_tool_bar->addMenu ("Change n");
  change_n_menu->addAction (m_actions.n_mult_2 ());
  change_n_menu->addAction (m_actions.n_divide_2 ());

  QMenu *change_error_menu = m_tool_bar->addMenu ("Change Error");
  change_error_menu->addAction (m_actions.add_error ());
  change_error_menu->addAction (m_actions.subtract_error ());

  m_tool_bar->addAction (m_actions.quit ());
}

void MainWindow::setup_connections ()
{
  // Actions from ActionRegistry
  connect (m_actions.next_function (), &QAction::triggered,
           &m_action_dispatcher, &ActionDispatcher::next_function);
  connect (m_actions.prev_function (), &QAction::triggered,
           &m_action_dispatcher, &ActionDispatcher::prev_function);
  connect (m_actions.zoom_in (), &QAction::triggered,
           &m_action_dispatcher, &ActionDispatcher::zoom_in);
  connect (m_actions.zoom_out (), &QAction::triggered,
           &m_action_dispatcher, &ActionDispatcher::zoom_out);
  connect (m_actions.next_graph_mode (), &QAction::triggered,
           &m_action_dispatcher, &ActionDispatcher::next_graph_mode);
  connect (m_actions.prev_graph_mode (), &QAction::triggered,
           &m_action_dispatcher, &ActionDispatcher::prev_graph_mode);
  connect (m_actions.n_mult_2 (), &QAction::triggered,
           &m_action_dispatcher, &ActionDispatcher::n_mult_2);
  connect (m_actions.n_divide_2 (), &QAction::triggered,
           &m_action_dispatcher, &ActionDispatcher::n_divide_2);
  connect (m_actions.add_error (), &QAction::triggered,
           &m_action_dispatcher, &ActionDispatcher::add_error);
  connect (m_actions.subtract_error (), &QAction::triggered,
           &m_action_dispatcher, &ActionDispatcher::subtract_error);
  connect (m_actions.quit (), &QAction::triggered,
           qApp, &QApplication::quit);
}
