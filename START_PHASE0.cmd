@echo off
setlocal
pushd "%~dp0"
where codex >nul 2>&1
if errorlevel 1 (
  echo Codex CLI not found on PATH. Use START_HERE.md.
  popd
  pause
  exit /b 1
)
echo Starting fresh Phase 0 with requested GPT-6.3 Astra / Extra High.
echo Review project trust, permissions and model availability in Codex.
call codex -m gpt-6.3-astra -c "model_reasoning_effort=xhigh" "Read AGENTS.md and .codex/prompts/PHASE0.md. Read the entire planning v1.1 package and state. Start or resume VF001 and dependency-ready Phase 0 tasks only. Stop if current and authorized phase are not P0. Use model-specific subagents as supported. Verify and record work; do not proceed to Phase 1 without explicit owner approval."
set "rc=%errorlevel%"
popd
if not "%rc%"=="0" (
  echo Codex exited with code %rc%. See START_HERE.md. No automatic retry.
  pause
)
exit /b %rc%
