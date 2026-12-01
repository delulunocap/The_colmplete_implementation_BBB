#include "trend_screen.hpp"
#include "../../services/history_service.hpp"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>

namespace display {
namespace screens {

TrendScreen::TrendScreen(
    std::shared_ptr<services::HistoryService> history_service,
    QWidget* parent)
    : QWidget(parent),
      history_service_(history_service) {

  setup_ui();
  setup_connections();
}

TrendScreen::~TrendScreen() {
}

void TrendScreen::setup_ui() {
  QVBoxLayout* main_layout = new QVBoxLayout(this);

  // Title
  QLabel* title = new QLabel("Sensor Trends");
  title->setStyleSheet("font-size: 20px; font-weight: bold;");
  main_layout->addWidget(title);

  // Controls
  QHBoxLayout* control_layout = new QHBoxLayout();

  QLabel* sensor_label = new QLabel("Sensor:");
  control_layout->addWidget(sensor_label);

  sensor_combo_ = new QComboBox();
  sensor_combo_->addItems({"Sensor 1", "Sensor 2", "Sensor 3", "Sensor 4"});
  sensor_combo_->setMinimumHeight(44);
  connect(sensor_combo_, QOverload<const QString&>::of(&QComboBox::currentTextChanged),
          this, &TrendScreen::on_sensor_changed);
  control_layout->addWidget(sensor_combo_);

  QLabel* range_label = new QLabel("Time Range:");
  control_layout->addWidget(range_label);

  range_combo_ = new QComboBox();
  range_combo_->addItems({"1h", "6h", "24h", "7d", "30d"});
  range_combo_->setMinimumHeight(44);
  connect(range_combo_, QOverload<const QString&>::of(&QComboBox::currentTextChanged),
          this, &TrendScreen::on_time_range_changed);
  control_layout->addWidget(range_combo_);

  control_layout->addStretch();

  main_layout->addLayout(control_layout);

  // Chart area (placeholder)
  chart_label_ = new QLabel("Chart: Sensor readings over time");
  chart_label_->setStyleSheet(
    "border: 1px solid #ccc; padding: 20px; background-color: #f5f5f5; "
    "text-align: center; color: #666; font-size: 14px;"
  );
  chart_label_->setMinimumHeight(300);
  chart_label_->setAlignment(Qt::AlignCenter);
  main_layout->addWidget(chart_label_, 1);

  refresh_chart();
}

void TrendScreen::setup_connections() {
  // Connections set up in setup_ui
}

void TrendScreen::on_time_range_changed(const QString& range) {
  refresh_chart();
}

void TrendScreen::on_sensor_changed(const QString& sensor) {
  refresh_chart();
}

void TrendScreen::refresh_chart() {
  QString sensor = sensor_combo_->currentText();
  QString range = range_combo_->currentText();

  chart_label_->setText(
    QString("Trend Chart: %1 (%2)\n\n[In production, this would display a line chart]\n"
            "[Using Chart.js or similar library]")
      .arg(sensor).arg(range)
  );
}

} // namespace screens
} // namespace display
