#pragma once

#include <QWidget>
#include <QLabel>

#include "ui_settings.h"
#include "../states.h"

class InfoWidget : public QWidget
{
  Q_OBJECT

public:
  explicit InfoWidget (QWidget *parent, const ui_settings &new_ui_settings);

public slots:
  void set_info_state (const info_state& new_info_state);

private:
  void setup_ui ();
  void setup_connections ();

private:
  info_state m_info_state;

  QLabel *m_function_label;
  QLabel *m_x_min_label;
  QLabel *m_x_max_label;
  QLabel *m_f_abs_max_label;
  QLabel *m_interpolate_n_label;
  QLabel *m_err_weight_label;
  QLabel *m_graph_mode_label;

  const ui_settings &m_ui_settings;
};
