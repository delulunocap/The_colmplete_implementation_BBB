#include "configuration_screen.hpp"
#include "../../services/configuration_service.hpp"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QSpinBox>
#include <QComboBox>
#include <QPushButton>
#include <QFormLayout>

namespace display {
namespace screens {

ConfigurationScreen::ConfigurationScreen(
    std::shared_ptr<services::ConfigurationService> config_service,
    QWidget* parent)
    : QWidget(parent),
      config_service_(config_service) {

  setup_ui();
  setup_connections();
}

ConfigurationScreen::~ConfigurationScreen() {
}

void ConfigurationScreen::setup_ui() {
  QVBoxLayout* main_layout = new QVBoxLayout(this);

  // Title
  QLabel* title = new QLabel("Configuration");
  title->setStyleSheet("font-size: 20px; font-weight: bold;");
  main_layout->addWidget(title);

  // Tab widget for different configuration sections
  tab_widget_ = new QTabWidget();

  // Sensors tab
  QWidget* sensors_tab = new QWidget();
  QVBoxLayout* sensors_layout = new QVBoxLayout(sensors_tab);

  QLabel* sensors_label = new QLabel("Manage Sensors");
  sensors_label->setStyleSheet("font-weight: bold;");
  sensors_layout->addWidget(sensors_label);

  QPushButton* add_sensor_btn = new QPushButton("Add Sensor");
  add_sensor_btn->setMinimumHeight(44);
  connect(add_sensor_btn, &QPushButton::clicked, this, &ConfigurationScreen::on_sensor_add);
  sensors_layout->addWidget(add_sensor_btn);

  sensors_layout->addStretch();
  tab_widget_->addTab(sensors_tab, "Sensors");

  // Outputs tab
  QWidget* outputs_tab = new QWidget();
  QVBoxLayout* outputs_layout = new QVBoxLayout(outputs_tab);

  QLabel* outputs_label = new QLabel("Manage Outputs");
  outputs_label->setStyleSheet("font-weight: bold;");
  outputs_layout->addWidget(outputs_label);

  QPushButton* add_output_btn = new QPushButton("Add Output");
  add_output_btn->setMinimumHeight(44);
  connect(add_output_btn, &QPushButton::clicked, this, &ConfigurationScreen::on_output_add);
  outputs_layout->addWidget(add_output_btn);

  outputs_layout->addStretch();
  tab_widget_->addTab(outputs_tab, "Outputs");

  // Rules tab
  QWidget* rules_tab = new QWidget();
  QVBoxLayout* rules_layout = new QVBoxLayout(rules_tab);

  QLabel* rules_label = new QLabel("Manage Rules");
  rules_label->setStyleSheet("font-weight: bold;");
  rules_layout->addWidget(rules_label);

  QPushButton* add_rule_btn = new QPushButton("Add Rule");
  add_rule_btn->setMinimumHeight(44);
  connect(add_rule_btn, &QPushButton::clicked, this, &ConfigurationScreen::on_rule_add);
  rules_layout->addWidget(add_rule_btn);

  rules_layout->addStretch();
  tab_widget_->addTab(rules_tab, "Rules");

  // Settings tab
  QWidget* settings_tab = new QWidget();
  QFormLayout* settings_layout = new QFormLayout(settings_tab);

  QLabel* polling_label = new QLabel("Polling Interval (ms):");
  QSpinBox* polling_spin = new QSpinBox();
  polling_spin->setRange(100, 60000);
  polling_spin->setValue(1000);
  polling_spin->setMinimumHeight(44);
  settings_layout->addRow(polling_label, polling_spin);

  QLabel* retention_label = new QLabel("Retention (days):");
  QSpinBox* retention_spin = new QSpinBox();
  retention_spin->setRange(1, 3650);
  retention_spin->setValue(30);
  retention_spin->setMinimumHeight(44);
  settings_layout->addRow(retention_label, retention_spin);

  QLabel* log_level_label = new QLabel("Logging Level:");
  QComboBox* log_level_combo = new QComboBox();
  log_level_combo->addItems({"DEBUG", "INFO", "WARNING", "ERROR"});
  log_level_combo->setMinimumHeight(44);
  settings_layout->addRow(log_level_label, log_level_combo);

  settings_layout->addStretch();

  QPushButton* save_settings_btn = new QPushButton("Save Settings");
  save_settings_btn->setMinimumHeight(44);
  connect(save_settings_btn, &QPushButton::clicked, this, &ConfigurationScreen::on_setting_save);
  settings_layout->addRow(save_settings_btn);

  tab_widget_->addTab(settings_tab, "Settings");

  main_layout->addWidget(tab_widget_, 1);
}

void ConfigurationScreen::setup_connections() {
  // Connections set up in setup_ui
}

void ConfigurationScreen::on_sensor_add() {
  // Show sensor add dialog (in production)
}

void ConfigurationScreen::on_output_add() {
  // Show output add dialog (in production)
}

void ConfigurationScreen::on_rule_add() {
  // Show rule add dialog (in production)
}

void ConfigurationScreen::on_setting_save() {
  // Save settings via config_service_
}

} // namespace screens
} // namespace display
