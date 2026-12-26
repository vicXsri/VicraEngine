$ErrorActionPreference = 'Stop'
try {
    $buildDir = (Get-Location).Path
    if ((Split-Path -Leaf $buildDir) -ne 'Debug') { Write-Output 'OK'; exit 0 }
    $statePath = Join-Path $buildDir '.analysis-makefile-state.json'
    $previous = @{}
    if (Test-Path -LiteralPath $statePath) {
        $state = Get-Content -LiteralPath $statePath -Raw | ConvertFrom-Json
        foreach ($entry in $state.entries) { $previous[$entry.path] = $entry }
    }
    $files = @(Get-ChildItem -LiteralPath $buildDir -Filter subdir.mk -Recurse -File)
    foreach ($name in @('makefile', 'objects.list', 'objects.mk', 'sources.mk')) {
        $path = Join-Path $buildDir $name
        if (Test-Path -LiteralPath $path) { $files += Get-Item -LiteralPath $path }
    }
    $entries = @()
    $sha = [Security.Cryptography.SHA256]::Create()
    $utf8 = New-Object Text.UTF8Encoding($false)
    foreach ($file in ($files | Sort-Object FullName)) {
        $relative = $file.FullName.Substring($buildDir.Length).TrimStart('\', '/')
        $oldEntry = $previous[$relative]
        $currentTime = $file.LastWriteTimeUtc
        $currentStamp = $currentTime.ToString('o')
        if ($null -ne $oldEntry -and $oldEntry.timestamp -eq $currentStamp -and $oldEntry.length -eq $file.Length) {
            $entries += $oldEntry
            continue
        }
        $before = [IO.File]::ReadAllText($file.FullName)
        $after = $before
        if ($file.Name -eq 'subdir.mk') {
            $after = [regex]::Replace($before, '(?m)^((?:\\ |[^\s])*%\.o)(?: (?:\\ |[^\s])*%\.(?:su|cyclo))+:', '$1:')
            $after = $after.Replace(' -fstack-usage', '').Replace(' -fcyclomatic-complexity', '')
        }
        $canonical = $after.Replace("`r`n", "`n")
        $hash = [BitConverter]::ToString($sha.ComputeHash($utf8.GetBytes($canonical))).Replace('-', '')
        if ($after -ne $before) { [IO.File]::WriteAllText($file.FullName, $after, $utf8) }
        if ($null -ne $oldEntry -and $oldEntry.hash -eq $hash) {
            $stableTime = [DateTime]::Parse($oldEntry.timestamp, [Globalization.CultureInfo]::InvariantCulture, [Globalization.DateTimeStyles]::RoundtripKind).ToUniversalTime()
            if ([IO.File]::GetLastWriteTimeUtc($file.FullName) -ne $stableTime) {
                [IO.File]::SetLastWriteTimeUtc($file.FullName, $stableTime)
            }
        }
        $entries += [pscustomobject]@{
            path = $relative
            hash = $hash
            timestamp = [IO.File]::GetLastWriteTimeUtc($file.FullName).ToString('o')
            length = (Get-Item -LiteralPath $file.FullName).Length
        }
    }
    $sha.Dispose()
    $json = [pscustomobject]@{version=2; entries=$entries} | ConvertTo-Json -Depth 4 -Compress
    if (!(Test-Path -LiteralPath $statePath) -or [IO.File]::ReadAllText($statePath) -ne $json) {
        [IO.File]::WriteAllText($statePath, $json, $utf8)
    }
    Write-Output 'OK'
} catch {
    [Console]::Error.WriteLine($_.Exception.Message)
    exit 1
}
