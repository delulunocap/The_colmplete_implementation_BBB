#include "output_control_screen.hpp"
#include "../../services/control_service.hpp"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFrame>
#include <QTimer>

namespace display {
namespace screens {

OutputCard::OutputCard(const std::string& output_id, QWidget* parent)
    : QWidget(parent), output_id_(output_id) {

  QVBoxLayout* layout = new QVBoxLayout(this);
  layout->setSpacing(5);

  setStyleSheet(
    "QWidget { border: 1px solid #ccc; border-radius: 5px; padding: 10px; "
    "background-color: #f9f9f9; }"
  );

  // Output name
  QLabel* name_label = new QLabel(QString::fromStdString(output_id));
  name_label->setStyleSheet("font-weight: bold; font-size: 14px;");
  layout->addWidget(name_label);

  // State display
  state_label_ = new QLabel("OFF");
  state_label_->setStyleSheet("font-size: 18px; font-weight: bold; color: #666;");
  state_label_->setAlignment(Qt::AlignCenter);
  layout->addWidget(state_label_);

  // Toggle button
  toggle_btn_ = new QPushButton("TOGGLE");
  toggle_btn_->setMinimumHeight(44);
  toggle_btn_->setStyleSheet("QPushButton { background-color: #0066cc; color: white; }");
  connect(toggle_btn_, &QPushButton::clicked, this, &OutputCard::on_toggle_clicked);
  layout->addWidget(toggle_btn_);

  setMinimumSize(150, 150);
}

void OutputCard::update_state(const std::string& state) {
  state_label_->setText(QString::fromStdString(state));

  if (state == "ON") {
    state_label_->setStyleSheet("font-size: 18px; font-weight: bold; color: #00cc00;");
  } else if (state == "OFF") {
    state_label_->setStyleSheet("font-size: 18px; font-weight: bold; color: #cc0000;");
  }
}

void OutputCard::show_fault(const std::string& error_msg) {
  state_label_->setText("FAULT");
  state_label_->setStyleSheet("font-size: 18px; font-weight: bold; color: #ff0000;");
  toggle_btn_->setEnabled(false);
}

void OutputCard::on_toggle_clicked() {
  // In production, would call control_service_->toggle_output()
}

OutputControlScreen::OutputControlScreen(
    std::shared_ptr<services::ControlService> control_service,
    QWidget* parent)
    : QWidget(parent),
      control_service_(control_service) {

  setup_ui();
  setup_connections();
}

OutputControlScreen::~OutputControlScreen() {
}

void OutputControlScreen::setup_ui() {
  QVBoxLayout* main_layout = new QVBoxLayout(this);

  // Title
  QLabel* title = new QLabel("Output Control");
  title->setStyleSheet("font-size: 20px; font-weight: bold;");
  main_layout->addWidget(title);

  // Scroll area for output cards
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
  connect(refresh_btn, &QPushButton::clicked, this, &OutputControlScreen::refresh_outputs);
  main_layout->addWidget(refresh_btn);

  refresh_outputs();
}

void OutputControlScreen::setup_connections() {
  // Set up timer for periodic updates
  QTimer* update_timer = new QTimer(this);
  connect(update_timer, &QTimer::timeout, this, &OutputControlScreen::refresh_outputs);
  update_timer->start(1000);  // Update every 1 second
}

void OutputControlScreen::on_output_state_changed() {
  refresh_outputs();
}

void OutputControlScreen::on_output_fault() {
  refresh_outputs();
}

void OutputControlScreen::refresh_outputs() {
  // Clear existing cards
  for (auto& pair : output_cards_) {
    delete pair.second;
  }
  output_cards_.clear();

  // Create new output cards (in production, would query from control_service_)
  int row = 0;
  int col = 0;
  const int cols_per_row = 3;

  for (int i = 0; i < 4; ++i) {
    std::string output_id = "Output " + std::to_string(i + 1);
    OutputCard* card = new OutputCard(output_id);

    // Alternate ON/OFF states for demonstration
    std::string state = (i % 2 == 0) ? "ON" : "OFF";
    card->update_state(state);

    output_cards_[output_id] = card;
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
