#include "info_widget.h"

#include <QFormLayout>

InfoWidget::InfoWidget (QWidget *parent, const ui_settings &new_ui_settings)
    : QWidget (parent), m_ui_settings (new_ui_settings)
{
  setup_ui ();
  setup_connections ();
}

void InfoWidget::set_info_state (const info_state& new_info_state)
{
  m_info_state = new_info_state;
  m_function_label->setText (m_info_state.function_formula);
  m_x_min_label->setText (QString::number (m_info_state.min_x));
  m_x_max_label->setText (QString::number (m_info_state.max_x));
  m_f_abs_max_label->setText (QString::number (m_info_state.f_abs_max, 'e', 4));
  m_interpolate_n_label->setText (QString::number (m_info_state.interpolate_n));
  m_err_weight_label->setText (QString::number (m_info_state.err_weight));
  m_graph_mode_label->setText (m_info_state.graph_mode);
}

void InfoWidget::setup_ui ()
{
  setFixedWidth (200);

  m_function_label = new QLabel ("-", this);
  m_x_min_label = new QLabel ("-", this);
  m_x_max_label = new QLabel ("-", this);
  m_f_abs_max_label = new QLabel ("-", this);
  m_interpolate_n_label = new QLabel ("-", this);
  m_err_weight_label = new QLabel ("-", this);
  m_graph_mode_label = new QLabel ("-", this);

  QFormLayout *form_layout = new QFormLayout (this);
  form_layout->setFormAlignment (Qt::AlignLeft | Qt::AlignTop);
  form_layout->setLabelAlignment (Qt::AlignRight);
  form_layout->setVerticalSpacing   (2);
  form_layout->setHorizontalSpacing (8);

  form_layout->addRow ("Function:", m_function_label);
  form_layout->addRow ("x_min:", m_x_min_label);
  form_layout->addRow ("x_max:", m_x_max_label);
  form_layout->addRow ("F_abs_max:", m_f_abs_max_label);
  form_layout->addRow ("Interpolation N:", m_interpolate_n_label);
  form_layout->addRow ("Error Weight:", m_err_weight_label);
  form_layout->addRow ("Graph Mode:", m_graph_mode_label);

  // setAutoFillBackground (true);
  // QPalette pal = palette ();
  // pal.setColor (QPalette::Window, m_ui_settings.background_color);
  // pal.setColor (QPalette::WindowText, m_ui_settings.info_text_color);
  // setPalette (pal);

  // QString qss = QString {
  //   "InfoWidget {"
  //   " background-color: %1;"
  //   "}"
  // }.arg (m_ui_settings.background_color.name ());
  // setStyleSheet (qss);
}

void InfoWidget::setup_connections ()
{

}