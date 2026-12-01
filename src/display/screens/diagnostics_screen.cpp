#include "diagnostics_screen.hpp"
#include "../../services/diagnostics_service.hpp"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QTimer>

namespace display {
namespace screens {

DiagnosticsScreen::DiagnosticsScreen(
    std::shared_ptr<services::DiagnosticsService> diagnostics_service,
    QWidget* parent)
    : QWidget(parent),
      diagnostics_service_(diagnostics_service) {

  setup_ui();
  setup_connections();
}

DiagnosticsScreen::~DiagnosticsScreen() {
}

void DiagnosticsScreen::setup_ui() {
  QVBoxLayout* main_layout = new QVBoxLayout(this);

  // Title
  QLabel* title = new QLabel("System Diagnostics");
  title->setStyleSheet("font-size: 20px; font-weight: bold;");
  main_layout->addWidget(title);

  // System State section
  QGroupBox* state_group = new QGroupBox("System State");
  QHBoxLayout* state_layout = new QHBoxLayout(state_group);

  state_label_ = new QLabel("RUNNING");
  state_label_->setStyleSheet("font-size: 18px; font-weight: bold; color: #00cc00; padding: 10px;");
  state_label_->setAlignment(Qt::AlignCenter);
  state_layout->addWidget(state_label_);

  main_layout->addWidget(state_group);

  // CPU usage
  QGroupBox* cpu_group = new QGroupBox("CPU Usage");
  QVBoxLayout* cpu_layout = new QVBoxLayout(cpu_group);

  cpu_bar_ = new QProgressBar();
  cpu_bar_->setMaximum(100);
  cpu_bar_->setValue(45);
  cpu_bar_->setTextVisible(true);
  cpu_layout->addWidget(cpu_bar_);

  main_layout->addWidget(cpu_group);

  // Memory usage
  QGroupBox* mem_group = new QGroupBox("Memory Usage");
  QVBoxLayout* mem_layout = new QVBoxLayout(mem_group);

  memory_bar_ = new QProgressBar();
  memory_bar_->setMaximum(500);  // 500 MB max
  memory_bar_->setValue(150);
  memory_bar_->setFormat("%v / %m MB");
  memory_bar_->setTextVisible(true);
  mem_layout->addWidget(memory_bar_);

  main_layout->addWidget(mem_group);

  // Disk usage
  QGroupBox* disk_group = new QGroupBox("Disk Usage");
  QVBoxLayout* disk_layout = new QVBoxLayout(disk_group);

  disk_bar_ = new QProgressBar();
  disk_bar_->setMaximum(100);
  disk_bar_->setValue(35);
  disk_bar_->setTextVisible(true);
  disk_layout->addWidget(disk_bar_);

  main_layout->addWidget(disk_group);

  // Other metrics
  QGroupBox* metrics_group = new QGroupBox("System Metrics");
  QVBoxLayout* metrics_layout = new QVBoxLayout(metrics_group);

  uptime_label_ = new QLabel("Uptime: 123456 seconds");
  uptime_label_->setStyleSheet("font-size: 12px;");
  metrics_layout->addWidget(uptime_label_);

  queue_label_ = new QLabel("Event Queue: 1234 / 10000");
  queue_label_->setStyleSheet("font-size: 12px;");
  metrics_layout->addWidget(queue_label_);

  thread_status_label_ = new QLabel("Threads: ● ● ● ● ● ● ●");
  thread_status_label_->setStyleSheet("font-size: 12px;");
  metrics_layout->addWidget(thread_status_label_);

  main_layout->addWidget(metrics_group);

  main_layout->addStretch();
}

void DiagnosticsScreen::setup_connections() {
  // Set up timer for periodic updates (every 5 seconds)
  QTimer* update_timer = new QTimer(this);
  connect(update_timer, &QTimer::timeout, this, &DiagnosticsScreen::update_metrics);
  update_timer->start(5000);
}

QColor DiagnosticsScreen::get_health_color(float percentage) {
  if (percentage < 80.0f) {
    return QColor(0, 204, 0);  // Green
  } else if (percentage < 95.0f) {
    return QColor(255, 153, 0);  // Orange
  } else {
    return QColor(255, 0, 0);  // Red
  }
}

void DiagnosticsScreen::update_metrics() {
  if (!diagnostics_service_) return;

  auto result = diagnostics_service_->get_metrics();
  if (!result.is_ok()) return;

  const auto& metrics = *result;

  // Update state label
  state_label_->setText(QString::fromStdString(metrics.system_state));
  QColor state_color = QColor(0, 204, 0);
  if (metrics.system_state == "warning") {
    state_color = QColor(255, 153, 0);
  } else if (metrics.system_state == "degraded") {
    state_color = QColor(255, 102, 0);
  } else if (metrics.system_state == "fault") {
    state_color = QColor(255, 0, 0);
  }
  state_label_->setStyleSheet(
    QString("font-size: 18px; font-weight: bold; color: rgb(%1, %2, %3); padding: 10px;")
      .arg(state_color.red()).arg(state_color.green()).arg(state_color.blue())
  );

  // Update CPU bar
  cpu_bar_->setValue(static_cast<int>(metrics.cpu_percent));
  QColor cpu_color = get_health_color(metrics.cpu_percent);
  cpu_bar_->setStyleSheet(
    QString("QProgressBar::chunk { background-color: rgb(%1, %2, %3); }")
      .arg(cpu_color.red()).arg(cpu_color.green()).arg(cpu_color.blue())
  );

  // Update memory bar
  memory_bar_->setValue(metrics.memory_mb);
  QColor mem_color = (metrics.memory_mb < 400) ? QColor(0, 204, 0) :
                     (metrics.memory_mb < 450) ? QColor(255, 153, 0) :
                     QColor(255, 0, 0);
  memory_bar_->setStyleSheet(
    QString("QProgressBar::chunk { background-color: rgb(%1, %2, %3); }")
      .arg(mem_color.red()).arg(mem_color.green()).arg(mem_color.blue())
  );

  // Update disk bar
  disk_bar_->setValue(static_cast<int>(metrics.disk_percent));
  QColor disk_color = get_health_color(metrics.disk_percent);
  disk_bar_->setStyleSheet(
    QString("QProgressBar::chunk { background-color: rgb(%1, %2, %3); }")
      .arg(disk_color.red()).arg(disk_color.green()).arg(disk_color.blue())
  );

  // Update other metrics
  uptime_label_->setText(
    QString("Uptime: %1 seconds").arg(metrics.uptime_seconds)
  );

  queue_label_->setText(
    QString("Event Queue: %1 / %2").arg(metrics.event_queue_depth).arg(metrics.event_queue_max)
  );
}

} // namespace screens
} // namespace display
