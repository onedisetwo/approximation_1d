#pragma once

#include <QWidget>
#include <QMainWindow>
#include <QMenuBar>

#include "../states.h"
#include "ui_settings.h"

class PlotWidget;
class InfoWidget;

class ActionRegistry : public QObject
{
  Q_OBJECT

public:
  explicit ActionRegistry (QObject *parent = nullptr);

  QAction *next_function () const { return m_next_function; }
  QAction *prev_function () const { return m_prev_function; }
  QAction *next_graph_mode () const { return m_next_graph_mode; }
  QAction *prev_graph_mode () const { return m_prev_graph_mode; }
  QAction *zoom_in () const { return m_zoom_in; }
  QAction *zoom_out () const { return m_zoom_out; }
  QAction *n_mult_2 () const { return m_n_mult_2; }
  QAction *n_divide_2 () const { return m_n_divide_2; }
  QAction *add_error () const { return m_add_error; }
  QAction *subtract_error () const { return m_subtract_error; }
  QAction *quit () const { return m_quit; }

private:
  QAction *m_next_function;
  QAction *m_prev_function;
  QAction *m_next_graph_mode;
  QAction *m_prev_graph_mode;
  QAction *m_zoom_in;
  QAction *m_zoom_out;
  QAction *m_n_mult_2;
  QAction *m_n_divide_2;
  QAction *m_add_error;
  QAction *m_subtract_error;
  QAction *m_quit;
};

class ActionDispatcher : public QObject
{
  Q_OBJECT

public:
  explicit ActionDispatcher (QObject *parent = nullptr)
    : QObject (parent) {}

public slots:
  void next_function ();
  void prev_function ();
  void zoom_in ();
  void zoom_out ();
  void next_graph_mode ();
  void prev_graph_mode ();
  void n_mult_2 ();
  void n_divide_2 ();
  void add_error ();
  void subtract_error ();

signals:
  void request_command_execution (command_data command);
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

class MainWindow : public QMainWindow
{
  Q_OBJECT

public:
  explicit MainWindow (const QString &title, QWidget* parent = nullptr);

  QSize minimumSizeHint () const;
  QSize sizeHint () const;

  void set_initial_state (info_state init_info_state);
  const ActionDispatcher *get_action_dispatcher_ptr () const { return &m_action_dispatcher; }
  const InfoWidget *get_info_widget_ptr () const { return m_info_widget; }
  const PlotWidget *get_plot_widget_ptr () const { return m_plot_widget; }

private:
  void setup_ui ();
  void setup_ui_toolbar ();
  void setup_connections ();

private:
  QWidget *m_central_widget;

  InfoWidget *m_info_widget;
  PlotWidget *m_plot_widget;
  QMenuBar *m_tool_bar;

  const ActionRegistry m_actions;
  const ActionDispatcher m_action_dispatcher;

  const ui_settings m_ui_settings;
};
