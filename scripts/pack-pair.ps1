# Shared pack step for every driver.
#
# One place that unpacks the client's root pair, rewrites it and repacks it:
#   - every IPv4 literal in root/serverinfo.py becomes the test server's address
#   - REGION_DICT[<region>][<key>]["name"] becomes $ServerName (the label
#     intrologin.py puts on the server-select entry and uiminimap.py reads back
#     with net.GetServerInfo(); the pack is the only place it lives)
#   - SERVER01_CHANNEL_DICT gets the channel 99 entry (game port 12901) the
#     client's CH1-CH4 list is missing, so a dungeon map switch has somewhere to go
#
# This exists because the name rewrite once lived in two of the five pack steps and
# the other three quietly rebuilt the pair back to the vendor name, so a run's
# minimap said "Omega" again. Keep the rewrites here and nowhere else.
#
# Returns "ok", "failed", or "nopml" (no PackMakerLite.exe in the archive).
function Invoke-PackPair {
  param(
    [Parameter(Mandatory=$true)][string]$ClientRoot,
    [Parameter(Mandatory=$true)][string]$ServerIp,
    [string]$ServerName = "",
    [string]$Mode = "login"
  )
  $clientRoot = $ClientRoot
  $rebuilt = $false
  Step "pack probe"
  $pml = Get-ChildItem -Recurse -File $clientRoot -Filter 'PackMakerLite.exe' -ErrorAction SilentlyContinue | Select-Object -First 1
  if (-not $pml) { L "PackMakerLite.exe not found in the archive"; Shot "pack-nopml"; return "nopml" }
  L ("pml=" + $pml.FullName + " size=" + $pml.Length)
  $epk = Get-ChildItem -Recurse -File $clientRoot -Filter 'root.epk' -ErrorAction SilentlyContinue | Select-Object -First 1
  if ($epk) { L ("root.epk=" + $epk.FullName + " size=" + $epk.Length + " dir=" + $epk.DirectoryName) }
  $outF = Join-Path $env:RUNNER_TEMP 'pml_out.txt'
  $errF = Join-Path $env:RUNNER_TEMP 'pml_err.txt'
  $probeArgs = @()
  if ($Mode -eq 'pack') { $probeArgs = @('', '/?', '-h') }
  foreach ($argline in $probeArgs) {
    Remove-Item $outF, $errF -ErrorAction SilentlyContinue
    $tag = "args[" + $argline + "]"
    try {
      $p = Start-Process -FilePath $pml.FullName -ArgumentList $argline -WorkingDirectory $pml.DirectoryName -PassThru -WindowStyle Hidden -RedirectStandardOutput $outF -RedirectStandardError $errF
      Start-Sleep -Seconds 8
      if ($p.HasExited) { L ("pml " + $tag + " exited code=" + $p.ExitCode) }
      else { $p.Refresh(); L ("pml " + $tag + " still running title='" + $p.MainWindowTitle + "'"); Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue }
    } catch { L ("pml " + $tag + " launch failed: " + $_.Exception.Message) }
    if (Test-Path $outF) { Get-Content $outF -ErrorAction SilentlyContinue | Select-Object -First 40 | ForEach-Object { L ("  pml-out: " + $_) } }
    if (Test-Path $errF) { Get-Content $errF -ErrorAction SilentlyContinue | Select-Object -First 20 | ForEach-Object { L ("  pml-err: " + $_) } }
  }
  Shot "pack-after-probe"

  Step "pack: rebuild root"
  $rebuilt = $false
  $work = "C:\packwork"
  if (Test-Path $work) { Remove-Item -Recurse -Force $work }
  New-Item -ItemType Directory -Force -Path $work | Out-Null
  Copy-Item $pml.FullName $work -Force
  $pmlJson = Get-ChildItem -File $pml.DirectoryName -Filter 'PackMakerLite.json' -ErrorAction SilentlyContinue | Select-Object -First 1
  if ($pmlJson) { Copy-Item $pmlJson.FullName $work -Force; L ("pml json=" + $pmlJson.FullName) } else { L "no PackMakerLite.json beside PackMakerLite.exe" }
  $pmlExe = Join-Path $work 'PackMakerLite.exe'
  if ($epk) {
    Copy-Item (Join-Path $epk.DirectoryName 'root.eix') $work -Force
    Copy-Item $epk.FullName $work -Force
  }
  L ("work dir files=" + ((Get-ChildItem -File $work | ForEach-Object { $_.Name }) -join ","))
  Push-Location $work
  $un = (& $pmlExe --parallel --nolog -u root 2>&1 | Out-String)
  L ("unpack rc=" + $LASTEXITCODE)
  ($un -split "`n" | Select-Object -Last 10) | ForEach-Object { L ("  unpack| " + $_) }
  $tree = Get-ChildItem -Recurse $work -ErrorAction SilentlyContinue | Select-Object -First 25
  L ("tree after unpack: " + (($tree | ForEach-Object { $_.FullName.Replace($work, '') }) -join " | "))
  L ("files under work=" + (Get-ChildItem -Recurse -File $work -ErrorAction SilentlyContinue).Count)
  $siPath = Join-Path $work 'root\serverinfo.py'
  if (-not (Test-Path $siPath)) {
    $found = Get-ChildItem -Recurse -File $work -Filter 'serverinfo.py' -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($found) { $siPath = $found.FullName }
  }
  if (Test-Path $siPath) {
    L ("packed serverinfo.py=" + $siPath + " size=" + (Get-Item $siPath).Length)
    Get-Content $siPath | ForEach-Object { L ("  si| " + (Mask $_)) }
    $orig = Get-Content $siPath -Raw
    $new = [regex]::Replace($orig, '\b(?:\d{1,3}\.){3}\d{1,3}\b', $ServerIp)
    if ($new -ne $orig) { Set-Content -Path $siPath -Value $new -Encoding ascii -NoNewline; L "rewrote every IPv4 literal in the packed serverinfo.py" } else { L "no IPv4 literal found in the packed serverinfo.py" }

    # server name: REGION_DICT[<region>][<key>]["name"] is the label intrologin.py
    # puts on the server-select entry and the string uiminimap.py reads back with
    # net.GetServerInfo(); there is no server-side display name, so the pack is the
    # only place it lives. Change just the first name entry under REGION_DICT - the
    # channel names ("CH1   " ...) sit in SERVER01_CHANNEL_DICT above it and stay.
    if ($ServerName) {
      $cur = Get-Content $siPath -Raw
      $ri = $cur.IndexOf('REGION_DICT')
      if ($ri -lt 0) { L "server name: REGION_DICT not found in the packed serverinfo.py" }
      else {
        $head = $cur.Substring(0, $ri)
        $tail = $cur.Substring($ri)
        $rx = New-Object System.Text.RegularExpressions.Regex '"name"\s*:\s*"[^"]*"'
        $mm = $rx.Match($tail)
        if ($mm.Success) {
          $oldName = $mm.Value
          $tail2 = $rx.Replace($tail, ('"name" : "' + $ServerName + '"'), 1)
          Set-Content -Path $siPath -Value ($head + $tail2) -Encoding ascii -NoNewline
          L ("server name: " + $oldName + " -> " + ('"name" : "' + $ServerName + '"'))
          (Get-Content $siPath | Select-String -Pattern 'REGION_DICT|"name"' | Select-Object -First 8) | ForEach-Object { L ("namechk| " + $_.LineNumber + " " + $_.Line.Trim()) }
        } else { L "server name: no name entry found under REGION_DICT" }
      }
    } else { L "server name: not requested (ServerName empty), pack left as shipped" }
    # the dungeon lives on channel 99 (game port 12901) and the client's channel list
    # only knows CH1-CH4, so a channel switch for map 353 has nowhere to go and the
    # client bounces to the login screen. Append the entry the list is missing.
    $chanBlock = @'
SERVER01_CHANNEL_DICT[5] = {
	"key" : 15,
	"name" : "CH99  ",
	"ip" : "__IP__",
	"tcp_port" : 12901,
	"udp_port" : 12901,
	"state" : STATE_NONE,
	'count' : 0,
}
'@
    $chanBlock = $chanBlock.Replace('__IP__', $ServerIp)
    Add-Content -Path $siPath -Value $chanBlock -Encoding ascii
    L "appended a channel 99 entry (12901) to the packed serverinfo.py"
    # what version string the client will send: the server rejects a channel transfer
    # with "VERSION : WRONG VERSION" when these disagree, so record them every run.
    foreach ($vn in @('constinfo.py', 'localeinfo.py', 'version.py', 'serverinfo.py')) {
      $vp = Join-Path (Join-Path $work 'root') $vn
      if (Test-Path $vp) {
        Select-String -Path $vp -Pattern 'VERSION' -SimpleMatch -ErrorAction SilentlyContinue | Select-Object -First 6 | ForEach-Object { L ("ver| " + $vn + ":" + $_.LineNumber + " " + $_.Line.Trim()) }
      }
    }
    $exeVer = Get-ChildItem -Recurse -File $clientRoot -Include 'Metin2Release.exe' -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($exeVer) { L ("client exe version=" + $exeVer.VersionInfo.FileVersion + " product=" + $exeVer.VersionInfo.ProductVersion) }
  } else { L "packed serverinfo.py not found after unpack" }
  $pk = (& $pmlExe --parallel --nolog -p root 2>&1 | Out-String)
  L ("pack rc=" + $LASTEXITCODE)
  ($pk -split "`n" | Select-Object -Last 10) | ForEach-Object { L ("  pack| " + $_) }
  Pop-Location
  $newEix = Join-Path $work 'root.eix'
  $newEpk = Join-Path $work 'root.epk'
  if ((Test-Path $newEix) -and (Test-Path $newEpk)) {
    L ("rebuilt pair: root.eix=" + (Get-Item $newEix).Length + " root.epk=" + (Get-Item $newEpk).Length)
    L ("rebuilt sha eix=" + (Get-FileHash $newEix -Algorithm SHA256).Hash.Substring(0,16) + " epk=" + (Get-FileHash $newEpk -Algorithm SHA256).Hash.Substring(0,16))
    if ($epk) {
      $origEix = Join-Path $epk.DirectoryName 'root.eix.orig'
      $origEpk = Join-Path $epk.DirectoryName 'root.epk.orig'
      if (-not (Test-Path $origEix)) { Copy-Item (Join-Path $epk.DirectoryName 'root.eix') $origEix -Force; L ("backed up " + $origEix) } else { L ("backup already present " + $origEix) }
      if (-not (Test-Path $origEpk)) { Copy-Item $epk.FullName $origEpk -Force; L ("backed up " + $origEpk) } else { L ("backup already present " + $origEpk) }
      Copy-Item $newEix (Join-Path $epk.DirectoryName 'root.eix') -Force
      Copy-Item $newEpk $epk.FullName -Force
      L "installed the rebuilt pair into the client pack"
      $rebuilt = $true
    }
  } else { L "rebuild produced no root.eix/root.epk" }
  if ($rebuilt) { return "ok" }
  return "failed"
}
