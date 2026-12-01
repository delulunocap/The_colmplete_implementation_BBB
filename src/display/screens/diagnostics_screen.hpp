#pragma once

#include <QWidget>
#include <QLabel>
#include <QProgressBar>
#include <memory>

namespace services {
class DiagnosticsService;
}

namespace display {
namespace screens {

class DiagnosticsScreen : public QWidget {
  Q_OBJECT

public:
  explicit DiagnosticsScreen(
    std::shared_ptr<services::DiagnosticsService> diagnostics_service,
    QWidget* parent = nullptr);

  ~DiagnosticsScreen();

private slots:
  void update_metrics();

private:
  void setup_ui();
  void setup_connections();
  QColor get_health_color(float percentage);

  std::shared_ptr<services::DiagnosticsService> diagnostics_service_;
  QLabel* state_label_;
  QLabel* uptime_label_;
  QLabel* queue_label_;
  QProgressBar* cpu_bar_;
  QProgressBar* memory_bar_;
  QProgressBar* disk_bar_;
  QLabel* thread_status_label_;
};

} // namespace screens
} // namespace display
