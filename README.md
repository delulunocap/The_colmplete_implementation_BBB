# BeagleBone Monitoring & Control System

**A production-ready, embedded monitoring and control appliance for BeagleBone running Debian Linux.**

---

## Quick Start

### Prerequisites

**Linux (Ubuntu 20.04+)**:
```bash
sudo apt-get update
sudo apt-get install -y build-essential cmake git \
  libsqlite3-dev libyaml-cpp-dev qt6-base-dev libgtest-dev google-mock \
  libspdlog-dev nlohmann-json3-dev
```

### Build & Run

```bash
# Clone & setup
git clone https://github.com/your-org/monitoring-control-system.git
cd monitoring-control-system
mkdir -p build && cd build

# Build
cmake -DCMAKE_BUILD_TYPE=Release -DENABLE_TESTS=ON ..
make -j$(nproc)

# Run tests
make test

# Run application
./bin/monitoring-control-system

# Access web UI
# Open http://localhost:8080 in your browser
```

---

## Architecture Overview

**7-Layer Architecture** (strict dependencies, enforced by CMake):

```
┌──────────────────────────────────────────────────────────┐
│ PRESENTATION (REST API, Web UI, Qt Display)              │
├──────────────────────────────────────────────────────────┤
│ SERVICES (Monitoring, Alarm, Control, Diagnostics)       │
├──────────────────────────────────────────────────────────┤
│ BUSINESS LOGIC (SensorManager, RuleEngine, Event Process)│
├──────────────────────────────────────────────────────────┤
│ REPOSITORIES (SQLite-only persistence)                   │
├──────────────────────────────────────────────────────────┤
│ HAL (ISensorHal, IOutputHal interfaces)                  │
├──────────────────────────────────────────────────────────┤
│ DRIVERS (GPIO, I2C, SPI, UART, PWM)                     │
├──────────────────────────────────────────────────────────┤
│ HARDWARE (Sensors, Actuators, GPIO, I2C, SPI, UART)    │
└──────────────────────────────────────────────────────────┘
```

**7 Worker Threads**:
1. **Sensor Thread** — Poll sensors at configured intervals
2. **Database Thread** — Sole writer to SQLite (no contention)
3. **Event Thread** — Publish events, update ReadModel snapshot
4. **Control Thread** — Execute output commands, verify state
5. **Alarm Thread** — Persist alarms, update ReadModel
6. **API Thread** — HTTP server (Crow), handle REST requests
7. **Display Thread** — Qt local display, render from ReadModel

---

## Features (MVP - User Stories 1, 2, 7)

✅ **US1 — Monitor Live Sensor Data**
- Register sensors (temperature, humidity, voltage, current, digital/analog inputs)
- Poll at configurable intervals (min 100 ms)
- View current values on dashboard (web + local display)
- Real-time updates, synchronized < 1 second

✅ **US2 — Receive & Manage Alarms**
- Threshold-based alarms (critical, warning, info)
- State machine: active → acknowledged → cleared
- Critical alarms guaranteed never dropped (even under load)
- Display: banner, popup, flashing indicator
- Acknowledge & clear from UI
- Alarm history queryable

✅ **US7 — Reliable Unattended Operation**
- Auto-start on boot (systemd service)
- Restart after power loss (all configuration/data intact)
- 24x7 offline operation (local display/control work without network)
- Graceful shutdown (no data loss)
- Auto-recovery for transient failures (3-retry rule, then offline state)

---

## Performance Targets

| Metric | Target | Status |
|--------|--------|--------|
| Dashboard load | < 2 seconds | ⏳ Verification phase |
| UI synchronization | < 1 second | ⏳ Verification phase |
| Alarm raise → display | < 1 second | ⏳ Verification phase |
| Startup | < 30 seconds | ⏳ Verification phase |
| CPU @ 100 sensors | < 50% | ⏳ Verification phase |
| Memory @ 100 sensors | < 500 MB | ⏳ Verification phase |
| System availability | 99% | ⏳ Verification phase |

---

## Technology Stack

| Component | Technology | Rationale |
|-----------|-----------|-----------|
| Language | C++20 | Performance, embedded, real-time capable |
| Build | CMake 3.20+ | Layer dependency enforcement, cross-compilation |
| Database | SQLite3 | File-based, embedded, transactional |
| REST API | Crow | Header-only, fast, minimal dependencies |
| Web UI | HTML5 + Bootstrap 5 + Chart.js | Responsive, works on latest browsers |
| Local Display | Qt 6 | Touch-friendly, works at 800×480+ |
| Testing | GoogleTest + GoogleMock | Mocks for HAL/DB, fast unit testing |
| Logging | spdlog | Structured, rotating file output |
| Config | YAML + SQLite | Immutable bootstrap + hot-reload runtime config |

---

## Project Layout

```
docs/                      # Specification & design
├── spec.md              # Feature specification (8 user stories, 40 requirements)
├── plan.md              # Implementation plan (7 delivery phases)
├── tasks.md             # Task breakdown (192 atomic tasks)
├── architecture.md      # Layer diagram, thread model
├── research.md          # 15 design decisions + rationale
├── data-model.md        # 8 entities, state machines
├── contracts/           # API contracts, interface specs
└── quickstart.md        # Build, run & validation guide

src/                       # Source code (7 layers)
├── main/                # Composition root
├── common/              # Event Bus, logger, UUID
├── models/              # Data entities
├── config/              # Configuration management
├── database/            # Connection factory, migrations
├── repositories/        # Data access (SQLite only)
├── hal/                 # Hardware Abstraction Layer
├── drivers/             # Device drivers
├── business/            # Domain logic
├── services/            # Domain services
├── application/         # App lifecycle, threads
├── diagnostics/         # Health monitoring
├── api/                 # REST controllers
├── web/                 # Static assets
└── display/             # Qt local display

tests/                     # Test code
├── unit/                # Unit tests (mocks)
├── integration/         # Component tests
├── api/                 # Contract tests
├── hil/                 # Hardware-in-loop tests
├── system/              # End-to-end tests
├── performance/         # Load, stress, soak
├── mock/                # Mock implementations
└── fixtures/            # Test data

config/                    # Configuration
├── config.yaml          # Bootstrap config
└── strings.en.json      # UI text catalog

sql/
└── 001_initial.sql      # Database schema

web/                       # Web UI
├── index.html
├── css/
├── js/
└── pages/

scripts/                   # Build, test, deploy
cmake/                     # CMake modules
.specify/                  # Speckit (spec-driven development)
└── memory/
    └── constitution.md   # Project principles & governance
```

---

## Documentation

- **[CLAUDE.md](CLAUDE.md)** — Development guide (build, test, workflow, principles)
- **[docs/spec.md](docs/spec.md)** — Full specification
- **[docs/plan.md](docs/plan.md)** — Implementation plan
- **[docs/tasks.md](docs/tasks.md)** — Task breakdown (192 tasks, 11 phases)
- **[docs/architecture.md](docs/architecture.md)** — Architecture & design
- **[docs/quickstart.md](docs/quickstart.md)** — Validation scenarios
- **[.specify/memory/constitution.md](.specify/memory/constitution.md)** — Project constitution (7 principles, non-negotiables)

---

## Development Workflow

1. **Pick a task** from `docs/tasks.md`
2. **Implement** (follow exact file paths, write tests first)
3. **Test** (`make unit-tests`, `make integration-tests`)
4. **Commit** (atomic state, one task per commit)
5. **Review** (constitution compliance, code quality)
6. **Merge** (all CI checks pass, 1 approval)

See [CLAUDE.md](CLAUDE.md) for detailed workflow & commands.

---

## Contributing

1. Read [CLAUDE.md](CLAUDE.md) & [.specify/memory/constitution.md](.specify/memory/constitution.md)
2. Pick a task from [docs/tasks.md](docs/tasks.md)
3. Follow the strict 7-layer architecture (CMake enforces)
4. Write tests first (red-green-refactor)
5. Ensure all error paths logged + alarmed (no silent failures)
6. No hardcoded values (all tunables externalized)

---

## License

[Specify your license]

---

## Contact

- **Project Lead**: [Name]
- **Architecture**: See [docs/architecture.md](docs/architecture.md)
- **Questions**: Check [docs/](docs/) and [CLAUDE.md](CLAUDE.md)

---

**Status**: 🔨 Active Development (Phase 1 - Setup)  
**Last Updated**: 2026-11-30
# The_colmplete_implementation_BBB
