#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "src/business/rule_engine.hpp"
#include "src/models/rule.hpp"
#include "src/models/sensor_reading.hpp"
#include "src/common/uuid.hpp"
#include <memory>

namespace integration_tests {

class RuleExecutionTest : public ::testing::Test {
 protected:
  void SetUp() override {
    rule_engine = std::make_unique<business::RuleEngine>();
  }

  void TearDown() override {
    rule_engine.reset();
  }

  std::unique_ptr<business::RuleEngine> rule_engine;
};

// TC-401: Register single rule
TEST_F(RuleExecutionTest, RegisterSingleRule) {
  auto sensor_id = common::UUID::generate();
  auto output_id = common::UUID::generate();

  auto rule = std::make_shared<models::Rule>(
      common::UUID::generate(),
      sensor_id,
      output_id,
      "temperature >= 30",
      30.0f,
      models::OutputState::ON,
      1  // priority
  );

  auto result = rule_engine->register_rule(rule);
  EXPECT_TRUE(result.is_ok());
}

// TC-402: Rule triggered when threshold exceeded
TEST_F(RuleExecutionTest, RuleTriggeredAboveThreshold) {
  auto sensor_id = common::UUID::generate();
  auto output_id = common::UUID::generate();

  auto rule = std::make_shared<models::Rule>(
      common::UUID::generate(),
      sensor_id,
      output_id,
      "temperature >= 30",
      30.0f,
      models::OutputState::ON,
      1
  );

  EXPECT_TRUE(rule_engine->register_rule(rule).is_ok());

  // Create reading that exceeds threshold
  auto reading = std::make_shared<models::SensorReading>(
      common::UUID::generate(),
      sensor_id,
      35.5f
  );

  auto eval_result = rule_engine->evaluate_reading(reading);
  EXPECT_TRUE(eval_result.is_ok());
  EXPECT_GE(eval_result.value().size(), 1);
  EXPECT_EQ(eval_result.value()[0]->id(), rule->id());
}

// TC-403: Rule not triggered when below threshold
TEST_F(RuleExecutionTest, RuleNotTriggeredBelowThreshold) {
  auto sensor_id = common::UUID::generate();
  auto output_id = common::UUID::generate();

  auto rule = std::make_shared<models::Rule>(
      common::UUID::generate(),
      sensor_id,
      output_id,
      "temperature >= 30",
      30.0f,
      models::OutputState::ON,
      1
  );

  EXPECT_TRUE(rule_engine->register_rule(rule).is_ok());

  // Create reading below threshold
  auto reading = std::make_shared<models::SensorReading>(
      common::UUID::generate(),
      sensor_id,
      25.0f
  );

  auto eval_result = rule_engine->evaluate_reading(reading);
  EXPECT_TRUE(eval_result.is_ok());
  EXPECT_EQ(eval_result.value().size(), 0);
}

// TC-404: Multiple rules for same sensor
TEST_F(RuleExecutionTest, MultipleRulesForSameSensor) {
  auto sensor_id = common::UUID::generate();

  // Rule 1: Activate cooling if temp > 30
  auto rule1 = std::make_shared<models::Rule>(
      common::UUID::generate(),
      sensor_id,
      common::UUID::generate(),
      "temperature >= 30",
      30.0f,
      models::OutputState::ON,
      1
  );

  // Rule 2: Deactivate cooling if temp < 20
  auto rule2 = std::make_shared<models::Rule>(
      common::UUID::generate(),
      sensor_id,
      common::UUID::generate(),
      "temperature < 20",
      20.0f,
      models::OutputState::OFF,
      1
  );

  EXPECT_TRUE(rule_engine->register_rule(rule1).is_ok());
  EXPECT_TRUE(rule_engine->register_rule(rule2).is_ok());

  // Test with high temperature - should trigger rule1
  auto reading_high = std::make_shared<models::SensorReading>(
      common::UUID::generate(),
      sensor_id,
      35.0f
  );
  auto result_high = rule_engine->evaluate_reading(reading_high);
  EXPECT_TRUE(result_high.is_ok());
  EXPECT_EQ(result_high.value().size(), 1);
  EXPECT_EQ(result_high.value()[0]->id(), rule1->id());

  // Test with low temperature - should trigger rule2
  auto reading_low = std::make_shared<models::SensorReading>(
      common::UUID::generate(),
      sensor_id,
      15.0f
  );
  auto result_low = rule_engine->evaluate_reading(reading_low);
  EXPECT_TRUE(result_low.is_ok());
  EXPECT_EQ(result_low.value().size(), 1);
  EXPECT_EQ(result_low.value()[0]->id(), rule2->id());

  // Test with mid temperature - should trigger neither
  auto reading_mid = std::make_shared<models::SensorReading>(
      common::UUID::generate(),
      sensor_id,
      25.0f
  );
  auto result_mid = rule_engine->evaluate_reading(reading_mid);
  EXPECT_TRUE(result_mid.is_ok());
  EXPECT_EQ(result_mid.value().size(), 0);
}

// TC-405: Rule priority determines execution order
TEST_F(RuleExecutionTest, RulePriorityOrder) {
  auto sensor_id = common::UUID::generate();

  // Create 3 rules with different priorities
  auto rule_low = std::make_shared<models::Rule>(
      common::UUID::generate(),
      sensor_id,
      common::UUID::generate(),
      "temp >= 25",
      25.0f,
      models::OutputState::ON,
      1  // low priority
  );

  auto rule_mid = std::make_shared<models::Rule>(
      common::UUID::generate(),
      sensor_id,
      common::UUID::generate(),
      "temp >= 25",
      25.0f,
      models::OutputState::ON,
      5  // medium priority
  );

  auto rule_high = std::make_shared<models::Rule>(
      common::UUID::generate(),
      sensor_id,
      common::UUID::generate(),
      "temp >= 25",
      25.0f,
      models::OutputState::ON,
      10  // high priority
  );

  EXPECT_TRUE(rule_engine->register_rule(rule_low).is_ok());
  EXPECT_TRUE(rule_engine->register_rule(rule_mid).is_ok());
  EXPECT_TRUE(rule_engine->register_rule(rule_high).is_ok());

  auto reading = std::make_shared<models::SensorReading>(
      common::UUID::generate(),
      sensor_id,
      30.0f
  );

  auto result = rule_engine->evaluate_reading(reading);
  EXPECT_TRUE(result.is_ok());
  EXPECT_EQ(result.value().size(), 3);

  // Highest priority should be first
  EXPECT_EQ(result.value()[0]->priority(), 10);
  EXPECT_EQ(result.value()[1]->priority(), 5);
  EXPECT_EQ(result.value()[2]->priority(), 1);
}

// TC-406: Enable/disable rule affects evaluation
TEST_F(RuleExecutionTest, EnableDisableRule) {
  auto sensor_id = common::UUID::generate();

  auto rule = std::make_shared<models::Rule>(
      common::UUID::generate(),
      sensor_id,
      common::UUID::generate(),
      "temp >= 30",
      30.0f,
      models::OutputState::ON,
      1
  );

  EXPECT_TRUE(rule_engine->register_rule(rule).is_ok());

  auto reading = std::make_shared<models::SensorReading>(
      common::UUID::generate(),
      sensor_id,
      35.0f
  );

  // Rule should be triggered initially (enabled by default)
  auto result1 = rule_engine->evaluate_reading(reading);
  EXPECT_EQ(result1.value().size(), 1);

  // Disable rule
  EXPECT_TRUE(rule_engine->disable_rule(rule->id()).is_ok());

  // Rule should not be triggered now
  auto result2 = rule_engine->evaluate_reading(reading);
  EXPECT_EQ(result2.value().size(), 0);

  // Re-enable rule
  EXPECT_TRUE(rule_engine->enable_rule(rule->id()).is_ok());

  // Rule should be triggered again
  auto result3 = rule_engine->evaluate_reading(reading);
  EXPECT_EQ(result3.value().size(), 1);
}

// TC-407: Different output states
TEST_F(RuleExecutionTest, DifferentOutputStates) {
  auto sensor_id = common::UUID::generate();

  std::vector<models::OutputState> states = {
      models::OutputState::ON,
      models::OutputState::OFF,
  };

  for (const auto& state : states) {
    auto rule = std::make_shared<models::Rule>(
        common::UUID::generate(),
        sensor_id,
        common::UUID::generate(),
        "test",
        30.0f,
        state,
        1
    );

    EXPECT_TRUE(rule_engine->register_rule(rule).is_ok());
  }
}

// TC-408: Get all rules
TEST_F(RuleExecutionTest, GetAllRules) {
  auto sensor_id = common::UUID::generate();

  // Register 5 rules
  for (int i = 0; i < 5; ++i) {
    auto rule = std::make_shared<models::Rule>(
        common::UUID::generate(),
        sensor_id,
        common::UUID::generate(),
        "rule_" + std::to_string(i),
        30.0f,
        models::OutputState::ON,
        i + 1
    );
    EXPECT_TRUE(rule_engine->register_rule(rule).is_ok());
  }

  auto result = rule_engine->get_all_rules();
  EXPECT_TRUE(result.is_ok());
  EXPECT_GE(result.value().size(), 5);
}

// TC-409: Get rules for specific sensor
TEST_F(RuleExecutionTest, GetRulesForSensor) {
  auto sensor1_id = common::UUID::generate();
  auto sensor2_id = common::UUID::generate();

  // Create 3 rules for sensor1
  for (int i = 0; i < 3; ++i) {
    auto rule = std::make_shared<models::Rule>(
        common::UUID::generate(),
        sensor1_id,
        common::UUID::generate(),
        "sensor1_rule",
        30.0f,
        models::OutputState::ON,
        1
    );
    EXPECT_TRUE(rule_engine->register_rule(rule).is_ok());
  }

  // Create 2 rules for sensor2
  for (int i = 0; i < 2; ++i) {
    auto rule = std::make_shared<models::Rule>(
        common::UUID::generate(),
        sensor2_id,
        common::UUID::generate(),
        "sensor2_rule",
        30.0f,
        models::OutputState::ON,
        1
    );
    EXPECT_TRUE(rule_engine->register_rule(rule).is_ok());
  }

  // Get rules for sensor1
  auto result1 = rule_engine->get_rules_for_sensor(sensor1_id);
  EXPECT_TRUE(result1.is_ok());
  EXPECT_EQ(result1.value().size(), 3);

  // Get rules for sensor2
  auto result2 = rule_engine->get_rules_for_sensor(sensor2_id);
  EXPECT_TRUE(result2.is_ok());
  EXPECT_EQ(result2.value().size(), 2);
}

// TC-410: Get rules for specific output
TEST_F(RuleExecutionTest, GetRulesForOutput) {
  auto output_id = common::UUID::generate();

  // Create 4 rules targeting same output
  for (int i = 0; i < 4; ++i) {
    auto rule = std::make_shared<models::Rule>(
        common::UUID::generate(),
        common::UUID::generate(),
        output_id,
        "rule_" + std::to_string(i),
        30.0f + i,
        models::OutputState::ON,
        1
    );
    EXPECT_TRUE(rule_engine->register_rule(rule).is_ok());
  }

  auto result = rule_engine->get_rules_for_output(output_id);
  EXPECT_TRUE(result.is_ok());
  EXPECT_EQ(result.value().size(), 4);
}

// TC-411: Multiple readings from same sensor
TEST_F(RuleExecutionTest, SequentialReadingsFromSensor) {
  auto sensor_id = common::UUID::generate();

  auto rule = std::make_shared<models::Rule>(
      common::UUID::generate(),
      sensor_id,
      common::UUID::generate(),
      "temp >= 30",
      30.0f,
      models::OutputState::ON,
      1
  );

  EXPECT_TRUE(rule_engine->register_rule(rule).is_ok());

  // Sequential readings
  std::vector<float> readings = {25.0f, 28.0f, 31.0f, 32.0f, 29.0f, 25.0f};
  std::vector<bool> expected_trigger = {false, false, true, true, false, false};

  for (size_t i = 0; i < readings.size(); ++i) {
    auto reading = std::make_shared<models::SensorReading>(
        common::UUID::generate(),
        sensor_id,
        readings[i]
    );

    auto result = rule_engine->evaluate_reading(reading);
    EXPECT_TRUE(result.is_ok());

    if (expected_trigger[i]) {
      EXPECT_EQ(result.value().size(), 1);
    } else {
      EXPECT_EQ(result.value().size(), 0);
    }
  }
}

}  // namespace integration_tests
