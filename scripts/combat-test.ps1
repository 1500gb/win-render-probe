param(
  [Parameter(Mandatory=$true)][string]$ClientUrl,
  [string]$Mode = "recon",
  [string]$ServerIp = "",
  [string]$LoginPort = "11150",
  [string]$GamePort = "12101",
  [string]$AccountId = "",
  [string]$AccountPw = "",
  [int]$SampleSeconds = 30,
  [int64]$ExpectedBytes = 2027069716,
  [string]$CfgJson = "",
  [string]$RootPairUrl = "",
  [string]$RootEixUrl = "",
  [string]$RootEpkUrl = "",
  [string]$RootEixSha = "",
  [string]$RootEpkSha = "",
  [string]$ChatCommands = "",
  [string]$Steps = "",
  [int]$CharacterSlot = 0,
  [string]$Lang = "",
  [string]$ServerName = "mt2ar",
  [int]$Film = 0,
  [int]$Mob = 0,
  [int]$Respawn = 0
)
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
$rep = Join-Path $env:RUNNER_TEMP 'report.txt'
$shotDir = Join-Path $env:RUNNER_TEMP 'shots'
New-Item -ItemType Directory -Force -Path $shotDir | Out-Null
New-Item -ItemType File -Force -Path $rep | Out-Null
function L($s) { $s = [string]$s; Write-Host $s; Add-Content -Path $rep -Value $s -Encoding utf8 }
function Step($s) { L ""; L ("=== " + $s + " ===") }
function Mask($s) { return ([string]$s -replace '\b(?:\d{1,3}\.){3}\d{1,3}\b', '<addr>') }
try { Add-Type -AssemblyName System.Windows.Forms; Add-Type -AssemblyName System.Drawing } catch { }
function Shot($name) {
  $b = [System.Windows.Forms.SystemInformation]::VirtualScreen
  $bmp = New-Object System.Drawing.Bitmap $b.Width, $b.Height
  $g = [System.Drawing.Graphics]::FromImage($bmp)
  $g.CopyFromScreen($b.Left, $b.Top, 0, 0, $bmp.Size)
  # crop to the game window once it is up: the runner's console sits beside the client
  # and would otherwise land in every frame. The crop keeps the client's own 800x600,
  # so nothing measured against these frames moves.
  $cropped = $false
  if ($script:gameHwnd -and $script:gameHwnd -ne [IntPtr]::Zero) {
    try {
      $r = New-Object 'Win+RECT'
      if ([Win]::GetWindowRect($script:gameHwnd, [ref]$r)) {
        $w = $r.Right - $r.Left; $h = $r.Bottom - $r.Top
        if ($w -gt 200 -and $h -gt 200 -and $r.Left -ge 0 -and $r.Top -ge 0 -and ($r.Left + $w) -le $bmp.Width -and ($r.Top + $h) -le $bmp.Height) {
          $rect = New-Object System.Drawing.Rectangle -ArgumentList $r.Left, $r.Top, $w, $h
          $c2 = $bmp.Clone($rect, $bmp.PixelFormat)
          $bmp.Dispose(); $bmp = $c2; $cropped = $true
        }
      }
    } catch { }
  }
  $p = Join-Path $shotDir ($name + ".png")
  $bmp.Save($p, [System.Drawing.Imaging.ImageFormat]::Png)
  $g.Dispose(); $bmp.Dispose()
  $tag = " full-desktop"
  if ($cropped) { $tag = " cropped-to-game" }
  L ("screenshot " + $p + " " + (Get-Item $p).Length + $tag)
}


if (-not $CfgJson -and $env:CFG) { $CfgJson = $env:CFG }
if (-not $CharacterSlot -and $env:CHARACTER) { $CharacterSlot = [int]$env:CHARACTER }
if ($CfgJson) {
  $c = $CfgJson | ConvertFrom-Json
  if ($c.ip) { $ServerIp = $c.ip }
  if ($c.login_port) { $LoginPort = [string]$c.login_port }
  if ($c.game_port) { $GamePort = [string]$c.game_port }
  if ($c.account) { $AccountId = $c.account }
  if ($c.password) { $AccountPw = $c.password }
  if ($c.root_url) { $RootPairUrl = $c.root_url }
  if ($c.eix_url) { $RootEixUrl = $c.eix_url }
  if ($c.epk_url) { $RootEpkUrl = $c.epk_url }
  if ($c.eix_sha) { $RootEixSha = $c.eix_sha }
  if ($c.epk_sha) { $RootEpkSha = $c.epk_sha }
}

if ($Mode -like '*|*') {
  $parts = $Mode -split '\|'
  $Mode = $parts[0]
  if ($parts.Count -gt 1) { $ChatCommands = ($parts[1..($parts.Count - 1)] -join ';') }
}
if ($Mode -match '^(.*)/lang=([A-Za-z]{2})$') { $Lang = $Matches[2]; $Mode = $Matches[1] }
if ($Mode -match '^lang[:=]([A-Za-z]{2})$') { $Lang = $Matches[1]; $Mode = 'lang' }
if ($Mode -match '^(.*)/mob=1$') { $Mob = 1; $Mode = $Matches[1] }
if ($Mode -match '^(.*)/respawn=1$') { $Respawn = 1; $Mode = $Matches[1] }
if ($Mode -match '^(.*)/film=(\d)$') { $Film = [int]$Matches[2]; $Mode = $Matches[1] }
# A lang:xx token in the step list selects the client UI language before launch. The
# combat workflow passes -Mode login with no way to add a locale, so the step list is
# the only channel a dispatch has; the token is removed from the steps themselves.
if (-not $Lang -and $Steps -match '(?:^|;)\s*lang:([A-Za-z]{2})\s*(?:;|$)') {
  $Lang = $Matches[1]
  $Steps = ($Steps -replace '(?:^|;)\s*lang:[A-Za-z]{2}\s*(?=;|$)', '').Trim(';')
  L ("ui language from steps: " + $Lang + " | steps now: " + $Steps.Substring(0,[Math]::Min(120,$Steps.Length)))
}
# A char:<n> token in the step list picks the character slot before launch, the same
# way lang: picks the locale: the combat workflow passes no slot argument. Coordinates
# come from the Arabic select frame in run 52863421452 (1024x768 desktop), which showed
# slot 1 AgentTwo Lv.120 at 690,273 and slot 2 AgentOne Lv.1 at 690,316.
if (-not $CharacterSlot -and $Steps -match '(?:^|;)\s*char:(\d)\s*(?:;|$)') {
  $CharacterSlot = [int]$Matches[1]
  $Steps = ($Steps -replace '(?:^|;)\s*char:\d\s*(?=;|$)', '').Trim(';')
  L ("character slot from steps: " + $CharacterSlot)
}
if ($Lang) { L ("ui language requested: " + $Lang) }
if ($Steps -and $Respawn -eq 0 -and $Mode -eq 'login') { $Respawn = 1; L "combat driver: respawn=1 forced, the character may be dead between runs" }
if ($ChatCommands) { L ("chat commands queued: " + $ChatCommands) }

$clientRoot = "C:\client"

if (-not $ServerIp) { throw "server address not provided" }

Step "run info"
L ("mode=" + $Mode + " url=" + $ClientUrl)
L ("server=<addr> login_port=" + $LoginPort + " game_port=" + $GamePort + " account_set=" + [bool]($AccountId -ne ""))
L ("session=" + [System.Diagnostics.Process]::GetCurrentProcess().SessionId + " os=" + (Get-CimInstance Win32_OperatingSystem).Caption)

function Fetch-Archive([string]$url, [string]$out) {
  $ua = "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/120.0 Safari/537.36"
  $head = curl.exe -sIL --max-time 40 -A $ua $url
  $ct = ($head | Select-String -Pattern '^content-type:' | Select-Object -Last 1)
  $ct = ("$ct" -replace '(?i)^\s*content-type:\s*','').Trim()
  L ("head content-type: " + $ct)
  if ($ct -match '(?i)7z|octet-stream|zip|x-7z') {
    L "direct file URL"
    curl.exe -L --fail --retry 3 --retry-all-errors --retry-delay 5 --connect-timeout 30 --silent --show-error -o $out $url
    if ($LASTEXITCODE -ne 0) { throw "curl failed with exit $LASTEXITCODE" }
    return
  }
  L "treating as an interstitial page"
  $cj = Join-Path $env:RUNNER_TEMP 'cookies.txt'
  $page = curl.exe -sL --max-time 90 -A $ua -c $cj -b $cj $url
  $html = ($page -join "`n")
  if ($html -notmatch 'name="op"') { throw "no download form found on the page (unknown host layout)" }
  $fields = @{}
  foreach ($m in [regex]::Matches($html, 'name="([^"]+)"\s+value="([^"]*)"')) { $fields[$m.Groups[1].Value] = $m.Groups[2].Value }
  L ("form fields: " + (($fields.Keys | Sort-Object) -join ","))
  $formArgs = @()
  foreach ($k in @('op','id','rand','referer','method_free','method_premium','dt','down_script')) {
    $v = ""
    if ($k -eq 'op') { $v = 'download2' } elseif ($fields.ContainsKey($k)) { $v = $fields[$k] }
    if ($k -eq 'down_script' -and -not $fields.ContainsKey($k)) { $v = '1' }
    $formArgs += '-d'
    $formArgs += ($k + '=' + [uri]::EscapeDataString($v))
  }
  curl.exe -sL --max-time 3600 -A $ua -e $url -c $cj -b $cj @formArgs -o $out $url
  if ($LASTEXITCODE -ne 0) { throw "curl POST failed with exit $LASTEXITCODE" }
}

Step "download"
$arc = Join-Path $env:RUNNER_TEMP 'client.7z'
if ((Test-Path $arc) -and ((Get-Item $arc).Length -eq $ExpectedBytes)) {
  L "archive already present with the expected size, skipping download"
} else {
  if (Test-Path $arc) { Remove-Item -Force $arc }
  $sw = [Diagnostics.Stopwatch]::StartNew()
  Fetch-Archive $ClientUrl $arc
  $sw.Stop()
  L ("download finished in " + [int]$sw.Elapsed.TotalSeconds + "s")
}
if (-not (Test-Path $arc)) { throw "download produced no file" }
$len = (Get-Item $arc).Length
L ("archive bytes=" + $len + " expected=" + $ExpectedBytes)
if ($len -ne $ExpectedBytes) { throw ("archive size mismatch: got " + $len + " expected " + $ExpectedBytes + " - refusing to use it") }
$fs = [System.IO.File]::OpenRead($arc); $magic = New-Object byte[] 6; [void]$fs.Read($magic,0,6); $fs.Close()
L ("first bytes=" + (($magic | ForEach-Object { $_.ToString('x2') }) -join ' '))
if (-not ($magic[0] -eq 0x37 -and $magic[1] -eq 0x7a)) { throw "downloaded file is not a 7z archive" }

Step "verify"
$seven = "C:\Program Files\7-Zip\7z.exe"
if (-not (Test-Path $seven)) { $seven = "C:\Program Files (x86)\7-Zip\7z.exe" }
if (-not (Test-Path $seven)) {
  L "7-Zip missing, installing"
  choco install 7zip -y --no-progress | Select-Object -Last 3
  $seven = "C:\Program Files\7-Zip\7z.exe"
}
if (-not (Test-Path $seven)) { throw "7-Zip not available" }
L ("7z=" + $seven)
& $seven t $arc | Select-Object -Last 6 | ForEach-Object { L $_ }
if ($LASTEXITCODE -ne 0) { throw "7z integrity test failed" }

Step "extract"
if (-not (Test-Path $clientRoot)) {
  New-Item -ItemType Directory -Force -Path $clientRoot | Out-Null
  & $seven x $arc "-o$clientRoot" -y | Select-Object -Last 4 | ForEach-Object { L $_ }
  if ($LASTEXITCODE -ne 0) { throw "extract failed" }
} else { L "already extracted" }
$all = Get-ChildItem -Recurse -File $clientRoot -ErrorAction SilentlyContinue
L ("extracted files=" + $all.Count + " bytes=" + ($all | Measure-Object Length -Sum).Sum)

if ($Mob -eq 1) {
  # The server spawns with /mob <vnum-or-name> [count]. Rather than guess a vnum from
  # memory, read the archive's own mob table and pick a plain low-level mob from it.
  Step "mob data"
  $mn = Get-ChildItem -Recurse -File $clientRoot -Filter 'mob_names.txt' -ErrorAction SilentlyContinue | Select-Object -First 1
  if ($mn) {
    L ("mob_names.txt=" + $mn.FullName.Replace($clientRoot,'') + " " + $mn.Length)
    $lines = @(Get-Content $mn.FullName -TotalCount 6000 -ErrorAction SilentlyContinue | Where-Object { $_.Trim() })
    L ("mob table lines=" + $lines.Count)
    foreach ($l in ($lines | Select-Object -First 6)) { L ("mob| " + $l) }
    $pickName = ""; $pickVnum = ""
    foreach ($want in @('Wolf','WildDog','Boar','Ork','Skeleton','Slime','Dog','Wolfman','OrkWarrior')) {
      foreach ($l in $lines) {
        $f = $l -split "`t|,|;"
        if ($f.Count -ge 2) {
          if ($f[1].Trim() -eq $want) { $pickVnum = $f[0].Trim(); $pickName = $f[1].Trim(); break }
        }
      }
      if ($pickName) { break }
    }
    if (-not $pickName) {
      $l = $lines | Select-Object -First 1
      $f = $l -split "`t|,|;"
      if ($f.Count -ge 2) { $pickVnum = $f[0].Trim(); $pickName = $f[1].Trim() }
      L ("mob pick fallback: " + $l)
    }
    L ("mob pick: vnum=" + $pickVnum + " name=" + $pickName)
    if ($pickName) {
      $ChatCommands = "/level 95;/mob " + $pickName + " 8;/mob " + $pickVnum + " 8"
      L ("chat commands from mob data: " + $ChatCommands)
    }
  } else { L "mob_names.txt not found in the archive" }
}

if ($Mode -eq 'pack' -or $Mode -eq 'login') {
  Step "pack probe"
  $pml = Get-ChildItem -Recurse -File $clientRoot -Filter 'PackMakerLite.exe' -ErrorAction SilentlyContinue | Select-Object -First 1
  if (-not $pml) { L "PackMakerLite.exe not found in the archive"; Shot "pack-nopml"; exit 0 }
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

  if ($rebuilt) {
    $RootEixUrl = ""
    $RootEpkUrl = ""
    $RootPairUrl = ""
    $Mode = "login"
    L "pack mode: pair rebuilt on the runner; continuing into the normal launch and login flow"
  } else { L "pack mode: rebuild failed, stopping before launch"; exit 1 }
}

Step "inventory: layout"
Get-ChildItem $clientRoot | ForEach-Object { L ($(if ($_.PSIsContainer) {"DIR  "} else {"FILE "}) + $_.Name + $(if ($_.PSIsContainer) {""} else {" " + $_.Length})) }
$gameDir = Get-ChildItem -Recurse -Directory $clientRoot | Where-Object { $_.Name -match '^(full_client|game|Client)$' } | Select-Object -First 1
L ("game dir=" + $(if ($gameDir) { $gameDir.FullName } else { "not found" }))
if (-not $gameDir) { $gameDir = Get-Item $clientRoot }

if ($Lang -ne "") {
  # The client's UI language is a setting, not a build: loca.cfg next to the exe holds
  # "<codepage> <code>" and locale_list.txt is the menu the client and config.exe read.
  # Before writing it, look inside the locale pack so the report can say whether this
  # build actually ships the language folder, and what its interface file looks like.
  Step ("locale: look for '" + $Lang + "' and select it")
  $packDir = Get-ChildItem -Recurse -Directory $clientRoot -ErrorAction SilentlyContinue | Where-Object { $_.Name -eq 'pack' } | Select-Object -First 1
  $lx = $null
  if ($packDir) { $lx = Get-ChildItem -File $packDir.FullName -Filter 'locale.eix' -ErrorAction SilentlyContinue | Select-Object -First 1 }
  L ("locale.eix=" + $(if ($lx) { $lx.FullName.Replace($clientRoot,'') + " " + $lx.Length } else { "missing" }))
  if ($lx) {
    $lw = "C:\langwork"
    if (Test-Path $lw) { Remove-Item -Recurse -Force $lw }
    New-Item -ItemType Directory -Force -Path $lw | Out-Null
    Copy-Item $lx.FullName $lw -Force
    $lepk = Join-Path $lx.DirectoryName 'locale.epk'
    if (Test-Path $lepk) { Copy-Item $lepk $lw -Force; L ("locale.epk=" + (Get-Item $lepk).Length) } else { L "locale.epk missing" }
    $pml2 = Get-ChildItem -Recurse -File $clientRoot -Filter 'PackMakerLite.exe' -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($pml2) {
      Copy-Item $pml2.FullName $lw -Force
      $pj2 = Get-ChildItem -File $pml2.DirectoryName -Filter 'PackMakerLite.json' -ErrorAction SilentlyContinue | Select-Object -First 1
      if ($pj2) { Copy-Item $pj2.FullName $lw -Force }
      Push-Location $lw
      try { $lo = (& (Join-Path $lw 'PackMakerLite.exe') --parallel --nolog -u locale 2>&1 | Out-String) } catch { $lo = ("unpack threw: " + $_.Exception.Message) }
      Pop-Location
      $lo = ($lo -replace "\r?\n", " | ")
      if ($lo.Length -gt 400) { $lo = $lo.Substring(0,400) }
      L ("locale unpack: " + $lo)
    }
    $lroot = Join-Path $lw 'locale'
    if (Test-Path $lroot) {
      foreach ($d in (Get-ChildItem -Directory $lroot -ErrorAction SilentlyContinue)) { L ("locale top dir: " + $d.Name) }
      $codes = Get-ChildItem -Directory $lroot -Recurse -ErrorAction SilentlyContinue | Where-Object { $_.Name.Length -le 4 }
      L ("locale codes found: " + (($codes | ForEach-Object { $_.Name }) -join ","))
      $ae = $codes | Where-Object { $_.Name -eq $Lang } | Select-Object -First 1
      if ($ae) {
        L ("locale folder for '" + $Lang + "': " + $ae.FullName.Replace($lw,''))
        $files = Get-ChildItem -File $ae.FullName -ErrorAction SilentlyContinue
        foreach ($f in $files) { L ("  " + $f.Name + " " + $f.Length) }
        $iff = $files | Where-Object { $_.Name -match 'interface' } | Select-Object -First 1
        if ($iff) {
          L ("first lines of " + $iff.Name + ":")
          Get-Content $iff.FullName -TotalCount 20 -ErrorAction SilentlyContinue | ForEach-Object { L ("  ae| " + $_) }
        } else { L "no interface file in the locale folder" }
      } else { L ("no locale folder named '" + $Lang + "' inside the locale pack") }
    } else { L "locale unpack produced no locale folder" }
  }
  $lc = Join-Path $gameDir.FullName 'loca.cfg'
  $line = ""
  $listFile = Join-Path $gameDir.FullName 'locale_list.txt'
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
}
Step "config: snow off"
# The client ships SNOW_MODE_ON 1 and SNOW_TEXTURE_MODE 1 in metin2.cfg, so every map
# gets snow textures - Yongan renders as a white field with a green minimap on top, which
# is a config default, not a missing asset. Turn both off before launch so the frames show
# the real ground; the report records what the values were.
$snowCfg = Join-Path $gameDir.FullName 'metin2.cfg'
if (Test-Path $snowCfg) {
  $sraw = Get-Content $snowCfg -Raw
  L ("metin2.cfg snow before: " + ((($sraw -split "`n") | Where-Object { $_ -match 'SNOW' }) -join ' | '))
  $sraw = $sraw -replace '(?m)^\s*SNOW_MODE_ON\s+\d+', 'SNOW_MODE_ON 0'
  $sraw = $sraw -replace '(?m)^\s*SNOW_TEXTURE_MODE\s+\d+', 'SNOW_TEXTURE_MODE 0'
  Set-Content -Path $snowCfg -Value $sraw -NoNewline
  L ("metin2.cfg snow after: " + ((($sraw -split "`n") | Where-Object { $_ -match 'SNOW' }) -join ' | '))
} else { L "metin2.cfg not found next to the exe - snow mode left as shipped" }


Step "inventory: executables"
Get-ChildItem -Recurse -File -Include *.exe $clientRoot | Sort-Object Length -Descending | Select-Object -First 20 | ForEach-Object { L ($_.FullName.Replace($clientRoot,'') + " " + $_.Length) }

Step "inventory: config and text files"
Get-ChildItem -Recurse -File $clientRoot | Where-Object { $_.Length -lt 30000 -and $_.Extension -match '^\.(txt|cfg|ini|xml|json|eix|py)$' -and $_.FullName -notmatch '\\pack\\' } |
  Select-Object -First 40 | ForEach-Object {
    L ("--- " + $_.FullName.Replace($clientRoot,'') + " (" + $_.Length + ")")
    try { Get-Content $_.FullName -TotalCount 60 | ForEach-Object { L ("    " + $_) } } catch { L "    (unreadable)" }
  }

Step "inventory: pack"
$pack = Get-ChildItem -Recurse -Directory $clientRoot | Where-Object { $_.Name -eq 'pack' } | Select-Object -First 1
if ($pack) {
  Get-ChildItem $pack.FullName | ForEach-Object { L ("  " + $(if ($_.PSIsContainer) {"DIR  "} else {"FILE "}) + $_.Name) }
  $pf = Get-ChildItem -File -Recurse $pack.FullName
  L ("  pack files=" + $pf.Count + " bytes=" + ($pf | Measure-Object Length -Sum).Sum)
  $pf | Sort-Object Length -Descending | Select-Object -First 12 | ForEach-Object { L ("  big: " + $_.FullName.Replace($clientRoot,'') + " " + $_.Length) }
} else { L "no pack directory" }

Step "display adapters and modes"
Get-CimInstance Win32_VideoController | ForEach-Object { L ($_.Name + " | driver " + $_.DriverVersion + " | mode " + $_.VideoModeDescription) }

Add-Type -AssemblyName System.Windows.Forms, System.Drawing
Add-Type @"
using System;
using System.Runtime.InteropServices;
[StructLayout(LayoutKind.Sequential, CharSet=CharSet.Ansi)]
public struct DEVMODE {
    [MarshalAs(UnmanagedType.ByValTStr, SizeConst=32)] public string dmDeviceName;
    public short dmSpecVersion, dmDriverVersion, dmSize, dmDriverExtra;
    public int dmFields;
    public int dmPositionX, dmPositionY, dmDisplayOrientation, dmDisplayFixedOutput;
    public short dmColor, dmDuplex, dmYResolution, dmTTOption, dmCollate;
    [MarshalAs(UnmanagedType.ByValTStr, SizeConst=32)] public string dmFormName;
    public short dmLogPixels;
    public int dmBitsPerPel, dmPelsWidth, dmPelsHeight, dmDisplayFlags, dmDisplayFrequency;
  public int dmICMMethod, dmICMIntent, dmMediaType, dmDitherType, dmReserved1, dmReserved2, dmPanningWidth, dmPanningHeight;
}
public class Disp {
  [DllImport("user32.dll", CharSet=CharSet.Ansi)] public static extern int EnumDisplaySettings(string dev, int mode, ref DEVMODE dm);
  [DllImport("user32.dll")] public static extern int ChangeDisplaySettings(ref DEVMODE dm, int flags);
}
"@
$dm = New-Object DEVMODE
$dm.dmSize = [System.Runtime.InteropServices.Marshal]::SizeOf($dm)
if ([Disp]::EnumDisplaySettings($null, -1, [ref]$dm) -ne 0) { L ("current mode=" + $dm.dmPelsWidth + "x" + $dm.dmPelsHeight + " " + $dm.dmBitsPerPel + "bpp") }
$target = New-Object DEVMODE
$target.dmSize = [System.Runtime.InteropServices.Marshal]::SizeOf($target)
if ([Disp]::EnumDisplaySettings($null, -1, [ref]$target) -ne 0) {
  $target.dmPelsWidth = 1280; $target.dmPelsHeight = 720; $target.dmBitsPerPel = 32
  $target.dmFields = 0x80000 -bor 0x100000 -bor 0x40000
  $r = [Disp]::ChangeDisplaySettings([ref]$target, 0)
  L ("ChangeDisplaySettings 1280x720 -> " + $r)
} else { L "could not read current display mode" }
Start-Sleep -Seconds 2


Step "server address file"
$si = Get-ChildItem -Recurse -File $clientRoot -Filter 'serverinfo.py' -ErrorAction SilentlyContinue | Select-Object -First 1
if ($si) {
  L ("serverinfo.py: " + $si.FullName + " (" + $si.Length + " bytes)")
  L "--- before"
  Get-Content $si.FullName | ForEach-Object { L ("    " + (Mask $_)) }
  if ($Mode -ne 'recon') {
    $orig = Get-Content $si.FullName -Raw
    $new = [regex]::Replace($orig, '\b(?:\d{1,3}\.){3}\d{1,3}\b', $ServerIp)
    if ($new -ne $orig) {
      Set-Content -Path $si.FullName -Value $new -Encoding ascii -NoNewline
      L ("rewrote every IPv4 literal in serverinfo.py to <addr>")
    } else { L "no IPv4 literal found to rewrite" }
    L "--- after"
    Get-Content $si.FullName | ForEach-Object { L ("    " + (Mask $_)) }
  } else { L "(recon mode: serverinfo.py left untouched)" }
} else { L "no serverinfo.py found under the client" }

Step "patch the packed root files"
$epks = Get-ChildItem -Recurse -File $clientRoot -Include root.epk -ErrorAction SilentlyContinue
$vendor = $null
if ($si) {
  $txt = Get-Content $si.FullName -Raw
  $m = [regex]::Match($txt, '\b(?:\d{1,3}\.){3}\d{1,3}\b')
  if ($m.Success) { $vendor = $m.Value }
}
if (-not $vendor) { L "no vendor address found to search for in the packs" }
elseif ($vendor.Length -ne $ServerIp.Length) { L "vendor address and target differ in length, cannot do an in-place pack edit" }
else {
  $from = [System.Text.Encoding]::ASCII.GetBytes($vendor)
  $to   = [System.Text.Encoding]::ASCII.GetBytes($ServerIp)
  foreach ($f in $epks) {
    $bytes = [System.IO.File]::ReadAllBytes($f.FullName)
    $hits = 0
    for ($i = 0; $i -le $bytes.Length - $from.Length; $i++) {
      if ($bytes[$i] -eq $from[0]) {
        $ok = $true
        for ($j = 1; $j -lt $from.Length; $j++) { if ($bytes[$i + $j] -ne $from[$j]) { $ok = $false; break } }
        if ($ok) {
          for ($j = 0; $j -lt $to.Length; $j++) { $bytes[$i + $j] = $to[$j] }
          $hits++
          $i += $from.Length - 1
        }
      }
    }
    if ($hits -gt 0) {
      [System.IO.File]::WriteAllBytes($f.FullName, $bytes)
      L ("patched " + $hits + " address occurrence(s) inside " + $f.Name)
    }
  }
}

Step "install the client's own root pack"
$rootPack = Get-ChildItem -Recurse -File $clientRoot -Filter 'root.eix' -ErrorAction SilentlyContinue | Select-Object -First 1
if (-not $rootPack) { L "no root.eix found in the archive, cannot install the client pair" }
else {
  $packDir = $rootPack.DirectoryName
  L ("pack dir=" + $packDir)
  L ("archive pair: root.eix=" + (Get-Item $rootPack.FullName).Length + " root.epk=" + ((Get-ChildItem -File $packDir -Filter 'root.epk' | Select-Object -First 1).Length))
  if (-not $RootEixUrl -and $RootPairUrl) {
    if ($RootPairUrl.EndsWith('/')) { $RootEixUrl = $RootPairUrl + 'root.eix'; $RootEpkUrl = $RootPairUrl + 'root.epk' }
    else { L ("root pair url is not a directory base: " + (Mask $RootPairUrl)) }
  }
  $ok = $true
  $eix = Join-Path $env:RUNNER_TEMP 'root.eix'
  $epk = Join-Path $env:RUNNER_TEMP 'root.epk'
  foreach ($pair in @(@('eix', $RootEixUrl, $eix, $RootEixSha), @('epk', $RootEpkUrl, $epk, $RootEpkSha))) {
    $tag = $pair[0]; $url = $pair[1]; $out = $pair[2]; $want = $pair[3]
    if (-not $url) { L ("no " + $tag + " url provided"); $ok = $false; continue }
    try {
      Invoke-WebRequest -Uri $url -OutFile $out -UseBasicParsing -TimeoutSec 180
      $len = (Get-Item $out).Length
      $h = (Get-FileHash $out -Algorithm SHA256).Hash
      $match = ""
      if ($want) { $match = " sha_matches_expected=" + ($h -eq $want.ToUpper()) }
      L ("downloaded " + $tag + " bytes=" + $len + " sha=" + $h.Substring(0,16) + $match)
    } catch { L ("download failed for " + $tag + ": " + (Mask $_.Exception.Message)); $ok = $false }
  }
  if ($ok -and (Test-Path $eix) -and (Test-Path $epk)) {
    $tEpk = Join-Path $packDir 'root.epk'
    Copy-Item $rootPack.FullName ($rootPack.FullName + '.orig') -Force
    if (Test-Path $tEpk) { Copy-Item $tEpk ($tEpk + '.orig') -Force }
    Copy-Item $eix $rootPack.FullName -Force
    Copy-Item $epk $tEpk -Force
    $h1 = (Get-FileHash $rootPack.FullName -Algorithm SHA256).Hash
    $h2 = (Get-FileHash $tEpk -Algorithm SHA256).Hash
    L ("installed pair: root.eix=" + (Get-Item $rootPack.FullName).Length + " root.epk=" + (Get-Item $tEpk).Length + " eix_sha=" + $h1.Substring(0,16) + " epk_sha=" + $h2.Substring(0,16))
    L ("installed eix matches download: " + ($h1 -eq (Get-FileHash $eix -Algorithm SHA256).Hash) + " epk matches download: " + ($h2 -eq (Get-FileHash $epk -Algorithm SHA256).Hash))
  } else { L "pair not installed" }
}

Step "choose client executable"
$exe = $null
$cands = @()
if ($gameDir) { $cands += (Get-ChildItem -File $gameDir.FullName -Filter *.exe -ErrorAction SilentlyContinue) }
if (-not $cands -or $cands.Count -eq 0) { $cands = @(Get-ChildItem -Recurse -File -Include *.exe $clientRoot | Sort-Object Length -Descending) }
$pick = $cands | Where-Object { $_.Name -match '(?i)metin2(Release|Client)?\.exe$' } | Select-Object -First 1
if (-not $pick) { $pick = $cands | Where-Object { $_.Name -match '(?i)metin|client' } | Select-Object -First 1 }
if (-not $pick) { $pick = $cands | Sort-Object Length -Descending | Select-Object -First 1 }
$exe = $pick
L ("chosen exe=" + $exe.FullName + " size=" + $exe.Length)
$workdir = $exe.DirectoryName
L ("workdir=" + $workdir)

Step "write server address files"
$candidates = @("serverinfo.txt","metin2.cfg","server.cfg","config.ini")
foreach ($c in $candidates) {
  $p = Join-Path $workdir $c
  if (Test-Path $p) { L ("existing " + $c + ":") ; Get-Content $p | ForEach-Object { L ("    " + $_) } }
}
"$ServerIp $LoginPort" | Set-Content -Path (Join-Path $workdir 'serverinfo.txt') -Encoding ascii
L ("wrote serverinfo.txt with <addr> " + $LoginPort)

Step "network check"
try {
  $t = Test-NetConnection -ComputerName $ServerIp -Port ([int]$LoginPort) -WarningAction SilentlyContinue
  L ("auth port reachable from the runner: " + $t.TcpTestSucceeded)
} catch { L ("network check failed: " + $_.Exception.Message) }

Step "launch"
# what the client will actually load: the pair on disk, with sizes and shas. A stale
# pair then shows up as one line here instead of three screenshots of a desktop.
$packEix = Get-ChildItem -Recurse -File $clientRoot -Filter 'root.eix' -ErrorAction SilentlyContinue | Select-Object -First 1
if ($packEix) {
  $packEpk = Get-ChildItem -File $packEix.DirectoryName -Filter 'root.epk' -ErrorAction SilentlyContinue | Select-Object -First 1
  $eixSha = (Get-FileHash $packEix.FullName -Algorithm SHA256).Hash.Substring(0,16)
  $epkSha = "-"
  $epkLen = 0
  if ($packEpk) { $epkSha = (Get-FileHash $packEpk.FullName -Algorithm SHA256).Hash.Substring(0,16); $epkLen = $packEpk.Length }
  L ("installed pair at launch: root.eix=" + $packEix.Length + " sha=" + $eixSha + " root.epk=" + $epkLen + " sha=" + $epkSha)
} else { L "installed pair at launch: no root.eix found" }
Shot "00-desktop-before"
$proc = Start-Process -FilePath $exe.FullName -WorkingDirectory $workdir -PassThru
L ("started pid=" + $proc.Id)
$deadline = (Get-Date).AddSeconds(75)
$hwnd = 0
while ((Get-Date) -lt $deadline) {
  Start-Sleep -Seconds 3
  $proc.Refresh()
  if ($proc.HasExited) { L ("process exited early, code=" + $proc.ExitCode); break }
  if ($proc.MainWindowHandle -ne 0) { $hwnd = $proc.MainWindowHandle; break }
}
L ("main window handle=" + $hwnd)
$script:gameHwnd = $hwnd
Get-Process -Id $proc.Id -ErrorAction SilentlyContinue | ForEach-Object { L ("window title='" + $_.MainWindowTitle + "' responding=" + $_.Responding) }
Start-Sleep -Seconds 6
Shot "01-after-launch"
# the client's own error log: a pack pair from another build shows up here, not in any exit code
$syserr = Get-ChildItem -Recurse -File $workdir -Filter 'syserr*' -ErrorAction SilentlyContinue | Select-Object -First 3
if ($syserr) {
  foreach ($se in $syserr) {
    L ("syserr: " + $se.FullName + " size=" + $se.Length)
    Get-Content $se.FullName -ErrorAction SilentlyContinue | Select-Object -Last 25 | ForEach-Object { L ("  syserr| " + $_) }
  }
  $allErr = (($syserr | ForEach-Object { Get-Content $_.FullName -ErrorAction SilentlyContinue }) -join "`n")
  if ($allErr -match 'LZObject') { L "DIAGNOSIS: LZObject: key incorrect - the pack pair does not match this client build (not a login or server problem)" }
  if ($allErr -match 'RunMain Error') { L "DIAGNOSIS: RunMain Error - the client gave up during startup" }
} else { L "no syserr file found next to the client" }

Add-Type @"
using System;
using System.Runtime.InteropServices;
public class Win {
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] public static extern bool MoveWindow(IntPtr h, int x, int y, int w, int hh, bool repaint);
  [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h, ref RECT r);
  [DllImport("user32.dll")] public static extern bool ClientToScreen(IntPtr h, ref POINT p);
  [StructLayout(LayoutKind.Sequential)] public struct POINT { public int X, Y; }
  [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h, int c);
  [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
  [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
  [DllImport("user32.dll")] public static extern void mouse_event(uint f, uint dx, uint dy, uint d, IntPtr e);
  [StructLayout(LayoutKind.Sequential)] public struct RECT { public int Left, Top, Right, Bottom; }
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, ref RECT r);
}
"@
Add-Type @"
using System;
using System.Runtime.InteropServices;
public class Kbd {
  [StructLayout(LayoutKind.Sequential)]
  public struct KEYBDINPUT { public ushort wVk; public ushort wScan; public uint dwFlags; public uint time; public IntPtr dwExtraInfo; }
  [StructLayout(LayoutKind.Explicit, Size=40)]
  public struct INPUT { [FieldOffset(0)] public uint type; [FieldOffset(8)] public KEYBDINPUT ki; }
  [DllImport("user32.dll", SetLastError=true)] public static extern uint SendInput(uint n, INPUT[] p, int cb);
  [DllImport("user32.dll")] public static extern short VkKeyScanA(byte ch);
  [DllImport("user32.dll")] public static extern uint MapVirtualKey(uint code, uint mapType);
  public static void Type(string s) {
    foreach (char c in s) {
      short vk = VkKeyScanA((byte)c);
      int v = vk & 0xff;
      bool shift = (((vk >> 8) & 0x01) != 0);
      uint scan = MapVirtualKey((uint)v, 0);
      // Characters that need Shift (underscore, capitals, colon) lost the modifier and
      // arrived as their unshifted key - "/mob_ld" reached the server as "/mob-ld". Hold
      // Shift around any character whose VkKeyScan says it needs it.
      if (shift) {
        INPUT[] sd = new INPUT[1];
        sd[0].type = 1; sd[0].ki.wVk = 0x10;
        SendInput(1, sd, Marshal.SizeOf(typeof(INPUT)));
        System.Threading.Thread.Sleep(25);
      }
      INPUT[] a = new INPUT[2];
      a[0].type = 1; a[0].ki.wScan = (ushort)scan; a[0].ki.dwFlags = 0x0008;
      a[1].type = 1; a[1].ki.wScan = (ushort)scan; a[1].ki.dwFlags = 0x0008 | 0x0002;
      SendInput(2, a, Marshal.SizeOf(typeof(INPUT)));
      if (shift) {
        INPUT[] su = new INPUT[1];
        su[0].type = 1; su[0].ki.wVk = 0x10; su[0].ki.dwFlags = 0x0002;
        SendInput(1, su, Marshal.SizeOf(typeof(INPUT)));
      }
      System.Threading.Thread.Sleep(60);
    }
  }
  public static void Key(ushort vk) {
    INPUT[] a = new INPUT[2];
    a[0].type = 1; a[0].ki.wVk = vk; a[0].ki.dwFlags = 0;
    a[1].type = 1; a[1].ki.wVk = vk; a[1].ki.dwFlags = 0x0002;
    SendInput(2, a, Marshal.SizeOf(typeof(INPUT)));
  }
}
"@

# the runner's console sits beside the client and lands in every desktop screenshot;
# minimize every console window we can see (the script's own process has no window of
# its own under WindowsTerminal, so look for the terminal hosts by name)
try {
  $cons = Get-Process -ErrorAction SilentlyContinue | Where-Object { $_.MainWindowHandle -ne 0 -and $_.ProcessName -match 'WindowsTerminal|conhost|OpenConsole' }
  foreach ($c in $cons) {
    [Win]::ShowWindow($c.MainWindowHandle, 6) | Out-Null
    L ("minimized console window: " + $c.ProcessName + " pid=" + $c.Id)
    Start-Sleep -Milliseconds 300
  }
  if (-not $cons) { L "no console window found to minimize" }
} catch { L ("console minimize failed: " + $_.Exception.Message) }

# Pin the window. Its size and position drift between runs (the client is DPI-scaled
# and Windows places it), and every coordinate we have assumes one fixed geometry: a
# 30px drift is the difference between hitting the character button and hitting the
# chat gear. MoveWindow to a known rect and log what the client actually got, so the
# frames and the click map describe the same window every run.
try {
  [Win]::ShowWindow($hwnd, 9) | Out-Null
  Start-Sleep -Milliseconds 400
  [Win]::MoveWindow($hwnd, 0, 0, 816, 639, $true) | Out-Null
  Start-Sleep -Milliseconds 1200
  $pr = New-Object 'Win+RECT'
  [Win]::GetWindowRect($hwnd, [ref]$pr) | Out-Null
  $cr = New-Object 'Win+RECT'
  [Win]::GetClientRect($hwnd, [ref]$cr) | Out-Null
  $cp = New-Object 'Win+POINT'
  $cp.X = 0; $cp.Y = 0
  [Win]::ClientToScreen($hwnd, [ref]$cp) | Out-Null
  L ("window pinned: rect=" + $pr.Left + "," + $pr.Top + " " + ($pr.Right - $pr.Left) + "x" + ($pr.Bottom - $pr.Top) + " client=" + ($cr.Right - $cr.Left) + "x" + ($cr.Bottom - $cr.Top) + " clientorigin=" + $cp.X + "," + $cp.Y)
} catch { L ("window pin failed: " + $_.Exception.Message) }

function ClickAt([int]$x, [int]$y) {
  [Win]::SetCursorPos($x, $y) | Out-Null
  Start-Sleep -Milliseconds 150
  [Win]::mouse_event(0x0002, 0, 0, 0, [IntPtr]::Zero)
  Start-Sleep -Milliseconds 80
  [Win]::mouse_event(0x0004, 0, 0, 0, [IntPtr]::Zero)
  Start-Sleep -Milliseconds 250
}

function RightClickAt([int]$x, [int]$y) {
  [Win]::SetCursorPos($x, $y) | Out-Null
  Start-Sleep -Milliseconds 150
  [Win]::mouse_event(0x0008, 0, 0, 0, [IntPtr]::Zero)
  Start-Sleep -Milliseconds 90
  [Win]::mouse_event(0x0010, 0, 0, 0, [IntPtr]::Zero)
  Start-Sleep -Milliseconds 200
}

function RightHold([int]$x, [int]$y, [int]$ms) {
  [Win]::SetCursorPos($x, $y) | Out-Null
  Start-Sleep -Milliseconds 150
  [Win]::mouse_event(0x0008, 0, 0, 0, [IntPtr]::Zero)
  Start-Sleep -Milliseconds $ms
  [Win]::mouse_event(0x0010, 0, 0, 0, [IntPtr]::Zero)
  Start-Sleep -Milliseconds 200
}
if ($Lang -ne "") {
  # Runs here, not right after launch: ClickAt and the mouse helpers are defined above
  # this point and PowerShell needs them before they are called.
  Start-Sleep -Seconds 3
  Shot "01b-login-lang-dialog"
  # the client boots into the server-select dialog. Its OK button sits at 517,519 only
  # while the UI is Turkish: the Arabic layout mirrors the dialog and puts it on the
  # left, so the Turkish click hits nothing and the dialog stays open forever.
  L "closing the server-select dialog with the mirrored (Arabic) OK button at 293,520"
  ClickAt 293 520
  Start-Sleep -Seconds 4
  Shot "01c-login-lang"
  Start-Sleep -Seconds 2
  Shot "01d-login-lang"
}

Step "login"
if ($Mode -eq 'login' -and $AccountId -ne "") {
  Add-Type -AssemblyName System.Windows.Forms
  $proc.Refresh()
  $h = $proc.MainWindowHandle
  [Win]::ShowWindow($h, 9) | Out-Null
  [Win]::SetForegroundWindow($h) | Out-Null
  Start-Sleep -Milliseconds 500
  Start-Sleep -Seconds 2
  L ("foreground=" + [Win]::GetForegroundWindow() + " target=" + $h)
  Shot "03-before-login"
  # the login window sits centred: click the id field, type, tab, type, enter
  $b = [System.Windows.Forms.SystemInformation]::VirtualScreen
  $cx = [int]($b.Width / 2); $cy = [int]($b.Height / 2)
  # server select: click the OK ("Tamam") button, then wait for the login box
  ClickAt 517 519
  Start-Sleep -Seconds 6
  Shot "03a-after-server-ok"
  # one click, then keyboard only: in loginwindow.py the ID field's Return moves focus
  # to the password field and the password's Return fires Login. Fewer blind clicks,
  # and no way to press "connect" with an empty field (which is what the client's own
  # "ID not entered" dialog was reporting).
  ClickAt 405 249
  Start-Sleep -Milliseconds 900
  [Kbd]::Type($AccountId)
  Start-Sleep -Milliseconds 500
  [Kbd]::Key(0x0D)
  Start-Sleep -Milliseconds 700
  [Kbd]::Type($AccountPw)
  Start-Sleep -Milliseconds 500
  Shot "04-typed-credentials"
  [Kbd]::Key(0x0D)
  Start-Sleep -Milliseconds 800
  Start-Sleep -Seconds 2
  try {
    $conns = Get-NetTCPConnection -OwningProcess $proc.Id -ErrorAction SilentlyContinue | Where-Object { $_.RemoteAddress -ne '0.0.0.0' }
    if ($conns) { $conns | ForEach-Object { L ("client socket: dials_our_address=" + ($_.RemoteAddress -eq $ServerIp) + " port_offset_from_login=" + ([int]$_.RemotePort - [int]$LoginPort) + " state=" + $_.State) } }
    else { L "client opened no TCP connection after clicking connect" }
  } catch { L ("socket check failed: " + $_.Exception.Message) }
  Start-Sleep -Seconds 1
  Shot "05a-connecting-3s"
  Start-Sleep -Seconds 3
  Shot "05b-connecting-6s"
  Start-Sleep -Seconds 4
  Shot "05c-connecting-10s"
  # The character-select screen: capture it before Enter picks the default slot. Two
  # testers need this frame (the playbook agent to measure a slot for its creation run,
  # the basics tester to know which slot to click), and a shot: step cannot reach it
  # because steps only run once the character is already in the world.
  Start-Sleep -Milliseconds 1200
  Shot "05d-select"
  Start-Sleep -Milliseconds 1500
  Shot "05e-select"

  # character select: slot 1 is what Enter already picks. Other slots need the
  # select screen's own coordinates, which are only known once a run has reached it
  # and a frame has been measured - never guessed.
  # The select screen mirrors with the UI language: in Turkish the character list is on
  # the LEFT (x~163) and in Arabic on the RIGHT (x~690). Run 52867189582 clicked 690,316
  # in Turkish and landed on the description panel, so the client entered the default
  # slot instead of AgentOne - both layouts are measured from real frames now.
  # The Arabic panel sits lower than the Turkish one: measured from the Arabic select
  # frame of run 52875712489, AgentOne's row is centred on y=307 and AgentTwo's on y=350,
  # while the Turkish list starts at 273. Using the Turkish y on the Arabic screen
  # clicked above row 1 and left the client on whatever character it remembered.
  $slotX = 163
  $slotY = @(273,316,360,403)
  if ($Lang -eq 'ae') { $slotX = 690; $slotY = @(307,350,393,436) }
  $slotXY = @{}
  for ($i = 1; $i -le 4; $i++) { $slotXY[$i] = @($slotX, $slotY[$i - 1]) }
  if ($CharacterSlot -ge 1) {
    $xy = $slotXY[$CharacterSlot]
    if ($xy -and $xy[0] -ne 0) { L ("clicking character slot " + $CharacterSlot + " at " + $xy[0] + "," + $xy[1]); ClickAt $xy[0] $xy[1]; Start-Sleep -Milliseconds 800 }
    else { L ("character slot " + $CharacterSlot + " requested but its select-screen coordinates are not known yet - entering with the default slot") }
  }
  [Kbd]::Key(0x0D)
  Start-Sleep -Seconds 8
  Shot "06-after-start"
  Start-Sleep -Seconds 8
  Shot "07-later"
  Start-Sleep -Seconds 10
  Shot "08-last"
  L ("hasExited after login attempt=" + $proc.HasExited)
  if ($Respawn -eq 1) {
    # The character stays dead between runs until someone answers the resurrection dialog:
    # basics-5 filmed a corpse for a whole run because of it. Click the SECOND option,
    # "Şehirde yeniden başla" (restart in town) at 160,140: town is a safe zone, so the
    # character is not left standing next to whatever killed it.
    L "respawn: clicking restart-in-town in case the character is dead"
    [Win]::SetForegroundWindow($proc.MainWindowHandle) | Out-Null
    Start-Sleep -Milliseconds 400
    # The resurrection dialog does not appear until the map has fully loaded, which is
    # roughly 30s after login (run 52856202934 clicked once at +5s and missed it: the
    # dialog was visible in 09-world-a, after the click). Click repeatedly across a
    # 35s window instead: the first click that lands on the dialog revives the
    # character, later clicks just walk it a few steps in town.
    for ($i = 1; $i -le 7; $i++) {
      ClickAt 160 140
      Start-Sleep -Seconds 3
      Shot ("08b-respawn-" + $i)
      Start-Sleep -Seconds 2
    }
    Shot "08c-respawn"
  }

  # frame counter: grab a small patch of the client window in a tight loop and
  # count how many times its pixels change. The sampler runs far faster than the
  # client can draw, so the change count is the client's own frame rate (a lower
  # bound if the sampler ever falls behind). Two patches, so a static corner
  # cannot fake a number.
  Add-Type -AssemblyName System.Drawing
  function Measure-Frames([int]$px, [int]$py, [int]$secs, [string]$tag) {
    $w = 96; $hh = 96
    $bmp2 = New-Object System.Drawing.Bitmap $w, $hh
    $g2 = [System.Drawing.Graphics]::FromImage($bmp2)
    $rect = New-Object System.Drawing.Rectangle 0, 0, $w, $hh
    $prev = New-Object byte[] ($w * 4 * $hh)
    $bytes = New-Object byte[] ($w * 4 * $hh)
    $frames = 0; $samples = 0
    $gaps = New-Object System.Collections.ArrayList
    $proc.Refresh(); $cpu0 = $proc.TotalProcessorTime.TotalSeconds
    $sw2 = [Diagnostics.Stopwatch]::StartNew()
    $lastChange = 0.0
    while ($sw2.Elapsed.TotalSeconds -lt $secs) {
      $g2.CopyFromScreen($px, $py, 0, 0, $bmp2.Size)
      $data = $bmp2.LockBits($rect, [System.Drawing.Imaging.ImageLockMode]::ReadOnly, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
      [System.Runtime.InteropServices.Marshal]::Copy($data.Scan0, $bytes, 0, $bytes.Length)
      $bmp2.UnlockBits($data)
      $samples++
      $diff = $false
      for ($k = 0; $k -lt $bytes.Length; $k += 29) { if ($bytes[$k] -ne $prev[$k]) { $diff = $true; break } }
      if ($diff) {
        $frames++
        $now = $sw2.Elapsed.TotalSeconds
        if ($frames -gt 1) { [void]$gaps.Add($now - $lastChange) }
        $lastChange = $now
        [Array]::Copy($bytes, $prev, $bytes.Length)
      }
    }
    $sw2.Stop()
    $g2.Dispose(); $bmp2.Dispose()
    $proc.Refresh(); $cpu1 = $proc.TotalProcessorTime.TotalSeconds
    $el = $sw2.Elapsed.TotalSeconds
    if ($el -le 0) { $el = 0.001 }
    $gapTxt = "n/a"
    if ($gaps.Count -gt 0) {
      $sorted = $gaps | Sort-Object
      $med = $sorted[[int]($sorted.Count / 2)]
      $gapTxt = "median_gap_ms=" + [math]::Round($med * 1000, 1) + " min=" + [math]::Round($sorted[0] * 1000, 1) + " max=" + [math]::Round($sorted[$sorted.Count - 1] * 1000, 1)
    }
    L ("frame counter " + $tag + ": samples=" + $samples + " changes=" + $frames + " seconds=" + [math]::Round($el, 2) + " updates_per_second=" + [math]::Round($frames / $el, 1) + " sampler_rate=" + [math]::Round($samples / $el, 1) + " " + $gapTxt + " client_cpu_pct_of_one_core=" + [math]::Round(100 * ($cpu1 - $cpu0) / $el, 1))
  }
  Measure-Frames 200 200 8 "idle-200,200"
  Measure-Frames 480 360 8 "idle-480,360"
  [Kbd]::Key(0x27)
  Start-Sleep -Milliseconds 300
  Measure-Frames 200 200 6 "walking-200,200"
  [Kbd]::Key(0x25)
  Start-Sleep -Milliseconds 300
  Shot "09-world-a"
  Start-Sleep -Milliseconds 400
  Shot "10-world-b"
  Start-Sleep -Milliseconds 400
  Shot "11-world-c"

  # chat commands: Enter opens the chat line, type, Enter sends
  if ($ChatCommands) {
    # if the client reset to the login window, typing a command lands in the login box
    # and the client answers with its own "ID not entered" dialog. Check the game socket
    # first and refuse to type into a login screen.
    # This guard used to filter on the configured game port, so a client that entered the
    # world on any other channel looked like "reset to login" and every command was thrown
    # away. Now: any established socket to the server that is not the login port counts as
    # the world; the whole socket table is logged either way; and if nothing shows up, take
    # a frame and still try the command, because a wasted command costs less than a run.
    function Get-WorldSockets {
      try { return @(Get-NetTCPConnection -OwningProcess $proc.Id -ErrorAction SilentlyContinue | Where-Object { $_.RemoteAddress -eq $ServerIp -and $_.RemotePort -ne [int]$LoginPort }) }
      catch { return @() }
    }
    $socks = Get-WorldSockets
    foreach ($sk in $socks) { L ("client socket now: remote_port=" + $sk.RemotePort + " offset_from_login=" + ([int]$sk.RemotePort - [int]$LoginPort) + " state=" + $sk.State) }
    $worldUp = ($socks | Where-Object { $_.RemotePort -ne [int]$LoginPort }).Count -gt 0
    if (-not $worldUp) {
      L "no socket to the server besides the login port; taking a frame before deciding"
      Shot "11b-before-commands"
      Start-Sleep -Seconds 3
      $socks = Get-WorldSockets
      $worldUp = ($socks | Where-Object { $_.RemotePort -ne [int]$LoginPort }).Count -gt 0
      L ("second look: worldUp=" + $worldUp + " sockets=" + $socks.Count)
    }
    $n = 0
    foreach ($cmd in ($ChatCommands -split ';')) {
      if (-not $worldUp -and $n -eq 0) { L "no game socket seen: attempting the commands anyway (a wasted command beats a wasted run)" }
      if (-not $cmd.Trim()) { continue }
      $n++
      $proc.Refresh()
      if ($proc.HasExited) { L ("client exited before chat command " + $cmd); break }
      [Win]::SetForegroundWindow($proc.MainWindowHandle) | Out-Null
      Start-Sleep -Milliseconds 300
      # keys only reach the client when it has the foreground: click the title bar, never
      # the world (a ground click walks the character) and never Esc (it opens the menu).
      ClickAt 300 15
      Start-Sleep -Milliseconds 250
      [Kbd]::Key(0x0D)
      Start-Sleep -Milliseconds 600
      [Kbd]::Type($cmd.Trim())
      Start-Sleep -Milliseconds 500
      [Kbd]::Key(0x0D)
      L ("sent chat command: " + $cmd.Trim())
      Start-Sleep -Seconds 3
      Shot ("12-cmd-" + $n)
      Start-Sleep -Seconds 3
      Shot ("13-cmd-" + $n + "-later")
    }
    Start-Sleep -Seconds 4
    Shot "14-after-commands"
    Start-Sleep -Seconds 5
    Shot "15-after-commands-later"
  }

  if ($Film -ge 1) {
    # Real motion, not stills: hold the walk and capture on a cadence, swing the camera,
    # then attack repeatedly and capture the swing. Each frame is a full desktop grab, so
    # the cadence below is roughly 2-3 frames a second - enough to cut a few seconds.
    Step "film"
    $proc.Refresh()
    if ($proc.HasExited) { L "film: client exited before filming" } else {
      [Win]::SetForegroundWindow($proc.MainWindowHandle) | Out-Null
      Start-Sleep -Milliseconds 800
      Shot "film-00-start"
      $walkCount = 8; $walkGap = 200; $hitCount = 6
      if ($Film -eq 2) { $walkCount = 40; $walkGap = 320; $hitCount = 10 }
      if ($Film -eq 3) { $walkCount = 60; $walkGap = 350; $hitCount = 10 }
      if ($Film -ge 4) { $walkCount = 50; $walkGap = 320; $hitCount = 10 }
      L ("film: walking forward with the left button held (" + $walkCount + " frames)")
      [Win]::SetCursorPos(400, 300) | Out-Null
      Start-Sleep -Milliseconds 250
      [Win]::mouse_event(0x0002, 0, 0, 0, [IntPtr]::Zero)
      # holding the button only walks the character to the cursor, and the cursor sits
      # right in front of it - that is why film=3 barely moved. film=4 re-clicks a point
      # far up the screen every other frame so the character keeps walking.
      for ($i = 1; $i -le $walkCount; $i++) {
        if ($Film -ge 4 -and ($i % 2 -eq 1)) { ClickAt 400 160 }
        Start-Sleep -Milliseconds $walkGap
        Shot ("film-01-walk-" + ("{0:d2}" -f $i))
      }
      [Win]::mouse_event(0x0004, 0, 0, 0, [IntPtr]::Zero)
      Start-Sleep -Milliseconds 400
      L "film: swinging the camera with the right button held"
      [Win]::SetCursorPos(400, 340) | Out-Null
      Start-Sleep -Milliseconds 250
      [Win]::mouse_event(0x0008, 0, 0, 0, [IntPtr]::Zero)
      for ($i = 1; $i -le 6; $i++) { Start-Sleep -Milliseconds 220; Shot ("film-02-turn-" + ("{0:d2}" -f $i)) }
      [Win]::mouse_event(0x0010, 0, 0, 0, [IntPtr]::Zero)
      Start-Sleep -Milliseconds 400
      L ("film: attacking with space (" + $hitCount + " swings)")
      ClickAt 300 15
      Start-Sleep -Milliseconds 250
      for ($i = 1; $i -le $hitCount; $i++) {
        [Kbd]::Key(0x20)
        Start-Sleep -Milliseconds 150
        Shot ("film-03-hit-" + ("{0:d2}" -f $i) + "-a")
        Start-Sleep -Milliseconds 300
        Shot ("film-03-hit-" + ("{0:d2}" -f $i) + "-b")
      }
      if ($Film -ge 2) {
        L "film: second walk leg, uphill"
        [Win]::SetCursorPos(400, 220) | Out-Null
        Start-Sleep -Milliseconds 250
        [Win]::mouse_event(0x0002, 0, 0, 0, [IntPtr]::Zero)
        $leg2 = 25; if ($Film -ge 3) { $leg2 = 30 }
        for ($i = 1; $i -le $leg2; $i++) { Start-Sleep -Milliseconds 350; Shot ("film-04-walk2-" + ("{0:d2}" -f $i)) }
        [Win]::mouse_event(0x0004, 0, 0, 0, [IntPtr]::Zero)
        for ($i = 1; $i -le 5; $i++) { [Kbd]::Key(0x20); Start-Sleep -Milliseconds 250; Shot ("film-05-hit2-" + ("{0:d2}" -f $i)) }
      }
      L "film: done"
      Start-Sleep -Milliseconds 500
      Shot "film-09-end"
    }
  }
} else { L ("login skipped: mode=" + $Mode + " account='" + $AccountId + "'") }

function CloseOverlays([string]$tag) {
  # Esc closes the topmost dialog, or the chat line if one is open; with nothing open
  # the first Esc raises the client's own system menu and the second closes it, so the
  # pair is a no-op. Both frames are kept: if a dialog was up before, the postclose
  # frame shows whether it went away.
  Shot ($tag + "-preclose")
  [Kbd]::Key(0x1B)
  Start-Sleep -Milliseconds 600
  [Kbd]::Key(0x1B)
  Start-Sleep -Milliseconds 600
  Shot ($tag + "-postclose")
  L ($tag + " close: Esc twice, compare the preclose and postclose frames")
}

Step "actions"
# if the client reset to the login window, clicks and chat land nowhere useful and a
# typed command produces the client's own "ID not entered" dialog. Check the game
# socket first, record it, and stop the step list rather than pretending to test.
$worldUp = $true
try {
  $connAll = Get-NetTCPConnection -OwningProcess $proc.Id -ErrorAction SilentlyContinue | Where-Object { $_.State -eq 'Established' }
  foreach ($c in $connAll) { L ("socket: remote=" + (Mask $c.RemoteAddress) + " port=" + $c.RemotePort + " state=" + $c.State) }
  $connW = $connAll | Where-Object { $_.RemoteAddress -eq $ServerIp }
  if (-not $connW) { $worldUp = $false }
} catch { }
L ("world socket established=" + $worldUp + " (any established connection to the server address counts; login port=" + $LoginPort + " game port=" + $GamePort + ")")
if (-not $worldUp) {
  Shot "s00-not-in-world"
  L "NOT IN WORLD: the client has no established connection to the game port, so the step list was not run"
}
# clear whatever the client opened on its own (welcome dialogs, a chat window, the
# system menu) before the first world click, so a run never starts on top of a dialog
if ($worldUp) {
  [Win]::SetForegroundWindow($proc.MainWindowHandle) | Out-Null
  Start-Sleep -Milliseconds 300
  CloseOverlays "s00"
}
$stepIdx = 0
foreach ($a in ($Steps -split ';')) {
  $a = $a.Trim()
  if (-not $a) { continue }
  if (-not $worldUp) { break }
  $stepIdx++
  $proc.Refresh()
  if ($proc.HasExited) { L ("client exited before step " + $a); break }
  [Win]::SetForegroundWindow($proc.MainWindowHandle) | Out-Null
  Start-Sleep -Milliseconds 250
  # keyboard focus: click the window's title bar (chrome, not the game area) so the
  # next keystroke reaches the client. No Esc here on purpose - in this client Esc with
  # no chat line open raises the system menu, which would swallow the following click.
  ClickAt 300 15
  Start-Sleep -Milliseconds 250
  $tag = ("s{0:d2}" -f $stepIdx)
  if ($a -like 'cmd:*') {
    $c = $a.Substring(4).Trim()
    # which window has the keyboard: if this is not the client, every keystroke below
    # goes somewhere else and the command silently never runs
    L ($tag + " foreground=" + [Win]::GetForegroundWindow() + " game=" + $proc.MainWindowHandle)
    if ([Win]::GetForegroundWindow() -ne $proc.MainWindowHandle) {
      [Win]::SetForegroundWindow($proc.MainWindowHandle) | Out-Null
      Start-Sleep -Milliseconds 500
      L ($tag + " refocus: foreground now " + [Win]::GetForegroundWindow())
    }
    [Kbd]::Key(0x0D)
    Start-Sleep -Milliseconds 700
    [Kbd]::Type($c)
    Start-Sleep -Milliseconds 500
    # the chat line should show the text at this point; this frame is the evidence that
    # the keystrokes reached the client at all
    Shot ($tag + "-typed")
    [Kbd]::Key(0x0D)
    L ($tag + " chat command: " + $c)
    Start-Sleep -Seconds 2
    Shot ($tag + "-a")
    Start-Sleep -Seconds 3
    Shot ($tag + "-b")
    # Esc right after a command closes the chat line it was typed into, and with the
    # line open it does nothing else. Without this the next key: step types a bare
    # letter into chat instead of acting as a shortcut.
    [Kbd]::Key(0x1B)
    Start-Sleep -Milliseconds 400
    L ($tag + " esc to close the chat line")
  } elseif ($a -like 'close:*' -or $a -eq 'close') {
    CloseOverlays $tag
  } elseif ($a -like 'toggle:*') {
    # click a HUD icon, frame it, click the same icon again: in this client Esc does not
    # close a HUD window, but its own button does, and that is the only reliable close.
    $nums = $a.Substring(7).Split(',')
    $x = [int]$nums[0]; $y = [int]$nums[1]
    ClickAt $x $y
    Start-Sleep -Milliseconds 900
    Shot ($tag + "-opened")
    ClickAt $x $y
    Start-Sleep -Milliseconds 900
    Shot ($tag + "-closed")
    L ($tag + " toggle " + $x + "," + $y + ": clicked twice with a frame after each")
  } elseif ($a -like 'lclick:*' -or $a -like 'rclick:*' -or $a -like 'rhold:*') {
    $parts = $a.Split(':')
    $kind = $parts[0]
    $nums = $parts[1].Split(',')
    $x = [int]$nums[0]
    $y = [int]$nums[1]
    if ($kind -eq 'lclick') {
      ClickAt $x $y
      L ($tag + " left click at " + $x + "," + $y)
    } elseif ($kind -eq 'rclick') {
      RightClickAt $x $y
      L ($tag + " right click at " + $x + "," + $y)
    } else {
      $ms = 3000
      if ($nums.Count -gt 2) { $ms = [int]$nums[2] }
      RightHold $x $y $ms
      L ($tag + " right hold at " + $x + "," + $y + " for " + $ms + "ms")
    }
    Start-Sleep -Milliseconds 600
    Shot ($tag + "-a")
    Start-Sleep -Seconds 2
    Shot ($tag + "-b")
  } elseif ($a -like 'key:*') {
    $vk = [Convert]::ToInt32($a.Substring(4), 16)
    [Kbd]::Key([uint16]$vk)
    L ($tag + " key 0x" + $vk.ToString("X2"))
    Start-Sleep -Milliseconds 700
    Shot ($tag + "-a")
    Start-Sleep -Seconds 1
    Shot ($tag + "-b")
  } elseif ($a -like 'type:*') {
    # type:<text> types without the Enter that cmd: wraps around it, so a step list can
    # fill a form field (character name on the create screen, a mail subject, a guild
    # name) and leave the field open for the next step.
    $t = $a.Substring(5)
    [Kbd]::Type($t)
    L ($tag + " typed: " + $t)
    Start-Sleep -Milliseconds 500
    Shot ($tag + "-a")
    Start-Sleep -Seconds 1
    Shot ($tag + "-b")
  } elseif ($a -like 'wait:*') {
    $ms = [int]$a.Substring(5)
    Start-Sleep -Milliseconds $ms
    L ($tag + " wait " + $ms + "ms")
  } elseif ($a -like 'shot:*') {
    Shot ($tag + "-" + $a.Substring(5))
  } else {
    L ($tag + " unknown step: " + $a)
  }
}
L ("actions done, client exited=" + $proc.HasExited)

Step "presentmon sample"
if ($SampleSeconds -gt 0) {
$pm = Join-Path $env:RUNNER_TEMP 'PresentMon.exe'
try {
  curl.exe -L --fail --silent --show-error -o $pm "https://github.com/GameTechDev/PresentMon/releases/download/v2.6.1/PresentMon-2.6.1-x64.exe"
  if ((Test-Path $pm) -and ((Get-Item $pm).Length -gt 500000)) {
    $csv = Join-Path $env:RUNNER_TEMP 'pm.csv'
    $pname = [System.IO.Path]::GetFileNameWithoutExtension($exe.Name)
    L ("presentmon capturing process=" + $pname + " for " + $SampleSeconds + "s")
    $pmp = Start-Process -FilePath $pm -ArgumentList @('--process_name', $pname, '--output_file', $csv, '--timed', "$SampleSeconds") -PassThru -NoNewWindow
    if (-not $pmp.WaitForExit(($SampleSeconds + 45) * 1000)) {
      L "presentmon did not exit in time, killing it"
      try { $pmp.Kill() } catch {}
    }
    Start-Sleep -Seconds 4
    $found = Get-ChildItem $env:RUNNER_TEMP -Filter *.csv -ErrorAction SilentlyContinue | Sort-Object LastWriteTime -Descending | Select-Object -First 1
    if (-not (Test-Path $csv) -and $found) { Copy-Item $found.FullName $csv -Force; L ("picked up csv " + $found.Name) }
    if (Test-Path $csv) {
      $rows = Import-Csv $csv
      L ("csv rows=" + $rows.Count)
      if ($rows.Count -gt 5) {
        $ms = $rows | ForEach-Object { [double]$_.msBetweenPresents } | Where-Object { $_ -gt 0 }
        if ($ms.Count -gt 5) {
          $avg = ($ms | Measure-Object -Average).Average
          $sorted = $ms | Sort-Object
          $p95 = $sorted[[int]($sorted.Count * 0.95) - 1]
          L ("FPS avg=" + [math]::Round(1000/$avg,2) + " over " + $ms.Count + " frames; avg_ms=" + [math]::Round($avg,2) + "; p95_ms=" + [math]::Round($p95,2) + "; min_ms=" + [math]::Round($sorted[0],2))
        } else { L "not enough frames captured" }
        $rows | Select-Object -First 3 | ForEach-Object { L ("head: " + $_.TimeInSeconds + " " + $_.msBetweenPresents) }
      } else { L "presentmon produced no frames (process may not be presenting)" }
    } else { L "presentmon wrote no csv" }
  } else { L "presentmon download failed" }
} catch { L ("presentmon step error: " + $_.Exception.Message) }

}

Step "post-run state"
Shot "02-after-sample"
$proc.Refresh()
L ("hasExited=" + $proc.HasExited)
Get-Process | Where-Object { $_.MainWindowTitle } | ForEach-Object { L ("window: " + $_.ProcessName + " | " + $_.MainWindowTitle) }
foreach ($f in @("syserr.txt","syslog.txt","log.txt")) {
  $p = Join-Path $workdir $f
  if (Test-Path $p) { L ("--- client " + $f); Get-Content $p -TotalCount 40 | ForEach-Object { L ("    " + $_) } }
}
$se = Get-ChildItem -Recurse -Directory $clientRoot -Filter 'syserr' -ErrorAction SilentlyContinue | Select-Object -First 1
if ($se) {
  $newest = Get-ChildItem -File $se.FullName | Sort-Object LastWriteTime -Descending | Select-Object -First 3
  foreach ($nf in $newest) {
    L ("--- newest syserr " + $nf.Name + " (" + $nf.Length + " bytes, " + $nf.LastWriteTime + ")")
    Get-Content $nf.FullName -TotalCount 60 | ForEach-Object { L ("    " + (Mask $_)) }
  }
} else { L "no syserr directory found" }
if (-not $proc.HasExited) { try { Stop-Process -Id $proc.Id -Force } catch {} ; L "client stopped" }

Step "publish"
$pub = Join-Path $env:RUNNER_TEMP 'pub'
if (Test-Path $pub) { Remove-Item -Recurse -Force $pub }
New-Item -ItemType Directory -Force -Path $pub | Out-Null
Set-Location $pub
$resultsBranch = "results"
if ($env:RESULTS_BRANCH) { $resultsBranch = $env:RESULTS_BRANCH.Trim() }
if ($resultsBranch -eq "results") { $resultsBranch = "results-" + $env:GITHUB_RUN_ID }
L ("results branch: " + $resultsBranch)
git init -q
git config user.email "actions@github.com"
git config user.name "client test"
git checkout -q -b $resultsBranch
New-Item -ItemType Directory -Force -Path 'out' | Out-Null
Copy-Item $rep 'out/report.txt' -Force
Get-ChildItem $shotDir -File -ErrorAction SilentlyContinue | ForEach-Object { Copy-Item $_.FullName ('out/' + $_.Name) -Force }
git add -A
git commit -q -m ("client test " + (Get-Date -Format o))
# auth: reuse the credential actions/checkout already put on the workspace repo.
# GITHUB_TOKEN is NOT an environment variable by default, so the old remote URL
# was "https://x-access-token:@github.com/..." and every push was rejected.
$auth = ""
try { $auth = (git -C $env:GITHUB_WORKSPACE config --get http.https://github.com/.extraheader) } catch { }
if ($auth) { git config http.https://github.com/.extraheader $auth }
elseif ($env:GITHUB_TOKEN) { git config http.https://github.com/.extraheader ("AUTHORIZATION: basic " + [Convert]::ToBase64String([Text.Encoding]::ASCII.GetBytes("x-access-token:" + $env:GITHUB_TOKEN))) }
else { L "publish: no git credential available from the checkout and no GITHUB_TOKEN" }
git remote add origin ("https://github.com/" + $env:GITHUB_REPOSITORY + ".git")
$pushOut = (git push -f origin $resultsBranch 2>&1 | Out-String)
L ("git push output: " + $pushOut.Trim())
if ($LASTEXITCODE -ne 0) {
  L ("PUBLISH FAILED rc=" + $LASTEXITCODE)
  Add-Content -Path $rep -Value ("PUBLISH FAILED rc=" + $LASTEXITCODE + " " + $pushOut)
  Copy-Item $rep 'out/report.txt' -Force
  L "done with a failed publish"
  exit 1
}
L ("pushed results to https://github.com/" + $env:GITHUB_REPOSITORY + "/tree/" + $resultsBranch + "/out")

L "done"
exit 0
