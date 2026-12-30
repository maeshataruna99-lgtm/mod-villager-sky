# Launch a fresh Codex CLI session using the authorized project's current phase.
# Review before running. Does not change global config, trust, approval, login, saves, or state.
[CmdletBinding()]
param(
    [switch]$ShowRoute,
    [switch]$Phase0Only,
    [string]$ModelOverride,
    [ValidateSet('low','medium','high','xhigh','max')]
    [string]$EffortOverride
)
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$state = Get-Content -Raw -LiteralPath (Join-Path $root 'tasks/project_state.json') | ConvertFrom-Json
$policy = Get-Content -Raw -LiteralPath (Join-Path $root '.codex/routing/model-routing.json') | ConvertFrom-Json
if ($state.schema_version -ne 1 -or $policy.schema_version -ne 1) {
    throw 'Invalid project state or routing schema. Review the files; do not reset progress.'
}
$phase = [string]$state.current_phase
if ($phase -notmatch '^P[0-8]$' -or $phase -cne [string]$state.authorized_phase) {
    throw 'Current phase is not the authorized phase. Owner gate approval required.'
}
if ($Phase0Only -and $phase -ne 'P0') {
    throw 'This is a Phase 0-only start. Use normal Start-Codex.ps1 for an approved later phase.'
}
$index = [int]$phase.Substring(1)
# Fail closed for earlier phase owner reviews; a human must have recorded approval.
$backlog = Import-Csv -LiteralPath (Join-Path $root 'tasks/backlog.csv')
for ($i=0; $i -lt $index; $i++) {
    $previous = "P$i"
    $review = $state.phase_reviews.PSObject.Properties[$previous]
    if ($null -eq $review -or $review.Value.status -ne 'OWNER_APPROVED' -or
        [string]::IsNullOrWhiteSpace([string]$review.Value.owner_decision_ref)) {
        throw "Missing explicit owner review for $previous. Stop and review DECISIONS.md."
    }
    foreach ($row in ($backlog | Where-Object { $_.phase -eq $previous })) {
        $taskId = [string]$row.id
        $task = $state.task_states.PSObject.Properties[$taskId]
        if ($null -eq $task -or $task.Value.status -ne 'VERIFIED') {
            throw "Prior task $($row.id) lacks VERIFIED evidence. Do not advance phases."
        }
    }
}
$route = $policy.phases.PSObject.Properties[$phase]
if ($null -eq $route) { throw "No model route for $phase." }
$model = [string]$route.Value.model
$effort = [string]$route.Value.reasoning_effort
if (-not [string]::IsNullOrWhiteSpace($ModelOverride)) { $model = $ModelOverride }
if (-not [string]::IsNullOrWhiteSpace($EffortOverride)) { $effort = $EffortOverride }
if ($model -notmatch '^[a-zA-Z0-9][a-zA-Z0-9._-]{0,127}$' -or
    @('low','medium','high','xhigh','max') -notcontains $effort) {
    throw 'Invalid requested model or effort.'
}
Write-Host "Authorized phase: $phase -- $($route.Value.name)"
Write-Host "Requested new-session model: $model / $effort"
Write-Host 'Actual model availability is checked by Codex. No route changes to an already-running session.'
if ($ShowRoute) { return }
if (-not (Get-Command codex -ErrorAction SilentlyContinue)) {
    throw 'Codex CLI is not installed or on PATH. Use the Desktop/IDE project instructions or install the official CLI yourself.'
}
$promptFile = if ($phase -eq 'P0') { '.codex/prompts/PHASE0.md' } else { '.codex/prompts/RESUME.md' }
$prompt = (Get-Content -Raw -LiteralPath (Join-Path $root $promptFile))
$prompt += "`nAuthorized phase for this invocation: $phase. Requested primary model: $model / $effort. Stop if actual state or model support differs; report observed model."
Push-Location -LiteralPath $root
try {
    # User and managed approval/sandbox settings remain intact.
    $cliArgs = @('-m', $model, '-c', "model_reasoning_effort=$effort", '-C', $root, $prompt)
    & codex @cliArgs
    if ($LASTEXITCODE -ne 0) {
        Write-Warning "Codex exited with code $LASTEXITCODE. Review error; no automatic model retry or privilege change."
        exit $LASTEXITCODE
    }
}
finally { Pop-Location }
