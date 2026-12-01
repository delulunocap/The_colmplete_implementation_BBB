#include "sensor_dashboard_screen.hpp"
#include "../../services/monitoring_service.hpp"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFrame>
#include <QTimer>
#include <QDateTime>

namespace display {
namespace screens {

SensorCard::SensorCard(const std::string& sensor_id, QWidget* parent)
    : QWidget(parent), sensor_id_(sensor_id) {

  QVBoxLayout* layout = new QVBoxLayout(this);
  layout->setSpacing(5);

  // Frame for card appearance
  setStyleSheet(
    "QWidget { border: 1px solid #ccc; border-radius: 5px; padding: 10px; "
    "background-color: #f9f9f9; }"
  );

  // Sensor name (ID)
  QLabel* name_label = new QLabel(QString::fromStdString(sensor_id));
  name_label->setStyleSheet("font-weight: bold; font-size: 14px;");
  layout->addWidget(name_label);

  // Value display
  value_label_ = new QLabel("-- ");
  value_label_->setStyleSheet("font-size: 24px; font-weight: bold; color: #0066cc;");
  value_label_->setAlignment(Qt::AlignCenter);
  layout->addWidget(value_label_);

  // Status badge
  status_label_ = new QLabel("OFFLINE");
  status_label_->setStyleSheet(
    "background-color: #ff6666; color: white; padding: 5px; border-radius: 3px; "
    "text-align: center; font-weight: bold;"
  );
  status_label_->setAlignment(Qt::AlignCenter);
  layout->addWidget(status_label_);

  // Last update time
  time_label_ = new QLabel("--:--:--");
  time_label_->setStyleSheet("font-size: 10px; color: #666;");
  time_label_->setAlignment(Qt::AlignCenter);
  layout->addWidget(time_label_);

  setMinimumSize(150, 150);
}

void SensorCard::update_reading(float value, const std::string& status) {
  // Update value with animation effect
  value_label_->setText(QString::number(value, 'f', 2));

  // Update status badge color
  if (status == "ONLINE") {
    status_label_->setStyleSheet(
      "background-color: #66cc66; color: white; padding: 5px; border-radius: 3px;"
    );
  } else if (status == "OFFLINE") {
    status_label_->setStyleSheet(
      "background-color: #ff6666; color: white; padding: 5px; border-radius: 3px;"
    );
  } else if (status == "ERROR") {
    status_label_->setStyleSheet(
      "background-color: #ff9933; color: white; padding: 5px; border-radius: 3px;"
    );
  }
  status_label_->setText(QString::fromStdString(status));

  // Update timestamp
  QString current_time = QDateTime::currentDateTime().toString("hh:mm:ss");
  time_label_->setText("Updated: " + current_time);
}

SensorDashboardScreen::SensorDashboardScreen(
    std::shared_ptr<services::MonitoringService> monitoring_service,
    QWidget* parent)
    : QWidget(parent),
      monitoring_service_(monitoring_service) {

  setup_ui();
  setup_connections();
}

SensorDashboardScreen::~SensorDashboardScreen() {
}

void SensorDashboardScreen::setup_ui() {
  QVBoxLayout* main_layout = new QVBoxLayout(this);

  // Title
  QLabel* title = new QLabel("Sensor Dashboard");
  title->setStyleSheet("font-size: 20px; font-weight: bold;");
  main_layout->addWidget(title);

  // Scroll area for sensor cards
  scroll_area_ = new QScrollArea();
  scroll_area_->setWidgetResizable(true);

  QWidget* scroll_content = new QWidget();
  grid_layout_ = new QGridLayout(scroll_content);
  grid_layout_->setSpacing(10);

  scroll_area_->setWidget(scroll_content);
  main_layout->addWidget(scroll_area_, 1);

  // Refresh button
  QPushButton* refresh_btn = new QPushButton("Refresh");
  refresh_btn->setMinimumHeight(44);
  connect(refresh_btn, &QPushButton::clicked, this, &SensorDashboardScreen::refresh_sensors);
  main_layout->addWidget(refresh_btn);

  refresh_sensors();
}

void SensorDashboardScreen::setup_connections() {
  // Set up timer for periodic updates
  QTimer* update_timer = new QTimer(this);
  connect(update_timer, &QTimer::timeout, this, &SensorDashboardScreen::on_sensor_reading_updated);
  update_timer->start(1000);  // Update every 1 second
}

void SensorDashboardScreen::on_sensor_reading_updated() {
  // In production, this would receive updates from event bus
  // For now, placeholder for event handling
}

void SensorDashboardScreen::refresh_sensors() {
  // Clear existing cards
  for (auto& pair : sensor_cards_) {
    delete pair.second;
  }
  sensor_cards_.clear();

  // Create new sensor cards (in production, would query from monitoring_service_)
  // For now, placeholder demonstrating card creation

  // Example: Create placeholder cards for demonstration
  int row = 0;
  int col = 0;
  const int cols_per_row = 3;

  for (int i = 0; i < 6; ++i) {
    std::string sensor_id = "Sensor " + std::to_string(i + 1);
    SensorCard* card = new SensorCard(sensor_id);
    card->update_reading(23.5 + i * 0.5, "ONLINE");

    sensor_cards_[sensor_id] = card;
    grid_layout_->addWidget(card, row, col);

    col++;
    if (col >= cols_per_row) {
      col = 0;
      row++;
    }
  }

  grid_layout_->addStretch(row + 1, 0);
}

} // namespace screens
} // namespace display
