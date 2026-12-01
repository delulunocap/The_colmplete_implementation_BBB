#pragma once

#include <QWidget>
#include <QGridLayout>
#include <QLabel>
#include <QScrollArea>
#include <memory>
#include <map>

namespace services {
class MonitoringService;
}

namespace display {
namespace screens {

class SensorCard : public QWidget {
  Q_OBJECT

public:
  explicit SensorCard(const std::string& sensor_id, QWidget* parent = nullptr);
  void update_reading(float value, const std::string& status);

private:
  QLabel* value_label_;
  QLabel* status_label_;
  QLabel* time_label_;
  std::string sensor_id_;
};

class SensorDashboardScreen : public QWidget {
  Q_OBJECT

public:
  explicit SensorDashboardScreen(
    std::shared_ptr<services::MonitoringService> monitoring_service,
    QWidget* parent = nullptr);

  ~SensorDashboardScreen();

private slots:
  void on_sensor_reading_updated();
  void refresh_sensors();

private:
  void setup_ui();
  void setup_connections();

  std::shared_ptr<services::MonitoringService> monitoring_service_;
  QGridLayout* grid_layout_;
  QScrollArea* scroll_area_;
  std::map<std::string, SensorCard*> sensor_cards_;
};

} // namespace screens
} // namespace display
