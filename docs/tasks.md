# Tasks: Monitoring & Control System

**Branch**: `001-monitoring-control-system` | **Input**: Design documents from `/docs/`

**Prerequisites**: plan.md (required), spec.md (required for user stories), research.md, data-model.md, contracts/

**Organization**: Tasks are grouped by user story (US1–US8) to enable independent implementation and testing. Each story is independently completable and testable.

**Format**: `- [ ] [TaskID] [P?] [Story?] Description with file path`
- **[P]**: Can run in parallel (different files, no blocking dependencies)
- **[Story]**: User story label (US1–US8) for story-phase tasks only

---

## Phase 1: Setup (Project Initialization)

**Purpose**: Project structure, build system, toolchain, CI/CD

- [ ] T001 Create project directory structure per plan.md (CMakeLists.txt, src/, tests/, web/, config/, sql/, scripts/, docs/)
- [ ] T002 [P] Initialize CMakeLists.txt with C++20, GoogleTest, spdlog, nlohmann/json, Crow, yaml-cpp, SQLite3, Qt6 dependencies
- [ ] T003 [P] Create CMake toolchain file for BeagleBone ARM cross-compilation in cmake/beaglebone-armhf.cmake
- [ ] T004 [P] Setup CMake layer dependencies to enforce strict layering (link rules prevent forbidden edges at build time)
- [ ] T005 [P] Setup CI/CD configuration (.github/workflows/ or equivalent) with unit/integration test gates
- [ ] T006 [P] Create README.md with build prerequisites, build/run steps, and architecture overview
- [ ] T007 [P] Setup GoogleTest framework with mocks in tests/CMakeLists.txt
- [ ] T008 [P] Create build/test/coverage helper scripts in scripts/ (build.sh, test.sh, coverage.sh, install.sh)
- [ ] T009 Create sql/001_initial.sql with database schema (8 tables: Sensor, Reading, Alarm, Output, Rule, Event, Configuration, State) + indexes + constraints from data-model.md
- [ ] T010 Verify CMake build succeeds; produces empty executable

**Checkpoint**: Project structure ready for implementation

---

## Phase 2: Foundational (Blocking Prerequisites for ALL User Stories)

**⚠️ CRITICAL**: No user story work begins until Phase 2 is 100% complete

### Common & Infrastructure

- [ ] T011 Create Result/Error types in src/common/result.hpp (success/error union, error codes per domain)
- [ ] T012 Create UUID generation utility in src/common/uuid.hpp (application-generated, RFC 4122 v4)
- [ ] T013 [P] Create thread safety utilities in src/common/thread_utils.hpp (thread-safe queues, synchronization primitives, thread ID helpers)
- [ ] T014 [P] Create time utilities in src/common/time_utils.hpp (timestamp handling, ISO 8601 formatting)
- [ ] T015 Implement Event Bus in src/common/event_bus.hpp (FIFO 10K slots, critical events never dropped, thread-safe publish/subscribe, type-erased event storage)
- [ ] T016 Implement typed queues in src/common/queues.hpp (thread-safe, bounded, with overflow semantics for critical events: drop oldest non-critical first)
- [ ] T017 Create spdlog wrapper in src/common/logger.hpp (error, warning, info, debug, trace levels; console + rotating file output; selectable at runtime)

### Database & Models

- [ ] T018 Implement database connection factory in src/database/connection_factory.hpp (SQLite3, connection pool, read-only connections for queries)
- [ ] T019 Create database migrations infrastructure in src/database/migrations.hpp (apply 001_initial.sql on startup; versioning support)
- [ ] T020 Create model classes in src/models/:
  - **T020a** Sensor model with fields: id (UUID), name (1–255), type (enum), unit (1–50), polling_interval_ms (≥100), status (unknown|online|offline|error|disabled), enabled (bool), hal_device_address (string optional), calibration_offset (float, default 0), created_at, updated_at
  - **T020b** SensorReading model: id (UUID), sensor_id (FK), timestamp (NOT NULL), value (float, post-calibration), quality (enum: good|stale|out_of_range|calibration_pending), raw_value (optional), created_at
  - **T020c** Alarm model: id (UUID), source_id (UUID), source_type (enum: sensor|output|system|communication|resource), severity (enum: critical|warning|info), state (enum: active|acknowledged|cleared), message (1–1000), raised_at, acknowledged_at, cleared_at, acknowledged_by (optional), created_at
  - **T020d** OutputDevice model: id (UUID), name (1–255), type (enum: relay|digital_output|pwm_output|led|buzzer|motor), enabled (bool), state (enum: unknown|off|on|fault|disabled), connection_interface (enum), safe_state (enum: off|on, default off), hal_device_address (optional), created_at, updated_at
  - **T020e** Rule model: id (UUID), name (optional), enabled (bool), sensor_id (FK), operator (enum: gt|lt|gte|lte|eq|ne), threshold_value (float), output_id (FK), action (enum: on|off|toggle), priority (int 1–1000), created_at, updated_at
  - **T020f** Event model: id (UUID), type (enum: SensorPollFailed, SensorReadingCaptured, AlarmRaised, etc.), source (string), timestamp (NOT NULL), details (JSON), created_at
  - **T020g** ConfigurationSetting model: id (UUID), key (string, unique), value (string), updated_at
  - **T020h** SystemState model: state (enum: initializing|loading_config|starting|ready|running|warning|degraded|fault), cpu_percent (float), memory_mb (int), disk_percent (float), event_queue_depth (int), event_queue_max_depth (int), event_queue_dropped_count (int), component_heartbeats (JSON), updated_at
  - Add validation constraints from data-model.md (priority 1–1000, polling_interval_ms ≥ 100, string lengths, enum values, state machine transitions)

### Repositories

- [ ] T021 Create repository interfaces in src/repositories/i_*.hpp (ISensorRepository, IReadingRepository, IAlarmRepository, IOutputRepository, IRuleRepository, IEventRepository, IConfigRepository, IStateRepository)
  - Methods: CRUD operations, query by time range/filter, pagination support
- [ ] T022 Implement SQLite repositories in src/repositories/*.cpp (8 implementations, one per entity; use prepared statements for SQL injection prevention)
- [ ] T023 Create repository factory in src/repositories/repository_factory.hpp (DI for repository creation)

### Configuration

- [ ] T024 Implement YAML config loader in src/config/config_loader.hpp (bootstrap file at /etc/monitoring-control/config.yaml; validates schema; populates runtime config)
- [ ] T025 Implement runtime configuration manager in src/config/runtime_config.hpp (SQLite-backed storage, hot reload support, change notifications)
- [ ] T026 Create string catalog loader in src/config/string_catalog.hpp (loads strings.en.json, supports future localization, keys used throughout UI/API for error messages)

### Application Lifecycle & State

- [ ] T027 Implement application state machine in src/application/app_state.hpp (states: initializing → loading_config → starting → ready → running → warning|degraded|fault)
- [ ] T028 Implement system state manager in src/application/state_manager.hpp (tracks CPU, memory, disk, queue depth, component heartbeats; enforces state transitions)
- [ ] T029 Implement event-fed ReadModel snapshot in src/application/read_model.hpp (atomic in-memory cache updated by Event Thread on each event; all UIs read from snapshot, not database)
- [ ] T030 Create thread pool manager in src/application/thread_pool.hpp (spawns 7 worker threads: Sensor, Database, Event, Control, Alarm, API, Display)
- [ ] T031 Implement application lifecycle (startup sequence, shutdown sequence, signal handling) in src/application/application.hpp

### Build Validation

- [ ] T032 Configure CMake layer dependencies (verify build fails on forbidden edges; e.g., business cannot link database or drivers)
- [ ] T033 [P] Create build/test helper scripts in scripts/ (build.sh, test.sh, coverage.sh)
- [ ] T034 Verify build succeeds for all layers; produces test harness

**Checkpoint**: Foundation 100% complete — user story implementation can now proceed in parallel

---

## Phase 3: User Story 1 - Monitor Live Sensor Data (Priority: P1) 🎯 MVP

**Goal**: Operators continuously view current sensor values and health on dashboard without manual refresh

**Independent Test**: Register sensor → enable polling → confirm value/unit/status/timestamp appear on dashboard and update at cadence

### Contracts for US1

- [ ] T035 [P] Create ISensorHal interface in src/hal/i_sensor_hal.hpp (read methods per sensor type; mutable open/close/read; error handling)
- [ ] T036 [P] Create mock sensor drivers in tests/mock/mock_sensor_driver.cpp (inject success/timeout/invalid value for testing)

### Models & Repositories for US1

- [ ] T037 [P] Create Sensor model in src/models/sensor.hpp (fields per T020a; validation: polling_interval_ms ≥ 100 ms enforced at application layer)
- [ ] T038 [P] Create SensorReading model in src/models/sensor_reading.hpp (fields per T020b; immutable after insert; indexed on sensor_id + timestamp)
- [ ] T039 [P] Implement SensorRepository in src/repositories/sensor_repository.cpp (CRUD + query methods; findBySensorId with pagination)
- [ ] T040 [P] Implement ReadingRepository in src/repositories/reading_repository.cpp (save + query methods; auto-trigger rule evaluation on save)

### Business Logic for US1

- [ ] T041 Implement SensorManager in src/business/sensor_manager.hpp (register, enable, disable, poll, handlePollResult)
- [ ] T042 Implement sensor status state machine in src/business/sensor_manager.cpp:
  - **Transitions**: unknown → online|error; online ↔ offline (on 3 consecutive failures); can disable/enable at any state
  - **Events**: SensorStatusChanged, SensorPollFailed, SensorReadingCaptured, SensorOfflineAlarmRaised
- [ ] T043 Implement Sensor Thread in src/application/sensor_thread.hpp (poll all enabled sensors at intervals; call SensorManager.poll(); publish readings to Event Bus)
- [ ] T044 Implement MonitoringService in src/services/monitoring_service.hpp (get sensors, get readings, sensor status lookup)

### REST API for US1

- [ ] T045 Implement response envelope in src/api/response.hpp (`{ success, data, error: { code, message } }`)
- [ ] T046 Implement SensorController in src/api/controllers/sensor_controller.hpp:
  - GET /api/v1/sensors (paginated: default 100, max 1000)
  - GET /api/v1/sensors/{sensorId}
  - POST /api/v1/sensors (create, validate type/interface/unit/interval ≥ 100)
  - PUT /api/v1/sensors/{sensorId} (update, re-validate)
  - Response: 200 OK; 400 validation error; 404 not found
- [ ] T047 Implement ReadingsController in src/api/controllers/readings_controller.hpp:
  - GET /api/v1/sensors/{sensorId}/readings (paginated, with optional from/to, **format=json|csv** per clarification C-03)
  - CSV export: Content-Type text/csv with headers: timestamp, value, quality, unit
  - Response: 200 OK with data/CSV; 400 invalid parameters; 404 sensor not found

### Web UI for US1

- [ ] T048 Implement web dashboard skeleton in web/index.html (Bootstrap 5, responsive, header + system status + sensor grid + active alarms + recent events)
- [ ] T049 Implement sensor card component in web/js/sensor-card.js (displays: name, value, unit, status badge, last-update time; updates reactively)
- [ ] T050 [P] Implement sensor list view in web/pages/sensors.html (table or card grid, sortable, with Add/Edit/Delete buttons)
- [ ] T051 [P] Implement real-time dashboard update in web/js/dashboard.js (WebSocket push with polling fallback; refresh < 1 second)
- [ ] T052 Create light theme CSS in web/css/theme.css (WCAG AA contrast: online=green, offline=red, error=orange, unknown=gray)

### Local Display (Qt) for US1

- [ ] T053 Implement Qt local display main window in src/display/main_window.cpp (7"–10" display, 800×480 minimum, touch-friendly)
- [ ] T054 Implement Qt splash screen in src/display/splash_screen.cpp (3-second duration, name + version + progress)
- [ ] T055 Implement sensor dashboard screen in src/display/screens/sensor_dashboard_screen.cpp:
  - Sensor cards (44×44 px min targets, 48×48 preferred), status indicator, last-update timestamp
  - Touch-operable without keyboard/mouse
  - Synchronized with ReadModel, updates < 1 second
- [ ] T056 Implement sensor monitoring detail screen in src/display/screens/sensor_monitoring_screen.cpp (detailed view, polling interval, type, interface, status)

### Integration & Performance Tests for US1

- [ ] T057 [P] Write sensor polling integration test in tests/integration/test_sensor_polling.cpp:
  - Scenario: Register sensor → enable polling → mock driver returns value → verify reading persisted → ReadModel updated → UI reflects < 1 second
  - Timing: Reading persist < 1 s; UI reflect < 1 s
  - Variants: Success, timeout, invalid value
- [ ] T058 [P] Write sensor failure test in tests/integration/test_sensor_failure.cpp:
  - Scenario: Poll fails 3× → sensor OFFLINE → alarm raised → verified in ReadModel and database
- [ ] T059 [P] Write sensor recovery test in tests/integration/test_sensor_recovery.cpp:
  - Scenario: Offline sensor → poll succeeds → sensor returns to ONLINE → ReadModel updated
- [ ] T060 Write dashboard load perf test in tests/performance/test_dashboard_perf.cpp:
  - Target: GET /api/v1/sensors + GET /api/v1/sensors/{id}/readings < 2 seconds (SC-001)
  - Data: 100 sensors, paginated
- [ ] T061 Write sensor polling load test in tests/performance/test_polling_load.cpp:
  - Target: 100 sensors at 1 Hz; CPU < 50%, memory < 500 MB (SC-007); rule eval < 100 ms (SC-008)
  - Duration: 1 hour

**Checkpoint**: US1 complete — sensor monitoring fully functional end-to-end (REST API + web UI + Qt, all synchronized < 1 second)

---

## Phase 4: User Story 2 - Receive and Manage Alarms (Priority: P1)

**Goal**: Operators are notified of abnormal conditions; can acknowledge alarms; critical alarms guaranteed never lost

**Independent Test**: Raise alarm → verify display < 1 second → acknowledge → verify cleared (and history retained)

### Models for US2

- [ ] T062 [P] Create Alarm model in src/models/alarm.hpp (fields per T020c; lifecycle: active → acknowledged → cleared (one-way, immutable); retention 90 days after cleared)

### Core Business Logic for US2

- [ ] T063 Implement AlarmService in src/services/alarm_service.hpp (raiseAlarm, acknowledgeAlarm, clearAlarm; events: AlarmRaised, AlarmAcknowledged, AlarmCleared)
- [ ] T064 Implement alarm state machine in src/services/alarm_service.cpp:
  - Active alarms only; transition to acknowledged (user action); cleared only after condition resolves
  - **Critical Alarm Guarantee**: On event queue overflow, discard oldest non-critical events first; critical reserved slots
  - Display: Raise and display < 1 second (SC-003)
  - Critical alarms: Red banner + popup + flashing indicator until acknowledged AND cleared
- [ ] T065 Modify Event Bus (src/common/event_bus.hpp) to implement critical event guarantee:
  - Reserve N slots for critical events; on overflow, drop oldest non-critical first
  - Log warning on overflow; raise diagnostic event
- [ ] T066 Implement Alarm Thread handler in src/application/alarm_thread.hpp (consume AlarmRaised events, persist to database, publish AlarmPersisted events, atomic ReadModel update)
- [ ] T067 Implement threshold-based alarm trigger in RuleEngine:
  - On SensorReading published → check thresholds → raise AlarmThresholdExceeded with severity (critical|warning|info)
  - Trigger < 100 ms after reading arrival

### REST API for US2

- [ ] T068 Implement AlarmController in src/api/controllers/alarm_controller.hpp:
  - GET /api/v1/alarms (list active/acknowledged/cleared, with filters; default 100, max 1000)
  - GET /api/v1/alarms/{alarmId}
  - PUT /api/v1/alarms/{alarmId}/acknowledge (acknowledge alarm, return updated alarm)
  - Response: 200 OK; 404 missing; 400 invalid state transition

### Web UI for US2

- [ ] T069 Implement alarm banner in web/js/alarm-banner.js (red banner at top for critical; show count + first message; flash 1 Hz; persist until acknowledged AND cleared)
- [ ] T070 Implement alarm list view in web/pages/alarms.html:
  - Columns: Source, severity (color-coded), state, message, timestamp
  - Sorting: By severity desc, then raised_at desc
  - Action: "Acknowledge" button for active alarms
- [ ] T071 Implement alarm history query in web/pages/alarm-history.html:
  - Filters: By severity, source, date range
  - Paginated with state transitions (raised → acknowledged → cleared with timestamps)

### Local Display (Qt) for US2

- [ ] T072 Implement alarm screen in src/display/screens/alarm_screen.cpp:
  - Active alarms at top (sorted by severity); acknowledged below; cleared in history
  - Critical alarm popup: Modal dialog with auto-focus "Acknowledge" button (touch-safe 44×44 px)
  - Flashing: Visual indicator for critical alarms (1 Hz pulse)
  - Touch-operable, no keyboard needed
- [ ] T073 Add optional buzzer control in src/display/alarm_screen.cpp:
  - Config: buzzer_enabled (bool, default false) in runtime config
  - Behavior: 3-second beep on critical alarm (if enabled); silence on acknowledge

### Integration Tests for US2

- [ ] T074 [P] Write alarm raise test in tests/integration/test_alarm_raise.cpp:
  - Scenario: Sensor reading exceeds threshold → AlarmRaised event → alarm persisted → ReadModel updated → UI reflects < 1 second
  - Assert: Alarm severity correct; timestamp accurate
- [ ] T075 [P] Write alarm acknowledge test in tests/integration/test_alarm_acknowledge.cpp:
  - Scenario: Active alarm → acknowledge via API/UI → state = acknowledged → ReadModel updated → banner disappears
- [ ] T076 [P] Write alarm clear test in tests/integration/test_alarm_clear.cpp:
  - Scenario: Acknowledged alarm condition resolves → alarm cleared → history retained, queryable
- [ ] T077 Write critical alarm guarantee test in tests/system/test_critical_alarm_guarantee.cpp:
  - Scenario: 100 sensors at 10 Hz (1K events/sec) with heavy alarm load → verify 0 critical alarms lost (track via Event Bus debug counters)

**Checkpoint**: US2 complete — alarm system fully functional; critical alarms guaranteed never dropped

---

## Phase 5: User Story 7 - Reliable Unattended Operation and Recovery (Priority: P1)

**Goal**: Device starts on boot, restores state, runs 24x7 without network, recovers from failure

**Independent Test**: Reboot device → starts < 30 seconds → config/rules/data intact → local display/control work without network

### Application Startup for US7

- [ ] T078 Implement startup sequence in src/application/startup.cpp:
  - Stages: INITIALIZING → LOADING_CONFIG → STARTING → READY → RUNNING
  - Timing: Target < 30 seconds total (measure from main() to RUNNING) (SC-004)
  - Logging: Log each stage with timestamp; warn if threshold exceeded
- [ ] T079 Implement configuration loading in startup sequence:
  - Load bootstrap YAML → verify paths → initialize SQLite → load runtime config → load sensor/output/rule configs
  - Fallback: If runtime config corrupt, use bootstrap defaults + log critical error
- [ ] T080 Implement DEGRADED state handling in src/application/startup.cpp:
  - Triggers: Individual sensor/output registration fails (but continues); partial HAL initialization
  - Behavior: Log warning, mark failed device DISABLED, continue startup
  - Result: System reaches RUNNING in degraded state (reduced functionality, operator aware)

### Fault State & Recovery for US7

- [ ] T081 Implement FAULT state triggers and exit strategy in src/application/state_manager.cpp:
  - Triggers: Database corruption/unavailable; HAL critical failure; startup timeout > 30 seconds; unrecoverable configuration error
  - Behavior: Publish diagnostic alarm; drive outputs to safe_state (default OFF); display fault banner
  - Exit: Manual restart only (systemd restart external)
- [ ] T082 Implement graceful shutdown in src/application/application.cpp:
  - Sequence: Stop polling sensors → flush pending events → flush database writes → close HAL connections → signal exit
  - Guarantee: No data loss on clean shutdown (compare flushed counts vs. expected)

### Persistence & Recovery for US7

- [ ] T083 Implement configuration recovery in src/application/startup.cpp:
  - Data: Sensor definitions, output definitions, rules, thresholds, strings
  - Strategy: Load from SQLite runtime config (source of truth); bootstrap YAML is immutable per deployment
  - Verification: Query count of loaded sensors/outputs/rules; warn if less than expected
- [ ] T084 Implement state recovery (alarms, events, readings) in src/application/startup.cpp:
  - Data: Active alarms, recent events, readings (last 24 hours for initial dashboard)
  - Verification: Query counts; check for orphaned references (deleted sensor → old readings)
- [ ] T085 Implement data cleanup and consistency check on startup in src/application/startup.cpp:
  - Logic: Remove readings older than retention period; verify no orphaned readings/alarms; rebuild indexes if detected corruption
  - Logging: Log each action; fail gracefully if cleanup fails

### Offline Operation for US7

- [ ] T086 Ensure local display (Qt) is NOT network-dependent in src/display/main_window.cpp:
  - Verification: Disable network → verify dashboard still renders, sensor values update, touch controls work
  - Strategy: Read from ReadModel snapshot (in-memory, event-fed); no database queries; no REST API calls
- [ ] T087 Ensure local control (manual output commands) works without network in src/services/control_service.hpp:
  - Verification: Disable network → toggle output via local touch interface → verify output state changes locally + persisted to database
- [ ] T088 Test network disconnection gracefully in src/api/server.cpp:
  - Behavior: REST API continues running; web UI polling/WebSocket handles disconnection gracefully with retry logic (SC-005)

### Systemd & Auto-Restart for US7

- [ ] T089 Create systemd unit file in scripts/monitoring-control.service:
  - Config: Type=simple, ExecStart=/opt/monitoring-control/bin/monitoring-control-system
  - Restart: on-failure (automatic restart if application crashes)
  - Restart Delay: RestartSec=5 (wait 5 seconds before restarting)
  - Target: WantedBy=multi-user.target (start on boot)
  - Environment: Set environment variables (config path, log path, etc.)
- [ ] T090 Create installation script in scripts/install.sh:
  - Tasks: Copy binary to /opt/monitoring-control/bin/; copy config to /etc/monitoring-control/; create log directory; install systemd unit; enable auto-start

### Recovery Tests for US7

- [ ] T091 [P] Write restart recovery test in tests/system/test_restart_recovery.cpp:
  - Scenario: Create sensor + readings → rule + output command → kill app → restart → verify all config/data intact
  - Assert: Sensor definitions match; readings count matches; last reading still accessible; rule still fires on new reading
- [ ] T092 [P] Write graceful shutdown test in tests/system/test_graceful_shutdown.cpp:
  - Scenario: 100 sensors polling → initiate shutdown → measure event flush time → verify no pending writes
- [ ] T093 Write offline operation test in tests/system/test_offline_operation.cpp:
  - Scenario: Start system → disconnect network (simulate in test) → verify: local display continues updating, touch controls work, sensor polling continues
  - Assert: No REST API calls attempted; no database connection failures (all ops complete locally)

**Checkpoint**: US7 complete — system is production-ready for 24x7 unattended operation

---

## Phase 6: User Story 3 - Control Outputs Manually and Automatically (Priority: P2)

**Goal**: Operators manually toggle outputs; engineers define rules to auto-control outputs based on sensor values

**Independent Test**: Create rule "if sensor > limit then output ON" → inject reading → verify output activates + verified + persisted

### Models for US3

- [ ] T094 [P] Create OutputDevice model in src/models/output_device.hpp (fields per T020d; semantics: manual commands verify within 1-second timeout; rule commands async; mismatch → fault + alarm; all OFF on boot)
- [ ] T095 [P] Create Rule model in src/models/rule.hpp (fields per T020e; validation: priority range 1–1000, sensor/output exist)

### Core Business Logic for US3

- [ ] T096 Implement ControlService in src/services/control_service.hpp (commandOutput, verifyOutput; verify every command; on mismatch, mark fault + raise alarm)
- [ ] T097 Implement RuleEngine in src/business/rule_engine.hpp:
  - Trigger: On each SensorReading published → evaluate all enabled rules for that sensor
  - Matching: Queue output commands to Control Thread
  - Timing: Complete evaluation < 100 ms per reading (SC-008)
- [ ] T098 Implement conflict resolution in RuleEngine:
  - Strategy: If multiple rules match same output, higher priority wins; ties broken by rule creation time (earliest first)
  - Event: Publish RuleConflictResolved event with conflict details
  - Logging: Log each conflict resolution
- [ ] T099 Implement Control Thread in src/application/control_thread.hpp:
  - Duty: Consume RuleEngine output commands; call ControlService.commandOutput(); publish OutputCommandExecuted/OutputCommandFailed events
  - Ordering: FIFO queue; execute sequentially
- [ ] T100 Implement RuleService in src/services/rule_service.hpp:
  - Methods: createRule, updateRule, deleteRule, listRules
  - Validation: Verify sensor/output exist; check syntax; validate priority; disable invalid rules (auto-disable + diagnostic warning)

### HAL & Verification for US3

- [ ] T101 Create IOutputHal interface in src/hal/i_output_hal.hpp (setState, getState; immediate read-back for verification)
- [ ] T102 Create mock output drivers in tests/mock/mock_output_driver.cpp (inject success/verification failure/timeout for testing)
- [ ] T103 Implement output verification logic in src/services/control_service.cpp:
  - Manual commands: Block synchronously for verification (1-second timeout); return error if timeout/mismatch
  - Rule commands: Queue to Control Thread; verify async; on failure, raise OUTPUT_FAULT alarm; mark output FAULT state

### REST API for US3

- [ ] T104 Implement OutputController in src/api/controllers/output_controller.hpp:
  - GET /api/v1/outputs (paginated)
  - GET /api/v1/outputs/{outputId}
  - POST /api/v1/outputs (create output)
  - PUT /api/v1/outputs/{outputId}/state (set state: on|off, verify within 1 sec)
  - Response: 200 OK with new state; 400 invalid; 409 verification fails (conflict: state mismatch)
- [ ] T105 Implement RuleController in src/api/controllers/rule_controller.hpp:
  - GET /api/v1/rules (paginated)
  - GET /api/v1/rules/{ruleId}
  - POST /api/v1/rules (create rule, validate sensor/output exist + priority range)
  - PUT /api/v1/rules/{ruleId} (update; disable if invalid)
  - DELETE /api/v1/rules/{ruleId}
  - Response: 201 Created; 400 validation error; 409 invalid (auto-disabled)

### Web UI for US3

- [ ] T106 Implement output control view in web/pages/outputs.html:
  - Output cards (name, type, current state, last-command time)
  - Toggle buttons (ON/OFF) for manual control
  - Verification status feedback; indicate fault state
- [ ] T107 Implement rule creation form in web/pages/rules.html:
  - Fields: Rule name (optional), sensor (dropdown), operator (dropdown: gt|lt|gte|lte|eq|ne), threshold (numeric), output (dropdown), action (dropdown: on|off|toggle), priority (numeric 1–1000)
  - Validation: Client-side + server-side re-validate
- [ ] T108 Implement rule list view in web/pages/rules.html:
  - Columns: Name, sensor, operator, threshold, output, action, priority, enabled (toggle), actions (edit/delete)
  - Filtering: By sensor, output, enabled status
  - Conflict indicator: Badge showing "conflicts with [rule IDs]"

### Local Display (Qt) for US3

- [ ] T109 Implement output control screen in src/display/screens/output_control_screen.cpp:
  - Output card per output (name, type, state, last-command time)
  - Large ON/OFF buttons (48×48 px min, touch-friendly spacing)
  - Feedback: Visual state change + "Verifying..." indicator
  - Fault display: Red outline + error message if output FAULT
- [ ] T110 Implement rule management screen in src/display/screens/rule_management_screen.cpp:
  - Rule list (compact view; tap to edit/delete)
  - Form to add new rule (dropdown UIs for sensor, operator, output, action, priority)
  - Large touch buttons, readable fonts

### Integration Tests for US3

- [ ] T111 [P] Write manual output control test in tests/integration/test_manual_output_control.cpp:
  - Scenario: Output OFF → user toggles ON via API → ControlService verifies → output state = ON + persisted → ReadModel updated → UI reflects < 1 second
  - Variants: Verification success, timeout, mismatch (fault)
- [ ] T112 [P] Write rule execution test in tests/integration/test_rule_execution.cpp:
  - Scenario: Create rule "if sensor > 30 then output ON" → inject reading > 30 → verify output activates < 100 ms after reading
  - Assert: RuleExecuted event published; output state changed; command verified
- [ ] T113 [P] Write conflict resolution test in tests/integration/test_rule_conflict.cpp:
  - Scenario: 2 rules target same output with different priorities → both conditions met → verify higher-priority rule wins; event logs conflict
- [ ] T114 Write output fault test in tests/integration/test_output_fault.cpp:
  - Scenario: Output command fails verification → mark FAULT → raise OUTPUT_FAULT alarm → manual commands blocked (409 conflict) → rule commands ignored

**Checkpoint**: US3 complete — manual and automatic output control fully functional

---

## Phase 7: User Story 5 - System Health & Diagnostics (Priority: P2)

**Goal**: Operators monitor device health (CPU, memory, disk, queue, heartbeat); early warning before degradation

**Independent Test**: Open diagnostics view → verify metrics update every 5 seconds → cross resource threshold → see warning state

### Models for US5

- [ ] T115 Create SystemState model in src/models/system_state.hpp (fields per T020h; thresholds: Warning @ CPU > 70%, memory > 60%, disk < 100 MB; Degraded @ sensor offline or output fault; Fault @ storage unavailable or timeout > 30s)

### Diagnostics Collection for US5

- [ ] T116 Implement diagnostics collector in src/diagnostics/diagnostics_collector.hpp:
  - CPU percent (via /proc/stat or sysinfo)
  - Memory usage in MB (via /proc/self/status or sysinfo)
  - Disk usage percent (via statvfs on database directory)
  - Event queue depth (from Event Bus)
  - Component heartbeat status (map of thread ID → last heartbeat time)
  - Update frequency: Every 5 seconds
- [ ] T117 Implement thread heartbeat mechanism in src/application/heartbeat.hpp:
  - Each worker thread publishes Heartbeat event every 5 seconds (or configurable)
  - Application monitors heartbeats; thread missing heartbeat for 30 seconds → diagnostic alarm (critical for Database Thread)
  - Recovery: Restart thread or enter DEGRADED state depending on thread criticality

### State Machine for US5

- [ ] T118 Implement system state transitions in src/application/state_manager.cpp:
  - Triggers for WARNING: CPU > 70% OR memory > 60% OR disk < 100 MB
  - Triggers for DEGRADED: Sensor offline OR output fault OR missing non-critical heartbeat
  - Triggers for FAULT: Database unavailable OR HAL critical failure OR startup timeout > 30s OR missing Database Thread heartbeat
  - Persistence: State changes published as SystemStateChanged event; logged
- [ ] T119 Implement diagnostics event publication in src/application/application.cpp:
  - Event: DiagnosticsUpdated (every 5 seconds with full SystemState)
  - Consumers: API server, local display (both read from ReadModel snapshot)

### REST API for US5

- [ ] T120 Implement DiagnosticsController in src/api/controllers/diagnostics_controller.hpp:
  - **Endpoint**: GET /api/v1/diagnostics (from clarification C-04: real-time metrics with 5-second refresh cadence)
  - **Response**: 200 OK with SystemState JSON (all metrics + current state + thresholds)
  - **Refresh**: Data valid for 5 seconds (server-side caching); client can poll up to 1 Hz
  - Description: Real-time system metrics (CPU, memory, disk, queue depth, component heartbeat) accessible via `/api/v1/diagnostics` with 5-second refresh cadence matching UI

### Web UI for US5

- [ ] T121 Implement diagnostics dashboard in web/pages/diagnostics.html:
  - Gauges: CPU %, memory MB, disk % (visual gauges with color zones: green < 70%, yellow 70–90%, red > 90%)
  - Queue metrics: Event queue current/max depth, dropped events counter
  - Component status: Table of threads (Sensor, Database, Event, Control, Alarm, API, Display) with last-heartbeat time
  - System state: Large indicator showing current state (running/warning/degraded/fault) with status message
  - Updates: Auto-refresh every 5 seconds (via polling or WebSocket)
- [ ] T122 Implement state indicator in web/js/state-indicator.js:
  - Display: Running = green, Warning = yellow, Degraded = orange, Fault = red + alert banner
  - Message: Show reason for warning/degraded/fault (e.g., "CPU 85%, exceeds 70% threshold")

### Local Display (Qt) for US5

- [ ] T123 Implement diagnostics screen in src/display/screens/diagnostics_screen.cpp:
  - Gauges: CPU %, memory MB, disk % (vertical bars or circular gauges)
  - Thread heartbeats: List of threads with status badge (green = alive, red = missing)
  - Queue depth: Text display of current/max/dropped
  - System state: Large status bar at bottom (running/warning/degraded/fault)
  - Touch-navigable, no keyboard needed
- [ ] T124 Implement auto-refresh in diagnostics screen (every 5 seconds from ReadModel snapshot)

### Integration Tests for US5

- [ ] T125 [P] Write diagnostics collection test in tests/integration/test_diagnostics_collection.cpp:
  - Scenario: Collect metrics every 5 seconds → verify CPU/memory/disk values reasonable → verify queue depth increases/decreases with event load → verify heartbeats present for all 7 threads
- [ ] T126 [P] Write state transition test in tests/integration/test_state_transitions.cpp:
  - Scenario: 
    - Normal → trigger CPU > 70% → state = WARNING
    - Inject sensor offline → state = DEGRADED
    - Trigger database disconnection → state = FAULT (recovery requires manual restart)
  - Assert: StateTransitioned events published; correct event details

**Checkpoint**: US5 complete — comprehensive diagnostics available to operators

---

## Phase 8: User Story 4 - Review Historical Trends and Records (Priority: P2)

**Goal**: Operators query historical sensor data, view trend charts, review alarm/event history

**Independent Test**: Store readings for 1 hour → query as CSV → verify 60 rows with correct timestamps/values

### Services for US4

- [ ] T127 Implement data retention cleanup in src/application/cleanup_thread.hpp:
  - Schedule: Every 24 hours (configurable)
  - Policy: Delete readings > 30 days; events > 60 days; alarms > 90 days (defaults; configurable)
  - Safety: Don't delete if retention period in config has changed
  - Logging: Log count of deleted records; warn if deletion fails
- [ ] T128 Implement historical data queries in src/services/history_service.hpp:
  - Methods: getReadingsByTimeRange(sensor_id, from, to, format=json|csv), getAlarmHistory(filters), getEventHistory(filters)
  - Pagination: Support pageSize (default 100, max 1000) + pageNumber
  - **CSV Format** (from clarification C-03): Headers: timestamp, value, quality, unit; one row per reading; RFC 4180 compliant

### REST API for US4

- [ ] T129 Implement historical data endpoints (extend T047 from US1):
  - GET /api/v1/sensors/{sensorId}/readings with **format=json|csv** (from T047)
  - CSV response: Content-Type: text/csv; filename: readings_{sensor}_{timestamp_range}.csv
  - Pagination: pageSize, pageNumber query parameters
  - Filters: from, to (ISO 8601), sensor_id, format
- [ ] T130 Implement alarm history endpoint in src/api/controllers/alarm_controller.hpp:
  - GET /api/v1/alarms/history (paginated, with time range filters)
  - Response: List of alarms with state transitions (raised_at, acknowledged_at, cleared_at)
- [ ] T131 Implement event history endpoint in src/api/controllers/event_controller.hpp:
  - GET /api/v1/events (paginated, with type/source/time range filters)
  - Response: Events with type, source, timestamp, details

### Web UI for US4

- [ ] T132 Implement history/trends view in web/pages/history.html:
  - Date range picker: Select from 1h, 6h, 24h, 7d, 30d (preset buttons + custom date range)
  - Sensor selection: Dropdown or multi-select (single sensor initially)
  - Chart display: Chart.js line chart with:
    - Axes: X = timestamp, Y = sensor value (with unit label)
    - Styling: Line chart, responsive, smooth curves
    - Interactions: Zoom (pinch or drag), pan, tooltip on hover
    - **Export**: "Download CSV" button → fetch /api/v1/sensors/{id}/readings?format=csv (per clarification C-03)
  - Performance: Chart must render within 2 seconds (SC-001)
- [ ] T133 Implement alarm history view in web/pages/alarm-history.html:
  - Columns: Source, severity, state transition times (raised → acknowledged → cleared), message
  - Sorting: By raised_at descending
  - Filters: By severity, source, date range
  - Pagination: 100 items per page
- [ ] T134 Implement event history view in web/pages/event-history.html:
  - Columns: Type, source, timestamp, details (expandable)
  - Filtering: By type, source, date range
  - Search: Free-text search in event details

### Local Display (Qt) for US4

- [ ] T135 Implement trend screen in src/display/screens/trend_screen.cpp:
  - Date range: Preset buttons (1h, 6h, 24h, 7d, 30d)
  - Chart: Simple line plot showing sensor readings over time
  - Touch-operable; no keyboard needed
  - Performance: < 2 seconds to render chart for 7-day range

### Integration Tests for US4

- [ ] T136 [P] Write historical data retrieval test in tests/integration/test_history_retrieval.cpp:
  - Scenario: Insert 1000 readings over 1 hour → query as JSON (paginated) → query as CSV → verify counts/values/timestamps match
- [ ] T137 [P] Write retention cleanup test in tests/integration/test_retention_cleanup.cpp:
  - Scenario: Insert readings with timestamps spanning 60 days ago → run cleanup → verify readings > 30 days deleted; < 30 days retained; alarm/event retention separate
- [ ] T138 Write trend chart performance test in tests/api/test_trend_chart_perf.cpp:
  - Target: GET /api/v1/sensors/{id}/readings for 7-day range < 2 seconds (SC-001)
  - Data: 100 sensors × 7 days × 1 Hz = ~600K readings in database; query one sensor = ~600 readings

**Checkpoint**: US4 complete — full historical data access and trend visualization

---

## Phase 9: User Story 6 - Configure Sensors, Outputs, Rules, Settings (Priority: P3)

**Goal**: Administrators add/edit/remove sensors, outputs, rules; change thresholds without restart

**Independent Test**: Change polling interval via UI → verify effect immediately on next poll → no restart warning

### Services for US6

- [ ] T139 Extend ConfigurationService in src/services/configuration_service.hpp:
  - Methods: updateSetting(key, value), getSetting(key), validateSetting(key, value)
  - Validation: Type check, range check, enum validation per data-model.md constraints
  - Persistence: Write to SQLite configuration table (atomic update)
  - Hot reload: Publish SettingUpdated event on successful update
- [ ] T140 Implement setting classification in src/services/configuration_service.cpp:
  - Immediate effect: Thresholds, polling intervals, retention periods, strings, logging level
  - Requires restart: Web port, database path, logging directory (mark with metadata; warn user)
  - UI guidance: Show "requires restart" indicator

### REST API for US6

- [ ] T141 Implement configuration endpoints in src/api/controllers/configuration_controller.hpp:
  - GET /api/v1/settings (list all configuration settings)
  - GET /api/v1/settings/{key} (get single setting)
  - PUT /api/v1/settings/{key} (update setting, validate, return success/error)
  - Response: 200 OK with updated value; 400 validation error; special response for restart-required settings (200 OK + requiresRestart: true)
- [ ] T142 Extend sensor/output/rule endpoints (from T046, T104, T105) to support full CRUD:
  - POST /api/v1/sensors (create sensor, validate type/interface/unit/interval)
  - PUT /api/v1/sensors/{id} (update sensor, re-validate)
  - DELETE /api/v1/sensors/{id} (delete sensor, cascade delete readings)
  - Same for outputs and rules

### Web UI for US6

- [ ] T143 Implement configuration page in web/pages/configuration.html:
  - Sections:
    - Sensor management: Add/edit/delete sensors (form with type, unit, interval, etc.)
    - Output management: Add/edit/delete outputs (form with type, interface, safe_state, etc.)
    - Rule management: Add/edit/delete rules (form with sensor, operator, threshold, output, action, priority)
    - System settings: Thresholds, retention periods, logging level, buzzer enabled, etc.
  - Validation: Client-side validation; server-side re-validation
  - Restart warning: Flag settings that require restart
- [ ] T144 Implement sensor add/edit form in web/js/sensor-form.js:
  - Fields: Name, type (dropdown), unit, polling interval (min 100 ms), connection interface, HAL device address
  - Validation: Name 1–255 chars, interval ≥ 100 ms, unit 1–50 chars
- [ ] T145 [P] Implement output add/edit form in web/js/output-form.js (similar structure)
- [ ] T146 [P] Implement rule add/edit form in web/js/rule-form.js:
  - Fields: Name (optional), sensor (dropdown), operator (dropdown), threshold, output (dropdown), action (dropdown), priority (1–1000)
  - Validation: Sensor/output must exist; priority in range

### Local Display (Qt) for US6

- [ ] T147 Implement configuration screen in src/display/screens/configuration_screen.cpp:
  - Tabs: Sensors, Outputs, Rules, System Settings
  - Actions: Add button → opens form; edit button → opens edit form; delete button → confirmation dialog
  - Touch: Form fields touch-friendly; large buttons for Add/Edit/Delete
- [ ] T148 Implement settings form in src/display/screens/settings_form.cpp:
  - Fields: Polling interval, retention periods, logging level, threshold values, etc.
  - Validation: Client-side (interval ≥ 100, priority 1–1000, etc.)
  - Feedback: "Setting saved" message on success; error message if validation fails

### Integration Tests for US6

- [ ] T149 [P] Write sensor configuration test in tests/integration/test_sensor_configuration.cpp:
  - Scenario: Add sensor via API → verify registered in database → polling starts → update polling interval → verify effect on next poll
- [ ] T150 [P] Write output configuration test in tests/integration/test_output_configuration.cpp:
  - Scenario: Add output → verify registered + state = unknown → delete output → verify rules targeting output are disabled (auto-disable with diagnostic warning)
- [ ] T151 [P] Write rule configuration test in tests/integration/test_rule_configuration.cpp:
  - Scenario: Create rule with invalid sensor → rule auto-disabled + diagnostic warning → update rule to valid sensor → rule re-enabled
- [ ] T152 Write restart-required setting test in tests/integration/test_restart_required_setting.cpp:
  - Scenario: Try to change web port via API → response includes requiresRestart: true → user acknowledges → restart system → new port active

**Checkpoint**: US6 complete — full configuration management accessible to administrators

---

## Phase 10: User Story 8 - Consistent Experience Across Web and Local Display (Priority: P2)

**Goal**: Operators see identical sensor values, alarms, outputs, diagnostics on browser and touch display within 1 second

**Independent Test**: Change output on browser → verify touch display reflects < 1 second; change on display → verify browser < 1 second

### Real-Time Synchronization for US8

- [ ] T153 Implement optional WebSocket push channel in src/web/websocket_handler.hpp:
  - Fallback: HTTP polling (always available; default 1 Hz if WebSocket unavailable)
  - Data: Send ReadModel snapshot updates (events, state changes) to connected clients
  - Handshake: Client connects → server sends current snapshot; then push-only updates thereafter
  - Reconnection: Client handles WebSocket disconnection → auto-reconnect with exponential backoff
- [ ] T154 Implement polling fallback in web/js/poll-client.js:
  - Strategy: GET /api/v1/diagnostics + /api/v1/[sensors|alarms|outputs] every 1 second (or configurable)
  - Optimization: Send timestamp of last known state → server only returns changes
  - Fallback trigger: WebSocket connection fails → fallback to polling

### UI Synchronization Protocol for US8

- [ ] T155 Implement ReadModel snapshot versioning in src/application/read_model.hpp:
  - Mechanism: Each event increments version counter; clients request "give me all changes since version N"
  - Benefit: Efficient delta updates; no duplicate data
- [ ] T156 Implement change delta API endpoint in src/api/controllers/state_controller.hpp:
  - Endpoint: GET /api/v1/state/changes?since=N (returns all changes with version > N)
  - Response: { changes: [...], newVersion: M }

### Web UI Synchronization for US8

- [ ] T157 Implement web UI state manager in web/js/state-manager.js:
  - Store: Current snapshot (sensors, alarms, outputs, diagnostics, system state)
  - Listeners: DOM elements that subscribe to changes in specific entities
  - Update: On push or poll, update store → trigger listeners → update DOM
- [ ] T158 Implement reactive sensor card in web/js/sensor-card.js (re-render on value/status/timestamp changes; animate over 500 ms)
- [ ] T159 [P] Implement reactive alarm banner in web/js/alarm-banner.js (flashing, count updates)
- [ ] T160 [P] Implement reactive output card in web/js/output-card.js (state changes, verification status)
- [ ] T161 [P] Implement reactive diagnostics in web/js/diagnostics.js (gauge updates, state color changes)

### Local Display Synchronization for US8

- [ ] T162 Implement Qt event-driven UI updates in src/display/main_window.cpp:
  - Mechanism: Subscribe to ReadModel changes via signal-slot connections
  - Strategy: Timer-driven update (every 100 ms check for new events); apply changes to widgets
- [ ] T163 Implement Qt sensor dashboard reactivity in src/display/screens/sensor_dashboard_screen.cpp:
  - Update: On SensorReadingUpdated event → update sensor card (value, status badge, last-update time)
  - Animation: Smooth value transition (if supported)
- [ ] T164 Implement Qt alarm screen reactivity in src/display/screens/alarm_screen.cpp:
  - Update: On AlarmRaised → move alarm to active list + flash; on AlarmAcknowledged → move to acknowledged; on AlarmCleared → move to history
  - Performance: < 100 ms from event publish to widget update
- [ ] T165 Implement Qt output screen reactivity in src/display/screens/output_control_screen.cpp:
  - Update: On OutputStateChanged → update output card; on OutputFault → highlight + error message
- [ ] T166 Implement Qt diagnostics screen reactivity in src/display/screens/diagnostics_screen.cpp:
  - Update: On DiagnosticsUpdated (every 5 seconds) → update gauges + heartbeat status + state indicator

### Integration Tests for US8

- [ ] T167 [P] Write synchronization latency test in tests/system/test_sync_latency.cpp:
  - Scenario: Publish event (sensor reading, alarm, output state change) → measure time to reach web UI + local display
  - Target: < 1 second (SC-002); alert if any update takes > 1 second
  - Method: Instrument both UIs with client-side timestamp logging
- [ ] T168 [P] Write WebSocket push test in tests/system/test_websocket_push.cpp:
  - Scenario: 100 sensors at 1 Hz → WebSocket connected → verify all updates reach client < 1 second
- [ ] T169 [P] Write polling fallback test in tests/system/test_polling_fallback.cpp:
  - Scenario: WebSocket unavailable → client falls back to polling → verify updates reach within ~1 second (1 Hz polling = ~1 second latency)
- [ ] T170 Write WebSocket reconnection test in tests/system/test_websocket_reconnection.cpp:
  - Scenario: WebSocket connected → kill connection → verify client auto-reconnects → new events flow correctly

**Checkpoint**: US8 complete — both interfaces perfectly synchronized

---

## Phase 11: Polish & Cross-Cutting Concerns

**Purpose**: Performance, security, documentation, and final validation

### Performance Testing & Hardening

- [ ] T171 Write dashboard load performance test in tests/performance/test_dashboard_perf.cpp:
  - Target: Dashboard renders in < 2 seconds (SC-001); navigation < 500 ms (SC-001)
  - Data: 100 sensors, 100 active alarms; query paginated results

- [ ] T172 Write sensor event end-to-end latency test in tests/performance/test_sensor_latency.cpp:
  - Target: Sensor reading → database persist → ReadModel update → web/Qt display < 500 ms (SC-008)

- [ ] T173 Write rule evaluation latency test in tests/performance/test_rule_latency.cpp:
  - Target: Rule evaluation complete < 100 ms per reading (SC-008)
  - Data: 100 sensors at 1 Hz; 50 rules

- [ ] T174 [P] Write load test: 100 sensors at 1 Hz in tests/performance/test_load_100_sensors.cpp:
  - Target: CPU < 50%, memory < 500 MB (SC-007); no dropped events (except non-critical on overflow)
  - Duration: 1 hour; measure resource usage over time (watch for memory leak)

- [ ] T175 [P] Write stress test: 200 sensors at 10 Hz in tests/performance/test_stress_200_sensors.cpp:
  - Target: System handles up to 2000 events/sec; queue reaches capacity; non-critical events dropped (critical never dropped)
  - Measurement: Track dropped event count; verify critical alarms preserved

- [ ] T176 Write soak test: 72 hours at normal load in tests/performance/test_soak_72_hours.cpp:
  - Target: No memory leak, no database corruption, no threads hung, no event loss
  - Measurement: Continuous background job; monitor memory, DB file size, thread status

### Security Hardening

- [ ] T177 Implement input validation for all API endpoints (audit all controllers for sanitization):
  - Validation: String length limits, enum value checks, numeric range checks, SQL injection prevention (use prepared statements)
  - Response: 400 Bad Request with error details if validation fails
- [ ] T178 Implement HTTPS support (optional for v1, but infrastructure ready):
  - Code: Support https:// in Crow config (read cert/key from /etc/monitoring-control/certs/)
  - Fallback: Warn user if not configured (default HTTP for local network, per clarification C-01)
- [ ] T179 Review rate-limiting design (not implemented in v1, but document strategy):
  - Future: Add rate-limiting per client IP if deploying to untrusted network
  - Document: Recommendation in deployment guide

### Code Quality & Documentation

- [ ] T180 Add inline documentation for all public APIs:
  - Doxygen comments: Function signatures, parameter descriptions, return values, example usage
  - Layer documentation: Each layer README explaining role, key components, threading model
- [ ] T181 [P] Create deployment guide in docs/DEPLOYMENT.md:
  - Topics: System requirements, install steps, configuration, database initialization, systemd setup, troubleshooting
- [ ] T182 [P] Create operator guide in docs/OPERATOR_GUIDE.md:
  - Topics: Dashboard walkthrough, sensor management, alarm handling, output control, historical data review, troubleshooting
- [ ] T183 [P] Create administrator guide in docs/ADMIN_GUIDE.md:
  - Topics: Configuration management, rule creation, threshold tuning, diagnostics interpretation, backup/restore

### Accessibility & Localization Prep

- [ ] T184 Audit web UI for WCAG AA compliance:
  - Checks: Color contrast (4.5:1 for text), keyboard navigation, focus indicators, semantic HTML, alt text
  - Tools: axe-core, WAVE browser extension
  - Fix: Any failures in high-impact areas

- [ ] T185 Audit local display (Qt) for touch accessibility:
  - Checks: Button/input sizes (44×44 px minimum, 48×48 preferred), spacing, font sizes, color contrast
  - Testing: Test on 7"–10" devices with various hand sizes

- [ ] T186 Prepare string externalization for localization:
  - Catalog: Verify all UI text is in strings.en.json (no hardcoded strings in code)
  - Keys: Consistent, hierarchical key naming (e.g., dashboard.sensor.offline, alarm.raised)

### Final Validation

- [ ] T187 Run complete quickstart.md scenarios:
  - V1: Register sensor → view dashboard → verify updates
  - V2: Raise alarm → acknowledge → verify clear
  - V3: Toggle output → verify state
  - V4: Query trends → download CSV
  - V5: Check diagnostics → verify metrics
  - V6: Change setting → verify effect
  - V7: Sensor failure → verify offline
  - V8: Sync test → web + Qt consistent < 1 second

- [ ] T188 Run all contract tests:
  - Target: All endpoints match openapi.yaml spec; response envelopes consistent; error messages structured
  - Tool: Validate API responses against OpenAPI schema

- [ ] T189 [P] Run full unit test suite with coverage:
  - Target: ≥80% line coverage across all layers
  - Command: make unit-tests && ./bin/unit-tests

- [ ] T190 [P] Run full integration test suite:
  - Target: All 56+ integration/system tests pass (US1–US8 scenarios + corner cases)
  - Command: make integration-tests && ./bin/integration-tests

- [ ] T191 Run HIL tests on BeagleBone hardware (if available):
  - Target: GPIO, I2C, SPI, UART, PWM, touch display all functional on physical device
  - Data: Verify sensors → readings → database → API → UI on actual hardware

- [ ] T192 Create release checklist in docs/RELEASE_CHECKLIST.md:
  - Pre-release: All tests pass, code review complete, performance targets met, documentation reviewed, security review (if deploying to untrusted network), user training materials ready

**Checkpoint**: All quality gates passed; product ready for release

---

## Task Summary

**Total Tasks**: 192

**By Phase**:
- Phase 1 (Setup): 10 tasks
- Phase 2 (Foundational): 24 tasks
- Phase 3 (US1 – Monitor Sensors): 27 tasks
- Phase 4 (US2 – Alarms): 18 tasks
- Phase 5 (US7 – Reliability): 16 tasks
- Phase 6 (US3 – Control Outputs): 18 tasks
- Phase 7 (US5 – Diagnostics): 10 tasks
- Phase 8 (US4 – Historical Trends): 12 tasks
- Phase 9 (US6 – Configuration): 13 tasks
- Phase 10 (US8 – Synchronization): 18 tasks
- Phase 11 (Polish): 22 tasks

**Parallelizable Tasks**: 73 tasks marked [P]

**MVP Scope**: Complete Phases 1–2, then Phase 3 (US1) + Phase 4 (US2) + Phase 5 (US7) for a fully functional, production-ready monitoring system.

---

## Dependencies & Execution Order

### Critical Path

1. **Phase 1**: Setup → foundation ready
2. **Phase 2**: Foundational → blocks all user stories; MUST be 100% complete before Phase 3+
3. **Phase 3–10**: User stories → can run in parallel (if staffed with 1–8 developers) OR sequentially
4. **Phase 11**: Polish → after all user stories complete

### Parallel Opportunities

- **Setup tasks [P]**: Can run simultaneously (T002–T006)
- **Foundational tasks [P]**: Models (T020), repos (T021–T022), config (T024–T025), logging (T017) can run in parallel within Phase 2
- **User story models [P]**: Each story's model tasks (e.g., T037–T040 for US1) can run in parallel
- **User story tests [P]**: Contract tests can run before implementation in each story
- **Different stories**: US1, US2, US7 can run in parallel after Phase 2 (independent);  US3–US6 can follow once prerequisite stories complete
- **Performance tests [P]**: Load, stress, soak tests (T174–T176) can run in parallel

---

## Suggested MVP Execution (Fastest Path to Market)

1. ✅ Complete Phase 1–2 (Setup + Foundational) — ~3 weeks
2. ✅ Complete Phase 3 (US1 – Monitor Sensors) — ~1 week
   - **MVP Demo**: View live sensor data on dashboard (web + Qt, synchronized < 1 second)
3. ✅ Complete Phase 4 (US2 – Alarms) — ~1 week
   - **MVP Demo**: Sensor data + alarm system (critical alarms guaranteed, operator acknowledges)
4. ✅ Complete Phase 5 (US7 – Reliability) — ~1 week
   - **MVP Demo**: MVP survives reboot, runs offline, operates 24x7
5. 🧪 **MVP RELEASE** (3 user stories + foundation = fully functional monitoring system)
6. ✅ Continue with P2 stories (US3, US4, US5, US8) in parallel — ~2 weeks
7. ✅ Continue with P3 story (US6) — ~1 week
8. ✅ Phase 11 (Polish & Hardening) — ~1 week

**Total MVP Time**: ~7 weeks (with 1–2 person team); 3–4 weeks with 4+ person team

---

## Notes

- **[P] marking**: Parallelizable tasks (independent files/no blocking dependencies)
- **Task IDs**: T001–T192 sequential for reference
- **Timing**: Each phase duration varies by team size; estimates assume 1–2 person team (sequential within stories, parallel only across independent stories)
- **Testing Strategy**: Unit tests (mocks) on Linux PC; integration tests in CI; HIL on BeagleBone (pre-release)
- **Build Targets**: `make build`, `make unit-tests`, `make integration-tests`, `make api-tests`
- **Commits**: One commit per task or logical group (models commit, services commit, API commit)
