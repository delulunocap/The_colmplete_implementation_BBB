# CLAUDE.md: Monitoring & Control System Development Guide

**Branch**: 001-monitoring-control-system  
**Spec**: docs/spec.md | **Plan**: docs/plan.md | **Tasks**: docs/tasks.md

---

## Quick Build & Run

```bash
# Build
mkdir -p build && cd build
cmake -DCMAKE_BUILD_TYPE=Release -DENABLE_TESTS=ON ..
make -j$(nproc)

# Run tests
make test

# Run application (after implementation)
./bin/monitoring-control-system

# Web UI
http://localhost:8080
```

---

## Speckit Workflow Commands

```bash
# 1. Clarify requirements (resolve ambiguities in spec.md)
/speckit-clarify docs/spec.md

# 2. Generate implementation plan (create plan.md)
/speckit-plan docs/spec.md

# 3. Generate task breakdown (create tasks.md)
/speckit-tasks docs/plan.md

# 4. Create checklists (create requirements.md)
/speckit-checklist docs/spec.md
```

---

## Project Structure

```
src/              # Source code (7 layers)
├── main/         # Composition root (DI, startup, shutdown)
├── common/       # Event Bus, logger, UUID, types (no deps)
├── models/       # Data entities (no business logic)
├── config/       # Configuration management
├── database/     # Connection factory, migrations
├── repositories/ # Data access layer (SQLite only)
├── hal/          # Hardware Abstraction Layer
├── drivers/      # Device drivers (GPIO, I2C, SPI, UART, PWM)
├── business/     # Domain logic (SensorManager, RuleEngine)
├── services/     # Domain services (Monitoring, Alarm, Control, etc.)
├── application/  # App lifecycle, threads, state, ReadModel
├── diagnostics/  # Health monitoring (CPU, memory, etc.)
├── api/          # REST controllers, response envelope
├── web/          # Static asset serving
└── display/      # Qt local display

tests/            # Test code
├── unit/         # Unit tests (mocks)
├── integration/  # Component interaction tests
├── api/          # API contract tests
├── hil/          # Hardware-in-loop tests
├── system/       # End-to-end system tests
├── mock/         # Mock implementations
├── fixtures/     # Test data, database fixtures
└── performance/  # Load, stress, soak tests

config/           # Configuration files
├── config.yaml   # Bootstrap config (immutable per deployment)
└── strings.en.json # UI text catalog

sql/              # Database
└── 001_initial.sql # Schema + indexes + defaults

web/              # Web UI
├── index.html    # Main dashboard
├── css/          # Stylesheets
├── js/           # JavaScript
├── pages/        # Page templates
└── assets/       # Images, fonts

scripts/          # Build, test, deploy scripts
cmake/            # CMake modules (toolchain, warnings, coverage)
docs/             # Specification, plans, architecture
.specify/         # Speckit templates, memory, workflows
```

---

## Principles (Non-Negotiable)

See `.specify/memory/constitution.md` for full governance. TL;DR:

1. **Strict Layering** — 7 layers, unidirectional dependencies (CMake enforces)
2. **HAL Mandatory** — All hardware via ISensorHal/IOutputHal (no direct I/O)
3. **Repository-Isolated Persistence** — Single Database Thread writer (no deadlocks)
4. **Event Bus & Thread Ownership** — 7 threads, one duty each (no race conditions)
5. **Configuration-Driven** — No hardcoded values (all tunables in YAML or database)
6. **Test-First** — ≥80% coverage, red-green-refactor (CI gates)
7. **Reliability & Safe Failure** — 24x7 unattended operation (recovery automated where safe)

---

## Task Workflow

1. **Pick a task** from docs/tasks.md (follow Phase order: Phase 1 → Phase 2 → Phase 3+)
2. **Create a branch** (optional, since all on `001-monitoring-control-system`)
3. **Implement** following the task description (exact file paths provided)
4. **Test**: Run `make unit-tests` and `make integration-tests`
5. **Commit**: One task per commit, atomic state
   - Format: "What" and "why", not "how"
   - Example: `Implement SensorManager state machine for poll retry logic`
   - Sign-off: `Co-Authored-By: Claude Haiku 4.5 <noreply@anthropic.com>`
6. **Review**: Verify constitution compliance (layering, no hardcoded values, all error paths logged)
7. **Merge**: When all CI checks pass + 1 reviewer approval

---

## Common Commands

```bash
# Build with debug symbols
cmake -DCMAKE_BUILD_TYPE=Debug -DENABLE_TESTS=ON -B build
cd build && make -j$(nproc)

# Run specific test
./bin/unit-tests --gtest_filter=SensorManager*

# Generate coverage report
bash ../scripts/coverage.sh
open coverage/index.html

# Cross-compile for BeagleBone
cmake -DENABLE_CROSS_COMPILE=ON -DCMAKE_BUILD_TYPE=Release -B build
cd build && make -j$(nproc)

# Format code (if clang-format available)
find src tests -name "*.cpp" -o -name "*.hpp" | xargs clang-format -i

# Lint code (if clang-tidy available)
clang-tidy src/**/*.cpp -- -I$(pwd)/src
```

---

## Testing Strategy

| Level | Tool | Coverage | Purpose |
|-------|------|----------|---------|
| **Unit** | GoogleTest + mocks | ≥80% per layer | Fast CI feedback (< 2 min) |
| **Integration** | GoogleTest + real repos | 56+ scenarios | Component interactions (< 10 min) |
| **System** | Custom test harness | TC-001–TC-012 | End-to-end (slow but comprehensive) |
| **Hardware-in-Loop** | On BeagleBone target | GPIO, I2C, SPI, UART, PWM | Pre-release validation |
| **Performance** | Benchmarks | 100 sensors, load/stress/soak | Performance targets met |
| **API Contract** | openapi.yaml validator | All endpoints | No API drift |

**CI Gates** (all must pass to merge):
- ✅ Build succeeds
- ✅ Unit tests pass (≥80% coverage)
- ✅ Integration tests pass
- ✅ API contract tests pass
- ✅ No performance regressions (CPU < 50%, memory < 500 MB @ 100 sensors)
- ✅ No critical events dropped
- ✅ Code review approved

---

## Code Style

- **Language**: C++20 (modern idioms encouraged)
- **Formatting**: clang-format (`.clang-format` config in repo)
- **Naming**: snake_case for functions/variables, PascalCase for classes, UPPER_CASE for constants
- **Comments**: Only WHY is non-obvious; don't document WHAT (code should be self-documenting)
- **Errors**: All errors must be logged + published as events (no silent failures)
- **Logging**: Use src/common/logger.hpp (spdlog wrapper); structured JSON preferred

---

## Documentation Requirements

Before merging:
- [ ] Public APIs have Doxygen comments (signature, params, return, example)
- [ ] All configuration keys documented in `config/config.yaml`
- [ ] Architecture decisions recorded in `docs/research.md`
- [ ] New test scenarios documented in test file headers
- [ ] Performance benchmarks recorded in `tests/performance/`

---

## Performance Targets (Design-time Constraints)

Must achieve or feature fails validation:

| Metric | Target | Verification |
|--------|--------|--------------|
| Dashboard load | < 2 seconds | tests/performance/test_dashboard_perf.cpp |
| UI navigation | < 500 ms | tests/performance/test_navigation_perf.cpp |
| UI synchronization | < 1 second | tests/system/test_sync_latency.cpp |
| Alarm raise → display | < 1 second | tests/integration/test_alarm_raise.cpp |
| Startup | < 30 seconds | tests/system/test_startup.cpp |
| Sensor event processing | < 500 ms | tests/performance/test_sensor_latency.cpp |
| Rule evaluation | < 100 ms per reading | tests/performance/test_rule_latency.cpp |
| CPU @ 100 sensors | < 50% | tests/performance/test_load_100_sensors.cpp |
| Memory @ 100 sensors | < 500 MB | tests/performance/test_load_100_sensors.cpp |
| System availability | 99% uptime | tests/performance/test_soak_72_hours.cpp |

---

## Security & Compliance

- **v1 Security Posture**: Trusted local network only (no auth, no HTTPS)
- **Network Exposure**: Requires Security team review before untrusted network deployment
- **Input Validation**: All API inputs validated (length, enum, range, SQL injection prevention)
- **Error Messages**: Externalized (no system internals leaked)
- **Logging**: No credentials/secrets (passwords, tokens never logged)

---

## References

- **Specification**: docs/spec.md (8 user stories, 40 requirements, 12 success criteria)
- **Implementation Plan**: docs/plan.md (7 delivery phases, complexity tracking)
- **Task Breakdown**: docs/tasks.md (192 atomic tasks, Phase 1–11)
- **Data Model**: docs/data-model.md (8 entities, state machines, validation)
- **Architecture**: docs/architecture.md (layer diagram, thread model, sequences)
- **Research Decisions**: docs/research.md (15 decisions, rationale, alternatives)
- **API Contracts**: docs/contracts/openapi.yaml (REST endpoints, response format)
- **Constitution**: .specify/memory/constitution.md (7 principles, governance, non-negotiables)
- **Quickstart**: docs/quickstart.md (8 validation scenarios, build/run instructions)
- **Checklists**: docs/checklists/requirements.md (128 requirement verification items)

---

## Getting Help

- **Architecture questions**: Review docs/architecture.md + docs/research.md
- **Task clarification**: Check docs/tasks.md task description (file paths provided)
- **Design decisions**: See docs/research.md (decision + rationale)
- **Constitution questions**: Read .specify/memory/constitution.md (principles + governance)
- **Speckit help**: `/help` or see `.specify/skills/`

---

**Last Updated**: 2026-11-30 | **Status**: Active Development (Phase 1 Setup)
