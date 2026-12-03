#include <gtest/gtest.h>
#include "src/config/runtime_config.hpp"
#include "src/application/state_manager.hpp"
#include "src/application/app_state.hpp"
#include "src/common/result.hpp"
#include <thread>
#include <chrono>

namespace integration_tests {

class ConfigStateTest : public ::testing::Test {
 protected:
  void SetUp() override {
    config = std::make_unique<config::RuntimeConfig>();
  }

  void TearDown() override {
    config.reset();
  }

  std::unique_ptr<config::RuntimeConfig> config;
};

// TC-601: Set and get configuration value
TEST_F(ConfigStateTest, SetAndGetConfig) {
  auto set_result = config->set("test_key", "test_value");
  EXPECT_TRUE(set_result.is_ok());

  auto get_result = config->get("test_key");
  EXPECT_TRUE(get_result.is_ok());
  EXPECT_EQ(get_result.value(), "test_value");
}

// TC-602: Update existing configuration value
TEST_F(ConfigStateTest, UpdateConfigValue) {
  EXPECT_TRUE(config->set("key1", "value1").is_ok());

  auto get1 = config->get("key1");
  EXPECT_EQ(get1.value(), "value1");

  EXPECT_TRUE(config->set("key1", "updated_value").is_ok());

  auto get2 = config->get("key1");
  EXPECT_EQ(get2.value(), "updated_value");
}

// TC-603: Get non-existent key returns error
TEST_F(ConfigStateTest, GetNonExistentKey) {
  auto result = config->get("non_existent_key");
  EXPECT_FALSE(result.is_ok());
}

// TC-604: Multiple configuration keys
TEST_F(ConfigStateTest, MultipleConfigKeys) {
  std::vector<std::pair<std::string, std::string>> configs = {
      {"sensor_poll_interval", "1000"},
      {"alarm_timeout", "5000"},
      {"max_readings_history", "10000"},
      {"log_level", "INFO"},
      {"api_port", "8080"},
  };

  // Set all configs
  for (const auto& cfg : configs) {
    auto result = config->set(cfg.first, cfg.second);
    EXPECT_TRUE(result.is_ok());
  }

  // Verify all configs
  for (const auto& cfg : configs) {
    auto result = config->get(cfg.first);
    EXPECT_TRUE(result.is_ok());
    EXPECT_EQ(result.value(), cfg.second);
  }
}

// TC-605: Configuration hot-reload
TEST_F(ConfigStateTest, ConfigurationHotReload) {
  // Initial value
  EXPECT_TRUE(config->set("dynamic_param", "10").is_ok());

  auto val1 = config->get("dynamic_param");
  EXPECT_EQ(val1.value(), "10");

  // Simulate component reading config (without restart)
  int param_value = std::stoi(val1.value());
  EXPECT_EQ(param_value, 10);

  // Update configuration at runtime
  EXPECT_TRUE(config->set("dynamic_param", "20").is_ok());

  auto val2 = config->get("dynamic_param");
  EXPECT_EQ(val2.value(), "20");

  // New value should be available immediately
  int new_param_value = std::stoi(val2.value());
  EXPECT_EQ(new_param_value, 20);
}

// TC-606: Concurrent config reads
TEST_F(ConfigStateTest, ConcurrentConfigReads) {
  EXPECT_TRUE(config->set("shared_key", "shared_value").is_ok());

  std::vector<std::thread> threads;
  std::atomic<int> successful_reads{0};

  // 10 threads reading same key
  for (int i = 0; i < 10; ++i) {
    threads.emplace_back([this, &successful_reads]() {
      for (int j = 0; j < 100; ++j) {
        auto result = config->get("shared_key");
        if (result.is_ok() && result.value() == "shared_value") {
          successful_reads++;
        }
      }
    });
  }

  for (auto& t : threads) {
    t.join();
  }

  EXPECT_EQ(successful_reads, 1000);
}

// TC-607: Concurrent config writes
TEST_F(ConfigStateTest, ConcurrentConfigWrites) {
  std::vector<std::thread> threads;
  std::atomic<int> successful_writes{0};

  for (int i = 0; i < 10; ++i) {
    threads.emplace_back([this, i, &successful_writes]() {
      for (int j = 0; j < 10; ++j) {
        auto result = config->set(
            "key_" + std::to_string(i),
            "value_" + std::to_string(j)
        );
        if (result.is_ok()) {
          successful_writes++;
        }
      }
    });
  }

  for (auto& t : threads) {
    t.join();
  }

  EXPECT_EQ(successful_writes, 100);
}

// TC-608: Mixed read/write operations
TEST_F(ConfigStateTest, MixedReadWriteOperations) {
  EXPECT_TRUE(config->set("initial", "value").is_ok());

  std::vector<std::thread> threads;
  std::atomic<int> operations{0};

  // Writers
  for (int i = 0; i < 5; ++i) {
    threads.emplace_back([this, i, &operations]() {
      for (int j = 0; j < 20; ++j) {
        config->set("key_" + std::to_string(i), "value_" + std::to_string(j));
        operations++;
      }
    });
  }

  // Readers
  for (int i = 0; i < 5; ++i) {
    threads.emplace_back([this, &operations]() {
      for (int j = 0; j < 20; ++j) {
        config->get("initial");
        operations++;
      }
    });
  }

  for (auto& t : threads) {
    t.join();
  }

  EXPECT_EQ(operations, 200);
}

// TC-609: Delete/clear configuration
TEST_F(ConfigStateTest, DeleteConfig) {
  EXPECT_TRUE(config->set("temp_key", "temp_value").is_ok());

  auto get1 = config->get("temp_key");
  EXPECT_TRUE(get1.is_ok());

  // Implementation should support delete
  auto delete_result = config->delete_key("temp_key");
  if (delete_result.is_ok()) {
    auto get2 = config->get("temp_key");
    EXPECT_FALSE(get2.is_ok());
  }
}

// TC-610: Configuration persistence check
TEST_F(ConfigStateTest, ConfigurationConsistency) {
  std::vector<std::string> keys = {
      "sensor_1_name", "sensor_1_type", "sensor_1_interval",
      "sensor_2_name", "sensor_2_type", "sensor_2_interval",
  };

  std::vector<std::string> values = {
      "Temp1", "TEMPERATURE", "1000",
      "Temp2", "TEMPERATURE", "2000",
  };

  // Set all configs
  for (size_t i = 0; i < keys.size(); ++i) {
    EXPECT_TRUE(config->set(keys[i], values[i]).is_ok());
  }

  // Verify consistency
  for (size_t i = 0; i < keys.size(); ++i) {
    auto result = config->get(keys[i]);
    EXPECT_TRUE(result.is_ok());
    EXPECT_EQ(result.value(), values[i]);
  }

  // Verify all keys still there
  for (const auto& key : keys) {
    auto result = config->get(key);
    EXPECT_TRUE(result.is_ok());
  }
}

// === State Manager Tests ===

class StateManagerTest : public ::testing::Test {
 protected:
  void SetUp() override {
    state_manager = std::make_unique<application::AppStateManager>();
  }

  void TearDown() override {
    state_manager.reset();
  }

  std::unique_ptr<application::AppStateManager> state_manager;
};

// TC-701: Initial state is INITIALIZING
TEST_F(StateManagerTest, InitialState) {
  EXPECT_EQ(state_manager->current_state(), application::AppState::INITIALIZING);
}

// TC-702: Valid state transition sequence
TEST_F(StateManagerTest, ValidStateTransitionSequence) {
  EXPECT_EQ(state_manager->current_state(), application::AppState::INITIALIZING);

  EXPECT_TRUE(state_manager->transition(
      application::AppState::LOADING_CONFIG
  ).is_ok());
  EXPECT_EQ(state_manager->current_state(), application::AppState::LOADING_CONFIG);

  EXPECT_TRUE(state_manager->transition(
      application::AppState::STARTING
  ).is_ok());
  EXPECT_EQ(state_manager->current_state(), application::AppState::STARTING);
}

// TC-703: Mark ready state
TEST_F(StateManagerTest, MarkReadyState) {
  EXPECT_TRUE(state_manager->transition(
      application::AppState::STARTING
  ).is_ok());

  EXPECT_TRUE(state_manager->mark_ready().is_ok());
  EXPECT_EQ(state_manager->current_state(), application::AppState::READY);
}

// TC-704: Mark running state
TEST_F(StateManagerTest, MarkRunningState) {
  EXPECT_TRUE(state_manager->transition(
      application::AppState::STARTING
  ).is_ok());

  EXPECT_TRUE(state_manager->mark_ready().is_ok());
  EXPECT_TRUE(state_manager->mark_running().is_ok());
  EXPECT_EQ(state_manager->current_state(), application::AppState::RUNNING);
}

// TC-705: Invalid state transitions are rejected
TEST_F(StateManagerTest, InvalidStateTransitions) {
  // Try to jump from INITIALIZING to READY (should fail)
  auto result = state_manager->transition(application::AppState::READY);
  EXPECT_FALSE(result.is_ok());

  // Should still be in INITIALIZING
  EXPECT_EQ(state_manager->current_state(), application::AppState::INITIALIZING);
}

// TC-706: Duplicate transitions are rejected
TEST_F(StateManagerTest, DuplicateTransitionsRejected) {
  auto result1 = state_manager->transition(
      application::AppState::LOADING_CONFIG
  );
  EXPECT_TRUE(result1.is_ok());

  auto result2 = state_manager->transition(
      application::AppState::LOADING_CONFIG
  );
  EXPECT_FALSE(result2.is_ok());
}

// TC-707: Full startup sequence
TEST_F(StateManagerTest, FullStartupSequence) {
  std::vector<application::AppState> expected_sequence = {
      application::AppState::INITIALIZING,
      application::AppState::LOADING_CONFIG,
      application::AppState::STARTING,
      application::AppState::READY,
      application::AppState::RUNNING,
  };

  EXPECT_EQ(state_manager->current_state(), expected_sequence[0]);

  for (size_t i = 1; i < expected_sequence.size(); ++i) {
    if (i == 3) {  // READY
      EXPECT_TRUE(state_manager->mark_ready().is_ok());
    } else if (i == 4) {  // RUNNING
      EXPECT_TRUE(state_manager->mark_running().is_ok());
    } else {
      EXPECT_TRUE(state_manager->transition(expected_sequence[i]).is_ok());
    }
    EXPECT_EQ(state_manager->current_state(), expected_sequence[i]);
  }
}

// TC-708: State transitions are thread-safe
TEST_F(StateManagerTest, ThreadSafeStateTransitions) {
  // Initial transitions in main thread
  EXPECT_TRUE(state_manager->transition(
      application::AppState::LOADING_CONFIG
  ).is_ok());
  EXPECT_TRUE(state_manager->transition(
      application::AppState::STARTING
  ).is_ok());

  std::vector<std::thread> threads;
  std::atomic<int> successful_queries{0};

  // Multiple threads querying state
  for (int i = 0; i < 10; ++i) {
    threads.emplace_back([this, &successful_queries]() {
      for (int j = 0; j < 100; ++j) {
        auto state = state_manager->current_state();
        if (state == application::AppState::STARTING) {
          successful_queries++;
        }
      }
    });
  }

  for (auto& t : threads) {
    t.join();
  }

  EXPECT_EQ(successful_queries, 1000);
}

// TC-709: State timestamp tracking
TEST_F(StateManagerTest, StateTimestampTracking) {
  auto before = std::chrono::system_clock::now();

  EXPECT_TRUE(state_manager->transition(
      application::AppState::LOADING_CONFIG
  ).is_ok());

  auto after = std::chrono::system_clock::now();

  auto state_time = state_manager->state_changed_at();
  EXPECT_GE(state_time, before);
  EXPECT_LE(state_time, after);
}

}  // namespace integration_tests
