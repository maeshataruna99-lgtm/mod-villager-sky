#!/usr/bin/env python3
"""Read-only starter check; Python 3.11+. Does not run Codex or require auth."""
from pathlib import Path
import csv
import json
import re
import tomllib

ROOT = Path(__file__).resolve().parent.parent
BASELINE_DOCS = (
    "README.md", "01_GDD.md", "02_Requirements.md", "03_Architecture.md",
    "04_Asset_Catalog.md", "05_Production.md", "06_Feasibility.md", "07_Testing.md",
    "08_Roadmap.md", "tasks/plan.md", "tasks/todo.md", "tasks/backlog.csv",
    "reference/Sources.md"
)
PHASES = [f"P{i}" for i in range(9)]
STATUSES = {"NOT_STARTED", "IN_PROGRESS", "BLOCKED", "AWAITING_USER", "VERIFIED", "FAILED"}
P0_ORDER = ["VF001","VF002","VF003","VF004","VF005","VF006","VF007","VF008","VF009",
            "VF010","VF011","VF012","VF101","VF102","VF103","VF104","VF013"]

def validate():
    for path in BASELINE_DOCS:
        assert (ROOT / path).is_file(), path
    with (ROOT / "tasks/backlog.csv").open(encoding="utf-8-sig", newline="") as f:
        rows = list(csv.DictReader(f))
    assert len(rows) == 109
    previous = set()
    for row in rows:
        tid = row["id"]
        assert tid not in previous, tid
        deps = set() if row["dependencies"] == "—" else set(row["dependencies"].split(","))
        assert deps <= previous, (tid, deps - previous)
        previous.add(tid)
        assert all(row[k] for k in ("phase", "title", "acceptance", "verification"))
    assert [r["id"] for r in rows if r["phase"] == "P0"] == P0_ORDER
    config = tomllib.loads((ROOT / ".codex/config.toml").read_text())
    routes = json.loads((ROOT / ".codex/routing/model-routing.json").read_text())
    state = json.loads((ROOT / "tasks/project_state.json").read_text())
    assert routes["schema_version"] == state["schema_version"] == 1
    assert list(routes["phases"]) == PHASES
    assert list(routes["task_routes"]) == P0_ORDER
    assert config["model"] == routes["phases"]["P0"]["model"]
    assert config["model_reasoning_effort"] == routes["phases"]["P0"]["reasoning_effort"]
    assert config["agents"]["enabled"] is True
    assert config["agents"]["max_concurrent_threads_per_session"] == routes["limits"]["max_concurrent_subagents"]
    assert set(config) == {"model", "model_reasoning_effort", "agents"}  # no sandbox/auth changes
    for role_name, role_route in routes["roles"].items():
        assert re.fullmatch(r"vf_[a-z_]+", role_name)
        assert role_route["config"] == f".codex/agents/{role_name}.toml"
        role = tomllib.loads((ROOT / role_route["config"]).read_text())
        assert role["name"] == role_name
        assert role["model"] == role_route["model"]
        assert role["model_reasoning_effort"] == role_route["reasoning_effort"]
        assert role["description"] and role["developer_instructions"]
    for tid, entry in routes["task_routes"].items():
        assert entry["lead"] in routes["roles"], tid
        assert set(entry["support"]) <= routes["roles"].keys(), tid
    assert state["current_phase"] in PHASES and state["authorized_phase"] in PHASES
    assert set(state["task_states"]) == previous
    assert set(state["phase_reviews"]) == set(PHASES)
    assert all(e["status"] in STATUSES for e in state["task_states"].values())
    assert all(e["gate_outcome"] in {"NOT_RUN","PASS","FAIL"} for e in state["task_states"].values())
    assert all(isinstance(e["evidence"], list) for e in state["task_states"].values())
    # Check primary route for current authorized phase, same logic as launcher.
    phase = state["current_phase"]
    assert phase == state["authorized_phase"], "phase not authorized"
    for p in PHASES[:PHASES.index(phase)]:
        review = state["phase_reviews"][p]
        assert review["status"] == "OWNER_APPROVED" and review["owner_decision_ref"]
        assert all(state["task_states"][r["id"]]["status"] == "VERIFIED" for r in rows if r["phase"] == p)
    route = routes["phases"][phase]
    print(f"Starter structure valid: {len(rows)} tasks, {len(P0_ORDER)} P0 tasks, {len(routes['roles'])} roles, {len(PHASES)} phases.")
    print(f"Authorized route (request, not actual execution): {phase} {route['model']} {route['reasoning_effort']}")
    print("This check did not launch Codex, inspect Skyrim, or verify Windows/engine functionality.")

if __name__ == "__main__":
    validate()
