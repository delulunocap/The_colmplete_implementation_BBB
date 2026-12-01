# Quickstart: Build, Run & Validation

**Date**: 2026-11-30 | **Status**: Phase 1 Design

## Prerequisites

**OS/Compiler**: Linux (Ubuntu 20.04+), GCC 12+ or Clang 16+  
**Build**: CMake 3.20+  
**Dependencies**: SQLite3, YAML, Qt6, GoogleTest, spdlog, nlohmann/json, Crow

**Install**:
```bash
sudo apt-get update
sudo apt-get install -y build-essential cmake git \
  libsqlite3-dev libyaml-cpp-dev qt6-base-dev libgtest-dev google-mock
```

## Build & Run

```bash
cd /home/delvin/the_new_project
mkdir -p build && cd build
cmake -DCMAKE_BUILD_TYPE=Release -DENABLE_TESTS=ON ..
make -j$(nproc)

# Run application
./bin/monitoring-control-system

# Expected: [INFO] System ready. State: RUNNING
# Web UI: http://localhost:8080
```

## Validation Scenarios

### V1: Register Sensor & View Live Data
1. Open http://localhost:8080
2. Configuration → Add Sensor: "Test Temp" (temp, i2c, 1000ms)
3. Dashboard shows sensor card with updates every 1s

**Verify**: `curl http://localhost:8080/api/v1/sensors | jq .`

### V2: Raise & Acknowledge Alarm
1. Create rule: IF sensor > 30°C THEN output ON
2. Inject reading > 30°C (mock driver)
3. Alarm appears on dashboard
4. Click "Acknowledge"

**Verify**: `curl 'http://localhost:8080/api/v1/alarms?state=active'`

### V3: Manual Output Control
1. Control → Toggle output relay OFF → ON
2. Observe verification (1-sec timeout)
3. State synced to database and both UIs

**Verify**: `curl -X POST http://localhost:8080/api/v1/outputs/{id}/command -d '{"state":"on"}'`

### V4: Review Historical Trend
1. History → Trends → Select 1 hour
2. Chart loads within 2s
3. Zoom/pan works; export image succeeds

**Verify**: `curl 'http://localhost:8080/api/v1/sensors/{id}/readings?per_page=100' | jq '.pagination.total'`

### V5: Diagnostics View
1. Diagnostics → Observe CPU, Memory, Disk, Queue metrics
2. All gauges update every 5 seconds
3. Component heartbeats visible

**Verify**: `curl http://localhost:8080/api/v1/diagnostics | jq .data`

### V6: Configuration Change
1. Settings → Change Logging Level → Save (immediate)
2. Settings → Change Web Port → Save (requires restart warning)

**Verify**: Check logs and config in database

### V7: Sensor Failure & Offline
1. Inject 3 consecutive sensor failures (mock)
2. Sensor transitions to OFFLINE
3. Alarm raised and displayed

**Verify**: `curl http://localhost:8080/api/v1/sensors/{id} | jq .data.status`

### V8: Performance under Load
1. Register 100 sensors, 50 rules
2. Monitor: CPU < 50%, Memory < 500 MB
3. Dashboard < 2s, navigation < 500ms
4. Rule evaluation < 100ms per reading

**Verify**: `curl http://localhost:8080/api/v1/diagnostics | jq '.data | {cpu_percent, memory_mb}'`

## Test Validation

```bash
# Unit tests (≥80% coverage)
make unit-tests && ./bin/unit-tests

# Integration tests (all database & service paths)
make integration-tests && ./bin/integration-tests

# API contract tests (OpenAPI compliance)
make api-tests && ./bin/api-tests
```

## Checklist

- [ ] Build succeeds (Linux PC + ARM cross-compile)
- [ ] App starts, reaches RUNNING in < 30s
- [ ] Web UI loads < 2s, navigation < 500ms
- [ ] All 8 scenarios (V1–V8) pass
- [ ] Unit/integration tests pass with ≥80% coverage
- [ ] No events dropped under load (100 sensors)
- [ ] CPU < 50%, Memory < 500 MB at 100 sensors
- [ ] API responses match OpenAPI spec
- [ ] Local display (Qt) renders and responds to touch

## Troubleshooting

| Issue | Cause | Fix |
|-------|-------|-----|
| Database lock | Concurrent writes | Check Database Thread only writes |
| Sensor stuck OFFLINE | 3-failure rule failing | Verify mock failure injection |
| Port 8080 in use | Running app already | Kill process or change port |
| High CPU | Polling too fast | Increase interval_ms (min 100) |
| Events dropped | Queue overflow | Increase queue size or reduce event volume |

## References

- **Data Model**: [data-model.md](data-model.md)
- **Contracts**: [contracts/openapi.yaml](contracts/openapi.yaml), [contracts/interfaces.md](contracts/interfaces.md), [contracts/events.md](contracts/events.md)
- **Implementation Plan**: [plan.md](plan.md)
- **Research Decisions**: [research.md](research.md)
