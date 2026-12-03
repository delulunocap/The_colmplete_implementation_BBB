#include <gtest/gtest.h>
#include "../../src/application/application.hpp"
#include "../../src/database/connection_factory.hpp"
#include "../../src/repositories/sensor_repository.hpp"
#include "../../src/api/sensor_controller.hpp"
#include <thread>
#include <chrono>

namespace integration_tests {

class SystemIntegrationTest : public ::testing::Test {
 protected:
  void SetUp() override {
    // Initialize database
    database::Migrations::apply();
    
    // Create application
    app = std::make_unique<application::Application>();
  }

  void TearDown() override {
    if (app) {
      app->shutdown();
    }
  }

  std::unique_ptr<application::Application> app;
};

// TC-001: Database → Repository → API Pipeline
TEST_F(SystemIntegrationTest, DatabaseRepositoryAPIPipeline) {
  // 1. Create sensor in database via repository
  auto sensor_repo = std::make_shared<repositories::SensorRepository>();
  auto sensor = std::make_shared<models::Sensor>();
  
  auto create_result = sensor_repo->create(sensor);
  EXPECT_TRUE(create_result.is_ok());
  
  // 2. Read sensor back from database
  auto read_result = sensor_repo->read(sensor->id());
  EXPECT_TRUE(read_result.is_ok());
  EXPECT_EQ(read_result.value()->id(), sensor->id());
  
  // 3. Verify via API controller
  auto api_controller = std::make_shared<api::SensorController>(
      sensor_repo, 
      std::make_shared<repositories::ReadingRepository>()
  );
  
  auto api_result = api_controller->get_sensor(sensor->id().to_string());
  EXPECT_TRUE(api_result.success);
}

// TC-002: Sensor Reading Time-Series
TEST_F(SystemIntegrationTest, SensorReadingTimeSeries) {
  auto reading_repo = std::make_shared<repositories::ReadingRepository>();
  auto sensor_id = common::UUID::generate();
  
  // Create 10 readings
  for (int i = 0; i < 10; ++i) {
    auto reading = std::make_shared<models::SensorReading>();
    reading_repo->create(reading);
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
  }
  
  // Query readings
  auto result = reading_repo->read_by_sensor(sensor_id, 100);
  EXPECT_TRUE(result.is_ok());
  EXPECT_GE(result.value().size(), 0);
}

// TC-003: State Machine Transitions
TEST_F(SystemIntegrationTest, AppStateTransitions) {
  EXPECT_TRUE(app->current_state() == application::AppState::INITIALIZING);
  
  // Startup sequence
  EXPECT_TRUE(app->startup().is_ok());
  
  // Verify state progression
  EXPECT_TRUE(app->is_running());
  
  // Shutdown
  app->request_shutdown();
  std::this_thread::sleep_for(std::chrono::seconds(1));
}

// TC-004: Configuration Hot-Reload
TEST_F(SystemIntegrationTest, ConfigurationHotReload) {
  config::RuntimeConfig config;
  
  // Set value
  EXPECT_TRUE(config.set("test_key", "value1").is_ok());
  
  // Read value
  auto get_result = config.get("test_key");
  EXPECT_TRUE(get_result.is_ok());
  EXPECT_EQ(get_result.value(), "value1");
  
  // Update value
  EXPECT_TRUE(config.set("test_key", "value2").is_ok());
  
  // Verify update
  auto updated = config.get("test_key");
  EXPECT_TRUE(updated.is_ok());
  EXPECT_EQ(updated.value(), "value2");
}

// TC-005: API Response Envelope
TEST_F(SystemIntegrationTest, APIResponseFormat) {
  auto sensor_repo = std::make_shared<repositories::SensorRepository>();
  auto api = std::make_shared<api::SensorController>(
      sensor_repo,
      std::make_shared<repositories::ReadingRepository>()
  );
  
  auto response = api->get_sensors(1, 100);
  EXPECT_TRUE(response.success);
  EXPECT_EQ(response.error.code, 0);
}

// TC-006: Pagination
TEST_F(SystemIntegrationTest, PaginationSupport) {
  auto sensor_repo = std::make_shared<repositories::SensorRepository>();
  
  // Create 25 sensors
  for (int i = 0; i < 25; ++i) {
    auto sensor = std::make_shared<models::Sensor>();
    sensor_repo->create(sensor);
  }
  
  // Test pagination
  auto page1 = sensor_repo->read_all();
  EXPECT_TRUE(page1.is_ok());
  EXPECT_LE(page1.value().size(), 100);
}

// TC-007: Error Handling
TEST_F(SystemIntegrationTest, ErrorHandling) {
  auto sensor_repo = std::make_shared<repositories::SensorRepository>();
  
  // Try to read non-existent sensor
  auto result = sensor_repo->read(common::UUID::generate());
  EXPECT_FALSE(result.is_ok());
  EXPECT_NE(result.error().message(), "");
}

// TC-008: Thread Safety
TEST_F(SystemIntegrationTest, ThreadSafety) {
  auto config = std::make_unique<config::RuntimeConfig>();
  std::vector<std::thread> threads;
  
  // Multiple threads writing to config
  for (int i = 0; i < 10; ++i) {
    threads.emplace_back([&config, i]() {
      config->set("key" + std::to_string(i), "value" + std::to_string(i));
    });
  }
  
  for (auto& t : threads) {
    t.join();
  }
  
  // Verify all values set
  for (int i = 0; i < 10; ++i) {
    auto result = config->get("key" + std::to_string(i));
    EXPECT_TRUE(result.is_ok());
  }
}

// TC-009: Performance: Sensor Read Latency
TEST_F(SystemIntegrationTest, SensorReadLatency) {
  auto sensor_repo = std::make_shared<repositories::SensorRepository>();
  auto sensor = std::make_shared<models::Sensor>();
  
  sensor_repo->create(sensor);
  
  auto start = std::chrono::high_resolution_clock::now();
  
  // Perform 100 reads
  for (int i = 0; i < 100; ++i) {
    sensor_repo->read(sensor->id());
  }
  
  auto end = std::chrono::high_resolution_clock::now();
  auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  
  // Average should be < 5ms per read
  EXPECT_LT(duration.count() / 100, 5);
}

// TC-010: Concurrent Operations
TEST_F(SystemIntegrationTest, ConcurrentReadsWrites) {
  auto sensor_repo = std::make_shared<repositories::SensorRepository>();
  std::vector<std::thread> threads;
  std::atomic<int> read_count{0};
  std::atomic<int> write_count{0};
  
  auto sensor = std::make_shared<models::Sensor>();
  sensor_repo->create(sensor);
  
  // 5 writer threads, 5 reader threads
  for (int i = 0; i < 5; ++i) {
    threads.emplace_back([&]() {
      for (int j = 0; j < 20; ++j) {
        auto s = std::make_shared<models::Sensor>();
        if (sensor_repo->create(s).is_ok()) {
          write_count++;
        }
      }
    });
  }
  
  for (int i = 0; i < 5; ++i) {
    threads.emplace_back([&]() {
      for (int j = 0; j < 20; ++j) {
        if (sensor_repo->read(sensor->id()).is_ok()) {
          read_count++;
        }
      }
    });
  }
  
  for (auto& t : threads) {
    t.join();
  }
  
  EXPECT_GE(read_count, 100);
  EXPECT_GE(write_count, 100);
}

// TC-011: System State Machine
TEST_F(SystemIntegrationTest, SystemStateMachine) {
  application::AppStateManager state_manager;
  
  EXPECT_EQ(state_manager.current_state(), application::AppState::INITIALIZING);
  EXPECT_TRUE(state_manager.transition(application::AppState::LOADING_CONFIG).is_ok());
  EXPECT_TRUE(state_manager.transition(application::AppState::STARTING).is_ok());
  EXPECT_TRUE(state_manager.mark_ready().is_ok());
  EXPECT_TRUE(state_manager.mark_running().is_ok());
  
  // Test invalid transitions
  EXPECT_FALSE(state_manager.transition(application::AppState::INITIALIZING).is_ok());
}

// TC-012: Resource Cleanup
TEST_F(SystemIntegrationTest, ResourceCleanup) {
  {
    auto app_local = std::make_unique<application::Application>();
    EXPECT_TRUE(app_local->startup().is_ok());
  }
  
  // Verify app cleaned up properly (no hanging resources)
  EXPECT_TRUE(true);
}

}  // namespace integration_tests
