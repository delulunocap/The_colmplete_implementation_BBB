# Speckit Workflow Automation Guide

**Use Speckit's built-in workflow runner to automate the entire implementation cycle.**

---

## 🤖 Available Speckit Workflows

### Full SDD Cycle Workflow

**Location**: `.specify/workflows/speckit/workflow.yml`

**What it does**:
1. ✅ Specify — Generate/clarify requirements
2. ✅ Plan — Create implementation plan
3. ✅ Tasks — Break into atomic tasks
4. ✅ Implement — Guide implementation

**With review gates** at each step for quality control.

---

## 🚀 Run Speckit Workflow

### Option 1: Interactive Mode (Recommended)

```bash
cd /home/delvin/the_new_project

# Run the Full SDD Cycle workflow
speckit workflow run

# It will prompt you:
# 1. What workflow? → Select "Full SDD Cycle"
# 2. Spec file? → docs/spec.md
# 3. Integration? → auto (uses Claude)
```

### Option 2: Direct Command

```bash
speckit workflow run \
  --workflow "Full SDD Cycle" \
  --spec docs/spec.md \
  --integration auto
```

### Option 3: With Review Gates

```bash
speckit workflow run \
  --workflow "Full SDD Cycle" \
  --spec docs/spec.md \
  --integration claude \
  --no-auto-approve

# Gates will pause and ask for approval:
# "Review the generated spec before planning"
# "Review the plan before generating tasks"
```

---

## 📋 What the Workflow Does

### Step 1: Specify
```bash
# Runs: speckit specify
# Input: Your feature description
# Output: docs/spec.md (clarified and complete)
# Action: Identify ambiguities, resolve gaps
```

### Step 2: Review Gate
```bash
# Workflow pauses
# You review the spec
# Approve ✅ → continue
# Reject ❌ → abort and fix spec manually
```

### Step 3: Plan
```bash
# Runs: speckit plan
# Input: docs/spec.md
# Output: docs/plan.md (implementation strategy)
# Action: Break spec into phases, identify dependencies
```

### Step 4: Review Gate
```bash
# Workflow pauses
# You review the plan
# Approve ✅ → continue
# Reject ❌ → abort and refine plan
```

### Step 5: Tasks
```bash
# Runs: speckit tasks
# Input: docs/spec.md + docs/plan.md
# Output: docs/tasks.md (192 atomic tasks)
# Action: Create independent, testable tasks
```

### Step 6: Implement
```bash
# Runs: speckit implement
# Input: docs/tasks.md
# Output: Guidance for each task (file paths, acceptance criteria)
# Action: Provide implementation hints
```

---

## 🔄 Workflow with Your Project

Since you **already have** a complete spec, plan, and tasks:

### Option A: Regenerate Everything (Clean Slate)

```bash
# Delete existing spec/plan/tasks
rm docs/spec.md docs/plan.md docs/tasks.md

# Run workflow
speckit workflow run --workflow "Full SDD Cycle" --spec "BeagleBone Monitoring System"

# Wait for each gate approval
```

### Option B: Validate Existing Plan (Recommended Now)

```bash
# Run workflow but skip to review gates
# This validates your existing spec/plan/tasks

speckit workflow run \
  --workflow "Full SDD Cycle" \
  --spec docs/spec.md \
  --no-regenerate  # Skip regeneration, just validate
```

### Option C: Continue Implementation (Most Practical)

Since your spec/plan/tasks are **already complete**, you don't need the workflow runner. Instead, use:

```bash
# For each task, get implementation guidance
speckit implement T001
speckit implement T002
# ... continue for each task

# Or automate:
for task in {1..192}; do
  printf -v taskid "T%03d" $task
  echo "=== $taskid ==="
  speckit implement $taskid
  # implement
  # test
  # commit
done
```

---

## 📊 Automation Script (Recommended)

Create an automated task runner:

```bash
#!/bin/bash
# run-tasks.sh - Automate task implementation

set -e

PROJECT_DIR="/home/delvin/the_new_project"
cd "$PROJECT_DIR"

# Configuration
START_TASK=${1:-1}
END_TASK=${2:-192}
LOG_FILE="IMPLEMENTATION_LOG.txt"

echo "Starting task automation from T$(printf "%03d" $START_TASK) to T$(printf "%03d" $END_TASK)"
echo "Log: $LOG_FILE"

for i in $(seq $START_TASK $END_TASK); do
  TASK_ID=$(printf "T%03d" $i)
  
  echo ""
  echo "========================================"
  echo "Processing $TASK_ID..."
  echo "========================================"
  
  # 1. Get implementation guidance
  echo "1. Getting implementation guidance..."
  speckit implement $TASK_ID | tee -a $LOG_FILE
  
  # 2. Build
  echo "2. Building..."
  if bash scripts/build.sh >> $LOG_FILE 2>&1; then
    echo "✓ Build successful"
  else
    echo "✗ Build failed for $TASK_ID"
    exit 1
  fi
  
  # 3. Test
  echo "3. Testing..."
  cd build
  if make test >> ../$LOG_FILE 2>&1; then
    echo "✓ Tests passed"
  else
    echo "✗ Tests failed for $TASK_ID"
    exit 1
  fi
  cd ..
  
  # 4. Update progress
  echo "✓ $TASK_ID complete"
  echo "- [x] $TASK_ID - $(date)" >> IMPLEMENTATION_PROGRESS.md
  
  # 5. Commit
  echo "5. Committing..."
  git add .
  git commit -m "Task $TASK_ID implementation" || true
  
done

echo ""
echo "✅ All tasks completed!"
```

**Usage:**

```bash
# Run tasks 1-10
bash run-tasks.sh 1 10

# Run tasks 11-50
bash run-tasks.sh 11 50

# Run all tasks (this takes time!)
bash run-tasks.sh 1 192
```

---

## 🎯 Recommended Workflow for Your Project

Since you **already have everything set up**, here's the optimal path:

### For Phase 1 Setup (T001–T010) ✅ DONE

Tasks are complete. Skip to Phase 2.

### For Phase 2 Foundational (T011–T034)

```bash
# Automate with guidance
for task in {11..34}; do
  printf -v id "T%03d" $task
  
  # Get guidance
  speckit implement $id
  
  # Implement following the guidance
  # (add code, create files)
  
  # Build & test
  bash scripts/build.sh
  cd build && make test
  
  # Commit
  git commit -m "Task $id: Implement foundation layer"
done

# After Phase 2: Validate foundation complete
bash scripts/test.sh  # Must pass 100%
bash scripts/coverage.sh  # Must be ≥80%
```

### For Phase 3+ User Stories (T035–T192)

Same process, but can parallelize across team:

```bash
# Team member 1: US1 (T035–T061)
for task in {35..61}; do
  speckit implement T$(printf "%03d" $task)
  # implement
done

# Team member 2: US2 (T062–T079)
for task in {62..79}; do
  speckit implement T$(printf "%03d" $task)
  # implement
done

# Team member 3: US7 (T080–T095)
for task in {80..95}; do
  speckit implement T$(printf "%03d" $task)
  # implement
done

# Then merge & validate together
bash scripts/test.sh  # Full validation
```

---

## 🔧 Speckit Commands Cheat Sheet

```bash
# 1. Clarify requirements
speckit clarify docs/spec.md

# 2. Generate plan
speckit plan docs/spec.md

# 3. Create tasks
speckit tasks docs/plan.md

# 4. Get implementation guidance for a task
speckit implement T001

# 5. Run full SDD workflow
speckit workflow run

# 6. Create checklists
speckit checklist docs/spec.md

# 7. Analyze completeness
speckit analyze docs/spec.md

# 8. Establish constitution
speckit constitution
```

---

## ✅ Validation Gates (Built-In)

The workflow has **review gates** that pause and ask:

1. **After Spec**: "Review the generated spec before planning"
   - Approve ✅ → Continue to plan
   - Reject ❌ → Abort, fix spec, retry

2. **After Plan**: "Review the plan before generating tasks"
   - Approve ✅ → Continue to tasks
   - Reject ❌ → Abort, refine plan, retry

---

## 📊 Expected Output After Workflow

```bash
# After running full workflow:
docs/spec.md        # Complete, clarified specification
docs/plan.md        # Implementation plan with phases
docs/tasks.md       # 192 atomic, independent tasks
docs/research.md    # Design decisions & rationale
```

**All existing files validated and updated!**

---

## 🚀 For Your Current State

**You're at the IMPLEMENTATION stage.**

You have:
- ✅ Spec (clarified)
- ✅ Plan (complete)
- ✅ Tasks (192 items)
- ✅ Project structure (all directories/files)
- ✅ Build system (CMake, CI/CD)
- ✅ Constitution (7 principles)

**Next step**: Use `speckit implement T###` for each task as you work through them.

---

## 🎯 Recommended Approach Now

```bash
# 1. For each task from docs/tasks.md:
speckit implement T011  # Get guidance

# 2. Follow the guidance, implement the code
# (create files, write code, follow spec)

# 3. Test locally
bash scripts/build.sh
cd build && make test

# 4. Validate no constraints violated
# (no hardcoded values, proper layering, all errors logged)

# 5. Commit
git commit -m "Task T011: Implement foundation"

# 6. Repeat for next task
```

**This is the optimal workflow for your project! 🚀**

---

## Alternative: Fully Automated (For Testing)

```bash
#!/bin/bash
# Full automation (for testing/CI)

cd /home/delvin/the_new_project

# Phase 1: Setup (already done, skip)
# Phase 2: Foundational (do now)

bash scripts/build.sh           # Build
cd build && make test          # Test
bash scripts/coverage.sh       # Coverage report

# If Phase 2 passes:
# - Proceed to Phase 3+ (user stories)
# - Each can be assigned to team members

echo "✅ Ready for Phase 3 implementation!"
```

---

## 📞 Reference

- **Workflow file**: `.specify/workflows/speckit/workflow.yml`
- **Implementation guide**: `SPECKIT_WORKFLOW.md`
- **Tasks**: `docs/tasks.md` (192 items)
- **Constitution**: `.specify/memory/constitution.md` (7 principles)

---

**You're ready to build! Use `speckit implement T###` for each task.** 🚀
