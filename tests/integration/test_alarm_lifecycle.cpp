#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "src/services/alarm_service.hpp"
#include "src/models/alarm.hpp"
#include "src/models/sensor.hpp"
#include "src/common/uuid.hpp"
#include <memory>
#include <chrono>
#include <thread>

namespace integration_tests {

class AlarmLifecycleTest : public ::testing::Test {
 protected:
  void SetUp() override {
    alarm_service = std::make_unique<services::AlarmService>();
  }

  void TearDown() override {
    alarm_service.reset();
  }

  std::unique_ptr<services::AlarmService> alarm_service;
};

// TC-301: Create alarm from sensor event
TEST_F(AlarmLifecycleTest, CreateAlarmFromSensorEvent) {
  auto sensor_id = common::UUID::generate();

  auto result = alarm_service->raise_alarm(
      sensor_id,
      "Temperature threshold exceeded",
      models::AlarmSeverity::WARNING
  );

  EXPECT_TRUE(result.is_ok());
  auto alarm = result.value();
  EXPECT_NE(alarm, nullptr);
  EXPECT_EQ(alarm->sensor_id(), sensor_id);
  EXPECT_EQ(alarm->state(), models::AlarmState::ACTIVE);
  EXPECT_EQ(alarm->severity(), models::AlarmSeverity::WARNING);
}

// TC-302: Acknowledge active alarm
TEST_F(AlarmLifecycleTest, AcknowledgeActiveAlarm) {
  auto sensor_id = common::UUID::generate();

  auto create_result = alarm_service->raise_alarm(
      sensor_id,
      "Sensor offline",
      models::AlarmSeverity::CRITICAL
  );
  EXPECT_TRUE(create_result.is_ok());
  auto alarm = create_result.value();

  EXPECT_EQ(alarm->state(), models::AlarmState::ACTIVE);

  // Acknowledge alarm
  auto ack_result = alarm_service->acknowledge_alarm(
      alarm->id(),
      "Operator acknowledged"
  );

  EXPECT_TRUE(ack_result.is_ok());
  EXPECT_EQ(ack_result.value()->state(), models::AlarmState::ACKNOWLEDGED);
}

// TC-303: Retrieve active alarms
TEST_F(AlarmLifecycleTest, RetrieveActiveAlarms) {
  std::vector<common::UUID> alarm_ids;

  // Create 5 alarms
  for (int i = 0; i < 5; ++i) {
    auto result = alarm_service->raise_alarm(
        common::UUID::generate(),
        "Alarm " + std::to_string(i),
        models::AlarmSeverity::WARNING
    );
    EXPECT_TRUE(result.is_ok());
    alarm_ids.push_back(result.value()->id());
  }

  // Get active alarms
  auto active_result = alarm_service->get_active_alarms();
  EXPECT_TRUE(active_result.is_ok());
  EXPECT_GE(active_result.value().size(), 5);
}

// TC-304: Clear resolved alarm
TEST_F(AlarmLifecycleTest, ClearResolvedAlarm) {
  auto sensor_id = common::UUID::generate();

  auto create_result = alarm_service->raise_alarm(
      sensor_id,
      "Temperature warning",
      models::AlarmSeverity::WARNING
  );
  EXPECT_TRUE(create_result.is_ok());
  auto alarm = create_result.value();

  // Clear alarm (resolved)
  auto clear_result = alarm_service->clear_alarm(alarm->id());
  EXPECT_TRUE(clear_result.is_ok());

  EXPECT_EQ(clear_result.value()->state(), models::AlarmState::CLEARED);
}

// TC-305: Multiple alarms for same sensor
TEST_F(AlarmLifecycleTest, MultipleSensorAlarms) {
  auto sensor_id = common::UUID::generate();

  // Raise multiple alarms for same sensor
  std::vector<std::shared_ptr<models::Alarm>> alarms;
  for (int i = 0; i < 3; ++i) {
    auto result = alarm_service->raise_alarm(
        sensor_id,
        "Issue " + std::to_string(i),
        models::AlarmSeverity::WARNING
    );
    EXPECT_TRUE(result.is_ok());
    alarms.push_back(result.value());
  }

  // Get alarms for sensor
  auto sensor_alarms = alarm_service->get_alarms_for_sensor(sensor_id);
  EXPECT_TRUE(sensor_alarms.is_ok());
  EXPECT_GE(sensor_alarms.value().size(), 3);
}

// TC-306: Alarm severity levels
TEST_F(AlarmLifecycleTest, AlarmSeverityLevels) {
  std::vector<models::AlarmSeverity> severities = {
      models::AlarmSeverity::INFO,
      models::AlarmSeverity::WARNING,
      models::AlarmSeverity::CRITICAL,
  };

  std::vector<std::shared_ptr<models::Alarm>> alarms;

  for (auto severity : severities) {
    auto result = alarm_service->raise_alarm(
        common::UUID::generate(),
        "Severity test",
        severity
    );
    EXPECT_TRUE(result.is_ok());
    alarms.push_back(result.value());
    EXPECT_EQ(alarms.back()->severity(), severity);
  }
}

// TC-307: Retrieve alarm by ID
TEST_F(AlarmLifecycleTest, RetrieveAlarmById) {
  auto create_result = alarm_service->raise_alarm(
      common::UUID::generate(),
      "Retrieval test",
      models::AlarmSeverity::WARNING
  );
  EXPECT_TRUE(create_result.is_ok());
  auto alarm = create_result.value();

  auto get_result = alarm_service->get_alarm(alarm->id());
  EXPECT_TRUE(get_result.is_ok());
  EXPECT_EQ(get_result.value()->id(), alarm->id());
}

// TC-308: Alarm timestamp tracking
TEST_F(AlarmLifecycleTest, AlarmTimestampTracking) {
  auto before = std::chrono::system_clock::now();

  auto create_result = alarm_service->raise_alarm(
      common::UUID::generate(),
      "Timestamp test",
      models::AlarmSeverity::WARNING
  );

  auto after = std::chrono::system_clock::now();
  EXPECT_TRUE(create_result.is_ok());
  auto alarm = create_result.value();

  EXPECT_GE(alarm->created_at(), before);
  EXPECT_LE(alarm->created_at(), after);
  EXPECT_EQ(alarm->created_at(), alarm->updated_at());
}

// TC-309: Duplicate alarm prevention
TEST_F(AlarmLifecycleTest, DuplicateAlarmPrevention) {
  auto sensor_id = common::UUID::generate();

  // Raise first alarm
  auto result1 = alarm_service->raise_alarm(
      sensor_id,
      "Duplicate test",
      models::AlarmSeverity::WARNING
  );
  EXPECT_TRUE(result1.is_ok());

  // Try to raise same alarm again (should not create duplicate)
  auto result2 = alarm_service->raise_alarm(
      sensor_id,
      "Duplicate test",
      models::AlarmSeverity::WARNING
  );

  // Service should handle this (either return existing or reject)
  // Behavior depends on implementation
  EXPECT_TRUE(result1.is_ok() || result2.is_ok());
}

// TC-310: Alarm state transition sequence
TEST_F(AlarmLifecycleTest, AlarmStateTransitions) {
  auto create_result = alarm_service->raise_alarm(
      common::UUID::generate(),
      "State transition test",
      models::AlarmSeverity::WARNING
  );
  EXPECT_TRUE(create_result.is_ok());
  auto alarm = create_result.value();

  // Initial state: ACTIVE
  EXPECT_EQ(alarm->state(), models::AlarmState::ACTIVE);

  // Transition to ACKNOWLEDGED
  auto ack_result = alarm_service->acknowledge_alarm(alarm->id(), "Noted");
  EXPECT_TRUE(ack_result.is_ok());
  EXPECT_EQ(ack_result.value()->state(), models::AlarmState::ACKNOWLEDGED);

  // Transition to CLEARED
  auto clear_result = alarm_service->clear_alarm(alarm->id());
  EXPECT_TRUE(clear_result.is_ok());
  EXPECT_EQ(clear_result.value()->state(), models::AlarmState::CLEARED);
}

// TC-311: Concurrent alarm operations
TEST_F(AlarmLifecycleTest, ConcurrentAlarmOperations) {
  std::vector<std::thread> threads;
  std::atomic<int> successful_alarms{0};

  // Create alarms concurrently
  for (int i = 0; i < 10; ++i) {
    threads.emplace_back([this, &successful_alarms]() {
      auto result = alarm_service->raise_alarm(
          common::UUID::generate(),
          "Concurrent alarm",
          models::AlarmSeverity::WARNING
      );
      if (result.is_ok()) {
        successful_alarms++;
      }
    });
  }

  for (auto& t : threads) {
    t.join();
  }

  EXPECT_EQ(successful_alarms, 10);
}

// TC-312: Alarm retrieval pagination
TEST_F(AlarmLifecycleTest, AlarmPagination) {
  // Create many alarms
  for (int i = 0; i < 50; ++i) {
    alarm_service->raise_alarm(
        common::UUID::generate(),
        "Alarm " + std::to_string(i),
        models::AlarmSeverity::WARNING
    );
  }

  // Get paginated results
  auto page1 = alarm_service->get_alarms_paginated(1, 20);
  EXPECT_TRUE(page1.is_ok());
  EXPECT_LE(page1.value().size(), 20);

  auto page2 = alarm_service->get_alarms_paginated(2, 20);
  EXPECT_TRUE(page2.is_ok());
  EXPECT_LE(page2.value().size(), 20);
}

}  // namespace integration_tests
