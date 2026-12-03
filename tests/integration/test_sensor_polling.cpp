#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "src/business/sensor_manager.hpp"
#include "src/models/sensor.hpp"
#include "src/models/sensor_reading.hpp"
#include "src/common/uuid.hpp"
#include "src/hal/i_sensor_hal.hpp"
#include <memory>
#include <thread>
#include <chrono>

namespace integration_tests {

// Mock HAL for testing
class MockSensorHal : public hal::ISensorHal {
 public:
  MOCK_METHOD(common::Result<float>, read_value, (), (override));
  MOCK_METHOD(void, initialize, (), (override));
  MOCK_METHOD(void, shutdown, (), (override));
};

class SensorPollingTest : public ::testing::Test {
 protected:
  void SetUp() override {
    sensor_manager = std::make_unique<business::SensorManager>();
  }

  void TearDown() override {
    sensor_manager.reset();
  }

  std::unique_ptr<business::SensorManager> sensor_manager;
};

// TC-101: Register single sensor and poll successfully
TEST_F(SensorPollingTest, RegisterAndPollSensor) {
  auto sensor = std::make_shared<models::Sensor>(
      common::UUID::generate(),
      "Temperature Sensor",
      models::SensorType::TEMPERATURE,
      "°C",
      1000
  );

  auto mock_hal = std::make_shared<MockSensorHal>();
  EXPECT_CALL(*mock_hal, read_value())
      .WillOnce(testing::Return(common::Result<float>::ok(25.5f)));

  EXPECT_TRUE(sensor_manager->register_sensor(sensor, mock_hal).is_ok());

  auto poll_result = sensor_manager->poll_sensor(sensor->id());
  EXPECT_TRUE(poll_result.is_ok());
  EXPECT_NE(poll_result.value(), nullptr);
  EXPECT_FLOAT_EQ(poll_result.value()->value(), 25.5f);
}

// TC-102: Poll multiple sensors sequentially
TEST_F(SensorPollingTest, PollMultipleSensors) {
  std::vector<std::shared_ptr<models::Sensor>> sensors;
  std::vector<std::shared_ptr<MockSensorHal>> mocks;

  for (int i = 0; i < 5; ++i) {
    auto sensor = std::make_shared<models::Sensor>(
        common::UUID::generate(),
        "Sensor_" + std::to_string(i),
        models::SensorType::TEMPERATURE,
        "°C",
        1000
    );
    sensors.push_back(sensor);

    auto mock_hal = std::make_shared<MockSensorHal>();
    float expected_value = 20.0f + i * 2.5f;
    EXPECT_CALL(*mock_hal, read_value())
        .WillRepeatedly(testing::Return(
            common::Result<float>::ok(expected_value)
        ));

    mocks.push_back(mock_hal);
    EXPECT_TRUE(sensor_manager->register_sensor(sensor, mock_hal).is_ok());
  }

  // Poll each sensor
  for (size_t i = 0; i < sensors.size(); ++i) {
    auto result = sensor_manager->poll_sensor(sensors[i]->id());
    EXPECT_TRUE(result.is_ok());
    float expected = 20.0f + i * 2.5f;
    EXPECT_FLOAT_EQ(result.value()->value(), expected);
  }
}

// TC-103: Repeated polling maintains reading history
TEST_F(SensorPollingTest, RepeatedPollingSequence) {
  auto sensor = std::make_shared<models::Sensor>(
      common::UUID::generate(),
      "Repeating Sensor",
      models::SensorType::TEMPERATURE,
      "°C",
      100
  );

  auto mock_hal = std::make_shared<MockSensorHal>();
  std::vector<float> readings = {20.0f, 21.5f, 22.3f, 20.8f, 19.9f};

  for (float val : readings) {
    EXPECT_CALL(*mock_hal, read_value())
        .WillOnce(testing::Return(common::Result<float>::ok(val)));
  }

  EXPECT_TRUE(sensor_manager->register_sensor(sensor, mock_hal).is_ok());

  for (float expected : readings) {
    auto result = sensor_manager->poll_sensor(sensor->id());
    EXPECT_TRUE(result.is_ok());
    EXPECT_FLOAT_EQ(result.value()->value(), expected);
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
  }
}

// TC-104: Poll disabled sensor returns error
TEST_F(SensorPollingTest, DisabledSensorCannotBePoll) {
  auto sensor = std::make_shared<models::Sensor>(
      common::UUID::generate(),
      "Disabled Sensor",
      models::SensorType::TEMPERATURE,
      "°C",
      1000
  );
  sensor->set_enabled(false);

  auto mock_hal = std::make_shared<MockSensorHal>();
  EXPECT_TRUE(sensor_manager->register_sensor(sensor, mock_hal).is_ok());

  auto result = sensor_manager->poll_sensor(sensor->id());
  EXPECT_FALSE(result.is_ok());
}

// TC-105: Sensor state transitions from UNKNOWN to ONLINE
TEST_F(SensorPollingTest, SensorStateTransitionToOnline) {
  auto sensor = std::make_shared<models::Sensor>(
      common::UUID::generate(),
      "State Tracking Sensor",
      models::SensorType::TEMPERATURE,
      "°C",
      1000
  );

  EXPECT_EQ(sensor->status(), models::SensorStatus::UNKNOWN);

  auto mock_hal = std::make_shared<MockSensorHal>();
  EXPECT_CALL(*mock_hal, read_value())
      .WillOnce(testing::Return(common::Result<float>::ok(25.0f)));

  EXPECT_TRUE(sensor_manager->register_sensor(sensor, mock_hal).is_ok());
  auto poll_result = sensor_manager->poll_sensor(sensor->id());
  EXPECT_TRUE(poll_result.is_ok());

  auto retrieved = sensor_manager->get_sensor(sensor->id());
  EXPECT_TRUE(retrieved.is_ok());
  EXPECT_EQ(retrieved.value()->status(), models::SensorStatus::ONLINE);
}

// TC-106: Poll with varying value ranges
TEST_F(SensorPollingTest, PollVariousValueRanges) {
  struct TestCase {
    std::string name;
    float value;
    models::SensorType type;
  };

  std::vector<TestCase> cases = {
      {"Temperature", 36.5f, models::SensorType::TEMPERATURE},
      {"Humidity", 65.3f, models::SensorType::HUMIDITY},
      {"Pressure", 1013.25f, models::SensorType::PRESSURE},
      {"Light", 450.0f, models::SensorType::LIGHT},
      {"Proximity", 15.5f, models::SensorType::PROXIMITY},
  };

  for (const auto& test_case : cases) {
    auto sensor = std::make_shared<models::Sensor>(
        common::UUID::generate(),
        test_case.name,
        test_case.type,
        "unit",
        1000
    );

    auto mock_hal = std::make_shared<MockSensorHal>();
    EXPECT_CALL(*mock_hal, read_value())
        .WillOnce(testing::Return(
            common::Result<float>::ok(test_case.value)
        ));

    EXPECT_TRUE(sensor_manager->register_sensor(sensor, mock_hal).is_ok());
    auto result = sensor_manager->poll_sensor(sensor->id());
    EXPECT_TRUE(result.is_ok());
    EXPECT_FLOAT_EQ(result.value()->value(), test_case.value);
  }
}

// TC-107: Concurrent sensor polling (thread safety)
TEST_F(SensorPollingTest, ConcurrentSensorPolling) {
  std::vector<std::shared_ptr<models::Sensor>> sensors;
  std::vector<std::shared_ptr<MockSensorHal>> mocks;

  // Create 10 sensors
  for (int i = 0; i < 10; ++i) {
    auto sensor = std::make_shared<models::Sensor>(
        common::UUID::generate(),
        "ConcurrentSensor_" + std::to_string(i),
        models::SensorType::TEMPERATURE,
        "°C",
        1000
    );
    sensors.push_back(sensor);

    auto mock_hal = std::make_shared<MockSensorHal>();
    float value = 20.0f + i;
    EXPECT_CALL(*mock_hal, read_value())
        .WillRepeatedly(testing::Return(
            common::Result<float>::ok(value)
        ));

    mocks.push_back(mock_hal);
    EXPECT_TRUE(sensor_manager->register_sensor(sensor, mock_hal).is_ok());
  }

  std::vector<std::thread> threads;
  std::atomic<int> successful_polls{0};

  // Poll each sensor in parallel
  for (const auto& sensor : sensors) {
    threads.emplace_back([this, &sensor, &successful_polls]() {
      for (int j = 0; j < 5; ++j) {
        auto result = sensor_manager->poll_sensor(sensor->id());
        if (result.is_ok()) {
          successful_polls++;
        }
      }
    });
  }

  for (auto& t : threads) {
    t.join();
  }

  EXPECT_EQ(successful_polls, 50);
}

// TC-108: Polling with intermediate enable/disable
TEST_F(SensorPollingTest, ToggleSensorEnableState) {
  auto sensor = std::make_shared<models::Sensor>(
      common::UUID::generate(),
      "Toggle Sensor",
      models::SensorType::TEMPERATURE,
      "°C",
      1000
  );

  auto mock_hal = std::make_shared<MockSensorHal>();
  EXPECT_CALL(*mock_hal, read_value())
      .Times(testing::AtLeast(2))
      .WillRepeatedly(testing::Return(
          common::Result<float>::ok(25.0f)
      ));

  EXPECT_TRUE(sensor_manager->register_sensor(sensor, mock_hal).is_ok());

  // Should succeed when enabled
  EXPECT_TRUE(sensor_manager->poll_sensor(sensor->id()).is_ok());

  // Disable sensor
  EXPECT_TRUE(sensor_manager->disable_sensor(sensor->id()).is_ok());

  // Should fail when disabled
  EXPECT_FALSE(sensor_manager->poll_sensor(sensor->id()).is_ok());

  // Re-enable sensor
  EXPECT_TRUE(sensor_manager->enable_sensor(sensor->id()).is_ok());

  // Should succeed again
  EXPECT_TRUE(sensor_manager->poll_sensor(sensor->id()).is_ok());
}

}  // namespace integration_tests
