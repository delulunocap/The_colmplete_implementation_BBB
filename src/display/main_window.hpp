#pragma once

#include <QMainWindow>
#include <QStackedWidget>
#include <QLabel>
#include <memory>

namespace application {
class ReadModel;
}

namespace services {
class MonitoringService;
class AlarmService;
class ControlService;
class DiagnosticsService;
}

namespace display {

class MainWindow : public QMainWindow {
  Q_OBJECT

public:
  explicit MainWindow(
    std::shared_ptr<services::MonitoringService> monitoring_service,
    std::shared_ptr<services::AlarmService> alarm_service,
    std::shared_ptr<services::ControlService> control_service,
    std::shared_ptr<services::DiagnosticsService> diagnostics_service,
    std::shared_ptr<application::ReadModel> read_model,
    QWidget* parent = nullptr);

  ~MainWindow();

protected:
  void closeEvent(QCloseEvent* event) override;

private slots:
  void on_sensor_updated();
  void on_alarm_raised();
  void on_alarm_cleared();
  void on_output_state_changed();
  void on_diagnostics_updated();
  void on_navigation_home();
  void on_navigation_sensors();
  void on_navigation_alarms();
  void on_navigation_outputs();
  void on_navigation_diagnostics();
  void on_navigation_settings();

private:
  void setup_ui();
  void setup_connections();
  void setup_timer();

  QStackedWidget* stack_widget_;
  QLabel* status_bar_label_;
  std::shared_ptr<services::MonitoringService> monitoring_service_;
  std::shared_ptr<services::AlarmService> alarm_service_;
  std::shared_ptr<services::ControlService> control_service_;
  std::shared_ptr<services::DiagnosticsService> diagnostics_service_;
  std::shared_ptr<application::ReadModel> read_model_;
};

} // namespace display
