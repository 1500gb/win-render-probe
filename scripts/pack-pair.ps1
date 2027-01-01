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
# Client-side settings that are not in the pair but decide what the frames show.
# These lived in two of the five drivers (client-test and combat-test) and were
# silently missing from the other three, so an items run rendered Yongan as a
# white snowfield: the same trap as the name rewrite, one layer up. Every driver
# goes through Invoke-PackPair, so the guarantee lives here and nowhere else.
#
#   - metin2.cfg: SNOW_MODE_ON and SNOW_TEXTURE_MODE forced to 0, so the ground
#     is the real ground and not the winter overlay the client ships by default.
#   - loca.cfg: "<codepage> <code>" for -Lang (e.g. ae -> "1256 ae"), the switch
#     that makes the client come up in Arabic. Skipped when -Lang is empty.
function Set-ClientConfig {
  param(
    [Parameter(Mandatory=$true)][string]$ClientRoot,
    [string]$Lang = ""
  )
  Step "config: client settings (shared)"
  $cfgPath = $null
  $exe = Get-ChildItem -Recurse -File $ClientRoot -Filter 'Metin2Release.exe' -ErrorAction SilentlyContinue | Select-Object -First 1
  if ($exe) { $cfgPath = Join-Path $exe.DirectoryName 'metin2.cfg' }
  if (-not ($cfgPath -and (Test-Path $cfgPath))) {
    $found = Get-ChildItem -Recurse -File $ClientRoot -Filter 'metin2.cfg' -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($found) { $cfgPath = $found.FullName }
  }
  if ($cfgPath -and (Test-Path $cfgPath)) {
    $raw = Get-Content $cfgPath -Raw
    L ("metin2.cfg=" + $cfgPath + " size=" + (Get-Item $cfgPath).Length)
    L ("snow before: " + ((($raw -split "`n") | Where-Object { $_ -match 'SNOW' }) -join ' | '))
    $new = $raw -replace '(?m)^\s*SNOW_MODE_ON\s+\d+', 'SNOW_MODE_ON 0'
    $new = $new -replace '(?m)^\s*SNOW_TEXTURE_MODE\s+\d+', 'SNOW_TEXTURE_MODE 0'
    if ($new -notmatch '(?m)^\s*SNOW_MODE_ON\s+0') { $new = $new.TrimEnd() + "`r`nSNOW_MODE_ON 0`r`n"; L "snow: no SNOW_MODE_ON line in the file, appended SNOW_MODE_ON 0" }
    if ($new -notmatch '(?m)^\s*SNOW_TEXTURE_MODE\s+0') { $new = $new.TrimEnd() + "`r`nSNOW_TEXTURE_MODE 0`r`n"; L "snow: no SNOW_TEXTURE_MODE line in the file, appended SNOW_TEXTURE_MODE 0" }
    if ($new -ne $raw) { Set-Content -Path $cfgPath -Value $new -NoNewline; L "snow: wrote SNOW_MODE_ON 0 and SNOW_TEXTURE_MODE 0" }
    else { L "snow: already off, file untouched" }
    L ("snow after: " + ((((Get-Content $cfgPath -Raw) -split "`n") | Where-Object { $_ -match 'SNOW' }) -join ' | '))
  } else { L "metin2.cfg not found under the client root - snow settings left as shipped" }

  # Which locales the client actually carries. locale_list.txt can name a language the
  # client has no data for, so list the locale directories beside the exe every run.
  $lgd = $ClientRoot
  if ($cfgPath) { $lgd = Split-Path $cfgPath -Parent }
  foreach ($cand in @((Join-Path $lgd 'locale'), (Join-Path (Split-Path $lgd -Parent) 'locale'))) {
    if (Test-Path $cand) {
      $ldirs = Get-ChildItem -Directory $cand -ErrorAction SilentlyContinue
      L ("locale dir=" + $cand + " subdirs=" + (($ldirs | ForEach-Object { $_.Name }) -join ","))
      foreach ($d in $ldirs) {
        $lf = Get-ChildItem -Recurse -File $d.FullName -ErrorAction SilentlyContinue
        L ("  locale " + $d.Name + " files=" + $lf.Count + " bytes=" + ($lf | Measure-Object Length -Sum).Sum)
      }
    }
  }
  if ($Lang) {
    $gd = $ClientRoot
    if ($cfgPath) { $gd = Split-Path $cfgPath -Parent }
    $lc = Join-Path $gd 'loca.cfg'
    $line = ""
    $listFile = Join-Path $gd 'locale_list.txt'
    if (Test-Path $listFile) {
      foreach ($row in (Get-Content $listFile -ErrorAction SilentlyContinue)) {
        $fields = (($row -split '\s+') | Where-Object { $_ })
        if ($fields.Count -ge 2 -and $fields[-1] -eq $Lang) { $line = $fields[-2] + " " + $fields[-1] }
      }
    }
    if (-not $line) { $line = "1256 " + $Lang }
    L ("loca.cfg before: " + $(if (Test-Path $lc) { (Get-Content $lc -Raw).Trim() } else { "missing" }))
    Set-Content -Path $lc -Value $line -NoNewline -Encoding ASCII
    L ("loca.cfg after: " + (Get-Content $lc -Raw).Trim())
  } else { L "ui language: not requested (-Lang empty), loca.cfg left as shipped" }
  return "ok"
}

# Returns "ok", "failed", or "nopml" (no PackMakerLite.exe in the archive).
function Invoke-PackPair {
  param(
    [Parameter(Mandatory=$true)][string]$ClientRoot,
    [Parameter(Mandatory=$true)][string]$ServerIp,
    [string]$ServerName = "",
    [string]$Mode = "login",
    [string]$Lang = "",
    [string]$ItemVnum = "on"
  )
  $clientRoot = $ClientRoot
  $rebuilt = $false
  # client-side settings first: they must be right whichever way the pack step ends
  Set-ClientConfig -ClientRoot $clientRoot -Lang $Lang | Out-Null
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
  # A test pack pair can replace the archive's own pair as the source for the
  # rebuild: set ROOT_PAIR_OVERRIDE to a directory URL holding root.eix and
  # root.epk. The rewrite and repack below still run, so the test pair gets the
  # server address, name and channel 99 like every other run. Empty (the normal
  # case) leaves the archive's pair in place.
  if ($env:ROOT_PAIR_OVERRIDE) {
    $base = $env:ROOT_PAIR_OVERRIDE.Trim()
    if (-not $base.EndsWith('/')) { $base = $base + '/' }
    L ("pair override base=" + (Mask $base))
    # A test pair can also arrive as one root.rar (RAR5). Fetch it and let 7-Zip
    # unpack it into the work dir, which leaves root.eix/root.epk ready for the
    # unpack below. Falls back to the two loose files when the base has no rar.
    $rarDst = Join-Path $work 'root.rar'
    $gotRar = $false
    try {
      Invoke-WebRequest -Uri ($base + 'root.rar') -OutFile $rarDst -UseBasicParsing -TimeoutSec 180
      L ("pair override root.rar bytes=" + (Get-Item $rarDst).Length + " sha=" + (Get-FileHash $rarDst -Algorithm SHA256).Hash.Substring(0,16))
      $gotRar = $true
    } catch { L "pair override: no root.rar at the base, using the loose pair" }
    if ($gotRar) {
      $sevenZip = @("C:\Program Files\7-Zip\7z.exe","C:\Program Files (x86)\7-Zip\7z.exe") | Where-Object { Test-Path $_ } | Select-Object -First 1
      if (-not $sevenZip) { $sevenZip = (Get-Command 7z.exe -ErrorAction SilentlyContinue).Source }
      if ($sevenZip) {
        L ("pair override 7z=" + $sevenZip)
        $zx = (& $sevenZip x -y ("-o" + $work) $rarDst 2>&1 | Out-String)
        $zrc = $LASTEXITCODE
        L ("pair override 7z rc=" + $zrc)
        ($zx -split "`n" | Select-Object -Last 12) | ForEach-Object { L ("  7z| " + $_) }
        foreach ($n in @('root.eix','root.epk')) {
          $p = Join-Path $work $n
          if (Test-Path $p) { L ("pair override " + $n + " bytes=" + (Get-Item $p).Length + " sha=" + (Get-FileHash $p -Algorithm SHA256).Hash.Substring(0,16)) }
          else { L ("pair override " + $n + " MISSING after 7z") }
        }
      } else { L "pair override: 7-Zip not found on the runner, cannot extract root.rar" }
    } else {
      foreach ($n in @('root.eix','root.epk')) {
        $dst = Join-Path $work $n
        try {
          Invoke-WebRequest -Uri ($base + $n) -OutFile $dst -UseBasicParsing -TimeoutSec 180
          L ("pair override " + $n + " bytes=" + (Get-Item $dst).Length + " sha=" + (Get-FileHash $dst -Algorithm SHA256).Hash.Substring(0,16))
        } catch { L ("pair override download failed for " + $n + ": " + (Mask $_.Exception.Message)) }
      }
    }
  }
  L ("work dir files=" + ((Get-ChildItem -File $work | ForEach-Object { $_.Name }) -join ","))
  Push-Location $work
  $un = (& $pmlExe --parallel --nolog -u root 2>&1 | Out-String)
  L ("unpack rc=" + $LASTEXITCODE)
  ($un -split "`n" | Select-Object -Last 10) | ForEach-Object { L ("  unpack| " + $_) }
  $tree = Get-ChildItem -Recurse $work -ErrorAction SilentlyContinue | Select-Object -First 25
  L ("tree after unpack: " + (($tree | ForEach-Object { $_.FullName.Replace($work, '') }) -join " | "))
  L ("files under work=" + (Get-ChildItem -Recurse -File $work -ErrorAction SilentlyContinue).Count)
  # Where does the item tooltip's VNUM line come from? That is client-side Python
  # inside the root pack, not the repo's PowerShell, and a hand edit on the packed
  # copy dies with the runner. Look for it every pack step so the report says which
  # file carries it (and whether the archive already has the line).
  $rootPy = Join-Path $work 'root'
  if (Test-Path $rootPy) {
    $pys = Get-ChildItem -Recurse -File $rootPy -Filter '*.py' -ErrorAction SilentlyContinue
    L ("root python files=" + $pys.Count)
    $vnumHits = $pys | Select-String -Pattern 'VNUM' -SimpleMatch -List -ErrorAction SilentlyContinue | Select-Object -First 10
    if ($vnumHits) { $vnumHits | ForEach-Object { L ("vnum| " + $_.Path.Replace($work,'') + ":" + $_.LineNumber + " " + $_.Line.Trim()) } }
    else { L "vnum| no 'VNUM' string in any packed root .py" }
    $ttHits = $pys | Select-String -Pattern 'tooltip' -SimpleMatch -List -ErrorAction SilentlyContinue | Select-Object -First 10
    if ($ttHits) { $ttHits | ForEach-Object { L ("tooltip| " + $_.Path.Replace($work,'') + ":" + $_.LineNumber + " " + $_.Line.Trim()) } }
    else { L "tooltip| no 'tooltip' string in any packed root .py" }
  } else { L "no unpacked root directory to probe for the tooltip python" }
  # Diagnostic: the mailbox write window crashed with a TypeError in
  # uiMailBox.py __BindEvent (SetHyperLinkImpossible called with one argument).
  # Find every copy of that file that can reach the client - loose on disk in the
  # client tree, inside the pair we are about to repack, and inside the client's own
  # original pair (kept as root.epk.orig) - so the report says which version the
  # client actually runs and how its call site differs.
  $mbProbe = {
    param($label, $file)
    if (-not $file) { L ("mbprobe| " + $label + ": not found"); return }
    $sha = (Get-FileHash $file.FullName -Algorithm SHA256).Hash.Substring(0,16)
    L ("mbprobe| " + $label + " path=" + $file.FullName + " size=" + $file.Length + " sha=" + $sha + " mtime=" + $file.LastWriteTime)
    $ln = 0
    foreach ($line in (Get-Content $file.FullName -ErrorAction SilentlyContinue)) {
      $ln++
      if ($line -match 'SetHyperLinkImpossible') { L ("mbprobe| " + $label + ":" + $ln + " " + (Mask $line)) }
    }
  }
  $uiProbe = {
    param($label, $root)
    $uif = Get-ChildItem -Recurse -File $root -Filter 'ui.py' -ErrorAction SilentlyContinue
    foreach ($u in $uif) {
      $ln = 0
      foreach ($line in (Get-Content $u.FullName -ErrorAction SilentlyContinue)) {
        $ln++
        if ($line -match 'def SetHyperLinkImpossible') { L ("uiprobe| " + $label + ":" + $ln + " " + (Mask $line)) }
      }
    }
  }
  $loose = Get-ChildItem -Recurse -File $clientRoot -Filter 'uiMailBox.py' -ErrorAction SilentlyContinue
  if ($loose) { foreach ($f in $loose) { & $mbProbe "loose" $f } } else { L "mbprobe| loose: no uiMailBox.py anywhere in the client tree" }
  $inpack = Get-ChildItem -Recurse -File $work -Filter 'uiMailBox.py' -ErrorAction SilentlyContinue
  if ($inpack) { foreach ($f in $inpack) { & $mbProbe "work" $f } } else { L "mbprobe| work: no uiMailBox.py in the unpacked pair" }
  & $uiProbe "work" $work
  if ($epk) {
    $origEpk = Join-Path $epk.DirectoryName 'root.epk.orig'
    $origEix = Join-Path $epk.DirectoryName 'root.eix.orig'
    if ((Test-Path $origEpk) -and (Test-Path $origEix)) {
      $ow = "C:\packwork-orig"
      if (Test-Path $ow) { Remove-Item -Recurse -Force $ow }
      New-Item -ItemType Directory -Force -Path $ow | Out-Null
      Copy-Item $pmlExe $ow -Force
      if ($pmlJson) { Copy-Item $pmlJson.FullName $ow -Force }
      Copy-Item $origEpk (Join-Path $ow 'root.epk') -Force
      Copy-Item $origEix (Join-Path $ow 'root.eix') -Force
      Push-Location $ow
      $oun = (& (Join-Path $ow 'PackMakerLite.exe') --parallel --nolog -u root 2>&1 | Out-String)
      $orc = $LASTEXITCODE
      Pop-Location
      L ("mbprobe| origpack unpack rc=" + $orc)
      $of = Get-ChildItem -Recurse -File $ow -Filter 'uiMailBox.py' -ErrorAction SilentlyContinue
      if ($of) { foreach ($f in $of) { & $mbProbe "origpack" $f } } else { L "mbprobe| origpack: no uiMailBox.py in the original client pair" }
      & $uiProbe "origpack" $ow
    } else { L "mbprobe| origpack: no root.epk.orig/root.eix.orig beside the client pack" }
  }
  # Client-side mailbox fix. The archive's uimailbox.py calls
  # SetHyperLinkImpossible() with no argument, while ui.py defines it as
  # (self, is_possible), so __BindEvent raises TypeError and the client dies the
  # moment the compose window loads. The pair the user fixed calls
  # SetHyperLinkImpossible(True) - four bytes more, nothing else changed. Make
  # every copy the client can load say that: the one inside the pack we install,
  # and every loose copy in the client tree, which is where the archive keeps its
  # own (broken) copies. Publish the fixed file with the run so the repo can carry
  # the canonical version. One byte-level replacement, so line endings, encoding
  # and everything else in the file stay exactly as shipped.
  $mbEnc = [System.Text.Encoding]::GetEncoding(28591)
  $mbPack = Get-ChildItem -Recurse -File $work -Filter 'uimailbox.py' -ErrorAction SilentlyContinue | Select-Object -First 1
  if ($mbPack) {
    $mbBytes = [System.IO.File]::ReadAllBytes($mbPack.FullName)
    $mbText = $mbEnc.GetString($mbBytes)
    if ($mbText.Contains('SetHyperLinkImpossible()')) {
      $mbText = $mbText.Replace('SetHyperLinkImpossible()', 'SetHyperLinkImpossible(True)')
      [System.IO.File]::WriteAllBytes($mbPack.FullName, $mbEnc.GetBytes($mbText))
      L ("mbfix| patched the call inside the pack: " + $mbPack.FullName)
    } elseif ($mbText.Contains('SetHyperLinkImpossible(True)')) {
      L ("mbfix| the pack's own copy already passes True: " + $mbPack.FullName)
    } else { L ("mbfix| no SetHyperLinkImpossible call found in the pack's copy: " + $mbPack.FullName) }
    $mbFixed = [System.IO.File]::ReadAllBytes($mbPack.FullName)
    $mbFixedSha = (Get-FileHash $mbPack.FullName -Algorithm SHA256).Hash.Substring(0,16)
    L ("mbfix| fixed copy size=" + $mbFixed.Length + " sha=" + $mbFixedSha)
    $looseFiles = Get-ChildItem -Recurse -File $clientRoot -Filter 'uimailbox.py' -ErrorAction SilentlyContinue
    foreach ($lf in $looseFiles) {
      $before = (Get-FileHash $lf.FullName -Algorithm SHA256).Hash.Substring(0,16)
      if ($before -eq $mbFixedSha) { L ("mbfix| loose copy already fixed: " + $lf.FullName); continue }
      try {
        [System.IO.File]::WriteAllBytes($lf.FullName, $mbFixed)
        L ("mbfix| replaced loose copy " + $lf.FullName + " " + $before + " -> " + (Get-FileHash $lf.FullName -Algorithm SHA256).Hash.Substring(0,16))
      } catch { L ("mbfix| could not replace " + $lf.FullName + ": " + $_.Exception.Message) }
    }
    if ($looseFiles.Count -eq 0) { L "mbfix| no loose uimailbox.py in the client tree" }
    try {
      $pubShots = Join-Path $env:RUNNER_TEMP 'shots'
      if (Test-Path $pubShots) { Copy-Item $mbPack.FullName (Join-Path $pubShots 'uimailbox-fixed.py') -Force; L "mbfix| published the fixed file with the run (uimailbox-fixed.py)" }
    } catch { L ("mbfix| could not publish the fixed file: " + $_.Exception.Message) }
  } else { L "mbfix| no uimailbox.py in the unpacked pack - nothing to fix or distribute" }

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
  # Item tooltip vnum: the packed root's osfinfo.py carries
  #   SHOW_ITEM_VNUM_TOOTIP = True   # Show the item vnum
  # and the archive ships it ON, so every tooltip ends with "VNUM:<n>". Test runs
  # want it on (the testers identify items by vnum in frames); trailer captures
  # want it off. Pin it either way and log before/after - a future archive must
  # not be able to flip a shipped frame's look.
  $osf = Join-Path $work 'root\osfinfo.py'
  if (-not (Test-Path $osf)) {
    $fo = Get-ChildItem -Recurse -File $work -Filter 'osfinfo.py' -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($fo) { $osf = $fo.FullName }
  }
  if (Test-Path $osf) {
    $wantVnum = 'True'
    if ($ItemVnum -eq 'off') { $wantVnum = 'False' }
    L ("tooltip vnum: wanted=" + $wantVnum + " (ItemVnum=" + $ItemVnum + ") file=" + $osf.Replace($work,''))
    L ("tooltip vnum before: " + (((Select-String -Path $osf -Pattern 'SHOW_ITEM_VNUM' -ErrorAction SilentlyContinue) | Select-Object -First 3 | ForEach-Object { $_.Line.Trim() }) -join ' | '))
    $ov = Get-Content $osf -Raw
    $nv = [regex]::Replace($ov, '(?m)^(\s*SHOW_ITEM_VNUM_TOOTIP\s*=\s*)(True|False)', ('${1}' + $wantVnum))
    if ($nv -eq $ov) {
      # the replacement can be identical to what is already there; say which case it is
      if ([regex]::IsMatch($ov, '(?m)^\s*SHOW_ITEM_VNUM_TOOTIP\s*=\s*(True|False)')) { L ("tooltip vnum: already " + $wantVnum + ", file untouched") }
      elseif ($ov -match 'SHOW_ITEM_VNUM_TOOTIP') { L "tooltip vnum: line present but not in the True/False form, file untouched" }
      else { $nv = $ov.TrimEnd() + "`r`nSHOW_ITEM_VNUM_TOOTIP = " + $wantVnum + "`r`n"; L "tooltip vnum: no SHOW_ITEM_VNUM_TOOTIP line in osfinfo.py, appended one" }
    }
    if ($nv -ne $ov) { Set-Content -Path $osf -Value $nv -NoNewline; L "tooltip vnum: rewrote the switch" }
    L ("tooltip vnum after: " + (((Select-String -Path $osf -Pattern 'SHOW_ITEM_VNUM' -ErrorAction SilentlyContinue) | Select-Object -First 3 | ForEach-Object { $_.Line.Trim() }) -join ' | '))
  } else { L "tooltip vnum: osfinfo.py not found in the packed root, left as shipped" }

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
      # A run that used a test pair also publishes the pair it actually built, so the
      # pack can be taken out of the artifact and committed back to packtest/ once a
      # fix in it has been proven.
      if ($env:ROOT_PAIR_OVERRIDE) {
        $outDir = Join-Path (Join-Path $env:RUNNER_TEMP 'shots') 'pack-out'
        New-Item -ItemType Directory -Force -Path $outDir | Out-Null
        Copy-Item $newEix (Join-Path $outDir 'root.eix') -Force
        Copy-Item $newEpk (Join-Path $outDir 'root.epk') -Force
        L ("published rebuilt pair to " + $outDir + " eix=" + (Get-Item (Join-Path $outDir 'root.eix')).Length + " epk=" + (Get-Item (Join-Path $outDir 'root.epk')).Length)
      }
      $rebuilt = $true
    }
  } else { L "rebuild produced no root.eix/root.epk" }
  if ($rebuilt) { return "ok" }
  return "failed"
}
