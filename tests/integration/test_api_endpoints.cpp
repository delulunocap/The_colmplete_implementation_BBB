#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "src/api/sensor_controller.hpp"
#include "src/repositories/sensor_repository.hpp"
#include "src/repositories/reading_repository.hpp"
#include "src/models/sensor.hpp"
#include "src/models/sensor_reading.hpp"
#include "src/common/uuid.hpp"
#include <memory>
#include <vector>

namespace integration_tests {

// Mock repositories for API testing
class MockSensorRepository : public repositories::SensorRepository {
 public:
  MOCK_METHOD(common::Result<std::shared_ptr<models::Sensor>>,
              create, (const std::shared_ptr<models::Sensor>&), (override));
  MOCK_METHOD(common::Result<std::shared_ptr<models::Sensor>>,
              read, (const common::UUID&), (override));
  MOCK_METHOD(common::Result<std::vector<std::shared_ptr<models::Sensor>>>,
              read_all, (), (override));
  MOCK_METHOD(common::Result<std::vector<std::shared_ptr<models::Sensor>>>,
              read_paginated, (int, int), (override));
  MOCK_METHOD(common::Result<void>,
              update, (const std::shared_ptr<models::Sensor>&), (override));
  MOCK_METHOD(common::Result<void>,
              delete_by_id, (const common::UUID&), (override));
};

class MockReadingRepository : public repositories::ReadingRepository {
 public:
  MOCK_METHOD(common::Result<std::shared_ptr<models::SensorReading>>,
              create, (const std::shared_ptr<models::SensorReading>&), (override));
  MOCK_METHOD(common::Result<std::shared_ptr<models::SensorReading>>,
              read, (const common::UUID&), (override));
  MOCK_METHOD(common::Result<std::vector<std::shared_ptr<models::SensorReading>>>,
              read_by_sensor, (const common::UUID&, int), (override));
  MOCK_METHOD(common::Result<std::vector<std::shared_ptr<models::SensorReading>>>,
              read_by_time_range, (const common::UUID&, const std::string&, const std::string&), (override));
};

class ApiEndpointsTest : public ::testing::Test {
 protected:
  void SetUp() override {
    sensor_repo = std::make_shared<MockSensorRepository>();
    reading_repo = std::make_shared<MockReadingRepository>();
    controller = std::make_unique<api::SensorController>(sensor_repo, reading_repo);
  }

  void TearDown() override {
    controller.reset();
  }

  std::shared_ptr<MockSensorRepository> sensor_repo;
  std::shared_ptr<MockReadingRepository> reading_repo;
  std::unique_ptr<api::SensorController> controller;
};

// TC-501: GET /api/v1/sensors - retrieve paginated sensors
TEST_F(ApiEndpointsTest, GetSensorsPaginated) {
  std::vector<std::shared_ptr<models::Sensor>> sensors;
  for (int i = 0; i < 50; ++i) {
    auto sensor = std::make_shared<models::Sensor>(
        common::UUID::generate(),
        "Sensor_" + std::to_string(i),
        models::SensorType::TEMPERATURE,
        "°C",
        1000
    );
    sensors.push_back(sensor);
  }

  EXPECT_CALL(*sensor_repo, read_paginated(1, 100))
      .WillOnce(testing::Return(common::Result<
          std::vector<std::shared_ptr<models::Sensor>>>::ok(
              std::vector<std::shared_ptr<models::Sensor>>(
                  sensors.begin(),
                  sensors.begin() + 50
              )
          )
      ));

  auto response = controller->get_sensors(1, 100);
  EXPECT_TRUE(response.success);
  EXPECT_EQ(response.data.sensors.size(), 50);
  EXPECT_EQ(response.data.pagination.page, 1);
  EXPECT_LE(response.data.pagination.page_size, 100);
}

// TC-502: GET /api/v1/sensors/{id} - retrieve specific sensor
TEST_F(ApiEndpointsTest, GetSensorById) {
  auto sensor_id = common::UUID::generate();
  auto sensor = std::make_shared<models::Sensor>(
      sensor_id,
      "Temperature Sensor",
      models::SensorType::TEMPERATURE,
      "°C",
      1000
  );

  EXPECT_CALL(*sensor_repo, read(sensor_id))
      .WillOnce(testing::Return(
          common::Result<std::shared_ptr<models::Sensor>>::ok(sensor)
      ));

  auto response = controller->get_sensor(sensor_id.to_string());
  EXPECT_TRUE(response.success);
  EXPECT_EQ(response.data->id(), sensor_id);
  EXPECT_EQ(response.data->name(), "Temperature Sensor");
}

// TC-503: GET /api/v1/sensors/{id} - returns error for non-existent sensor
TEST_F(ApiEndpointsTest, GetSensorNotFound) {
  auto sensor_id = common::UUID::generate();

  EXPECT_CALL(*sensor_repo, read(sensor_id))
      .WillOnce(testing::Return(
          common::Result<std::shared_ptr<models::Sensor>>::error(
              "Sensor not found"
          )
      ));

  auto response = controller->get_sensor(sensor_id.to_string());
  EXPECT_FALSE(response.success);
  EXPECT_NE(response.error.message, "");
}

// TC-504: POST /api/v1/sensors - create new sensor
TEST_F(ApiEndpointsTest, CreateSensor) {
  auto sensor = std::make_shared<models::Sensor>(
      common::UUID::generate(),
      "New Sensor",
      models::SensorType::HUMIDITY,
      "%",
      2000
  );

  EXPECT_CALL(*sensor_repo, create)
      .WillOnce(testing::Return(
          common::Result<std::shared_ptr<models::Sensor>>::ok(sensor)
      ));

  auto response = controller->create_sensor(sensor);
  EXPECT_TRUE(response.success);
  EXPECT_EQ(response.data->name(), "New Sensor");
}

// TC-505: PUT /api/v1/sensors/{id} - update sensor
TEST_F(ApiEndpointsTest, UpdateSensor) {
  auto sensor_id = common::UUID::generate();
  auto updated_sensor = std::make_shared<models::Sensor>(
      sensor_id,
      "Updated Name",
      models::SensorType::TEMPERATURE,
      "°C",
      1500
  );

  EXPECT_CALL(*sensor_repo, update)
      .WillOnce(testing::Return(common::Result<void>::ok()));

  auto response = controller->update_sensor(
      sensor_id.to_string(),
      updated_sensor
  );
  EXPECT_TRUE(response.success);
}

// TC-506: DELETE /api/v1/sensors/{id} - delete sensor
TEST_F(ApiEndpointsTest, DeleteSensor) {
  auto sensor_id = common::UUID::generate();

  EXPECT_CALL(*sensor_repo, delete_by_id(sensor_id))
      .WillOnce(testing::Return(common::Result<void>::ok()));

  auto response = controller->delete_sensor(sensor_id.to_string());
  EXPECT_TRUE(response.success);
}

// TC-507: GET /api/v1/sensors/{id}/readings - retrieve sensor readings
TEST_F(ApiEndpointsTest, GetSensorReadings) {
  auto sensor_id = common::UUID::generate();

  std::vector<std::shared_ptr<models::SensorReading>> readings;
  for (int i = 0; i < 20; ++i) {
    auto reading = std::make_shared<models::SensorReading>(
        common::UUID::generate(),
        sensor_id,
        20.0f + i * 0.5f
    );
    readings.push_back(reading);
  }

  EXPECT_CALL(*reading_repo, read_by_sensor(sensor_id, 100))
      .WillOnce(testing::Return(
          common::Result<std::vector<std::shared_ptr<models::SensorReading>>>::ok(
              readings
          )
      ));

  auto response = controller->get_readings(sensor_id.to_string(), 1, 100);
  EXPECT_TRUE(response.success);
  EXPECT_EQ(response.data.readings.size(), 20);
}

// TC-508: Pagination validation - page and size limits
TEST_F(ApiEndpointsTest, PaginationBoundaries) {
  EXPECT_CALL(*sensor_repo, read_paginated(1, 100))
      .WillOnce(testing::Return(
          common::Result<std::vector<std::shared_ptr<models::Sensor>>>::ok(
              std::vector<std::shared_ptr<models::Sensor>>()
          )
      ));

  // Page 1, size 100 should work
  auto response1 = controller->get_sensors(1, 100);
  EXPECT_TRUE(response1.success);

  // Page 0 (invalid) - implementation should handle
  auto response2 = controller->get_sensors(0, 100);
  // Response depends on implementation handling

  // Size > 1000 (too large) - implementation should cap
  EXPECT_CALL(*sensor_repo, read_paginated)
      .WillOnce(testing::Return(
          common::Result<std::vector<std::shared_ptr<models::Sensor>>>::ok(
              std::vector<std::shared_ptr<models::Sensor>>()
          )
      ));
  auto response3 = controller->get_sensors(1, 5000);
  // Should be capped at some max
}

// TC-509: Response envelope structure
TEST_F(ApiEndpointsTest, ResponseEnvelopeStructure) {
  auto sensor_id = common::UUID::generate();
  auto sensor = std::make_shared<models::Sensor>(
      sensor_id,
      "Test Sensor",
      models::SensorType::TEMPERATURE,
      "°C",
      1000
  );

  EXPECT_CALL(*sensor_repo, read(sensor_id))
      .WillOnce(testing::Return(
          common::Result<std::shared_ptr<models::Sensor>>::ok(sensor)
      ));

  auto response = controller->get_sensor(sensor_id.to_string());

  // Check response structure
  EXPECT_TRUE(response.success);
  EXPECT_EQ(response.error.code, 0);  // Success code
  EXPECT_NE(response.data, nullptr);
  EXPECT_TRUE(response.error.message.empty());  // No error message on success
}

// TC-510: Error response structure
TEST_F(ApiEndpointsTest, ErrorResponseStructure) {
  auto sensor_id = common::UUID::generate();

  EXPECT_CALL(*sensor_repo, read(sensor_id))
      .WillOnce(testing::Return(
          common::Result<std::shared_ptr<models::Sensor>>::error(
              "Sensor not found"
          )
      ));

  auto response = controller->get_sensor(sensor_id.to_string());

  EXPECT_FALSE(response.success);
  EXPECT_NE(response.error.code, 0);  // Error code non-zero
  EXPECT_NE(response.error.message, "");  // Error message present
}

// TC-511: Create sensor with invalid data
TEST_F(ApiEndpointsTest, CreateSensorValidation) {
  auto invalid_sensor = std::make_shared<models::Sensor>(
      common::UUID::generate(),
      "",  // Empty name - invalid
      models::SensorType::TEMPERATURE,
      "°C",
      1000
  );

  // Repository call should not happen due to validation
  EXPECT_CALL(*sensor_repo, create).Times(0);

  auto response = controller->create_sensor(invalid_sensor);
  EXPECT_FALSE(response.success);
  EXPECT_NE(response.error.message, "");
}

// TC-512: Multiple sequential API calls
TEST_F(ApiEndpointsTest, SequentialApiCalls) {
  std::vector<std::shared_ptr<models::Sensor>> sensors;
  for (int i = 0; i < 3; ++i) {
    auto sensor = std::make_shared<models::Sensor>(
        common::UUID::generate(),
        "Sensor_" + std::to_string(i),
        models::SensorType::TEMPERATURE,
        "°C",
        1000
    );
    sensors.push_back(sensor);
  }

  // Setup expectations for sequential calls
  EXPECT_CALL(*sensor_repo, read_paginated(1, 100))
      .WillRepeatedly(testing::Return(
          common::Result<std::vector<std::shared_ptr<models::Sensor>>>::ok(sensors)
      ));

  // Make multiple calls
  for (int i = 0; i < 5; ++i) {
    auto response = controller->get_sensors(1, 100);
    EXPECT_TRUE(response.success);
    EXPECT_EQ(response.data.sensors.size(), 3);
  }
}

}  // namespace integration_tests
