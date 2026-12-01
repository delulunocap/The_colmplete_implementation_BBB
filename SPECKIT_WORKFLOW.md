# Speckit Workflow Guide

**Complete guide to using Speckit in the terminal for the entire implementation lifecycle.**

---

## 🎯 Speckit Command Reference

### Available Commands (Installed Skills)

```bash
/speckit-clarify      # Resolve ambiguities in specifications
/speckit-plan        # Generate implementation plan from spec
/speckit-tasks       # Break plan into atomic tasks
/speckit-checklist   # Create requirement checklists
/speckit-implement   # Guide implementation of a task
/speckit-analyze     # Analyze spec for completeness
/speckit-converge    # Converge on requirements
/speckit-constitution # Create/validate project constitution
```

---

## 📋 Complete Workflow (Phase by Phase)

### PHASE 0: Specification & Planning (COMPLETED ✅)

```bash
# 1. Clarify Requirements (DONE)
/speckit-clarify docs/spec.md

# 2. Generate Implementation Plan (DONE)
/speckit-plan docs/spec.md

# 3. Create Task Breakdown (DONE)
/speckit-tasks docs/plan.md

# 4. Create Requirements Checklist (DONE)
/speckit-checklist docs/spec.md

# 5. Establish Project Constitution (DONE)
# Located at: .specify/memory/constitution.md
```

**Output**: 
- ✅ docs/spec.md (clarified)
- ✅ docs/plan.md (implementation plan)
- ✅ docs/tasks.md (192 atomic tasks)
- ✅ docs/checklists/requirements.md (128 items)
- ✅ .specify/memory/constitution.md (7 principles)

---

## 🏗️ PHASE 1: Setup & Implementation

### Step 1: Begin Implementation

```bash
# Start implementing a specific task
/speckit-implement T001

# Description: Create project structure per implementation plan
# This shows what to do, file paths, acceptance criteria
```

**What it does**:
- Shows task description, file paths, dependencies
- Provides acceptance criteria
- Suggests test cases
- Gives implementation hints

### Step 2: Track Progress

Create a progress file to track completed tasks:

```bash
# In your terminal, create a progress tracker
cat > IMPLEMENTATION_PROGRESS.md << 'EOF'
# Implementation Progress

## Phase 1: Setup (Tasks T001-T010)

- [x] T001 - Create project structure
- [x] T002 - Initialize CMakeLists.txt
- [x] T003 - Setup toolchain
- [x] T004 - Setup CMake layers
- [x] T005 - Setup CI/CD
- [x] T006 - Create README
- [x] T007 - Setup GoogleTest
- [x] T008 - Create build scripts
- [x] T009 - Create database schema
- [x] T010 - Verify build

## Phase 2: Foundational (Tasks T011-T034)

- [ ] T011 - Create Result/Error types
- [ ] T012 - Create UUID generator
...
EOF
```

---

## 🔨 Build & Test Workflow

### Build Phase

```bash
# Standard build
bash scripts/build.sh

# Or manually
mkdir -p build && cd build
cmake -DCMAKE_BUILD_TYPE=Release -DENABLE_TESTS=ON ..
make -j$(nproc)
```

**Expected Output**:
```
✓ All layers compile without warnings (-Werror)
✓ No layer dependency violations detected
✓ Binaries in build/bin/
```

### Test Phase

```bash
# Run all test suites
bash scripts/test.sh

# Or individually
cd build
make unit-tests && ./bin/unit-tests
make integration-tests && ./bin/integration-tests
make api-tests && ./bin/api-tests
```

**Expected Output**:
```
✓ Unit tests pass (≥80% coverage per layer)
✓ Integration tests pass (56+ scenarios)
✓ API contract tests pass
✓ No critical events dropped
✓ Performance targets met (CPU < 50%, memory < 500 MB)
```

### Coverage Report

```bash
bash scripts/coverage.sh
# Opens coverage/index.html with per-file coverage
```

---

## 🚀 Deploy Workflow

### Local Development Deployment

```bash
# Build in release mode
mkdir -p build && cd build
cmake -DCMAKE_BUILD_TYPE=Release -DENABLE_TESTS=ON ..
make -j$(nproc)

# (Optional) Install system-wide
sudo bash scripts/install.sh

# Start service
sudo systemctl start monitoring-control

# View logs
sudo journalctl -u monitoring-control -f

# Web UI
open http://localhost:8080
```

### Cross-Compile for BeagleBone

```bash
# Build for ARM (BeagleBone)
mkdir -p build-armhf && cd build-armhf
cmake -DENABLE_CROSS_COMPILE=ON \
       -DCMAKE_BUILD_TYPE=Release \
       -DCMAKE_TOOLCHAIN_FILE=../cmake/beaglebone-armhf.cmake \
       ..
make -j$(nproc)

# Binary is in build-armhf/bin/monitoring-control-system
# Copy to BeagleBone:
scp build-armhf/bin/monitoring-control-system debian@beaglebone:/tmp/
```

---

## ✅ Validation Workflow

### Pre-Commit Validation

Before committing, validate:

```bash
# 1. No hardcoded values
grep -r "TODO\|FIXME\|hardcoded" src/ tests/ | grep -v ".swp"

# 2. No direct I/O outside HAL
grep -r "gpio\|i2c_read\|spi" src/business src/services src/repositories

# 3. All errors logged
grep -r "throw\|return false" src/ | grep -v "log"

# 4. No silent failures
grep -r "catch.*{}" src/

# 5. Build succeeds
bash scripts/build.sh

# 6. All tests pass
bash scripts/test.sh
```

### Post-Merge Validation

```bash
# 1. Full test suite (unit + integration + api)
cd build && make test

# 2. Performance baseline
./bin/unit-tests --benchmark

# 3. Cross-compilation check
cmake -DENABLE_CROSS_COMPILE=ON -B build-armhf ..
make -C build-armhf

# 4. Code coverage
bash scripts/coverage.sh
# Target: ≥80% per layer
```

### Pre-Release Validation

```bash
# Run ALL validation scenarios from quickstart.md
bash scripts/test.sh

# V1: Register sensor → view dashboard
# V2: Raise alarm → acknowledge
# V3: Manual output control
# V4: Review historical trends
# V5: Diagnostics view
# V6: Configuration change
# V7: Sensor failure & offline
# V8: Performance under load

# Performance targets
# - Dashboard load < 2 seconds
# - UI sync < 1 second
# - Alarm raise < 1 second
# - CPU < 50%, memory < 500 MB @ 100 sensors
```

---

## 📊 Task Implementation Workflow

### For Each Task (T001–T192):

```bash
# 1. Read task from docs/tasks.md
cat docs/tasks.md | grep "T###"

# Example output:
# - [ ] T045 Implement response envelope in src/api/response.hpp

# 2. Get implementation guidance
/speckit-implement T045

# 3. Implement the task
# Create files, write code, follow spec

# 4. Write tests (test-first!)
# tests/unit/test_response.cpp

# 5. Build & test locally
bash scripts/build.sh
cd build && make unit-tests && ./bin/unit-tests

# 6. Validate no constraints violated
# - No hardcoded values
# - HAL-only hardware access
# - Repository-only DB access
# - All errors logged
# - Proper state transitions

# 7. Commit (atomic, one task per commit)
git add src/api/response.hpp tests/unit/test_response.cpp
git commit -m "Implement response envelope with structured error format"

# 8. Update progress tracker
# Mark task as complete in IMPLEMENTATION_PROGRESS.md
```

---

## 🔄 Phase Workflow

### Phase 1: Setup (T001–T010) — ~1 week

```bash
# Focus: Project structure, build system, CI/CD

for task in T001 T002 T003 T004 T005 T006 T007 T008 T009 T010; do
  echo "Implementing $task..."
  /speckit-implement $task
  # implement
  bash scripts/build.sh
  git commit -m "Task $task"
done

# Checkpoint: Project builds, structure complete
bash scripts/build.sh  # Should succeed
```

### Phase 2: Foundational (T011–T034) — ~2 weeks

```bash
# Focus: Common types, Event Bus, models, repositories

# These tasks MUST be 100% complete before Phase 3
# They block all user story implementation

for task in T011 T012 T013 T014 T015 T016 T017 T018 T019 T020 ... T034; do
  /speckit-implement $task
  # implement
  bash scripts/build.sh
  cd build && make unit-tests && ./bin/unit-tests
  git commit -m "Task $task: $description"
done

# Checkpoint: Foundation complete, no layer violations
# - All 7 layers defined
# - Event Bus functional
# - Database schema applied
# - Repositories implemented
```

### Phase 3–10: User Stories (T035–T192) — ~5–8 weeks

```bash
# Focus: Implement user stories in priority order
# US1 (P1): Monitor sensors — 27 tasks
# US2 (P1): Alarms — 18 tasks
# US7 (P1): Reliability — 16 tasks
# ... continue with P2, P3

# MVP = Phases 1–2 + US1 + US2 + US7
# Full = All phases

# Example: Implement US1
for task in T035 T036 T037 ... T061; do
  /speckit-implement $task
  # implement
  bash scripts/build.sh
  cd build && make integration-tests && ./bin/integration-tests
  git commit -m "Task $task: US1 — $description"
done

# After each user story, run full validation
bash scripts/test.sh
# All tests should pass
```

### Phase 11: Polish (T171–T192) — ~1 week

```bash
# Focus: Performance, security, documentation

# Verify all performance targets
bash scripts/test.sh  # Load, stress, soak tests

# Security review
/speckit-analyze docs/spec.md

# Final validation
bash scripts/test.sh  # 100% pass rate
bash scripts/coverage.sh  # ≥80% coverage
```

---

## 📈 Progress Tracking

### Daily Standup

```bash
# Check progress
cat IMPLEMENTATION_PROGRESS.md | grep -c "^\s*- \[x\]"  # Completed
cat IMPLEMENTATION_PROGRESS.md | grep -c "^\s*- \[ \]"  # Remaining

# Check build health
bash scripts/build.sh 2>&1 | tail -20

# Check test health
cd build && make test 2>&1 | tail -30
```

### Weekly Review

```bash
# Check git commit history
git log --oneline | head -20

# Check coverage trend
bash scripts/coverage.sh
# Target: ≥80% per layer, trending up

# Check performance regression
cd build && ./bin/unit-tests --benchmark
# Compare to baseline (should not regress)
```

### Phase Completion

```bash
# When phase complete, update milestone
echo "## Phase 1 Complete ✅ (DATE)" >> IMPLEMENTATION_PROGRESS.md

# Run full validation
bash scripts/build.sh
cd build && make test
bash scripts/coverage.sh

# Tag release (optional)
git tag v0.1.0-phase1
```

---

## 🎓 Speckit Tips & Tricks

### Get Help on a Specific Task

```bash
/speckit-implement T045
# Shows: description, file path, dependencies, acceptance criteria
```

### Analyze Spec Completeness

```bash
/speckit-analyze docs/spec.md
# Shows: gaps, ambiguities, risks
```

### Create Checklists

```bash
/speckit-checklist docs/spec.md
# Updates: docs/checklists/requirements.md
# Track: which requirements verified
```

### Validate Constitution Compliance

```bash
# Check that code follows the 7 principles
# (layering, HAL, repos, event bus, config-driven, test-first, reliability)

grep -r "std::cin\|direct I/O\|hardcoded" src/
# Should return: nothing

git log --oneline | head -20
# Should show: atomic commits, one task per commit
```

---

## 🚨 When Something Breaks

### Build Fails

```bash
# 1. Check layer dependencies
cmake -DCMAKE_BUILD_TYPE=Debug -B build-debug ..
make -C build-debug 2>&1 | grep -i "error\|dependency"

# 2. Verify no forbidden imports
grep -r "#include.*business" src/repositories/
grep -r "#include.*database" src/services/

# 3. Run configure again
cd build && cmake ..

# 4. Consult constitution
cat .specify/memory/constitution.md | grep -A5 "Principle"
```

### Tests Fail

```bash
# 1. Run specific test
cd build && ./bin/unit-tests --gtest_filter=SensorManager*

# 2. Check test helpers
cat tests/test_helpers.hpp

# 3. Verify mock setup
grep -r "MOCK_METHOD" tests/mock/

# 4. Check test isolation (no shared state)
```

### Performance Regresses

```bash
# 1. Baseline measurement
cd build && ./bin/unit-tests --benchmark > baseline.txt

# 2. After changes
cd build && ./bin/unit-tests --benchmark > current.txt

# 3. Compare
diff baseline.txt current.txt

# 4. Profile (if supported)
# use perf, valgrind, or gprof
```

---

## ✅ Validation Checklist

Before shipping each phase:

```bash
# Build
[ ] bash scripts/build.sh succeeds
[ ] No compiler warnings (-Werror)
[ ] No layer dependency violations

# Test
[ ] bash scripts/test.sh passes (100%)
[ ] Unit tests ≥80% coverage
[ ] Integration tests all pass
[ ] API contract tests all pass

# Quality
[ ] bash scripts/coverage.sh shows ≥80% per layer
[ ] No hardcoded values (grep for TODO/FIXME)
[ ] All error paths logged
[ ] No silent failures

# Performance
[ ] Dashboard load < 2 seconds
[ ] UI sync < 1 second
[ ] CPU < 50%, memory < 500 MB @ 100 sensors
[ ] No critical events dropped

# Documentation
[ ] README.md up to date
[ ] CLAUDE.md updated with new workflow
[ ] Code has Doxygen comments
[ ] Research.md records decisions

# Constitution
[ ] No strict-layering violations
[ ] All hardware via HAL
[ ] Repository-only DB access
[ ] Event bus guarding critical events
[ ] No hardcoded configuration
[ ] Test-first (tests written before code)
[ ] Reliability principles followed
```

---

## 🎯 Next Steps

1. **Start Phase 1**: `bash scripts/build.sh` (verify build)
2. **Begin Task T011**: `/speckit-implement T011` (start foundational layer)
3. **Track Progress**: Update `IMPLEMENTATION_PROGRESS.md` after each task
4. **Test Daily**: Run `bash scripts/test.sh` after every commit
5. **Commit Atomically**: One task = one commit

---

## 📞 Reference

- **CLAUDE.md** — Development guide
- **docs/spec.md** — Feature specification
- **docs/plan.md** — Implementation plan
- **docs/tasks.md** — 192 atomic tasks
- **.specify/memory/constitution.md** — 7 principles
- **docs/quickstart.md** — Validation scenarios

---

**Ready? Start with**: `bash scripts/build.sh` ✅
