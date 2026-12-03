# Implementation Roadmap: Monitoring & Control System

**Status**: Phase 1-2 Setup (Partial) → Phase 3+ User Stories  
**Last Updated**: 2026-12-03

---

## Current Implementation Status

### ✅ COMPLETE (Deployed)
- **BH1750 Driver**: I2C light sensor driver (216 lines)
- **Sensor HAL**: Hardware abstraction layer for sensors (101 lines)
- **Services**: Partial implementations
  - `alarm_service.cpp` (91 lines)
  - `configuration_service.cpp` (376 lines)
  - `control_service.cpp` (83 lines)
  - `diagnostics_service.cpp` (124 lines)
  - `history_service.cpp` (114 lines)
  - `monitoring_service.cpp` (90 lines)
- **Common Layer**: Partial
  - `event_bus.cpp` (working)
  - `logger.cpp` (working)
  - `result.hpp` (working)
  - `uuid.cpp` (working)
- **HAL Interfaces**: `i_sensor_hal.hpp`, `i_output_hal.hpp` (defined)
- **ReadModel**: `read_model.cpp` (54 lines)

### ⏳ STUBS (Need Implementation)

**Application Layer** (11 files)
- application.cpp - Lifecycle management
- startup.cpp - Initialization sequence
- app_state.cpp - State machine
- state_manager.cpp - System health tracking
- thread_pool.cpp - 7 worker threads
- sensor_thread.cpp - Sensor polling
- database_thread.cpp - Database writes
- event_thread.cpp - Event processing
- control_thread.cpp - Output control
- alarm_thread.cpp - Rule evaluation

**Configuration Layer** (3 files)
- config_loader.cpp - YAML bootstrap
- runtime_config.cpp - Hot-reload config
- string_catalog.cpp - Localization strings

**Database Layer** (4 files)
- connection_factory.cpp - SQLite connection pool
- migrations.cpp - Schema migrations
- 2 supporting files

**Repositories** (8 interfaces + 8 implementations)
- Sensor, Reading, Alarm, Output, Rule, Event, Configuration, State

**Models** (8 entities)
- Defined but need validation/constraints

**Drivers** (5 device interfaces)
- GPIO, I2C (partial), SPI, UART, PWM

**Diagnostics** (2 files)
- diagnostics_collector.cpp
- heartbeat.cpp

**API/Web** (Not yet started)
- REST endpoints (Crow framework)
- WebSocket support

**Display** (Not yet started)
- Qt local display

---

## Implementation Sequence (MVP Priority)

### PHASE 1: FOUNDATION (Must complete first)

**Week 1: Core Utilities**
```
Priority 1: Common Layer (3 days)
  ✅ event_bus.cpp          - VERIFY working
  ✅ logger.cpp             - VERIFY working
  ✅ result.hpp             - VERIFY types
  ✅ uuid.cpp               - VERIFY generation
  ⏳ thread_utils.hpp       - Thread-safe queues
  ⏳ time_utils.hpp         - Timestamp utilities
  ⏳ queues.hpp             - Bounded queues + overflow

Tasks: T011-T017
Estimated: 3 days
Test: Unit tests for each utility
```

**Week 1-2: Database Foundation (3-4 days)**
```
Priority 1: Database & Models
  ⏳ models/sensor.hpp      - Model with constraints
  ⏳ models/reading.hpp     - Reading model
  ⏳ models/alarm.hpp       - Alarm model
  ⏳ models/output.hpp      - Output model
  ⏳ models/rule.hpp        - Rule model
  ⏳ models/event.hpp       - Event model
  ⏳ models/config.hpp      - Config model
  ⏳ models/state.hpp       - State model
  
  ⏳ connection_factory.cpp - SQLite pool
  ⏳ migrations.cpp         - Schema application

Tasks: T020-T019
Estimated: 4 days
Test: Integration tests with database
```

**Week 2-3: Repositories (3-4 days)**
```
Priority 1: Repository Layer
  ⏳ repositories/i_*.hpp   - 8 interfaces (CRUD patterns)
  ⏳ repositories/*.cpp     - 8 SQLite implementations
  ⏳ repository_factory.cpp - DI factory

Tasks: T021-T023
Estimated: 3-4 days
Test: Integration tests with real database
```

### PHASE 2: CONFIGURATION & LIFECYCLE (1-2 weeks)

```
Priority 2: Config & State
  ⏳ config_loader.cpp      - YAML bootstrap
  ⏳ runtime_config.cpp     - Hot-reload
  ⏳ string_catalog.cpp     - Localization
  
  ⏳ app_state.cpp          - State machine
  ⏳ state_manager.cpp      - Health tracking
  ⏳ read_model.cpp         - VERIFY snapshot

Tasks: T024-T029
Estimated: 1 week
Test: Unit + integration tests
```

### PHASE 3: APPLICATION THREADS (2-3 weeks)

```
Priority 3: Thread Pool & Workers
  ⏳ thread_pool.cpp        - Spawn 7 threads
  ⏳ sensor_thread.cpp      - Poll sensors
  ⏳ database_thread.cpp    - Single writer
  ⏳ event_thread.cpp       - Event processing
  ⏳ control_thread.cpp     - Output commands
  ⏳ alarm_thread.cpp       - Rule evaluation
  ⏳ api_thread.cpp         - REST server (Crow)
  ⏳ display_thread.cpp     - Qt rendering
  
  ⏳ application.cpp        - Lifecycle
  ⏳ startup.cpp            - Init sequence
  ⏳ composition_root.cpp   - DI container

Tasks: T027-T031
Estimated: 2-3 weeks
Test: System-level tests
```

### PHASE 4: REST API (1 week)

```
Priority 2: API Layer
  ⏳ api/sensors_controller.cpp
  ⏳ api/readings_controller.cpp
  ⏳ api/alarms_controller.cpp
  ⏳ api/outputs_controller.cpp
  ⏳ api/rules_controller.cpp
  ⏳ api/diagnostics_controller.cpp
  
  ⏳ api/response_envelope.hpp - Standardized responses
  ⏳ api/error_handler.cpp     - Error formatting

Tasks: User Story 1-8
Estimated: 1 week
Test: API contract tests
```

### PHASE 5: DISPLAY (1 week)

```
Priority 3: Qt Display
  ⏳ display/main_window.cpp
  ⏳ display/sensor_panel.cpp
  ⏳ display/alarm_panel.cpp
  ⏳ display/settings_dialog.cpp

Tasks: User Story 1-8
Estimated: 1 week
Test: Manual UI testing
```

---

## Effort Estimates

| Phase | Tasks | Effort | Difficulty |
|-------|-------|--------|-----------|
| Phase 1: Foundation | T011-T023 | 10-12 days | Medium |
| Phase 2: Config/State | T024-T029 | 5-7 days | Medium |
| Phase 3: Threads | T027-T031 | 10-14 days | High |
| Phase 4: REST API | 20+ tasks | 7-10 days | Medium |
| Phase 5: Display | 4+ tasks | 5-7 days | Medium |
| **TOTAL** | **100+ tasks** | **5-6 weeks** | **High** |

---

## Critical Path (MVP Only)

To get a working system quickly (2-3 weeks):

1. ✅ Common utilities (3 days)
2. ✅ Database + models (4 days)
3. ✅ Repositories (3 days)
4. ✅ Config loader (2 days)
5. ✅ Thread pool (3 days)
6. ✅ Sensor thread (2 days)
7. ✅ Database thread (2 days)
8. ✅ Event thread (2 days)
9. ✅ API endpoints (5 days)
10. ✅ REST server (2 days)

**MVP Time**: 2-3 weeks (core sensor monitoring + REST API)

---

## Implementation Strategy

### Option 1: Sequential (Safe, Proven)
- Complete each phase fully before moving to next
- Risk: Slower time-to-working-system
- Benefit: Fewer integration issues

### Option 2: Parallel by Layer (Faster)
- Implement common layer → fork multiple workers
- Each implements repository + models in parallel
- Merge after Phase 1
- Risk: Integration delays
- Benefit: 30% faster time-to-first-milestone

### Option 3: MVP First (Pragmatic)
- Implement critical path only (see above)
- Get working system in 2-3 weeks
- Complete remaining features after
- Risk: Tech debt
- Benefit: Early feedback

**Recommendation**: **Option 3 (MVP First)** → then expand

---

## Task Breakdown by Day (MVP Fast Path)

### Week 1

**Day 1-2: Common Layer**
- ✅ event_bus: Verify
- ✅ logger: Verify  
- ✅ result: Verify
- ✅ uuid: Verify
- ⏳ thread_utils: Implement (mutexes, condition vars)
- ⏳ time_utils: Implement (ISO 8601 formatting)

**Day 3: Database Layer**
- ⏳ connection_factory: SQLite pool
- ⏳ migrations: Run 001_initial.sql
- ⏳ Create all 8 model classes with validation

**Day 4: Repositories**
- ⏳ Create 8 repository interfaces (CRUD patterns)
- ⏳ Implement 2-3 repository classes (sensor, reading, alarm)

**Day 5: Repositories Continued**
- ⏳ Implement remaining 5 repository classes
- ⏳ Repository factory (DI)
- ⏳ Unit tests

### Week 2

**Day 6-7: Config & State**
- ⏳ Config loader (YAML parsing)
- ⏳ Runtime config (hot reload)
- ⏳ App state machine
- ⏳ State manager

**Day 8-9: Thread Pool & Workers**
- ⏳ Thread pool manager (spawn 7 threads)
- ⏳ Sensor thread (poll loop)
- ⏳ Database thread (single writer)
- ⏳ Event thread (snapshot updates)

**Day 10: Integration**
- ⏳ Application lifecycle (startup/shutdown)
- ⏳ Composition root (DI setup)
- ⏳ Build & link validation

### Week 3

**Day 11-13: REST API**
- ⏳ Crow web server setup
- ⏳ 6 controller classes (sensors, readings, alarms, etc.)
- ⏳ Request/response envelope
- ⏳ Error handling

**Day 14: Polish & Testing**
- ⏳ API contract tests
- ⏳ Performance validation
- ⏳ Documentation

---

## Next Steps

1. **Choose implementation path** (Sequential, Parallel, or MVP)
2. **Pick starting task** (Common layer is safest)
3. **Run tests after each task** (TDD approach)
4. **Track progress** in this file

**Start with**:
```bash
# Verify common layer is complete
wc -l src/common/*.{cpp,hpp}

# Check what still needs work
grep -r "// Stub" src/

# Then implement Phase 1 tasks systematically
```

---

## Branch & CI/CD

- **Branch**: `001-monitoring-control-system` (all work here)
- **CI**: Run tests after each task
- **Build validation**: CMake enforces layer dependencies
- **Coverage**: Target ≥80% per layer

---

## References

- **Spec**: docs/spec.md (8 user stories)
- **Plan**: docs/plan.md (architecture)
- **Tasks**: docs/tasks.md (192 atomic tasks)
- **Architecture**: docs/architecture.md (layer diagram)
- **Data Model**: docs/data-model.md (entity definitions)
- **Constitution**: .specify/memory/constitution.md (principles)

