#include "main_window.hpp"
#include "../services/monitoring_service.hpp"
#include "../services/alarm_service.hpp"
#include "../services/control_service.hpp"
#include "../services/diagnostics_service.hpp"
#include "../application/read_model.hpp"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QTimer>
#include <QCloseEvent>

namespace display {

MainWindow::MainWindow(
    std::shared_ptr<services::MonitoringService> monitoring_service,
    std::shared_ptr<services::AlarmService> alarm_service,
    std::shared_ptr<services::ControlService> control_service,
    std::shared_ptr<services::DiagnosticsService> diagnostics_service,
    std::shared_ptr<application::ReadModel> read_model,
    QWidget* parent)
    : QMainWindow(parent),
      monitoring_service_(monitoring_service),
      alarm_service_(alarm_service),
      control_service_(control_service),
      diagnostics_service_(diagnostics_service),
      read_model_(read_model) {

  setWindowTitle("Monitoring & Control System v1.0.0");
  setGeometry(0, 0, 1024, 600);  // Adjusted for 7-10" display

  setup_ui();
  setup_connections();
  setup_timer();
}

MainWindow::~MainWindow() {
}

void MainWindow::setup_ui() {
  // Central widget
  QWidget* central = new QWidget(this);
  QVBoxLayout* main_layout = new QVBoxLayout(central);
  main_layout->setContentsMargins(0, 0, 0, 0);

  // Navigation bar
  QWidget* nav_widget = new QWidget();
  QHBoxLayout* nav_layout = new QHBoxLayout(nav_widget);
  nav_layout->setSpacing(5);

  QPushButton* btn_home = new QPushButton("Dashboard");
  btn_home->setMinimumHeight(44);
  connect(btn_home, &QPushButton::clicked, this, &MainWindow::on_navigation_home);
  nav_layout->addWidget(btn_home);

  QPushButton* btn_sensors = new QPushButton("Sensors");
  btn_sensors->setMinimumHeight(44);
  connect(btn_sensors, &QPushButton::clicked, this, &MainWindow::on_navigation_sensors);
  nav_layout->addWidget(btn_sensors);

  QPushButton* btn_alarms = new QPushButton("Alarms");
  btn_alarms->setMinimumHeight(44);
  connect(btn_alarms, &QPushButton::clicked, this, &MainWindow::on_navigation_alarms);
  nav_layout->addWidget(btn_alarms);

  QPushButton* btn_outputs = new QPushButton("Outputs");
  btn_outputs->setMinimumHeight(44);
  connect(btn_outputs, &QPushButton::clicked, this, &MainWindow::on_navigation_outputs);
  nav_layout->addWidget(btn_outputs);

  QPushButton* btn_diag = new QPushButton("Diagnostics");
  btn_diag->setMinimumHeight(44);
  connect(btn_diag, &QPushButton::clicked, this, &MainWindow::on_navigation_diagnostics);
  nav_layout->addWidget(btn_diag);

  QPushButton* btn_config = new QPushButton("Config");
  btn_config->setMinimumHeight(44);
  connect(btn_config, &QPushButton::clicked, this, &MainWindow::on_navigation_settings);
  nav_layout->addWidget(btn_config);

  main_layout->addWidget(nav_widget);

  // Stacked widget for screen switching
  stack_widget_ = new QStackedWidget();
  main_layout->addWidget(stack_widget_, 1);

  // Status bar
  status_bar_label_ = new QLabel("System: READY");
  statusBar()->addPermanentWidget(status_bar_label_);

  setCentralWidget(central);
}

void MainWindow::setup_connections() {
  // In production, would connect to event bus signals
  // For now, placeholder for event-driven updates
}

void MainWindow::setup_timer() {
  QTimer* update_timer = new QTimer(this);
  connect(update_timer, &QTimer::timeout, this, &MainWindow::on_diagnostics_updated);
  update_timer->start(5000);  // Update every 5 seconds
}

void MainWindow::on_sensor_updated() {
  // Handle sensor reading updated event
  // Update relevant screen in stack_widget_
}

void MainWindow::on_alarm_raised() {
  // Handle alarm raised event
  // Update alarm screen, flash banner
}

void MainWindow::on_alarm_cleared() {
  // Handle alarm cleared event
  // Update alarm screen
}

void MainWindow::on_output_state_changed() {
  // Handle output state changed event
  // Update output screen
}

void MainWindow::on_diagnostics_updated() {
  // Update status bar with current diagnostics
  if (diagnostics_service_) {
    auto result = diagnostics_service_->get_metrics();
    if (result.is_ok()) {
      const auto& metrics = *result;
      QString status = QString("CPU: %1% | Memory: %2 MB | State: %3")
        .arg(QString::number(metrics.cpu_percent, 'f', 1))
        .arg(metrics.memory_mb)
        .arg(QString::fromStdString(metrics.system_state));
      status_bar_label_->setText(status);
    }
  }
}

void MainWindow::on_navigation_home() {
  // Show dashboard screen (index 0)
}

void MainWindow::on_navigation_sensors() {
  // Show sensor dashboard screen (index 1)
}

void MainWindow::on_navigation_alarms() {
  // Show alarm screen (index 2)
}

void MainWindow::on_navigation_outputs() {
  // Show output control screen (index 3)
}

void MainWindow::on_navigation_diagnostics() {
  // Show diagnostics screen (index 4)
}

void MainWindow::on_navigation_settings() {
  // Show configuration screen (index 5)
}

void MainWindow::closeEvent(QCloseEvent* event) {
  // Confirm before closing
  event->accept();
}

} // namespace display
