#pragma once

#include <QWidget>
#include <QVBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QListWidget>
#include <memory>

namespace services {
class AlarmService;
}

namespace display {
namespace screens {

class AlarmScreen : public QWidget {
  Q_OBJECT

public:
  explicit AlarmScreen(
    std::shared_ptr<services::AlarmService> alarm_service,
    QWidget* parent = nullptr);

  ~AlarmScreen();

private slots:
  void on_alarm_raised();
  void on_alarm_acknowledged();
  void on_alarm_cleared();
  void on_acknowledge_clicked();
  void on_clear_clicked();
  void refresh_alarms();

private:
  void setup_ui();
  void setup_connections();
  void start_alarm_animation();

  std::shared_ptr<services::AlarmService> alarm_service_;
  QListWidget* active_alarms_list_;
  QListWidget* acknowledged_alarms_list_;
  QLabel* alarm_count_label_;
  QPushButton* acknowledge_btn_;
  QPushButton* clear_btn_;
  bool is_flashing_ = false;
};

} // namespace screens
} // namespace display
