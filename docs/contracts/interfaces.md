# C++ Interface Contracts

**Date**: 2026-11-30 | **Status**: Phase 1 Design | **Language**: C++20

## Repository Layer

All repositories are interface-based for testability. Only the Database Thread writes to SQLite; read connections are owned by repository instances.

### ISensorRepository

```cpp
class ISensorRepository {
  virtual Result<Sensor> create(const Sensor& sensor) = 0;
  virtual Result<Sensor> getById(const UUID& id) = 0;
  virtual Result<std::vector<Sensor>> list(int offset, int limit) = 0;
  virtual Result<void> update(const Sensor& sensor) = 0;
  virtual Result<void> deleteById(const UUID& id) = 0;
  virtual Result<std::vector<Sensor>> getAllEnabled() = 0;
};
```

### ISensorReadingRepository

```cpp
class ISensorReadingRepository {
  virtual Result<SensorReading> create(const SensorReading& reading) = 0;
  virtual Result<std::vector<SensorReading>> getByRange(
    const UUID& sensorId, 
    Timestamp startTime, 
    Timestamp endTime,
    int offset, 
    int limit) = 0;
  virtual Result<void> deleteOlderThan(Timestamp cutoffTime) = 0;
};
```

### IAlarmRepository

```cpp
class IAlarmRepository {
  virtual Result<Alarm> create(const Alarm& alarm) = 0;
  virtual Result<Alarm> getById(const UUID& id) = 0;
  virtual Result<std::vector<Alarm>> listByState(AlarmState state, int offset, int limit) = 0;
  virtual Result<void> updateState(const UUID& id, AlarmState newState, 
                                   const std::string& acknowledgedBy) = 0;
  virtual Result<void> deleteOlderThan(Timestamp cutoffTime) = 0;
};
```

### IOutputRepository

```cpp
class IOutputRepository {
  virtual Result<OutputDevice> create(const OutputDevice& output) = 0;
  virtual Result<OutputDevice> getById(const UUID& id) = 0;
  virtual Result<std::vector<OutputDevice>> list(int offset, int limit) = 0;
  virtual Result<void> updateState(const UUID& id, OutputState newState) = 0;
  virtual Result<void> deleteById(const UUID& id) = 0;
  virtual Result<std::vector<OutputDevice>> getAllEnabled() = 0;
};
```

### IRuleRepository

```cpp
class IRuleRepository {
  virtual Result<Rule> create(const Rule& rule) = 0;
  virtual Result<Rule> getById(const UUID& id) = 0;
  virtual Result<std::vector<Rule>> list(bool enabledOnly, int offset, int limit) = 0;
  virtual Result<void> update(const Rule& rule) = 0;
  virtual Result<void> deleteById(const UUID& id) = 0;
  virtual Result<std::vector<Rule>> getByOutput(const UUID& outputId) = 0;
};
```

### IEventRepository

```cpp
class IEventRepository {
  virtual Result<void> create(const Event& event) = 0;
  virtual Result<std::vector<Event>> listByRange(Timestamp start, Timestamp end, 
                                                 int offset, int limit) = 0;
  virtual Result<void> deleteOlderThan(Timestamp cutoffTime) = 0;
};
```

### IConfigurationRepository

```cpp
class IConfigurationRepository {
  virtual Result<std::string> getValue(const std::string& key) = 0;
  virtual Result<void> setValue(const std::string& key, const std::string& value) = 0;
  virtual Result<std::map<std::string, std::string>> getAll() = 0;
};
```

### ISystemStateRepository

```cpp
class ISystemStateRepository {
  virtual Result<SystemState> get() = 0;
  virtual Result<void> update(const SystemState& state) = 0;
};
```

---

## Service Layer

Services implement business logic, coordinate repositories, and publish events to the Event Bus.

### ISensorManager

```cpp
class ISensorManager {
  virtual Result<void> registerSensor(const Sensor& sensor) = 0;
  virtual Result<Sensor> getSensor(const UUID& id) = 0;
  virtual Result<void> updateSensor(const Sensor& updated) = 0;
  virtual Result<void> onSensorReadingCaptured(const SensorReading& reading) = 0;
  // Polled by Sensor Thread
  virtual Result<std::vector<UUID>> getSensorsToPoll() = 0;
};
```

### IAlarmService

```cpp
class IAlarmService {
  virtual Result<Alarm> raiseAlarm(const UUID& sourceId, const std::string& message,
                                   AlarmSeverity severity) = 0;
  virtual Result<void> acknowledgeAlarm(const UUID& alarmId, 
                                       const std::string& operatorId) = 0;
  virtual Result<void> clearAlarm(const UUID& alarmId) = 0;
  virtual Result<std::vector<Alarm>> getActiveAlarms() = 0;
};
```

### IRuleEngine

```cpp
class IRuleEngine {
  virtual Result<void> registerRule(const Rule& rule) = 0;
  virtual Result<void> onSensorReadingReceived(const SensorReading& reading) = 0;
  // Returns output commands to Control Thread
  virtual Result<std::vector<OutputCommand>> evaluateRules(const SensorReading& reading) = 0;
};
```

### IControlService

```cpp
class IControlService {
  virtual Result<void> commandOutput(const UUID& outputId, OutputCommand cmd,
                                     CommandSource source) = 0;
  virtual Result<OutputState> getOutputState(const UUID& outputId) = 0;
  virtual Result<void> executeEmergencyShutdown() = 0;
};
```

---

## HAL Layer

Hardware abstraction for sensors and outputs; supports mock implementations.

### ISensorHal

```cpp
class ISensorHal {
  // Poll the sensor; returns quality-tagged reading or error
  virtual Result<SensorReading> read(const Sensor& sensor) = 0;
};
```

### IOutputHal

```cpp
class IOutputHal {
  virtual Result<void> setState(const OutputDevice& output, OutputState desired) = 0;
  virtual Result<OutputState> readState(const OutputDevice& output) = 0;
};
```

### IHalFactory

```cpp
class IHalFactory {
  virtual std::unique_ptr<ISensorHal> createSensorHal(const Sensor& sensor) = 0;
  virtual std::unique_ptr<IOutputHal> createOutputHal(const OutputDevice& output) = 0;
};
```

---

## Event Bus & Read Model

### IEventBus

```cpp
class IEventBus {
  virtual void publish(const Event& event) = 0;
  virtual void subscribe(IEventSubscriber* subscriber) = 0;
};
```

### IReadModel

```cpp
class IReadModel {
  virtual void onEventPublished(const Event& event) = 0;
  virtual std::vector<Sensor> getSensorsSnapshot() = 0;
  virtual std::vector<Alarm> getActiveAlarmsSnapshot() = 0;
  virtual SystemState getSystemStateSnapshot() = 0;
};
```

---

## Threading Model

- **Main Thread**: Initialization, composition
- **Sensor Thread**: Poll sensors on interval; call SensorManager
- **Database Thread**: Queue-based write path; transactions; schema operations
- **Control Thread**: Queue-based output commands with verification
- **Event Thread**: Event Bus publisher; updates ReadModel snapshot
- **API Thread**: REST API (Crow, threadpool)
- **Display Thread**: Qt event loop for local display

---

## Error Handling

All interfaces return `Result<T>` where:

```cpp
template<typename T>
class Result {
  bool success() const;
  const T& value() const;  // throws if !success()
  std::string error_message() const;
  std::string error_code() const;
};
```

Recoverable errors (retry): temporary I2C, SPI, serial timeouts, transient DB lock  
Critical errors (fault): hardware init failure, DB corruption, missing HAL, timeout > 30s

---

## Testing Strategy

- **Unit tests**: Mock repositories, mock HAL; test services in isolation
- **Integration tests**: Real SQLite in-memory, mock HAL, event bus; test services + repositories
- **API tests**: In-process REST server, mock services
- **HIL tests**: Real GPIO/I2C/SPI/UART/PWM on BeagleBone
- **System tests**: Full stack; performance and soak on target
