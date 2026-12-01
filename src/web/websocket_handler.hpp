#pragma once

#include "../common/event_bus.hpp"
#include "../common/uuid.hpp"
#include <memory>
#include <string>
#include <vector>
#include <functional>

namespace web {

struct WebSocketMessage {
  std::string type;      // "snapshot", "update", "error"
  std::string data;      // JSON payload
  int version = 0;       // ReadModel version for this message
};

class WebSocketHandler {
public:
  WebSocketHandler();
  ~WebSocketHandler();

  // Connection management
  void on_client_connect(const std::string& client_id);
  void on_client_disconnect(const std::string& client_id);

  // Send snapshot to newly connected client
  void send_initial_snapshot(const std::string& client_id, const std::string& snapshot_json);

  // Send delta update to all connected clients
  void broadcast_update(const WebSocketMessage& message);

  // Send update to specific client
  void send_to_client(const std::string& client_id, const WebSocketMessage& message);

  // Get list of connected clients (for diagnostics)
  std::vector<std::string> get_connected_clients() const;

  // Statistics
  int get_client_count() const;
  int get_messages_sent() const;

private:
  std::vector<std::string> connected_clients_;
  int messages_sent_ = 0;
};

} // namespace web
