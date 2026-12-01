#include "websocket_handler.hpp"
#include <algorithm>

namespace web {

WebSocketHandler::WebSocketHandler() {
}

WebSocketHandler::~WebSocketHandler() {
}

void WebSocketHandler::on_client_connect(const std::string& client_id) {
  // Check if already connected
  if (std::find(connected_clients_.begin(), connected_clients_.end(), client_id)
      == connected_clients_.end()) {
    connected_clients_.push_back(client_id);
  }
}

void WebSocketHandler::on_client_disconnect(const std::string& client_id) {
  auto it = std::find(connected_clients_.begin(), connected_clients_.end(), client_id);
  if (it != connected_clients_.end()) {
    connected_clients_.erase(it);
  }
}

void WebSocketHandler::send_initial_snapshot(
    const std::string& client_id, const std::string& snapshot_json) {
  WebSocketMessage msg;
  msg.type = "snapshot";
  msg.data = snapshot_json;
  msg.version = 0;

  send_to_client(client_id, msg);
}

void WebSocketHandler::broadcast_update(const WebSocketMessage& message) {
  for (const auto& client_id : connected_clients_) {
    send_to_client(client_id, message);
  }
  messages_sent_++;
}

void WebSocketHandler::send_to_client(
    const std::string& client_id, const WebSocketMessage& message) {
  // In a real implementation, this would send via actual WebSocket
  // For now, this is a placeholder that tracks the message
  messages_sent_++;
}

std::vector<std::string> WebSocketHandler::get_connected_clients() const {
  return connected_clients_;
}

int WebSocketHandler::get_client_count() const {
  return connected_clients_.size();
}

int WebSocketHandler::get_messages_sent() const {
  return messages_sent_;
}

} // namespace web
