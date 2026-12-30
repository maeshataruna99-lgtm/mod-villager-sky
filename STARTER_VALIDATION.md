# Starter package validation (build-time)

## Verified locally
- All 13 original planning v1.1 documents were retained byte-for-byte.
- Backlog: 109 unique task IDs, valid ordered dependency references, 17 P0 tasks including VF101–VF104. All statuses initialized to NOT_STARTED, gate outcomes NOT_RUN.
- Parsed .codex/config.toml and five agent TOML files, routing and state JSON. Role keys/name/model/reasoning settings, route IDs, P0 counts, authorization and dependencies matched. No auth, global config, sandbox or network privileges in project config.
- Codex CLI help checked in the packaging environment (codex-cli 0.172.0-alpha.2): -m/--model, -c/--config, -C/--cd documented. Official local custom-agent and project config documentation consulted.
- Python static validator available at tools/validate_starter.py (optional Python 3.11+).
- ZIP integrity and contents checked, no game assets or mod binaries included.

## Not verified / limitations
- A local Codex debug prompt-input diagnostic was attempted with a temporary isolated config. It could not load AGENTS.md in the packaging Linux sandbox due to a bwrap network namespace permission error. Strict config was not supported on debug. This was not a model run; no sandbox settings were weakened to force it.
- Windows PowerShell/cmd launchers were inspected, but not executed on Windows; PowerShell is unavailable in this environment. Actual Codex model entitlement, project trust, custom-agent dispatch, client/version support and managed policy must be validated on the owner's device. Model preferences and status are not execution receipts.
- No SKSE/Skyrim/CK installation, assets, game session, native DLL build or feasibility gate was tested. No task in backlog marked complete. Start VF001 in the real local environment.

## Reproduce optional static validation
From extracted root, run: python tools/validate_starter.py
Then use START_HERE.md to start local Codex. Confirm project instructions loaded and role choices are available. Do not bypass policy to reproduce the diagnostic.
