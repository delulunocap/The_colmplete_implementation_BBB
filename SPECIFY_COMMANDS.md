# Specify Commands Reference

**Quick reference for all Specify (Speckit) commands.**

---

## 🚀 Workflow Commands

### List Available Workflows

```bash
specify workflow list
```

**Output:**
```
Installed Workflows:
  Full SDD Cycle (speckit) v1.0.2
    Runs specify → plan → tasks → implement with review gates
```

### Run Full SDD Cycle Workflow

```bash
# Interactive (will prompt for inputs)
specify workflow run speckit

# With explicit inputs
specify workflow run speckit \
  -i spec="docs/spec.md" \
  -i integration="auto"

# Output as JSON
specify workflow run speckit \
  -i spec="docs/spec.md" \
  --json
```

**What it does:**
1. ✅ Specify — Clarify requirements from docs/spec.md
2. ✅ Review gate — Approve spec before continuing
3. ✅ Plan — Generate implementation plan
4. ✅ Review gate — Approve plan before continuing
5. ✅ Tasks — Break into atomic tasks
6. ✅ Implement — Provide implementation guidance

---

## 📋 Individual Speckit Commands

### Clarify Specification

```bash
# Identify ambiguities and gaps in spec
specify clarify docs/spec.md
```

### Generate Implementation Plan

```bash
# Create phased implementation strategy
specify plan docs/spec.md
```

### Break Into Tasks

```bash
# Generate atomic, testable tasks
specify tasks docs/plan.md
```

### Get Implementation Guidance

```bash
# Get guidance for a specific task
specify implement T001
specify implement T011
# ... for each task ID from docs/tasks.md
```

### Create Requirements Checklist

```bash
# Generate verification checklist
specify checklist docs/spec.md
```

### Analyze Specification

```bash
# Review for completeness and consistency
specify analyze docs/spec.md
```

### Establish Constitution

```bash
# Create project governance rules
specify constitution
```

---

## 🔧 Available Options

### For `specify workflow run`

```bash
specify workflow run <WORKFLOW_ID> [OPTIONS]

Options:
  -i, --input <key=value>    Set input value (can use multiple times)
  --json                      Output as JSON
  --help                      Show help
```

### Examples

```bash
# Run with defaults
specify workflow run speckit

# Override spec location
specify workflow run speckit -i spec="docs/my-spec.md"

# Set integration
specify workflow run speckit -i integration="claude"

# Multiple inputs
specify workflow run speckit \
  -i spec="docs/spec.md" \
  -i integration="auto" \
  -i speckit_review_spec_verdict="approve"
```

---

## 📊 Workflow Parameters

### Input Parameters for Full SDD Cycle

| Parameter | Type | Default | Description |
|-----------|------|---------|-------------|
| `spec` | string | (required) | Spec file path or description |
| `integration` | string | auto | AI integration: claude, copilot, gemini |
| `speckit_review_spec_verdict` | string | (empty) | Verdict: approve, reject |
| `speckit_review_plan_verdict` | string | (empty) | Verdict: approve, reject |

---

## ✅ Your Workflow Right Now

Since you **already have** spec, plan, and tasks complete:

### Option 1: Validate Existing Artifacts

```bash
# Run workflow to validate your current spec
specify workflow run speckit \
  -i spec="docs/spec.md" \
  -i speckit_review_spec_verdict="approve" \
  -i speckit_review_plan_verdict="approve"

# This will:
# ✓ Verify spec completeness
# ✓ Validate plan against spec
# ✓ Ensure tasks are atomic and independent
```

### Option 2: Get Task Implementation Guidance

```bash
# For each task, get implementation hints
specify implement T011
specify implement T012
# ... continue for all tasks

# Or loop through (Phase 2: T011-T034)
for i in {11..34}; do
  printf -v id "T%03d" $i
  echo "=== $id ==="
  specify implement $id
done
```

### Option 3: Run Automated Pipeline

```bash
#!/bin/bash
# Automated implementation pipeline

cd /home/delvin/the_new_project

# Phase 2: Foundational (T011-T034)
for i in {11..34}; do
  printf -v id "T%03d" $i
  
  echo "Processing $id..."
  specify implement $id
  
  # Implement following guidance
  # (create files, write code)
  
  # Build & test
  bash scripts/build.sh
  cd build && make test
  cd ..
  
  # Commit
  git add .
  git commit -m "Task $id: Implement foundation"
done

echo "✅ Phase 2 complete!"
```

---

## 🎯 Recommended Workflow for Your Project

```bash
# 1. Validate your current setup
specify workflow run speckit \
  -i spec="docs/spec.md" \
  -i speckit_review_spec_verdict="approve" \
  -i speckit_review_plan_verdict="approve"

# 2. For each task from docs/tasks.md:
for task in {11..192}; do
  printf -v id "T%03d" $task
  
  # Get guidance
  specify implement $id
  
  # Implement
  # (follow guidance, create files, write code)
  
  # Verify
  bash scripts/build.sh
  cd build && make test
  
  # Commit
  git commit -m "Task $id: implementation"
done

# 3. Final validation
bash scripts/test.sh           # All tests pass
bash scripts/coverage.sh       # ≥80% coverage
```

---

## 📌 Quick Command Summary

```bash
# List workflows
specify workflow list

# Run workflow
specify workflow run speckit

# Individual commands
specify clarify docs/spec.md
specify plan docs/spec.md
specify tasks docs/plan.md
specify implement T001
specify checklist docs/spec.md
specify analyze docs/spec.md
specify constitution

# Get help
specify --help
specify workflow --help
specify workflow run --help
```

---

## ✨ You're All Set!

Your project has:
- ✅ Specification (docs/spec.md)
- ✅ Implementation Plan (docs/plan.md)
- ✅ Task Breakdown (docs/tasks.md - 192 tasks)
- ✅ Project Constitution (.specify/memory/constitution.md)
- ✅ Build System (CMake, scripts)
- ✅ CI/CD Pipeline (.github/workflows)

**Use `specify implement T###` to guide each task implementation!** 🚀
