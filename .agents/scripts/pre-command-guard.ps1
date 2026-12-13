$ErrorActionPreference = "SilentlyContinue"
$raw = [Console]::In.ReadToEnd()
if ([string]::IsNullOrWhiteSpace($raw)) {
    Write-Output '{"decision":"allow"}'
    exit 0
}

try {
    $payload = $raw | ConvertFrom-Json
    $cmd = $payload.toolCall.args.CommandLine
} catch {
    Write-Output '{"decision":"allow"}'
    exit 0
}

if (-not $cmd) {
    Write-Output '{"decision":"allow"}'
    exit 0
}

# Block destructive git pushes to main or recursive deletion of game assets / docs
$blockedPatterns = @(
    'git\s+push\s+.*--force.*\bmain\b',
    'git\s+push\s+-f\s+.*\bmain\b',
    'git\s+reset\s+--hard\s+HEAD~',
    'Remove-Item\s+.*game[\\/]assets.*-Recurse',
    'Remove-Item\s+.*The_Mysterious_Record_of_Henry_Dorian_copy\.docx'
)

foreach ($pattern in $blockedPatterns) {
    if ($cmd -match $pattern) {
        $resp = @{
            decision = "deny"
            reason   = "Blocked by .agents/hooks.json safety guardrail (matched: $pattern). Ask the user before performing destructive actions on main, assets, or the original story draft."
        } | ConvertTo-Json -Compress
        Write-Output $resp
        exit 0
    }
}

Write-Output '{"decision":"allow"}'
exit 0
