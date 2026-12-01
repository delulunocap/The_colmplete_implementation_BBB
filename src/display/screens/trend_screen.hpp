#pragma once

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QComboBox>
#include <memory>

namespace services {
class HistoryService;
}

namespace display {
namespace screens {

class TrendScreen : public QWidget {
  Q_OBJECT

public:
  explicit TrendScreen(
    std::shared_ptr<services::HistoryService> history_service,
    QWidget* parent = nullptr);

  ~TrendScreen();

private slots:
  void on_time_range_changed(const QString& range);
  void on_sensor_changed(const QString& sensor);
  void refresh_chart();

private:
  void setup_ui();
  void setup_connections();

  std::shared_ptr<services::HistoryService> history_service_;
  QComboBox* sensor_combo_;
  QComboBox* range_combo_;
  QLabel* chart_label_;
};

} // namespace screens
} // namespace display
