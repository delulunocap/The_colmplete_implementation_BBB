// test_helpers.hpp - Test utility functions and fixtures

#pragma once

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <memory>
#include <string>

// Forward declarations
namespace models {
  class Sensor;
  class OutputDevice;
  class Rule;
}

namespace hal {
  class ISensorHal;
  class IOutputHal;
}

namespace repositories {
  class ISensorRepository;
  class IReadingRepository;
  class IAlarmRepository;
  class IOutputRepository;
  class IRuleRepository;
}

// Test utilities
class TestHelpers {
public:
  // Create test sensor
  static std::unique_ptr<models::Sensor> createTestSensor(
    const std::string& name = "TestSensor",
    const std::string& type = "temperature",
    int pollIntervalMs = 1000
  );

  // Create test output
  static std::unique_ptr<models::OutputDevice> createTestOutput(
    const std::string& name = "TestOutput",
    const std::string& type = "relay"
  );

  // Create test rule
  static std::unique_ptr<models::Rule> createTestRule(
    const std::string& sensorId,
    const std::string& outputId,
    float threshold = 30.0f
  );
};

// Database test fixture
class DatabaseFixture : public ::testing::Test {
protected:
  void SetUp() override;
  void TearDown() override;

  // Helper methods
  void initializeDatabase();
  void clearDatabase();
  std::string getDatabasePath() const;

  std::string dbPath;
};

// Repository test fixture
class RepositoryFixture : public DatabaseFixture {
protected:
  void SetUp() override;
  void TearDown() override;

  std::shared_ptr<repositories::ISensorRepository> sensorRepo;
  std::shared_ptr<repositories::IReadingRepository> readingRepo;
  std::shared_ptr<repositories::IAlarmRepository> alarmRepo;
  std::shared_ptr<repositories::IOutputRepository> outputRepo;
  std::shared_ptr<repositories::IRuleRepository> ruleRepo;
};

// HAL test fixture (with mocks)
class HalFixture : public ::testing::Test {
protected:
  void SetUp() override;
  void TearDown() override;

  std::shared_ptr<hal::ISensorHal> sensorHal;
  std::shared_ptr<hal::IOutputHal> outputHal;
};

// Mock sensor readings generator
class SensorReadingGenerator {
public:
  SensorReadingGenerator(float startValue = 20.0f);

  float getNextReading();
  void setFailure();
  void setSuccess();

private:
  float currentValue;
  bool shouldFail;
};
