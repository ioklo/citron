#requires -Version 7.0
<#
.SYNOPSIS
Transfers unfinished work through a single custom Git ref.
.DESCRIPTION
push saves tracked, staged and untracked files with stash push -u, then sends
the snapshot to the configured remote at refs/wip/citron. The worktree becomes clean; the local
stash is retained even if transmission fails. Ignored files are excluded.
pull requires a clean worktree and linear history with the source HEAD. It
fast-forwards the current branch when behind, then uses stash apply --index
if unfinished work exists. A receiver ahead of the source keeps its HEAD.
All stash, remote and incoming backups are retained for manual cleanup.
With no worktree changes, push sends committed work only when -ExpectedHead
specifies a different receiving HEAD. Upgrade scripts on both devices before use.
Submodule changes must be handled separately. Do not edit files while running.
The remote ref is shared by all devices; it is not a private storage area.
Remote selection: -Remote, then git config handoff.remote. No implicit default.
Example per-device setup: git config --local handoff.remote github
.EXAMPLE
pwsh -NoProfile -File ./task/handoff.ps1 push
.EXAMPLE
pwsh -NoProfile -File ./task/handoff.ps1 pull
.EXAMPLE
pwsh -NoProfile -File ./task/handoff.ps1 status
.EXAMPLE
pwsh -NoProfile -File ./task/handoff.ps1 push -Remote origin -Ref refs/wip/other
#>
[CmdletBinding()]
param(
    [Parameter(Position = 0, Mandatory)]
    [ValidateSet('push', 'pull', 'status', 'check')]
    [string] $Action,
    [string] $Remote,
    [string] $Ref = 'refs/wip/citron',
    [string] $Repository = (Split-Path -Parent $PSScriptRoot),
    # Receiving HEAD is used to detect an empty transfer, not as an equality guard.
    [string] $ExpectedHead,
    [switch] $RequireChanges
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
# Check native exit codes explicitly, including when the caller enables this.
$PSNativeCommandUseErrorActionPreference = $false

function Invoke-Git {
    param(
        [switch] $Network,
        [Parameter(ValueFromRemainingArguments)][string[]] $GitArgs
    )
    $command = 'git ' + ($GitArgs -join ' ')
    $previousSshCommand = $env:GIT_SSH_COMMAND
    try {
        if ($IsWindows -and $Network) {
            # Win32-OpenSSH #2037: Git's intermediate shell can pass inherited
            # descriptor state to ssh.exe. Clear it in that shell, just before SSH.
            $sshCommand = $previousSshCommand
            if (-not $sshCommand) {
                $sshCommand = & git -C $Repository config --get core.sshCommand
                if ($LASTEXITCODE -notin @(0, 1)) { throw 'Could not read core.sshCommand.' }
            }
            if (-not $sshCommand) {
                if ($env:GIT_SSH) {
                    # GIT_SSH is an executable path, not a shell command.
                    $sshCommand = "'" + $env:GIT_SSH.Replace("'", "'\''") + "'"
                }
                else { $sshCommand = 'ssh' }
            }
            $env:GIT_SSH_COMMAND = "unset c28fc6f98a2c44abbbd89d6a3037d0d9_POSIX_FD_STATE; $sshCommand"
        }
        $result = & git -C $Repository @GitArgs
        $gitExit = $LASTEXITCODE
    }
    finally {
        if ($IsWindows -and $Network) { $env:GIT_SSH_COMMAND = $previousSshCommand }
    }
    if ($gitExit -ne 0) {
        throw "$command failed (exit $gitExit)."
    }
    $result
}

function Get-RemoteSnapshot {
    $lines = @(Invoke-Git -Network ls-remote --refs -- $Remote $Ref)
    if ($lines.Count -eq 0) { return '' }
    if ($lines.Count -ne 1) { throw 'Expected exactly one remote snapshot ref.' }
    ($lines[0] -split '\s+')[0]
}

function Test-Ancestor([string] $Ancestor, [string] $Descendant) {
    & git -C $Repository merge-base --is-ancestor $Ancestor $Descendant
    if ($LASTEXITCODE -notin @(0, 1)) { throw 'Could not compare commit histories.' }
    $LASTEXITCODE -eq 0
}

try {
    if (-not $Remote) {
        $Remote = & git -C $Repository config --get handoff.remote
        if ($LASTEXITCODE -notin @(0, 1)) { throw 'Could not read handoff.remote configuration.' }
        if (-not $Remote) {
            throw 'handoff.remote is not configured. Set it with: git config --local handoff.remote <remote-name> (or specify -Remote).'
        }
    }
    if ($Ref -notlike 'refs/wip/*') { throw '-Ref must be under refs/wip/.' }
    Invoke-Git check-ref-format $Ref | Out-Null
    # Accept a configured remote name, not an option or arbitrary URL.
    if ($Remote -notin @(Invoke-Git remote)) {
        throw "Unknown remote: $Remote. Set this device's remote with: git config --local handoff.remote <remote-name>"
    }
    $Repository = [string](Invoke-Git rev-parse --show-toplevel)
    $headOid = [string](Invoke-Git rev-parse --verify HEAD)
    $changes = @(Invoke-Git status --porcelain=v1 --untracked-files=all --ignore-submodules=none)

    if ($Action -eq 'status') {
        $remoteOid = Get-RemoteSnapshot
        Write-Host "HEAD: $headOid"
        Write-Host "${Remote}:${Ref}: $(if ($remoteOid) { $remoteOid } else { '(no snapshot)' })"
        $changes | ForEach-Object { Write-Host $_ }
        exit 0
    }

    # stash does not capture submodule worktrees or reliably restore gitlinks.
    $withoutSubmodules = @(Invoke-Git status --porcelain=v1 --untracked-files=all --ignore-submodules=all)
    if (($changes -join "`n") -cne ($withoutSubmodules -join "`n")) {
        throw 'Submodule changes detected. Commit or stash them separately first.'
    }
    foreach ($state in @('MERGE_HEAD', 'CHERRY_PICK_HEAD', 'REVERT_HEAD', 'rebase-merge', 'rebase-apply', 'sequencer')) {
        $statePath = [string](Invoke-Git rev-parse --git-path $state)
        if (-not [IO.Path]::IsPathRooted($statePath)) { $statePath = Join-Path $Repository $statePath }
        if (Test-Path -LiteralPath $statePath) { throw "Finish the active Git operation first ($state)." }
    }
    if (@(Invoke-Git ls-files --unmerged).Count -gt 0) { throw 'Resolve index conflicts first.' }

    if ($Action -eq 'check') {
        if ($changes.Count -gt 0) { throw 'Receiving requires a clean worktree (including untracked files).' }
        exit 0
    }

    if ($Action -eq 'push') {
        if ($changes.Count -eq 0) {
            if (-not $ExpectedHead -or $headOid -eq $ExpectedHead) {
                if ($RequireChanges) { throw 'Source has no commits or unfinished work to send.' }
                Write-Host 'No changes to send. The remote snapshot was not changed.'
                exit 0
            }
        }
        # Read before stashing so an unavailable remote leaves local work alone.
        $expected = Get-RemoteSnapshot
        $stash = ''
        if ($changes.Count -gt 0) {
            $previous = @(& git -C $Repository rev-parse --verify --quiet refs/stash)
            Invoke-Git stash push --include-untracked -m "handoff $([Environment]::MachineName) $([DateTimeOffset]::Now.ToString('o'))" | Out-Host
            $snapshot = [string](Invoke-Git rev-parse --verify refs/stash)
            if ($previous.Count -gt 0 -and $snapshot -eq $previous[0]) { throw 'No new stash was created.' }
            Write-Host "Local backup: $snapshot (retained in git stash list)."
            Write-Host "Restore locally with: git stash apply --index $snapshot"
            if (@(Invoke-Git status --porcelain=v1 --untracked-files=all --ignore-submodules=none).Count -gt 0) {
                throw 'Worktree is still dirty after stashing; snapshot was not sent. Local stash is retained.'
            }
            $stash = $snapshot
        }
        # One envelope keeps source history and optional stash reachable together.
        # The synthetic commit is never installed as the receiver's HEAD.
        $tree = [string](Invoke-Git rev-parse "${headOid}^{tree}")
        $parents = @('-p', $headOid)
        if ($stash) { $parents += @('-p', $stash) }
        $snapshot = [string](Invoke-Git -c user.name=Citron-Handoff -c user.email=handoff@example.invalid commit-tree $tree @parents -m 'citron-handoff-v1')
        $outgoing = "refs/handoff/outgoing/$([Guid]::NewGuid().ToString('N'))"
        Invoke-Git update-ref $outgoing $snapshot
        Write-Host "Outgoing backup: $outgoing"
        Write-Host "Retry transmission with: git push $Remote ${snapshot}:$Ref --force-with-lease=${Ref}:$expected"
        # An explicit lease prevents overwriting a snapshot changed during this run.
        Invoke-Git -Network -c push.followTags=false push "--force-with-lease=${Ref}:$expected" -- $Remote "${snapshot}:$Ref" | Out-Host
        Write-Host "Sent $snapshot to ${Remote}:${Ref}. Worktree is clean; local stash retained."
    }
    else {
        if ($changes.Count -gt 0) { throw 'Receiving requires a clean worktree (including untracked files).' }
        # A dedicated ref keeps the fetched object recoverable after later fetches.
        $incoming = "refs/handoff/incoming/$([Guid]::NewGuid().ToString('N'))"
        Invoke-Git -Network fetch --no-tags --no-recurse-submodules -- $Remote "${Ref}:$incoming" | Out-Host
        $snapshot = [string](Invoke-Git rev-parse --verify $incoming)
        Write-Host "Received snapshot: $snapshot (backup: $incoming)."
        $base = [string](Invoke-Git rev-parse --verify "${snapshot}^1")
        $stash = $snapshot
        $message = [string](Invoke-Git show -s --format=%B $snapshot)
        if ($message.Trim() -eq 'citron-handoff-v1') {
            $parents = ([string](Invoke-Git show -s --format=%P $snapshot)) -split ' '
            if ($parents.Count -notin @(1, 2)) { throw "Invalid handoff envelope. Backup retained at $incoming." }
            $stash = if ($parents.Count -eq 2) { $parents[1] } else { '' }
        }
        if ($headOid -ne $base) {
            if (Test-Ancestor $headOid $base) {
                & git -C $Repository symbolic-ref --quiet HEAD | Out-Null
                if ($LASTEXITCODE -ne 0) { throw "Check out a branch before fast-forwarding. Backup retained at $incoming." }
                Invoke-Git -c merge.autostash=false merge --ff-only --no-edit $base | Out-Host
            }
            elseif (-not (Test-Ancestor $base $headOid)) {
                throw "Histories have diverged. Merge or rebase manually, then retry pull. Backup retained at $incoming."
            }
        }
        if ($stash) {
            & git -C $Repository stash apply --index $stash
            if ($LASTEXITCODE -ne 0) {
                throw "Stash apply failed; inspect worktree and index before retrying. HEAD may already have fast-forwarded. Backup retained at $incoming (stash: $stash)."
            }
            Write-Host "Restored staged, unstaged and untracked work. Backup retained at $incoming."
        }
        else {
            Write-Host "Received committed work only. Backup retained at $incoming."
        }
    }
}
catch {
    Write-Error $_ -ErrorAction Continue
    exit 1
}
