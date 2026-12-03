#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "src/business/sensor_manager.hpp"
#include "src/models/sensor.hpp"
#include "src/common/uuid.hpp"
#include "src/hal/i_sensor_hal.hpp"
#include <memory>
#include <chrono>
#include <thread>

namespace integration_tests {

class MockSensorHalForFailure : public hal::ISensorHal {
 public:
  MOCK_METHOD(common::Result<float>, read_value, (), (override));
  MOCK_METHOD(void, initialize, (), (override));
  MOCK_METHOD(void, shutdown, (), (override));
};

class SensorFailureTest : public ::testing::Test {
 protected:
  void SetUp() override {
    sensor_manager = std::make_unique<business::SensorManager>();
  }

  void TearDown() override {
    sensor_manager.reset();
  }

  std::unique_ptr<business::SensorManager> sensor_manager;
};

// TC-201: Single poll failure doesn't transition to OFFLINE
TEST_F(SensorFailureTest, SingleFailureDoesNotCauseOfflineTransition) {
  auto sensor = std::make_shared<models::Sensor>(
      common::UUID::generate(),
      "Failure Test Sensor",
      models::SensorType::TEMPERATURE,
      "°C",
      1000
  );

  auto mock_hal = std::make_shared<MockSensorHalForFailure>();

  // First call succeeds, second fails
  EXPECT_CALL(*mock_hal, read_value())
      .WillOnce(testing::Return(common::Result<float>::ok(25.0f)))
      .WillOnce(testing::Return(
          common::Result<float>::error("HAL communication error")
      ));

  EXPECT_TRUE(sensor_manager->register_sensor(sensor, mock_hal).is_ok());

  // First poll succeeds
  auto result1 = sensor_manager->poll_sensor(sensor->id());
  EXPECT_TRUE(result1.is_ok());
  auto retrieved = sensor_manager->get_sensor(sensor->id());
  EXPECT_EQ(retrieved.value()->status(), models::SensorStatus::ONLINE);

  // Second poll fails
  auto result2 = sensor_manager->poll_sensor(sensor->id());
  EXPECT_FALSE(result2.is_ok());

  // Should still be ONLINE (not OFFLINE yet, only 1 failure)
  retrieved = sensor_manager->get_sensor(sensor->id());
  EXPECT_EQ(retrieved.value()->status(), models::SensorStatus::ONLINE);
}

// TC-202: Multiple consecutive failures transition to OFFLINE
TEST_F(SensorFailureTest, MultipleConsecutiveFailuresGoOffline) {
  auto sensor = std::make_shared<models::Sensor>(
      common::UUID::generate(),
      "Multi-Failure Sensor",
      models::SensorType::TEMPERATURE,
      "°C",
      1000
  );

  auto mock_hal = std::make_shared<MockSensorHalForFailure>();

  // All calls fail
  EXPECT_CALL(*mock_hal, read_value())
      .WillRepeatedly(testing::Return(
          common::Result<float>::error("HAL communication error")
      ));

  EXPECT_TRUE(sensor_manager->register_sensor(sensor, mock_hal).is_ok());

  // Accumulate failures (threshold is typically 3)
  for (int i = 0; i < 4; ++i) {
    auto result = sensor_manager->poll_sensor(sensor->id());
    EXPECT_FALSE(result.is_ok());
  }

  // Should now be OFFLINE
  auto retrieved = sensor_manager->get_sensor(sensor->id());
  EXPECT_EQ(retrieved.value()->status(), models::SensorStatus::OFFLINE);
}

// TC-203: Recovery from OFFLINE state via successful poll
TEST_F(SensorFailureTest, RecoverFromOfflineState) {
  auto sensor = std::make_shared<models::Sensor>(
      common::UUID::generate(),
      "Recovery Sensor",
      models::SensorType::TEMPERATURE,
      "°C",
      1000
  );

  auto mock_hal = std::make_shared<MockSensorHalForFailure>();

  // Start with failures, then success
  EXPECT_CALL(*mock_hal, read_value())
      .WillOnce(testing::Return(
          common::Result<float>::error("Error 1")
      ))
      .WillOnce(testing::Return(
          common::Result<float>::error("Error 2")
      ))
      .WillOnce(testing::Return(
          common::Result<float>::error("Error 3")
      ))
      .WillOnce(testing::Return(common::Result<float>::ok(25.0f)));

  EXPECT_TRUE(sensor_manager->register_sensor(sensor, mock_hal).is_ok());

  // Drive to OFFLINE
  for (int i = 0; i < 3; ++i) {
    sensor_manager->poll_sensor(sensor->id());
  }

  auto retrieved = sensor_manager->get_sensor(sensor->id());
  EXPECT_EQ(retrieved.value()->status(), models::SensorStatus::OFFLINE);

  // Recovery poll
  auto result = sensor_manager->poll_sensor(sensor->id());
  EXPECT_TRUE(result.is_ok());

  // Should be back ONLINE
  retrieved = sensor_manager->get_sensor(sensor->id());
  EXPECT_EQ(retrieved.value()->status(), models::SensorStatus::ONLINE);
}

// TC-204: Interleaved success/failure prevents offline transition
TEST_F(SensorFailureTest, InterleavedSuccessResetsFailureCounter) {
  auto sensor = std::make_shared<models::Sensor>(
      common::UUID::generate(),
      "Interleaved Sensor",
      models::SensorType::TEMPERATURE,
      "°C",
      1000
  );

  auto mock_hal = std::make_shared<MockSensorHalForFailure>();

  // Pattern: fail, fail, success, fail, fail, success (never reaches 3 consecutive)
  EXPECT_CALL(*mock_hal, read_value())
      .WillOnce(testing::Return(
          common::Result<float>::error("Error")
      ))
      .WillOnce(testing::Return(
          common::Result<float>::error("Error")
      ))
      .WillOnce(testing::Return(common::Result<float>::ok(25.0f)))
      .WillOnce(testing::Return(
          common::Result<float>::error("Error")
      ))
      .WillOnce(testing::Return(
          common::Result<float>::error("Error")
      ))
      .WillOnce(testing::Return(common::Result<float>::ok(26.0f)));

  EXPECT_TRUE(sensor_manager->register_sensor(sensor, mock_hal).is_ok());

  for (int i = 0; i < 6; ++i) {
    sensor_manager->poll_sensor(sensor->id());
  }

  // Should still be ONLINE (never had 3 consecutive failures)
  auto retrieved = sensor_manager->get_sensor(sensor->id());
  EXPECT_EQ(retrieved.value()->status(), models::SensorStatus::ONLINE);
}

// TC-205: Different sensor failures don't affect each other
TEST_F(SensorFailureTest, IndependentSensorFailures) {
  auto sensor1 = std::make_shared<models::Sensor>(
      common::UUID::generate(),
      "Sensor1",
      models::SensorType::TEMPERATURE,
      "°C",
      1000
  );

  auto sensor2 = std::make_shared<models::Sensor>(
      common::UUID::generate(),
      "Sensor2",
      models::SensorType::HUMIDITY,
      "%",
      1000
  );

  auto mock_hal1 = std::make_shared<MockSensorHalForFailure>();
  auto mock_hal2 = std::make_shared<MockSensorHalForFailure>();

  // Sensor1 fails repeatedly
  EXPECT_CALL(*mock_hal1, read_value())
      .WillRepeatedly(testing::Return(
          common::Result<float>::error("Sensor1 error")
      ));

  // Sensor2 succeeds
  EXPECT_CALL(*mock_hal2, read_value())
      .WillRepeatedly(testing::Return(common::Result<float>::ok(55.0f)));

  EXPECT_TRUE(sensor_manager->register_sensor(sensor1, mock_hal1).is_ok());
  EXPECT_TRUE(sensor_manager->register_sensor(sensor2, mock_hal2).is_ok());

  // Poll both multiple times
  for (int i = 0; i < 4; ++i) {
    sensor_manager->poll_sensor(sensor1->id());
    sensor_manager->poll_sensor(sensor2->id());
  }

  // Sensor1 should be OFFLINE
  auto s1 = sensor_manager->get_sensor(sensor1->id());
  EXPECT_EQ(s1.value()->status(), models::SensorStatus::OFFLINE);

  // Sensor2 should be ONLINE
  auto s2 = sensor_manager->get_sensor(sensor2->id());
  EXPECT_EQ(s2.value()->status(), models::SensorStatus::ONLINE);
}

// TC-206: Handle poll failure event publication
TEST_F(SensorFailureTest, PollFailureCallbackInvoked) {
  auto sensor = std::make_shared<models::Sensor>(
      common::UUID::generate(),
      "Callback Sensor",
      models::SensorType::TEMPERATURE,
      "°C",
      1000
  );

  auto mock_hal = std::make_shared<MockSensorHalForFailure>();

  EXPECT_CALL(*mock_hal, read_value())
      .WillOnce(testing::Return(common::Result<float>::ok(25.0f)))
      .WillOnce(testing::Return(
          common::Result<float>::error("Fail")
      ));

  EXPECT_TRUE(sensor_manager->register_sensor(sensor, mock_hal).is_ok());

  auto result1 = sensor_manager->poll_sensor(sensor->id());
  EXPECT_TRUE(result1.is_ok());

  auto result2 = sensor_manager->poll_sensor(sensor->id());
  EXPECT_FALSE(result2.is_ok());

  // Invoke failure handler
  auto handle_result = sensor_manager->handle_poll_failure(sensor->id());
  EXPECT_TRUE(handle_result.is_ok());
}

// TC-207: Failure in unregistered sensor returns error
TEST_F(SensorFailureTest, FailureOnUnregisteredSensorReturnsError) {
  auto sensor_id = common::UUID::generate();
  auto result = sensor_manager->handle_poll_failure(sensor_id);
  EXPECT_FALSE(result.is_ok());
}

// TC-208: Rapid successive failures trigger offline quickly
TEST_F(SensorFailureTest, RapidFailureSequence) {
  auto sensor = std::make_shared<models::Sensor>(
      common::UUID::generate(),
      "Rapid Failure Sensor",
      models::SensorType::TEMPERATURE,
      "°C",
      100  // Fast polling
  );

  auto mock_hal = std::make_shared<MockSensorHalForFailure>();

  EXPECT_CALL(*mock_hal, read_value())
      .WillRepeatedly(testing::Return(
          common::Result<float>::error("Rapid failure")
      ));

  EXPECT_TRUE(sensor_manager->register_sensor(sensor, mock_hal).is_ok());

  auto start = std::chrono::high_resolution_clock::now();

  // Rapid polling until offline
  int poll_count = 0;
  for (int i = 0; i < 10; ++i) {
    sensor_manager->poll_sensor(sensor->id());
    poll_count++;

    auto retrieved = sensor_manager->get_sensor(sensor->id());
    if (retrieved.value()->status() == models::SensorStatus::OFFLINE) {
      break;
    }
  }

  auto end = std::chrono::high_resolution_clock::now();
  auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);

  // Should transition within reasonable time
  EXPECT_LT(duration.count(), 5000);  // Less than 5 seconds
  EXPECT_LE(poll_count, 5);  // Should reach offline within 5 attempts
}

}  // namespace integration_tests
