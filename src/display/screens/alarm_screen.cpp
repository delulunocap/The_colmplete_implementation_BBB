#include "alarm_screen.hpp"
#include "../../services/alarm_service.hpp"
#include <QHBoxLayout>
#include <QTimer>
#include <QListWidgetItem>

namespace display {
namespace screens {

AlarmScreen::AlarmScreen(
    std::shared_ptr<services::AlarmService> alarm_service,
    QWidget* parent)
    : QWidget(parent),
      alarm_service_(alarm_service) {

  setup_ui();
  setup_connections();
}

AlarmScreen::~AlarmScreen() {
}

void AlarmScreen::setup_ui() {
  QVBoxLayout* main_layout = new QVBoxLayout(this);

  // Title with alarm count
  QHBoxLayout* title_layout = new QHBoxLayout();
  QLabel* title = new QLabel("Alarms");
  title->setStyleSheet("font-size: 20px; font-weight: bold;");
  title_layout->addWidget(title);

  alarm_count_label_ = new QLabel("(0 Active)");
  alarm_count_label_->setStyleSheet("font-size: 16px; color: #ff0000; font-weight: bold;");
  title_layout->addWidget(alarm_count_label_);
  title_layout->addStretch();

  main_layout->addLayout(title_layout);

  // Active alarms section
  QLabel* active_label = new QLabel("Active Alarms");
  active_label->setStyleSheet("font-size: 14px; font-weight: bold; color: #cc0000;");
  main_layout->addWidget(active_label);

  active_alarms_list_ = new QListWidget();
  active_alarms_list_->setStyleSheet(
    "QListWidget { border: 1px solid #ff6666; background-color: #ffe6e6; }"
  );
  main_layout->addWidget(active_alarms_list_);

  // Acknowledged alarms section
  QLabel* ack_label = new QLabel("Acknowledged Alarms");
  ack_label->setStyleSheet("font-size: 14px; font-weight: bold; color: #0066cc;");
  main_layout->addWidget(ack_label);

  acknowledged_alarms_list_ = new QListWidget();
  acknowledged_alarms_list_->setStyleSheet(
    "QListWidget { border: 1px solid #6699ff; background-color: #e6f0ff; }"
  );
  main_layout->addWidget(acknowledged_alarms_list_);

  // Action buttons
  QHBoxLayout* button_layout = new QHBoxLayout();

  acknowledge_btn_ = new QPushButton("Acknowledge Selected");
  acknowledge_btn_->setMinimumHeight(44);
  connect(acknowledge_btn_, &QPushButton::clicked, this, &AlarmScreen::on_acknowledge_clicked);
  button_layout->addWidget(acknowledge_btn_);

  clear_btn_ = new QPushButton("Clear Selected");
  clear_btn_->setMinimumHeight(44);
  connect(clear_btn_, &QPushButton::clicked, this, &AlarmScreen::on_clear_clicked);
  button_layout->addWidget(clear_btn_);

  QPushButton* refresh_btn = new QPushButton("Refresh");
  refresh_btn->setMinimumHeight(44);
  connect(refresh_btn, &QPushButton::clicked, this, &AlarmScreen::refresh_alarms);
  button_layout->addWidget(refresh_btn);

  main_layout->addLayout(button_layout);

  refresh_alarms();
}

void AlarmScreen::setup_connections() {
  // Set up timer for periodic updates
  QTimer* update_timer = new QTimer(this);
  connect(update_timer, &QTimer::timeout, this, &AlarmScreen::refresh_alarms);
  update_timer->start(2000);  // Update every 2 seconds
}

void AlarmScreen::on_alarm_raised() {
  refresh_alarms();
  start_alarm_animation();
}

void AlarmScreen::on_alarm_acknowledged() {
  refresh_alarms();
}

void AlarmScreen::on_alarm_cleared() {
  refresh_alarms();
}

void AlarmScreen::on_acknowledge_clicked() {
  // Get selected alarm and acknowledge it
  QListWidgetItem* item = active_alarms_list_->currentItem();
  if (item) {
    // In production, would call alarm_service_->acknowledge_alarm()
  }
}

void AlarmScreen::on_clear_clicked() {
  // Get selected alarm and clear it
  QListWidgetItem* item = acknowledged_alarms_list_->currentItem();
  if (item) {
    // In production, would call alarm_service_->clear_alarm()
  }
}

void AlarmScreen::refresh_alarms() {
  // Clear lists
  active_alarms_list_->clear();
  acknowledged_alarms_list_->clear();

  // Add example alarms for demonstration
  // In production, would query from alarm_service_

  // Active alarms
  QListWidgetItem* item1 = new QListWidgetItem("Temperature > 30°C (Critical)");
  item1->setBackground(QColor(255, 200, 200));
  active_alarms_list_->addItem(item1);

  // Acknowledged alarms
  QListWidgetItem* item2 = new QListWidgetItem("Humidity < 20% (Warning)");
  item2->setBackground(QColor(200, 220, 255));
  acknowledged_alarms_list_->addItem(item2);

  alarm_count_label_->setText(
    QString("(%1 Active, %2 Acknowledged)")
      .arg(active_alarms_list_->count())
      .arg(acknowledged_alarms_list_->count())
  );
}

void AlarmScreen::start_alarm_animation() {
  // Flash the alarm banner (implemented via timer-based color changes)
  is_flashing_ = true;

  QTimer* flash_timer = new QTimer(this);
  int flash_count = 0;
  connect(flash_timer, &QTimer::timeout, [this, flash_timer, &flash_count]() {
    flash_count++;
    if (flash_count % 2 == 0) {
      active_alarms_list_->setStyleSheet(
        "QListWidget { border: 2px solid #ff0000; background-color: #ffcccc; }"
      );
    } else {
      active_alarms_list_->setStyleSheet(
        "QListWidget { border: 1px solid #ff6666; background-color: #ffe6e6; }"
      );
    }

    if (flash_count > 10) {
      flash_timer->stop();
      delete flash_timer;
    }
  });
  flash_timer->start(200);
}

} // namespace screens
} // namespace display
