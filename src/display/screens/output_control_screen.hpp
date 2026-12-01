#pragma once

#include <QWidget>
#include <QGridLayout>
#include <QPushButton>
#include <QLabel>
#include <QScrollArea>
#include <memory>
#include <map>

namespace services {
class ControlService;
}

namespace display {
namespace screens {

class OutputCard : public QWidget {
  Q_OBJECT

public:
  explicit OutputCard(const std::string& output_id, QWidget* parent = nullptr);
  void update_state(const std::string& state);
  void show_fault(const std::string& error_msg);

private slots:
  void on_toggle_clicked();

private:
  QLabel* state_label_;
  QPushButton* toggle_btn_;
  std::string output_id_;
};

class OutputControlScreen : public QWidget {
  Q_OBJECT

public:
  explicit OutputControlScreen(
    std::shared_ptr<services::ControlService> control_service,
    QWidget* parent = nullptr);

  ~OutputControlScreen();

private slots:
  void on_output_state_changed();
  void on_output_fault();
  void refresh_outputs();

private:
  void setup_ui();
  void setup_connections();

  std::shared_ptr<services::ControlService> control_service_;
  QGridLayout* grid_layout_;
  QScrollArea* scroll_area_;
  std::map<std::string, OutputCard*> output_cards_;
};

} // namespace screens
} // namespace display
