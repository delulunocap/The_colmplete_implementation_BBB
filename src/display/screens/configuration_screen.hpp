#pragma once

#include <QWidget>
#include <QTabWidget>
#include <memory>

namespace services {
class ConfigurationService;
}

namespace display {
namespace screens {

class ConfigurationScreen : public QWidget {
  Q_OBJECT

public:
  explicit ConfigurationScreen(
    std::shared_ptr<services::ConfigurationService> config_service,
    QWidget* parent = nullptr);

  ~ConfigurationScreen();

private slots:
  void on_sensor_add();
  void on_output_add();
  void on_rule_add();
  void on_setting_save();

private:
  void setup_ui();
  void setup_connections();

  std::shared_ptr<services::ConfigurationService> config_service_;
  QTabWidget* tab_widget_;
};

} // namespace screens
} // namespace display
