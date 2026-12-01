# Implementation Plan: Monitoring & Control System

**Branch**: `001-monitoring-control-system` | **Date**: 2026-11-11 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/001-monitoring-control-system/spec.md`

## Summary

Build a self-contained, offline-capable monitoring and control appliance for BeagleBone running Debian-based
embedded Linux. The application is a single C++20 user-space process with seven fixed threads, a layered
architecture (Presentation → Application Services → Business Logic → Repositories/HAL → Drivers → Hardware),
an in-process FIFO Event Bus, a SQLite runtime store written by one Database Thread, a Crow-based REST API and
web UI, and a Qt 6 touch display. Both UIs read from a shared event-fed read model so they stay within 1 second
of each other. Technology and structure decisions come from the source specification (v1.0, Sections 5–18,
29–31, 55–88) and the project constitution; no open unknowns remain (see [research.md](research.md)).

## Technical Context

**Language/Version**: C++20 (GCC 12+ or Clang 16+)

**Primary Dependencies**: SQLite3, yaml-cpp, spdlog, nlohmann/json, Crow (HTTP/REST/static assets), Qt 6
(Widgets or QML local display), Bootstrap 5 and Chart.js (web UI assets)

**Storage**: SQLite3 file at `/var/lib/monitoring-control/system.db` (runtime source of truth); YAML bootstrap
file at `/etc/monitoring-control/config.yaml`

**Testing**: GoogleTest (+ GoogleMock) with mock drivers on a Linux PC; hardware-in-loop on a BeagleBone;
REST API tests against an in-process server

**Target Platform**: BeagleBone, Debian-based embedded Linux; development and CI on a Linux PC with
cross-compilation via CMake toolchain file

**Project Type**: Embedded single-process application (service + REST API + web assets + local GUI)

**Performance Goals**: dashboard < 2 s; navigation < 500 ms; UI sync ≤ 1 s; alarm raise and display < 1 s;
sensor event < 500 ms; rule evaluation < 100 ms per event; startup < 30 s

**Constraints**: CPU < 50% and memory < 500 MB at 100 sensors; 24x7 operation; fully offline; outputs fail
safe to OFF; single DB writer; no hard-coded thresholds, pins, addresses, intervals, retention or UI strings

**Scale/Scope**: 100 sensors target (50 minimum, 200 verified), 100 active alarms, 200 outputs, 100,000
historical records on screen-level queries; 8 REST API groups; 6 local screens and 7 web screens

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-checked after Phase 1 design.*

| Principle | Gate | Status | Evidence in this plan |
|-----------|------|--------|-----------------------|
| I. Strict layering | Single dependency direction; no forbidden edges | PASS | Layer diagram and CMake target link rules in [architecture.md](architecture.md) |
| II. HAL mandatory | All hardware via `ISensorHal`/`IOutputHal`; outputs fail safe OFF | PASS | `hal/` and `drivers/` modules; [contracts/interfaces.md](contracts/interfaces.md) |
| III. Repository-isolated persistence | Only repositories touch SQLite; one writer thread | PASS | Write path via Database Thread; read connections owned by repositories (research R-04) |
| IV. Event bus and thread ownership | FIFO bus, 10000 cap, critical never dropped, exclusive thread duties | PASS | Thread table in [architecture.md](architecture.md); [contracts/events.md](contracts/events.md) |
| V. Configuration-driven | No hard-coded tunables; validated runtime config | PASS | YAML bootstrap + `configuration` table; string catalog for UI text |
| VI. Test-first | GoogleTest, ≥80% line coverage, mocks, HIL | PASS | Test layout and CI gates in this plan; [quickstart.md](quickstart.md) |
| VII. Reliability and safe failure | Retry 3x/1 s, OFFLINE after 3 failures, DEGRADED start, FAULT rules, heartbeat 30 s | PASS | State machines in [architecture.md](architecture.md) |
| Stack and scope constraints | Fixed stack; excluded items stay excluded | PASS | No excluded capability introduced; web push is additive (R-07) |

**Post-design re-check**: PASS. Two items need architect sign-off but are not violations: the read-model and
read-connection design (R-04, R-05) and the additive push channel for the web UI (R-07).

## Project Structure

### Documentation (this feature)

```text
specs/001-monitoring-control-system/
├── plan.md              # This file
├── architecture.md      # Layers, threads, sequences, state machines
├── research.md          # Phase 0 decisions
├── data-model.md        # Entities, tables, validation, state transitions
├── quickstart.md        # Build, run and validation guide
├── contracts/
│   ├── openapi.yaml     # REST API /api/v1
│   ├── events.md        # Event catalog and payload schemas
│   └── interfaces.md    # C++ repository, service, HAL and driver contracts
├── checklists/
│   └── requirements.md
└── tasks.md             # Created later by /speckit-tasks
```

### Source Code (repository root)

```text
CMakeLists.txt
cmake/                       # toolchain files (beaglebone-armhf.cmake), warnings, coverage
config/                      # config.yaml (bootstrap), strings.en.json (UI text catalog)
sql/                         # 001_initial.sql, migrations
scripts/                     # install.sh, systemd unit, build/test helpers
docs/
web/                         # html/ css/ js/ assets/  (Bootstrap 5, Chart.js)
src/
├── main/                    # composition root: wiring, DI, startup/shutdown
├── common/                  # Result/Error types, time, UUID, thread utils, event bus, queues
├── models/                  # Sensor, SensorReading, Alarm, OutputDevice, Rule, Event, Setting
├── config/                  # YAML loader, validators, runtime config access
├── database/                # connection factory, migrations (used only by repositories)
├── repositories/            # I*Repository interfaces + SQLite implementations (7)
├── hal/                     # ISensorHal, IOutputHal, HAL factory, adapters
├── drivers/                 # gpio, i2c, spi, uart, pwm (+ mock/ for tests)
├── business/                # SensorManager, RuleEngine, event processing
├── services/                # Monitoring, Alarm, Control, Configuration, Diagnostics services
├── application/             # state manager, read model (event-fed snapshot), lifecycle
├── diagnostics/             # CPU/memory/disk/thread/queue collectors
├── api/                     # REST controllers, DTO mapping, response envelope
├── web/                     # static asset serving, push channel
└── display/                 # screens/ widgets/ resources/ models/  (Qt 6)
tests/
├── unit/                    # per module, mock HAL/repositories
├── integration/             # sensor→HAL, services→repositories, rules→control, API→services, DB
├── api/                     # REST contract tests against openapi.yaml
├── hil/                     # on-device GPIO/I2C/SPI/UART/PWM/display tests
└── system/                  # TC-001…TC-012 scenarios
```

**Structure Decision**: One CMake project, one executable, with one static library target per layer. Link
dependencies follow the layer direction only, so a forbidden dependency fails at build time (for example,
`business` cannot link `database` or `drivers`; `drivers` cannot link `business` or `display`). Only `main`
links everything, as the composition root. The source tree mirrors the source specification Section 9 layout.

## Delivery Phases

Phases map to the spec user stories and support independent verification (tasks are generated later).

| Phase | Scope | Spec stories |
|-------|-------|--------------|
| 0 Foundation | CMake, toolchain, common types, Event Bus, config loader, logging, DB migrations, repositories, test harness | all |
| 1 Acquisition | HAL/drivers (mock first), SensorManager, Sensor Thread, readings persistence, retry/offline logic | US1, US7 |
| 2 Alarms and state | AlarmService, state manager, critical-alarm guarantee, diagnostics | US2, US5, US7 |
| 3 Control | ControlService, Control Thread, output HAL, RuleEngine, conflict resolution | US3 |
| 4 API and history | REST controllers, response envelope, pagination, retention cleanup | US4, US6 |
| 5 Web UI | Dashboard, sensors, alarms, outputs, diagnostics, configuration, trends | US1–US6, US8 |
| 6 Local display | Qt splash, six screens, touch, read-model binding | US8 |
| 7 Hardening | systemd, HIL, performance and soak tests, acceptance and DoD | US7, all |

## Complexity Tracking

No constitution violations. The only added structure beyond the minimum is the event-fed read model and the
optional push channel; both are justified in [research.md](research.md) (R-05, R-07) and neither replaces a
mandated component.
