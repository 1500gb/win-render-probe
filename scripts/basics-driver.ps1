param(
  [Parameter(Mandatory=$true)][string]$ClientUrl,
  [string]$Mode = "recon",
  [string]$ServerIp = "",
  [string]$ServerName = "mt2ar",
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
  [int]$CharacterSlot = 0,
  [string]$Lang = "",
  [string]$ItemVnum = "on",
  [string]$Steps = ""
)
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'win-focus.ps1')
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
  # and would otherwise land in every frame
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
# char:<n> in the step list picks the character slot, so a run does not need a new
# workflow input (workflow files cannot be pushed with the contents-scope token).
# Coordinates are measured from real select frames: Turkish puts the character list on
# the LEFT at x=163, Arabic on the RIGHT at x=690.
if (-not $CharacterSlot -and $Steps -match '(?:^|;)\s*char:(\d)\s*(?:;|$)') {
  $CharacterSlot = [int]$Matches[1]
  $Steps = ($Steps -replace '(?:^|;)\s*char:\d\s*(?=;|$)', '').Trim(';')
  L ("character slot from steps: " + $CharacterSlot)
}
# card:<row> in the step list says which card row to click on the select screen. The
# card order is NOT fixed: the most recently played character is listed first, so the
# row for AgentOne is 1 on one run and 2 on the next. The caller reads it off the 05d
# frame and passes it, and 05e proves what was actually picked.
# lang:<code> picks the client's UI language from locale_list.txt (en, tr, ae, ...).
# Without it the run uses whatever loca.cfg the archive ships (Turkish on owsap).
# It has to be set before the pack step, which writes loca.cfg.
if ($Steps -match '(?:^|;)\s*lang:([A-Za-z]{2})\s*(?:;|$)') {
  $Lang = $Matches[1]
  $Steps = ($Steps -replace '(?:^|;)\s*lang:[A-Za-z]{2}\s*(?=;|$)', '').Trim(';')
  L ("ui language from steps: " + $Lang)
}
# pack:<name> makes the run rebuild the client pack from a test pair instead of the
# archive's own: packtest/<name>/root.eix and root.epk in this repository, fetched
# over raw.githubusercontent. Nothing else changes - the same rewrite and repack
# still run. No workflow input is needed, so a test pack can never leak into
# another tester's run: only the run whose step list carries the tag uses it.
if ($Steps -match '(?:^|;)\s*pack:([A-Za-z0-9_-]+)\s*(?:;|$)') {
  $packName = $Matches[1]
  $Steps = ($Steps -replace '(?:^|;)\s*pack:[A-Za-z0-9_-]+\s*(?=;|$)', '').Trim(';')
  $env:ROOT_PAIR_OVERRIDE = 'https://raw.githubusercontent.com/1500gb/win-render-probe/main/packtest/' + $packName + '/'
  L ("pack override from steps: " + $packName + " -> " + $env:ROOT_PAIR_OVERRIDE)
}
# dump:pml copies the archive's own packer (PackMakerLite + its config and helpers) into the
# evidence folder so it can be handed to the user, then exits.
$DumpPml = $false
if ($Steps -match '(?:^|;)\s*dump:pml\s*(?:;|$)') {
  $DumpPml = $true
  $Steps = ($Steps -replace '(?:^|;)\s*dump:pml\s*(?=;|$)', '').Trim(';')
  L "dump:pml requested from steps"
}
# dump:pack:<name> copies pack/<name>.eix and pack/<name>.epk into the evidence folder so the
# pack's own file list can be read offline instead of guessed.
$DumpPackName = $null
if ($Steps -match '(?:^|;)\s*dump:pack:([A-Za-z0-9_]+)\s*(?:;|$)') {
  $DumpPackName = $Matches[1]
  $Steps = ($Steps -replace '(?:^|;)\s*dump:pack:[A-Za-z0-9_]+\s*(?=;|$)', '').Trim(';')
  L ("dump:pack requested from steps: " + $DumpPackName)
}
# dump:packindex:<name> copies only pack/<name>.eix (a few KB) into the evidence folder and keeps
# going, so a run that is doing real work can also hand back a pack's own file list. The .eix index
# is read offline (packtest/eix.py: TEA with the EIX key + LZO1X), so the pack itself never has to
# be copied to answer "what is inside this pack".
$DumpPackIndexName = $null
if ($Steps -match '(?:^|;)\s*dump:packindex:([A-Za-z0-9_]+)\s*(?:;|$)') {
  $DumpPackIndexName = $Matches[1]
  $Steps = ($Steps -replace '(?:^|;)\s*dump:packindex:[A-Za-z0-9_]+\s*(?=;|$)', '').Trim(';')
  L ("dump:packindex requested from steps: " + $DumpPackIndexName)
}
# dump:pytree copies every python file the archive ships (loose Pack tree and the source Binary
# tree) into the evidence folder, so the scripts can be read and diffed offline instead of one
# dump run per file.
$DumpPyTree = $false
if ($Steps -match '(?:^|;)\s*dump:pytree\s*(?:;|$)') {
  $DumpPyTree = $true
  $Steps = ($Steps -replace '(?:^|;)\s*dump:pytree\s*(?=;|$)', '').Trim(';')
  L "dump:pytree requested from steps"
}
# dump:py:<file.py> prints that shipped python file from the pack tree (whole file, up to 400 lines)
# and exits, so a traceback line can be read instead of guessed at.
$DumpPyFile = $null
if ($Steps -match '(?:^|;)\s*dump:py:([A-Za-z0-9_.,]+)\s*(?:;|$)') {
  $DumpPyFile = $Matches[1]
  $Steps = ($Steps -replace '(?:^|;)\s*dump:py:[A-Za-z0-9_.,]+\s*(?=;|$)', '').Trim(';')
  L ("dump:py requested from steps: " + $DumpPyFile)
}
# dump:pyconsts prints every constant the archive's own client modules add to python, so the
# mirror can expose the same names with the same values instead of guessing.
$DumpPyConsts = $false
if ($Steps -match '(?:^|;)\s*dump:pyconsts\s*(?:;|$)') {
  $DumpPyConsts = $true
  $Steps = ($Steps -replace '(?:^|;)\s*dump:pyconsts\s*(?=;|$)', '').Trim(';')
  L "dump:pyconsts requested from steps"
}
# audit:pyapi lists the module functions the shipped python calls on the client modules, so the
# built exe can be checked for the ones it does not export.
$AuditPyApi = $false
if ($Steps -match '(?:^|;)\s*audit:pyapi\s*(?:;|$)') {
  $AuditPyApi = $true
  $Steps = ($Steps -replace '(?:^|;)\s*audit:pyapi\s*(?=;|$)', '').Trim(';')
  L "audit:pyapi requested from steps"
}
# dump:pysrc prints the client python around the line that raised, and every place the missing
# function name appears, so the C++ side can be given the function the shipped scripts expect.
$DumpPySrc = $false
if ($Steps -match '(?:^|;)\s*dump:pysrc\s*(?:;|$)') {
  $DumpPySrc = $true
  $Steps = ($Steps -replace '(?:^|;)\s*dump:pysrc\s*(?=;|$)', '').Trim(';')
  L "dump:pysrc requested from steps"
}
# probe:paths prints whether the candidate login/UI script paths exist, loose and packed, so a
# missing-file guess becomes a fact.
$ProbePaths = $false
if ($Steps -match '(?:^|;)\s*probe:paths\s*(?:;|$)') {
  $ProbePaths = $true
  $Steps = ($Steps -replace '(?:^|;)\s*probe:paths\s*(?=;|$)', '').Trim(';')
  L "probe:paths requested from steps"
}
# pair:repack rebuilds the root pack from the archive's loose root tree, overlays packtest/rootpatch
# on top of it and installs the result, so a python fix can ship without the archive's own key.
$PairRepack = $false
if ($Steps -match '(?:^|;)\s*pair:repack\s*(?:;|$)') {
  $PairRepack = $true
  $Steps = ($Steps -replace '(?:^|;)\s*pair:repack\s*(?=;|$)', '').Trim(';')
  L "pair:repack requested from steps"
}
# nopair keeps the archive's own root.eix/root.epk instead of installing the configured pair,
# so a run can tell whether the client reads the shipped packs or only our rebuilt pair.
$NoPair = $false
if ($Steps -match '(?:^|;)\s*nopair\s*(?:;|$)') {
  $NoPair = $true
  $Steps = ($Steps -replace '(?:^|;)\s*nopair\s*(?=;|$)', '').Trim(';')
  L "nopair requested from steps"
}
# dump:packkeys prints the pack-key material the archive carries (every ServiceDefs.h seed block,
# the packer config, any file naming the pack key symbol) plus the header bytes of the shipped
# root/locale packs, then exits. It touches nothing.
$DumpPackkeys = $false
if ($Steps -match '(?:^|;)\s*dump:packkeys\s*(?:;|$)') {
  $DumpPackkeys = $true
  $Steps = ($Steps -replace '(?:^|;)\s*dump:packkeys\s*(?=;|$)', '').Trim(';')
  L "dump:packkeys requested from steps"
}

# dump:eterpack copies the archive's own EterPack module (and the EterBase files it leans on)
# into the evidence folder so it can be diffed against the mirror, then exits.
$DumpEterpack = $false
if ($Steps -match '(?:^|;)\s*dump:eterpack\s*(?:;|$)') {
  $DumpEterpack = $true
  $Steps = ($Steps -replace '(?:^|;)\s*dump:eterpack\s*(?=;|$)', '').Trim(';')
  L "dump:eterpack requested from steps"
}
# build:owsap builds the client from the source the archive itself ships (Srcs\Client\M2Client.sln)
# instead of the mirror branch: that source is the one its packs and keys belong to, so the
# resulting exe should read the data without any key porting. The run ends after the build.
$BuildOwsap = $false
if ($Steps -match '(?:^|;)\s*build:owsap\s*(?:;|$)') {
  $BuildOwsap = $true
  $Steps = ($Steps -replace '(?:^|;)\s*build:owsap\s*(?=;|$)', '').Trim(';')
  L "build:owsap requested from steps"
}
# smoke:owsap builds the client from the archive's own source and then keeps going: the exe
# it produced is swapped in before launch, so the run can shoot the login screen with the
# client whose packs and keys are its own.
$SmokeOwsap = $false
if ($Steps -match '(?:^|;)\s*smoke:owsap\s*(?:;|$)') {
  $SmokeOwsap = $true
  $BuildOwsap = $true
  $SmokeBuilt = $true
  $Steps = ($Steps -replace '(?:^|;)\s*smoke:owsap\s*(?=;|$)', '').Trim(';')
  L "smoke:owsap requested from steps - build from the archive source, swap the exe in, launch"
}
# packkey:scan searches the archive's own packer and client binaries for the TEA key that
# owsap's packs were encrypted with, and exits. The oracle is the .eix index: its payload
# is a TEA-encrypted LZ object, so the right key decrypts the first block to the "MCOZ"
# fourcc. Nothing is modified and nothing is launched.
$PackKeyScan = $false
if ($Steps -match '(?:^|;)\s*packkey:scan\s*(?:;|$)') {
  $PackKeyScan = $true
  $Steps = ($Steps -replace '(?:^|;)\s*packkey:scan\s*(?=;|$)', '').Trim(';')
  L "packkey:scan requested from steps"
}
# srv:<ip>[:<login port>[:<game port>]] points the run at a different server than the one
# in the CFG secret, so a run can be aimed at a specific test box without touching the
# secret. The address is not a secret; the account and password still come from CFG.
if ($Steps -match '(?:^|;)\s*srv:([0-9A-Za-z\.\-]+)(?::(\d+))?(?::(\d+))?\s*(?:;|$)') {
  $ServerIp = $Matches[1]
  if ($Matches[2]) { $LoginPort = $Matches[2] }
  if ($Matches[3]) { $GamePort = $Matches[3] }
  $Steps = ($Steps -replace '(?:^|;)\s*srv:[0-9A-Za-z\.\-]+(?::\d+)?(?::\d+)?\s*(?=;|$)', '').Trim(';')
  L ("server override from steps: " + $ServerIp + " login=" + $LoginPort + " game=" + $GamePort)
}
# mode:select runs the step list on the character-select screen instead of entering the
# world. The create-character screen exists nowhere else, so this is the only way to
# reach it, and it is also how the select screen itself gets shot or clicked. The card
# pin and the Enter that enters the world are both skipped; the run ends after the
# steps.
$SelectMode = $false
if ($Steps -match '(?:^|;)\s*mode:select\s*(?:;|$)') {
  $SelectMode = $true
  $Steps = ($Steps -replace '(?:^|;)\s*mode:select\s*(?=;|$)', '').Trim(';')
  L "mode: select - steps run on the character-select screen, no card pin and no world entry"
}
$CardRow = 0
if ($Steps -match '(?:^|;)\s*card:(\d)\s*(?:;|$)') {
  $CardRow = [int]$Matches[1]
  $Steps = ($Steps -replace '(?:^|;)\s*card:\d\s*(?=;|$)', '').Trim(';')
  L ("card row from steps: " + $CardRow)
}
# zodiac:<on> patches the client pack on the runner: unpack the root pair, apply
# the F9 hook patch (game.py + interfacemodule.py) and drop uizodiacwindow.py in,
# then repack and reinstall it. The patch files live beside this script in
# scripts/zodiac/. No workflow input is needed, so a patched client can never
# leak into another tester's run.
$ZodiacPrep = $false
if ($Steps -match '(?:^|;)\s*zodiac:([A-Za-z0-9_-]+)\s*(?:;|$)') {
  $ZodiacPrep = $true
  $Steps = ($Steps -replace '(?:^|;)\s*zodiac:[A-Za-z0-9_-]+\s*(?=;|$)', '').Trim(';')
  L "zodiac prep from steps: on"
}

if ($ChatCommands) { L ("chat commands queued: " + $ChatCommands) }

# build:client turns this run into a measurement build of the C++ client instead of
# a game run: it pulls the client-src mirror branch out of this repository, runs
# msbuild with the modern toolset, and reports the error count and the error codes
# so a retarget can be judged on numbers instead of hope. It exits before any
# client download or launch.
$BuildClient = $false
if ($Steps -match '(?:^|;)\s*build:client\s*(?:;|$)') {
  $BuildClient = $true
  $Steps = ($Steps -replace '(?:^|;)\s*build:client\s*(?=;|$)', '').Trim(';')
  L "build:client requested from steps"
}
# smoke:built builds the client and then keeps going: the freshly built exe replaces
# the archive's own exe before launch, so the run can shoot the login screen without
# logging in anywhere.
$SmokeBuilt = $false
$script:BuiltExe = $null
if ($Steps -match '(?:^|;)\s*smoke:built\s*(?:;|$)') {
  $SmokeBuilt = $true
  $BuildClient = $true
  $Steps = ($Steps -replace '(?:^|;)\s*smoke:built\s*(?=;|$)', '').Trim(';')
  L "smoke:built requested from steps - build, swap the exe in, launch, do not log in"
}
# findkey:report logs what the archive itself says about the pack key (PackMakerLite config,
# packer tools, any source files) without changing the run.
$FindKey = $false
if ($Steps -match '(?:^|;)\s*findkey:report\s*(?:;|$)') {
  $FindKey = $true
  $Steps = ($Steps -replace '(?:^|;)\s*findkey:report\s*(?=;|$)', '').Trim(';')
  L "findkey:report requested from steps"
}
# loose:copy copies the archive's unpacked Pack tree (locale/root/ui sources) next to the
# client exe. The client searches packs first and falls back to loose files, so a client
# whose pack key does not match can still load the login screen from the loose tree.
$LooseCopy = $false
if ($Steps -match '(?:^|;)\s*loose:copy\s*(?:;|$)') {
  $LooseCopy = $true
  $Steps = ($Steps -replace '(?:^|;)\s*loose:copy\s*(?=;|$)', '').Trim(';')
  L "loose:copy requested from steps"
}

# measure:lib turns the run into a measurement pass instead of a game run: it lists every
# file under the client's lib/ directory and every Miles file in the client root and in
# .\miles, with the size and CRC32 the client's own self-check compares against, then
# exits. The generated table replaces the hardcoded one in the mirror source so the check
# keeps verifying the real paired files instead of the set the source snapshot shipped with.
$MeasureLib = $false
if ($Steps -match '(?:^|;)\s*measure:lib\s*(?:;|$)') {
  $MeasureLib = $true
  $Steps = ($Steps -replace '(?:^|;)\s*measure:lib\s*(?=;|$)', '').Trim(';')
  L "measure:lib requested from steps"
}
if ($BuildClient) {
  Step "build:client - client source mirror, msbuild retarget"
  try {
    $ws = $env:GITHUB_WORKSPACE
    $dest = Join-Path $env:RUNNER_TEMP 'clientsrc'
    if (Test-Path $dest) { Remove-Item -Recurse -Force $dest }
    New-Item -ItemType Directory -Force -Path $dest | Out-Null
    $refs = (& git -C $ws ls-remote --heads origin client-src 2>&1 | Out-String)
    L ("build: ls-remote client-src -> " + ($refs.Trim()))
    if (-not ($refs -match 'client-src')) { throw "branch client-src is not on the remote yet" }
    $fout = (& git -C $ws fetch --depth 1 origin client-src 2>&1 | Out-String)
    L ("build: fetch rc=" + $LASTEXITCODE)
    ($fout -split "`n" | Select-Object -Last 3) | ForEach-Object { if ($_ -ne "") { L ("  fetch| " + $_) } }
    Push-Location $ws
    try { & git archive FETCH_HEAD | tar -x -C $dest } finally { Pop-Location }
    L ("build: extracted files=" + (Get-ChildItem -Recurse -File $dest -ErrorAction SilentlyContinue | Measure-Object).Count)
    $sln = Get-ChildItem -Recurse -File $dest -Filter '*.sln' -ErrorAction SilentlyContinue | Where-Object { $_.Name -match 'Metin2Client' } | Select-Object -First 1
    if (-not $sln) { $sln = Get-ChildItem -Recurse -File $dest -Filter '*.sln' -ErrorAction SilentlyContinue | Select-Object -First 1 }
    if (-not $sln) { throw "no .sln found in the mirror" }
    L ("build: solution=" + $sln.FullName)
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    $msb = $null
    if (Test-Path $vswhere) { $msb = (& $vswhere -latest -products * -requires Microsoft.Component.MSBuild -find 'MSBuild\**\Bin\MSBuild.exe' | Select-Object -First 1) }
    if (-not $msb) { $g = Get-Command msbuild.exe -ErrorAction SilentlyContinue; if ($g) { $msb = $g.Source } }
    L ("build: msbuild=" + $msb)
    if (-not $msb) { throw "msbuild not found on the runner" }
    # The prebuilt cryptlib-5.6.1MT.lib carries a /FAILIFMISMATCH _MSC_VER of 1800
    # (VS2013), which the modern linker turns into 110 LNK2038 errors. cryptopp ships
    # its sources, so rebuild the same static MT lib with the same toolset the client
    # uses and drop it over the prebuilt one.
    $cryptProj = Join-Path $sln.DirectoryName '..\Extern\cryptopp\cryptlib.2008.vcxproj'
    if (Test-Path $cryptProj) {
      $cryptOut = Join-Path $env:RUNNER_TEMP 'cryptout'
      New-Item -ItemType Directory -Force -Path $cryptOut | Out-Null
      $clog = Join-Path $env:RUNNER_TEMP 'cryptlib.log'
      $swc = [Diagnostics.Stopwatch]::StartNew()
      $cout = (& $msb (Resolve-Path $cryptProj).Path /p:Configuration=MT /p:Platform=Win32 /p:PlatformToolset=v143 "/p:OutDir=$cryptOut\" /m /nologo /verbosity:minimal "/flp:logfile=$clog;verbosity=normal" 2>&1 | Out-String)
      $crc = $LASTEXITCODE
      $swc.Stop()
      L ("build: cryptopp rc=" + $crc + " seconds=" + [int]$swc.Elapsed.TotalSeconds)
      $clines = @(); if (Test-Path $clog) { $clines = Get-Content $clog }
      $cerrs = @($clines | Select-String -Pattern ': error ')
      L ("build: cryptopp errors=" + $cerrs.Count)
      $cerrs | Select-Object -First 15 | ForEach-Object { L ("  crypt-err| " + $_.Line.Trim()) }
      $cryptOuts = Get-ChildItem -Recurse -File $cryptOut -ErrorAction SilentlyContinue | Select-Object -First 20
      foreach ($co in $cryptOuts) { L ("  crypt-out| " + $co.FullName + " " + $co.Length) }
      # the project may keep its own OutDir, so look for the lib anywhere it landed
      $newLib = Get-ChildItem -Recurse -File $cryptOut -Filter 'cryptlib*.lib' -ErrorAction SilentlyContinue | Select-Object -First 1
      if (-not $newLib) {
        $newLib = Get-ChildItem -Recurse -File $dest -Filter 'cryptlib*.lib' -ErrorAction SilentlyContinue | Where-Object { $_.FullName -notmatch 'Extern.lib' } | Sort-Object LastWriteTime -Descending | Select-Object -First 1
      }
      if ($newLib) {
        $target = Join-Path $sln.DirectoryName '..\Extern\lib\cryptlib-5.6.1MT.lib'
        $target = [IO.Path]::GetFullPath($target)
        if (-not (Test-Path ($target + '.orig'))) { Copy-Item $target ($target + '.orig') -Force }
        Copy-Item $newLib.FullName $target -Force
        L ("build: installed rebuilt cryptlib " + $newLib.Length + " bytes -> " + $target)
      } else { L "build: cryptopp produced no cryptlib.lib" }
    } else { L ("build: cryptopp project not found at " + $cryptProj) }
    $log = Join-Path $env:RUNNER_TEMP 'msbuild.log'
    if (Test-Path $log) { Remove-Item $log -Force }
    $sw = [Diagnostics.Stopwatch]::StartNew()
    $buildOut = (& $msb $sln.FullName /p:Configuration=Distribute /p:Platform=Win32 /p:PlatformToolset=v143 /p:WindowsTargetPlatformVersion=10.0 /m /nologo /verbosity:minimal "/flp:logfile=$log;verbosity=normal" 2>&1 | Out-String)
    $rc = $LASTEXITCODE
    $sw.Stop()
    L ("build: msbuild rc=" + $rc + " seconds=" + [int]$sw.Elapsed.TotalSeconds)
    $lines = @()
    if (Test-Path $log) { $lines = Get-Content $log } else { $lines = ($buildOut -split "`n") }
    $errs = @($lines | Select-String -Pattern ': error ')
    $warns = @($lines | Select-String -Pattern ': warning ')
    L ("build: errors=" + $errs.Count + " warnings=" + $warns.Count)
    $errs | ForEach-Object { if ($_.Line -match ': error ([A-Z]+[0-9]+)') { $Matches[1] } } | Group-Object | Sort-Object Count -Descending | Select-Object -First 15 | ForEach-Object { L ("  code " + $_.Name + " x" + $_.Count) }
    foreach ($pat in @('auto_ptr','C1083','C2039','C2065','C4996','C2664','C2220','C2440','LNK','register','strcpy')) {
      L ("  count " + $pat + " = " + (@($lines | Select-String -Pattern $pat -SimpleMatch).Count))
    }
    $errs | Where-Object { $_.Line -match 'LNK2001|LNK2019' } | ForEach-Object { if ($_.Line -match '\(\?([^)]+)\)') { $Matches[1] } } | Sort-Object -Unique | Select-Object -First 25 | ForEach-Object { L ("  unresolved| " + $_) }
    $errs | Select-Object -First 40 | ForEach-Object { L ("  err| " + $_.Line.Trim()) }
    if ($errs.Count -eq 0 -and $rc -ne 0) { ($lines | Select-Object -Last 30) | ForEach-Object { L ("  tail| " + $_) } }
    $outExe = Get-ChildItem -Recurse -File $sln.DirectoryName -Filter 'metin2client.exe' -ErrorAction SilentlyContinue | Sort-Object Length -Descending | Select-Object -First 3
    foreach ($oe in $outExe) {
      L ("build: produced " + $oe.FullName + " " + $oe.Length + " bytes sha=" + (Get-FileHash $oe.FullName -Algorithm SHA256).Hash.Substring(0,16))
      # ship the exe in the evidence artifact so it can be dropped into a client copy
      if ($rc -eq 0) {
        $dest2 = Join-Path $shotDir 'metin2client-built.exe'
        Copy-Item $oe.FullName $dest2 -Force
        L ("build: artifact copy " + $dest2 + " " + (Get-Item $dest2).Length + " bytes")
        $script:BuiltExe = $oe.FullName
      }
    }
  } catch {
    L ("build FAILED: " + $_.Exception.Message)
  }
  if (-not $SmokeBuilt) { exit 0 }
  L "smoke: continuing into the normal launch with the built exe"
}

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
$ready = Join-Path $clientRoot '.client-ready'
$mirror = ""
foreach ($mf in @((Join-Path $PSScriptRoot '..\mirror.txt'), (Join-Path $PSScriptRoot 'mirror.txt'))) {
  if (($mirror -eq "") -and (Test-Path $mf)) {
    foreach ($line in (Get-Content $mf)) {
      $t = "$line".Trim()
      if (($t -ne "") -and (-not $t.StartsWith('#'))) { $mirror = $t; break }
    }
  }
}
if ($mirror -ne "") { L ("mirror configured: " + $mirror) } else { L "mirror configured: none" }
if (Test-Path $ready) {
  L ("client restored from cache: skipping download, archive checks and extract (" + $clientRoot + ")")
} else {
  $sources = @()
  if ($mirror -ne "") { $sources += @{ name = 'mirror'; url = $mirror } }
  $sources += @{ name = 'primary'; url = $ClientUrl }
  $got = $false
  foreach ($src in $sources) {
    if ($got) { break }
    if (Test-Path $arc) { Remove-Item -Force $arc }
    $sw = [Diagnostics.Stopwatch]::StartNew()
    try {
      Fetch-Archive $src.url $arc
      $sw.Stop()
      if (-not (Test-Path $arc)) { throw "no file produced" }
      $len = (Get-Item $arc).Length
      $fs = [System.IO.File]::OpenRead($arc); $magic = New-Object byte[] 6; [void]$fs.Read($magic,0,6); $fs.Close()
      if (-not ($magic[0] -eq 0x37 -and $magic[1] -eq 0x7a)) { throw "downloaded file is not a 7z archive" }
      if (($ExpectedBytes -gt 0) -and ($len -ne $ExpectedBytes)) { throw ("archive size mismatch: got " + $len + " expected " + $ExpectedBytes) }
      L ("archive bytes=" + $len + " expected=" + $ExpectedBytes)
      L ("first bytes=" + (($magic | ForEach-Object { $_.ToString('x2') }) -join ' '))
      L ("download finished in " + [int]$sw.Elapsed.TotalSeconds + "s source=" + $src.name + " url=" + $src.url)
      $got = $true
    } catch {
      $sw.Stop()
      L ("download source=" + $src.name + " failed after " + [int]$sw.Elapsed.TotalSeconds + "s url=" + $src.url + " error=" + $_.Exception.Message)
    }
  }
  if (-not $got) { throw "every download source failed" }
}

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
if (-not (Test-Path $ready)) { & $seven t $arc | Select-Object -Last 6 | ForEach-Object { L $_ } }
if ((Test-Path $ready) -eq $false) { if ($LASTEXITCODE -ne 0) { throw "7z integrity test failed" } }

Step "extract"
if (-not (Test-Path $clientRoot)) {
  New-Item -ItemType Directory -Force -Path $clientRoot | Out-Null
  & $seven x $arc "-o$clientRoot" -y | Select-Object -Last 4 | ForEach-Object { L $_ }
  if ($LASTEXITCODE -ne 0) { throw "extract failed" }
} else { L "already extracted" }
$all = Get-ChildItem -Recurse -File $clientRoot -ErrorAction SilentlyContinue
L ("extracted files=" + $all.Count + " bytes=" + ($all | Measure-Object Length -Sum).Sum)
if (-not (Test-Path $ready)) { Set-Content -Path $ready -Value (Get-Date -Format o) }
L ("client marker: " + $ready)

if ($Mode -eq 'pack' -or $Mode -eq 'login') {
  . (Join-Path $PSScriptRoot 'pack-pair.ps1')
  $packStatus = Invoke-PackPair -ClientRoot $clientRoot -ServerIp $ServerIp -ServerName $ServerName -Mode $Mode -Lang $Lang -ItemVnum $ItemVnum
  if ($packStatus -eq 'nopml') { exit 0 }
  if ($packStatus -ne 'ok') { L "pack mode: rebuild failed, stopping before launch"; exit 1 }
  $RootEixUrl = ""
  $RootEpkUrl = ""
  $RootPairUrl = ""
  $Mode = "login"
  L "pack mode: pair rebuilt on the runner; continuing into the normal launch and login flow"
}

if ($ZodiacPrep) {
  Step "zodiac prep: unpack root, apply the F9 hook, repack"
  try {
    $zDir = Join-Path $PSScriptRoot 'zodiac'
    foreach ($zf in @('game.py.patch','interfacemodule.py.patch','uizodiacwindow.py')) {
      L ("zodiac file " + $zf + " present=" + (Test-Path (Join-Path $zDir $zf)))
    }
    $pml = Get-ChildItem -Recurse -File $clientRoot -Filter 'PackMakerLite.exe' -ErrorAction SilentlyContinue | Select-Object -First 1
    $packEix = Get-ChildItem -Recurse -File $clientRoot -Filter 'root.eix' -ErrorAction SilentlyContinue | Select-Object -First 1
    if (-not $pml) { throw "PackMakerLite.exe not found under the client" }
    if (-not $packEix) { throw "root.eix not found under the client" }
    L ("zodiac packer=" + $pml.FullName)
    Get-ChildItem -Recurse -File $clientRoot -Filter 'root.eix' -ErrorAction SilentlyContinue | ForEach-Object { L ("zodiac root.eix candidate: " + $_.FullName + " size=" + $_.Length + " t=" + $_.LastWriteTimeUtc.ToString('HH:mm:ss')) }
    Get-ChildItem -Recurse -File $clientRoot -Filter 'root.epk' -ErrorAction SilentlyContinue | ForEach-Object { L ("zodiac root.epk candidate: " + $_.FullName + " size=" + $_.Length + " t=" + $_.LastWriteTimeUtc.ToString('HH:mm:ss')) }
    $packDir = $packEix.DirectoryName
    $packEpk = Get-ChildItem -File $packDir -Filter 'root.epk' | Select-Object -First 1
    L ("zodiac pair in client: eix=" + $packEix.Length + " epk=" + $packEpk.Length + " eix_time=" + $packEix.LastWriteTimeUtc.ToString('HH:mm:ss'))
    # reuse pack-pair's work dir when it is still there: it already holds the
    # unpacked root that was just repacked, with the test server's rewrites in it
    $work = "C:\packwork"
    $rootDir = Join-Path $work 'root'
    if (-not (Test-Path (Join-Path $rootDir 'game.py'))) {
      $work = Join-Path $env:RUNNER_TEMP 'zodwork'
      if (Test-Path $work) { Remove-Item -Recurse -Force $work }
      New-Item -ItemType Directory -Force -Path $work | Out-Null
      Copy-Item $pml.FullName $work -Force
      $pj = Get-ChildItem -File $pml.DirectoryName -Filter 'PackMakerLite.json' -ErrorAction SilentlyContinue | Select-Object -First 1
      if ($pj) { Copy-Item $pj.FullName $work -Force } else { throw "PackMakerLite.json missing beside the packer" }
      Copy-Item $packEix.FullName (Join-Path $work 'root.eix') -Force
      Copy-Item $packEpk.FullName (Join-Path $work 'root.epk') -Force
      Push-Location $work
      try { $un = (& (Join-Path $work 'PackMakerLite.exe') --parallel --nolog -u root 2>&1 | Out-String); $unrc = $LASTEXITCODE } finally { Pop-Location }
      L ("zodiac unpack rc=" + $unrc)
      ($un -split "`n" | Select-Object -Last 8) | ForEach-Object { L ("  unpack| " + $_) }
      $rootDir = Join-Path $work 'root'
    } else { L ("zodiac reusing unpacked root at " + $rootDir) }
    if (-not (Test-Path (Join-Path $rootDir 'game.py'))) { throw "no game.py in the unpacked root at $rootDir" }
    L ("zodiac unpacked files=" + (Get-ChildItem -Recurse -File $rootDir | Measure-Object).Count)
    # the applier matters: Strawberry Perl's bundled patch 2.5.9 aborts with
    # "Assertation failed! ... Expression: hunk" on these diffs, so try git's own
    # engine first, then Git for Windows' patch, then whatever patch.exe is on PATH.
    # Each attempt starts from a pristine copy so a half-applied file cannot hide
    # behind the next tool.
    $pyNames = @('game.py','interfacemodule.py')
    $pristine = @{}
    foreach ($py in $pyNames) {
      $dst = Join-Path $work ($py + '.pristine')
      Copy-Item (Join-Path $rootDir $py) $dst -Force
      $pristine[$py] = $dst
    }
    $gitExe = $null
    $gc = Get-Command git.exe -ErrorAction SilentlyContinue
    if ($gc) { $gitExe = $gc.Source }
    $gitPatch = "C:\Program Files\Git\usr\bin\patch.exe"
    $sp = Get-Command patch.exe -ErrorAction SilentlyContinue
    $appliers = @()
    foreach ($variant in @('lf','crlf')) {
      if ($gitExe) { $appliers += @{ kind='git'; exe=$gitExe; variant=$variant } }
      if (Test-Path $gitPatch) { $appliers += @{ kind='patch'; exe=$gitPatch; variant=$variant } }
      if ($sp) { $appliers += @{ kind='patch'; exe=$sp.Source; variant=$variant } }
    }
    L ("zodiac appliers: " + (($appliers | ForEach-Object { $_.kind + ":" + $_.exe }) -join " | "))
    $applied = $false
    foreach ($ap in $appliers) {
      if ($applied) { break }
      foreach ($py in $pyNames) { Copy-Item ($pristine[$py]) (Join-Path $rootDir $py) -Force }
      $allOk = $true
      foreach ($zf in @('game.py.patch','interfacemodule.py.patch','game.py.mouse.patch')) {
        if (-not (Test-Path (Join-Path $zDir $zf))) { L ("zodiac optional patch absent: " + $zf); continue }
        $pf = Join-Path $zDir $zf
        if ($ap.variant -eq 'crlf') {
          $pf2 = Join-Path $work ($zf + '.crlf')
          if (-not (Test-Path $pf2)) {
            $ptxt = [System.IO.File]::ReadAllText($pf)
            $ptxt = ($ptxt -replace "`r`n", "`n") -replace "`n", "`r`n"
            [System.IO.File]::WriteAllText($pf2, $ptxt)
          }
          $pf = $pf2
        }
        if ($ap.kind -eq 'git') {
          $out = (& $ap.exe -C $rootDir apply -p3 --ignore-whitespace --whitespace=nowarn $pf 2>&1 | Out-String); $rc = $LASTEXITCODE
        } else {
          Push-Location $rootDir
          try { $out = (& $ap.exe -p3 --batch --forward --binary -i $pf 2>&1 | Out-String); $rc = $LASTEXITCODE } finally { Pop-Location }
        }
        L ("zodiac apply[" + $ap.kind + "/" + $ap.variant + "] " + $zf + " rc=" + $rc)
        ($out -split "`n" | Select-Object -First 6) | ForEach-Object { if ($_ -ne "") { L ("  apply| " + $_) } }
        if ($rc -ne 0) { $allOk = $false; break }
      }
      if ($allOk) {
        $blocks = (Select-String -Path (Join-Path $rootDir 'game.py') -Pattern 'ZODIAC_TEMPLE_DEMO' -SimpleMatch | Measure-Object).Count
        $hooks = (Select-String -Path (Join-Path $rootDir 'interfacemodule.py') -Pattern 'OpenZodiacDemo' -SimpleMatch | Measure-Object).Count
        L ("zodiac after " + $ap.kind + "/" + $ap.variant + " (" + $ap.exe + "): game.py blocks=" + $blocks + " interfacemodule hooks=" + $hooks)
        $mouse = (Select-String -Path (Join-Path $rootDir 'game.py') -Pattern 'ZODIAC_TEMPLE_DEMO_MOUSE' -SimpleMatch | Measure-Object).Count
        L ("zodiac after " + $ap.kind + "/" + $ap.variant + ": mouse hook blocks=" + $mouse)
        if ($blocks -gt 0 -and $hooks -gt 0) { $applied = $true }
      }
    }
    if (-not $applied) {
      foreach ($py in $pyNames) { Copy-Item ($pristine[$py]) (Join-Path $rootDir $py) -Force }
      L "zodiac: EVERY applier failed - root restored, the pack goes out unpatched"
      Shot "zodiac-fail"
    }
    Copy-Item (Join-Path $zDir 'uizodiacwindow.py') (Join-Path $rootDir 'uizodiacwindow.py') -Force
    $msHits = @()
    Get-ChildItem -Recurse -File $rootDir -Filter '*.py' -ErrorAction SilentlyContinue | ForEach-Object {
      $msHits += (Select-String -Path $_.FullName -Pattern 'SetMouse[A-Za-z]+' -AllMatches -ErrorAction SilentlyContinue).Matches | ForEach-Object { $_.Value }
    }
    L ("zodiac SetMouse api names in the client root: " + (($msHits | Sort-Object -Unique) -join ", "))
    # ground truth for a client-compatible window: the zodiac uiscript the client ships,
    # and the real signatures in ui.py, so the next rewrite is not another guess
    $zr = Get-ChildItem -Recurse -File $rootDir -Filter '12zirewardwindow.py' -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($zr) {
      L ("zodiac shipped uiscript: " + $zr.FullName + " " + $zr.Length)
      Get-Content $zr.FullName -ErrorAction SilentlyContinue | Select-Object -First 90 | ForEach-Object { L ("  uis| " + $_) }
    } else {
      L "zodiac shipped uiscript 12zirewardwindow.py not found under the root"
      Get-ChildItem -Recurse -File $rootDir -Filter '*12zi*' -ErrorAction SilentlyContinue | ForEach-Object { L ("zodiac 12zi file: " + $_.FullName + " " + $_.Length) }
    }
    $uipy = Join-Path $rootDir 'ui.py'
    if (Test-Path $uipy) {
      Select-String -Path $uipy -Pattern '^class |def SetMouse|def SetEvent|def LoadImage|def SetCloseEvent' -ErrorAction SilentlyContinue | Select-Object -First 70 | ForEach-Object { L ("  ui.py| " + $_.Line.Trim()) }
    } else { L "zodiac ui.py not found in the unpacked root" }
    L ("zodiac game.py blocks final=" + ((Select-String -Path (Join-Path $rootDir 'game.py') -Pattern 'ZODIAC_TEMPLE_DEMO' -SimpleMatch | Measure-Object).Count))
    L ("zodiac interfacemodule hooks final=" + ((Select-String -Path (Join-Path $rootDir 'interfacemodule.py') -Pattern 'OpenZodiacDemo' -SimpleMatch | Measure-Object).Count))
    L ("zodiac uizodiacwindow.py in root=" + (Test-Path (Join-Path $rootDir 'uizodiacwindow.py')))
    # context dump: the mouse handlers in this client's game.py, so a click trigger
    # can be patched in against real context when a key press will not land
    $gl = Get-Content (Join-Path $rootDir 'game.py') -ErrorAction SilentlyContinue
    for ($i = 0; $i -lt $gl.Count; $i++) {
      if ($gl[$i] -match 'def On(Mouse|Key)(Down|Up|LeftButton|RightButton)') {
        L ("zodiac game.py:" + ($i + 1) + " " + $gl[$i].TrimEnd())
        for ($j = $i + 1; $j -le [Math]::Min($i + 3, $gl.Count - 1); $j++) { L ("zodiac game.py:" + ($j + 1) + "   " + $gl[$j].TrimEnd()) }
      }
    }
    Push-Location $work
    try { $pk = (& (Join-Path $work 'PackMakerLite.exe') --parallel --nolog -p root 2>&1 | Out-String); $pkrc = $LASTEXITCODE } finally { Pop-Location }
    L ("zodiac repack rc=" + $pkrc)
    ($pk -split "`n" | Select-Object -Last 8) | ForEach-Object { L ("  repack| " + $_) }
    $newEix = Join-Path $work 'root.eix'
    $newEpk = Join-Path $work 'root.epk'
    if (-not (Test-Path $newEix) -or -not (Test-Path $newEpk)) { throw "repack produced no root.eix/root.epk in $work" }
    $ni = Get-Item $newEix; $nk = Get-Item $newEpk
    L ("zodiac repacked: eix=" + $ni.Length + " (" + $ni.LastWriteTimeUtc.ToString('HH:mm:ss') + ") epk=" + $nk.Length + " (" + $nk.LastWriteTimeUtc.ToString('HH:mm:ss') + ")")
    L ("zodiac timestamps changed eix=" + ($ni.LastWriteTimeUtc -ne $packEix.LastWriteTimeUtc) + " epk=" + ($nk.LastWriteTimeUtc -ne $packEpk.LastWriteTimeUtc))
    Copy-Item $newEix $packEix.FullName -Force
    Copy-Item $newEpk $packEpk.FullName -Force
    $fi = Get-Item $packEix.FullName; $fk = Get-Item $packEpk.FullName
    L ("zodiac installed patched pair: eix=" + $fi.Length + " (" + $fi.LastWriteTimeUtc.ToString('HH:mm:ss') + ") epk=" + $fk.Length + " (" + $fk.LastWriteTimeUtc.ToString('HH:mm:ss') + ")")
  } catch {
    L ("zodiac prep FAILED: " + $_.Exception.Message)
    Shot "zodiac-fail"
  }
}

Step "inventory: layout"
Get-ChildItem $clientRoot | ForEach-Object { L ($(if ($_.PSIsContainer) {"DIR  "} else {"FILE "}) + $_.Name + $(if ($_.PSIsContainer) {""} else {" " + $_.Length})) }
$gameDir = Get-ChildItem -Recurse -Directory $clientRoot | Where-Object { $_.Name -match '^(full_client|game|Client)$' } | Select-Object -First 1
L ("game dir=" + $(if ($gameDir) { $gameDir.FullName } else { "not found" }))
if (-not $gameDir) { $gameDir = Get-Item $clientRoot }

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

if ($MeasureLib) {
  Step "measure:lib - size and CRC32 of the files the client self-check verifies"
  Add-Type @"
using System;
using System.IO;
public static class Crc32Meter {
  static readonly uint[] T = new uint[256];
  static Crc32Meter() {
    for (uint i = 0; i < 256; i++) {
      uint c = i;
      for (int k = 0; k < 8; k++) c = ((c & 1) != 0) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
      T[i] = c;
    }
  }
  public static uint File(string path) {
    using (FileStream fs = new FileStream(path, FileMode.Open, FileAccess.Read, FileShare.ReadWrite)) {
      uint c = 0xFFFFFFFFu;
      byte[] b = new byte[65536];
      int n;
      while ((n = fs.Read(b, 0, b.Length)) > 0) {
        for (int i = 0; i < n; i++) c = T[(c ^ b[i]) & 0xFF] ^ (c >> 8);
      }
      return c ^ 0xFFFFFFFFu;
    }
  }
}
"@
  $libDir = Join-Path $gameDir.FullName 'lib'
  if (Test-Path $libDir) {
    $libFiles = Get-ChildItem -Recurse -File $libDir | Sort-Object FullName
    L ("MEASURE lib dir=" + $libDir + " files=" + $libFiles.Count + " bytes=" + ($libFiles | Measure-Object Length -Sum).Sum)
    foreach ($lf in $libFiles) {
      $rel = $lf.FullName.Substring($libDir.Length).Replace('\', '/')
      $crc = [Crc32Meter]::File($lf.FullName)
      L ("LIBTAB|./lib" + $rel + "|" + $lf.Length + "|" + $crc)
    }
    $pySrc = $libFiles | Where-Object { $_.Extension -eq '.py' }
    L ("MEASURE lib .py source files=" + $pySrc.Count)
  } else { L ("MEASURE lib dir missing: " + $libDir) }
  foreach ($md in @($gameDir.FullName, (Join-Path $gameDir.FullName 'miles'))) {
    if (-not (Test-Path $md)) { L ("MEASURE miles dir missing: " + $md); continue }
    $mf = Get-ChildItem -File $md | Where-Object { $_.Extension.ToLower() -match '^\.(dll|asi|flt|m3d|mix)$' }
    L ("MEASURE miles dir=" + $md + " files=" + $mf.Count)
    foreach ($m in $mf) {
      $crc = [Crc32Meter]::File($m.FullName)
      L ("MILESTAB|" + $m.Name.ToLower() + "|" + $m.Length + "|" + $crc + "|" + $md)
    }
  }
  L "measure:lib done, exiting before launch"
  exit 0
}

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
if ($NoPair) { L ("nopair: keeping the archive's own pair, root.eix=" + (Get-Item $rootPack.FullName).Length) }
elseif (-not $rootPack) { L "no root.eix found in the archive, cannot install the client pair" }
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
if ($SmokeBuilt -and $script:BuiltExe -and (Test-Path $script:BuiltExe)) {
  $backup = $exe.FullName + '.archive'
  if (-not (Test-Path $backup)) { Copy-Item $exe.FullName $backup -Force }
  Copy-Item $script:BuiltExe $exe.FullName -Force
  L ("smoke: replaced the archive exe with the built one at " + $exe.FullName + " size=" + (Get-Item $exe.FullName).Length)
  # The built client (client-src main) is the newer pack-Index build: PackInitialize
  # refuses to start without pack/Index, which the owsap archive does not ship, and
  # stops on a "FATAL ERROR! File not exist: pack/Index" dialog before the login
  # screen. Write the minimal index (first line PACK, no extra pairs) so the client
  # registers pack/root, the pair the harness installed above.
  $packDir = Join-Path $exe.DirectoryName 'pack'
  if (Test-Path $packDir) {
    Get-ChildItem -File $packDir | Sort-Object Name | ForEach-Object { L ("  packdir: " + $_.Name + " " + $_.Length) }
    # Index format: first line PACK, then pairs of (folder, pack name). Registering every
    # .eix in the pack dir is what the client's PackInitialize expects; registering root
    # alone left it blind to the locale/ui packs, and the client stopped on
    # LoadLocaleError(locale/en/locale_game.txt).
    $eix = @(Get-ChildItem -File $packDir -Filter *.eix | Sort-Object Name)
    $sb = New-Object System.Text.StringBuilder
    [void]$sb.Append("PACK`r`n")
    foreach ($e in $eix) { [void]$sb.Append("pack`r`n"); [void]$sb.Append($e.BaseName + "`r`n") }
    $idxPath = Join-Path $packDir 'Index'
    [System.IO.File]::WriteAllText($idxPath, $sb.ToString(), [System.Text.Encoding]::ASCII)
    L ("smoke: wrote " + $idxPath + " with PACK and " + $eix.Count + " pack(s): " + (($eix | ForEach-Object { $_.BaseName }) -join ","))
  } else { L "smoke: no pack dir next to the exe, Index not written" }
} else {
  if ($SmokeBuilt) { L "smoke: no built exe to swap in" }
}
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

if ($LooseCopy) {
  Step "loose:copy - unpacked Pack tree next to the client exe"
  $unpacked = Get-ChildItem -Recurse -Directory $clientRoot | Where-Object {
    $_.Name -eq 'Pack' -and @(Get-ChildItem $_.FullName -Directory | Where-Object { $_.Name -match '^(locale|root|ui)$' }).Count -ge 2
  } | Select-Object -First 1
  if ($unpacked) {
    L ("loose: source tree=" + $unpacked.FullName)
    $dest = $exe.DirectoryName
    foreach ($child in (Get-ChildItem $unpacked.FullName)) {
      $target = Join-Path $dest $child.Name
      try {
        Copy-Item -Path $child.FullName -Destination $target -Recurse -Force -ErrorAction Stop
        $n = @(Get-ChildItem -Recurse -File $target -ErrorAction SilentlyContinue).Count
        L ("loose: copied " + $child.Name + " -> " + $target + " files=" + $n)
      } catch { L ("loose: copy failed for " + $child.Name + ": " + $_.Exception.Message) }
    }
  } else { L "loose: no unpacked Pack tree found" }
}

if ($FindKey) {
  Step "findkey:report - what the archive says about the pack key"
  Get-ChildItem -Recurse -File $clientRoot -Filter 'PackMakerLite.json' -ErrorAction SilentlyContinue | Select-Object -First 2 | ForEach-Object {
    L ("--- " + $_.FullName + " (" + $_.Length + ")")
    try { Get-Content $_.FullName | Select-Object -First 80 | ForEach-Object { L ("    " + $_) } } catch { L "    (unreadable)" }
  }
  Get-ChildItem -Recurse -Directory $clientRoot -ErrorAction SilentlyContinue | Where-Object { $_.Name -match '(?i)^pml$|packmaker' } | Select-Object -First 5 | ForEach-Object {
    L ("PML dir: " + $_.FullName)
    Get-ChildItem $_.FullName | ForEach-Object { L ("    " + $(if ($_.PSIsContainer) {"DIR  "} else {"FILE "}) + $_.Name + $(if ($_.PSIsContainer) {""} else {" " + $_.Length})) }
  }
  $src = @(Get-ChildItem -Recurse -File $clientRoot -Include *.sln,*.vcxproj,*.vcproj -ErrorAction SilentlyContinue)
  L ("source projects in the archive=" + $src.Count)
  $src | Select-Object -First 20 | ForEach-Object { L ("  proj: " + $_.FullName.Replace($clientRoot,'')) }
  $cands = @(Get-ChildItem -Recurse -File $clientRoot -Include *.txt,*.json,*.cfg,*.ini,*.py,*.h,*.cpp -ErrorAction SilentlyContinue | Where-Object { $_.Length -lt 300000 -and $_.FullName -notmatch '\\pack\\' })
  L ("key-hunt files=" + $cands.Count)
  $hits = 0
  foreach ($t in $cands) {
    try {
      $m = Select-String -Path $t.FullName -Pattern 'EterPackKey|EterPackSecurityKey|pack_key|PACK_KEY|packkey|EterPackKey' -ErrorAction Stop | Select-Object -First 2
      if ($m) { foreach ($x in $m) { $hits++; L ("KEYHIT " + $t.FullName.Replace($clientRoot,'') + ":" + $x.LineNumber + " " + $x.Line.Trim()) } }
    } catch {}
  }
  L ("key hits=" + $hits)
  Get-ChildItem -Recurse -File $clientRoot -ErrorAction SilentlyContinue | Where-Object { $_.Name -match '(?i)key' -and $_.Length -lt 200000 } | Select-Object -First 20 | ForEach-Object { L ("keyfile: " + $_.FullName.Replace($clientRoot,'') + " " + $_.Length) }
}

if ($PackKeyScan) {
  Step "packkey:scan - find the pack TEA key in the archive's binaries"
  Add-Type @"
using System;
public static class PackKeyScan {
  static uint K(uint idx, uint a, uint b, uint c, uint d) { return idx == 0 ? a : (idx == 1 ? b : (idx == 2 ? c : d)); }
  public static string Scan(string path, byte[] src, int srcOff) {
    if (!System.IO.File.Exists(path)) return null;
    byte[] d = System.IO.File.ReadAllBytes(path);
    uint s0 = BitConverter.ToUInt32(src, srcOff);
    uint s1 = BitConverter.ToUInt32(src, srcOff + 4);
    for (int i = 0; i + 16 <= d.Length; i++) {
      uint k0 = BitConverter.ToUInt32(d, i), k1 = BitConverter.ToUInt32(d, i + 4), k2 = BitConverter.ToUInt32(d, i + 8), k3 = BitConverter.ToUInt32(d, i + 12);
      uint y = s0, z = s1, sum = 0x9E3779B9u * 32u;
      for (int r = 0; r < 32; r++) {
        z -= ((y << 4 ^ y >> 5) + y) ^ (sum + K(sum >> 11 & 3, k0, k1, k2, k3));
        sum -= 0x9E3779B9u;
        y -= ((z << 4 ^ z >> 5) + z) ^ (sum + K(sum & 3, k0, k1, k2, k3));
      }
      if (y == 0x5A4F434Du) return k0 + "," + k1 + "," + k2 + "," + k3 + " at offset " + i;
    }
    return null;
  }
}
"@
  $eix = Join-Path $gameDir.FullName 'pack\root.eix'
  if (-not (Test-Path $eix)) { $eix = Get-ChildItem -Recurse -File $clientRoot -Filter 'root.eix' -ErrorAction SilentlyContinue | Select-Object -First 1 }
  if ($eix -and (Test-Path $eix)) {
    $eb = [System.IO.File]::ReadAllBytes($eix)
    L ("packkey: eix=" + $eix + " bytes=" + $eb.Length + " fourcc=" + (BitConverter.ToString($eb, 0, 4)) + " encsize=" + [BitConverter]::ToUInt32($eb,4) + " compsize=" + [BitConverter]::ToUInt32($eb,8) + " realsize=" + [BitConverter]::ToUInt32($eb,12))
    $cands = @()
    foreach ($pat in @('Metin2Release.exe','metin2client.exe','PackMakerLite.exe','config.exe')) {
      $cands += @(Get-ChildItem -Recurse -File $clientRoot -Filter $pat -ErrorAction SilentlyContinue)
    }
    $seen = @{}
    foreach ($c in $cands) {
      if ($seen.ContainsKey($c.FullName)) { continue }
      $seen[$c.FullName] = 1
      foreach ($off in @(16, 12)) {
        $hit = $null
        try { $hit = [PackKeyScan]::Scan($c.FullName, $eb, $off) } catch { L ("packkey: scan error on " + $c.Name + ": " + $_.Exception.Message) }
        if ($hit) { L ("PACKKEY|" + $c.Name + "|payload_off=" + $off + "|" + $hit) } else { L ("packkey: no match in " + $c.Name + " (payload_off=" + $off + ", bytes=" + $c.Length + ")") }
      }
    }
  } else { L "packkey: no root.eix found" }
  L "packkey:scan done"
  exit 0
}

if ($BuildOwsap) {
  Step "build:owsap - build the client from the source the archive ships"
  $sln = Get-ChildItem -Recurse -File $clientRoot -Filter 'M2Client.sln' -ErrorAction SilentlyContinue | Select-Object -First 1
  if (-not $sln) { L "build:owsap: M2Client.sln not found in the archive"; exit 0 }
  L ("build:owsap solution=" + $sln.FullName)
  $epp = Join-Path $sln.Directory.FullName 'EterPack\EterPack.cpp'
  if (Test-Path $epp) {
    $k = Select-String -Path $epp -Pattern 's_adwEterPackKey|s_adwEterPackSecurityKey' -Context 0,6 -ErrorAction SilentlyContinue
    foreach ($x in $k) { L ("  src| " + $x.Line.Trim()); foreach ($c in $x.Context.PostContext) { L ("  src| " + $c.Trim()) } }
  }
  # The archive ships the client sources but not the third-party SDKs they include
  # (lzo, cryptopp, granny, Miles, d3d8). The mirror branch carries them in Extern/, so
  # fetch it and point INCLUDE/LIB at it. The owsap sources include "lzo/..." while the
  # mirror keeps the same headers in lzo-2.03/, so a staging dir maps one onto the other.
  try {
    $ws = $env:GITHUB_WORKSPACE
    $mirror = Join-Path $env:RUNNER_TEMP 'mirrorsrc'
    if (Test-Path $mirror) { Remove-Item -Recurse -Force $mirror }
    New-Item -ItemType Directory -Force -Path $mirror | Out-Null
    & git -C $ws fetch --depth 1 origin client-src 2>&1 | Out-Null
    Push-Location $ws
    try { & git archive FETCH_HEAD | tar -x -C $mirror } finally { Pop-Location }
    $extInc = Join-Path $mirror 'Extern\include'
    $extLib = Join-Path $mirror 'Extern\lib'
    L ("build:owsap extern include=" + $extInc + " exists=" + (Test-Path $extInc))
    $stage = Join-Path $env:RUNNER_TEMP 'owsapinc'
    if (Test-Path $stage) { Remove-Item -Recurse -Force $stage }
    Copy-Item -Path $extInc -Destination $stage -Recurse -Force
    if (Test-Path (Join-Path $stage 'lzo-2.03')) { Copy-Item -Path (Join-Path $stage 'lzo-2.03') -Destination (Join-Path $stage 'lzo') -Recurse -Force }
    $incs = @($stage, (Join-Path $stage 'cryptopp'), (Join-Path $stage 'lzo-2.03'), (Join-Path $stage 'il'), (Join-Path $stage 'boost'))
    $env:INCLUDE = ($incs -join ';') + ';' + $env:INCLUDE
    if (Test-Path $extLib) { $env:LIB = $extLib + ';' + $env:LIB }
    L ("build:owsap INCLUDE=" + $env:INCLUDE)
    L ("build:owsap LIB=" + $env:LIB)
    # Quoted includes resolve relative to the including file first, and the VC++ build does
    # not inherit the INCLUDE environment by default, so put the SDK headers exactly where
    # the sources look for them.
    $sc = Join-Path $clientRoot 'owsap-6-4-2\Srcs\Client'
    $copies = @(
      @{ to = (Join-Path $sc 'EterBase\lzo'); from = (Join-Path $stage 'lzo-2.03'); dir = $true },
      @{ to = (Join-Path $sc 'EterPack\cryptopp'); from = (Join-Path $stage 'cryptopp'); dir = $true },
      @{ to = (Join-Path $sc 'EterGrnLib'); from = (Join-Path $stage 'granny.h'); dir = $false },
      @{ to = (Join-Path $sc 'EterLib'); from = (Join-Path $stage 'granny.h'); dir = $false },
      @{ to = (Join-Path $sc 'MilesLib'); from = (Join-Path $stage 'MSS.H'); dir = $false },
      @{ to = (Join-Path $sc 'SpeedTreeLib'); from = (Join-Path $stage 'SpeedTreeRT.h'); dir = $false }
    )
    foreach ($c in $copies) {
      try {
        if ($c.dir) { Copy-Item -Path $c.from -Destination $c.to -Recurse -Force }
        else { Copy-Item -Path $c.from -Destination (Join-Path $c.to (Split-Path $c.from -Leaf)) -Force }
      } catch { L ("build:owsap copy failed " + $c.from + ": " + $_.Exception.Message) }
    }
    $dx = @('d3d8.h','d3d8caps.h','d3d8types.h','d3d.h','d3dcaps.h','d3dtypes.h','d3dx8.h','d3dx8core.h','d3dx8effect.h','d3dx8math.h','d3dx8math.inl','d3dx8mesh.h','d3dx8shape.h','d3dx8tex.h','dxfile.h','dxtrans.h','amstream.h')
    foreach ($h in $dx) {
      $src = Join-Path $stage $h
      if (Test-Path $src) {
        foreach ($proj in @('EterLib','EffectLib','GameLib','ScriptLib','SphereLib','SpeedTreeLib','PRTerrainLib','EterPythonLib','EterImageLib','CRootLib')) {
          $dstDir = Join-Path $sc $proj
          if (Test-Path $dstDir) { Copy-Item -Path $src -Destination (Join-Path $dstDir $h) -Force -ErrorAction SilentlyContinue }
        }
      }
    }
    L "build:owsap SDK headers placed next to the sources"
  } catch { L ("build:owsap extern setup failed: " + $_.Exception.Message) }
  $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
  $msb = $null
  if (Test-Path $vswhere) { $msb = (& $vswhere -latest -products * -requires Microsoft.Component.MSBuild -find 'MSBuild\**\Bin\MSBuild.exe' | Select-Object -First 1) }
  if (-not $msb) { $g = Get-Command msbuild.exe -ErrorAction SilentlyContinue; if ($g) { $msb = $g.Source } }
  L ("build:owsap msbuild=" + $msb)
  $sdkRoot = 'C:\Program Files (x86)\Windows Kits\10\Include'
  $sdks = @()
  if (Test-Path $sdkRoot) { $sdks = @(Get-ChildItem -Directory $sdkRoot | Select-Object -ExpandProperty Name | Sort-Object) }
  L ("build:owsap installed SDKs=" + ($sdks -join ","))
  $sdk = $null
  if ($sdks.Count -gt 0) { $sdk = $sdks[$sdks.Count - 1] }
  L ("build:owsap using SDK=" + $sdk)
  $log = Join-Path $env:RUNNER_TEMP 'owsap-build.log'
  $buildStart = Get-Date
  $sw = [Diagnostics.Stopwatch]::StartNew()
  # Their projects pin both the toolset and an exact Windows SDK version. The runner has
  # one SDK and no v100/v120 toolset, and MSBuild refuses the pinned version outright, so
  # strip the pin (let MSBuild use its default) and move every project to v143. The archive
  # is a throwaway copy, so this is a build-time retarget, not a change to their source.
  $projs = @(Get-ChildItem -Recurse -File $sln.Directory.FullName -Include *.vcxproj,*.props -ErrorAction SilentlyContinue)
  $patched = 0
  foreach ($pj in $projs) {
    try {
      $txt = Get-Content $pj.FullName -Raw
      $orig = $txt
      $txt = [regex]::Replace($txt, '<WindowsTargetPlatformVersion>[^<]*</WindowsTargetPlatformVersion>', '')
      $txt = [regex]::Replace($txt, '<PlatformToolset>[^<]*</PlatformToolset>', '<PlatformToolset>v143</PlatformToolset>')
      if ($txt -ne $orig) { Set-Content -Path $pj.FullName -Value $txt -Encoding UTF8; $patched++ }
    } catch { L ("build:owsap retarget failed " + $pj.Name + ": " + $_.Exception.Message) }
  }
  L ("build:owsap retargeted projects=" + $patched + " of " + $projs.Count)
  # The mirror builds clean with the literal 10.0 (MSBuild picks the installed 10.x SDK); the
  # archive projects only fail when they carry an exact version, so use the same literal here.
  $sdkArg = @('/p:WindowsTargetPlatformVersion=10.0')
  & $msb $sln.FullName /m /nologo /v:m @sdkArg /p:Configuration=Distribute /p:Platform=Win32 /p:PlatformToolset=v143 /p:UseEnv=true /flp:LogFile=$log`;Verbosity=normal 2>&1 | ForEach-Object { L ("  build| " + $_) }
  $rc = $LASTEXITCODE
  $sw.Stop()
  L ("build:owsap rc=" + $rc + " seconds=" + [int]$sw.Elapsed.TotalSeconds)
  if (Test-Path $log) {
    $errs = Select-String -Path $log -Pattern 'error [A-Z]+[0-9]+' -ErrorAction SilentlyContinue
    L ("build:owsap errors=" + @($errs).Count)
    $codes = @{}
    foreach ($e in $errs) { if ($e.Line -match 'error ([A-Z]+[0-9]+)') { $c = $Matches[1]; $codes[$c] = 1 + $codes[$c] } }
    foreach ($k2 in ($codes.Keys | Sort-Object)) { L ("  count " + $k2 + " = " + $codes[$k2]) }
    $errs | Select-Object -First 30 | ForEach-Object { L ("  err| " + $_.Line.Trim()) }
  }
  $built = @(Get-ChildItem -Recurse -File $clientRoot -Include metin2client.exe,Metin2Release.exe -ErrorAction SilentlyContinue | Where-Object { $_.LastWriteTime -gt $buildStart } | Sort-Object LastWriteTime -Descending)
  $built | Select-Object -First 4 | ForEach-Object { L ("build:owsap exe " + $_.FullName + " " + $_.Length + " " + $_.LastWriteTime) }
  if ($built.Count -gt 0) {
    $script:BuiltExe = $built[0].FullName
    L ("build:owsap picked exe=" + $script:BuiltExe + " size=" + $built[0].Length)
  }
  L "build:owsap done"
  if (-not $SmokeOwsap) { exit 0 }
  L "smoke:owsap continuing into the normal launch with the archive-built exe"
}

if ($DumpEterpack) {
  Step "dump:eterpack - the archive's EterPack module into the evidence folder"
  $dst = Join-Path $shotDir 'eterpack'
  New-Item -ItemType Directory -Force -Path $dst | Out-Null
  $ep = Get-ChildItem -Recurse -Directory $clientRoot -ErrorAction SilentlyContinue | Where-Object { $_.FullName -match 'Srcs\\Client\\EterPack$' } | Select-Object -First 1
  if ($ep) {
    Copy-Item -Path (Join-Path $ep.FullName '*') -Destination $dst -Recurse -Force
    L ("dump: source=" + $ep.FullName)
  } else { L "dump: EterPack dir not found" }
  $base = Get-ChildItem -Recurse -Directory $clientRoot -ErrorAction SilentlyContinue | Where-Object { $_.FullName -match 'Srcs\\Client\\EterBase$' } | Select-Object -First 1
  if ($base) {
    foreach ($f in @('lzo.h','lzo.cpp','cipher.h','cipher.cpp','CRC32.cpp','CRC32.h','tea.h','tea.cpp')) {
      $p2 = Join-Path $base.FullName $f
      if (Test-Path $p2) { Copy-Item -Path $p2 -Destination (Join-Path $dst ('EterBase_' + $f)) -Force }
    }
    L ("dump: eterbase=" + $base.FullName)
  }
  # the whole EterBase module plus the config headers that carry the XTEA seed macros
  $ebDst = Join-Path $shotDir 'eterbase'
  New-Item -ItemType Directory -Force -Path $ebDst | Out-Null
  if ($base) {
    Copy-Item -Path (Join-Path $base.FullName '*') -Destination $ebDst -Recurse -Force
    L ("dump: eterbase full=" + $base.FullName)
  }
  $ui = Get-ChildItem -Recurse -File $clientRoot -Filter 'Locale_inc.h' -ErrorAction SilentlyContinue | Select-Object -First 1
  if ($ui) { Copy-Item -Path $ui.FullName -Destination (Join-Path $shotDir 'Locale_inc.h') -Force; L ("dump: Locale_inc=" + $ui.FullName) }
  foreach ($sd in @('service.h','StdAfx.h','LocaleService.h')) {
    $f2 = Get-ChildItem -Recurse -File $clientRoot -Filter $sd -ErrorAction SilentlyContinue | Where-Object { $_.FullName -match 'Srcs' } | Select-Object -First 2
    foreach ($x in $f2) { Copy-Item -Path $x.FullName -Destination (Join-Path $shotDir ('cfg_' + $x.Directory.Name + '_' + $x.Name)) -Force }
  }
  Get-ChildItem -Recurse -File $dst | Sort-Object FullName | ForEach-Object { L ("dump: " + $_.FullName.Replace($dst,'') + " " + $_.Length) }
  Get-ChildItem -Recurse -File $ebDst | Sort-Object FullName | ForEach-Object { L ("dump-eb: " + $_.Name + " " + $_.Length) }
  Get-ChildItem -File $shotDir | ForEach-Object { L ("dump-root: " + $_.Name + " " + $_.Length) }
  L "dump:eterpack done"
  exit 0
}

if ($DumpPml) {
  Step "dump:pml - the archive's packer, its config and helpers"
  $dst = Join-Path $shotDir 'pml'
  New-Item -ItemType Directory -Force -Path $dst | Out-Null
  $pmlDirs = @(Get-ChildItem -Recurse -Directory $clientRoot -ErrorAction SilentlyContinue | Where-Object { $_.Name -match '(?i)^PML$|PackMaker' })
  $seen = @{}
  foreach ($d in $pmlDirs) {
    foreach ($f in (Get-ChildItem -File $d.FullName -ErrorAction SilentlyContinue)) {
      $key = $f.Name + '|' + $f.Length
      if ($seen.ContainsKey($key)) { continue }
      $seen[$key] = 1
      Copy-Item -Path $f.FullName -Destination (Join-Path $dst ($d.Name + '_' + $f.Name)) -Force
    }
  }
  foreach ($pat in @('PackMakerLite.exe','PackMakerLite.json','PML_Pack.bat','PML_Unpack.bat','PackMakerLite.py','ReadMe.txt')) {
    foreach ($f in (Get-ChildItem -Recurse -File $clientRoot -Filter $pat -ErrorAction SilentlyContinue)) {
      $key = $f.Name + '|' + $f.Length
      if ($seen.ContainsKey($key)) { continue }
      $seen[$key] = 1
      Copy-Item -Path $f.FullName -Destination (Join-Path $dst $f.Name) -Force
    }
  }
  Get-ChildItem -Recurse -File $dst | Sort-Object Name | ForEach-Object { L ("dump-pml: " + $_.Name + " " + $_.Length) }
  $cfg = Join-Path $dst 'PackMakerLite.json'
  if (Test-Path $cfg) { L "--- PackMakerLite.json ---"; Get-Content $cfg | ForEach-Object { L ("    " + $_) } }
  L "dump:pml done"
  exit 0
}

if ($DumpPackkeys) {
  Step "dump:packkeys - pack key material and shipped pack headers"
  $sd = @(Get-ChildItem -Recurse -File $clientRoot -Filter 'ServiceDefs.h' -ErrorAction SilentlyContinue)
  L ("dump: ServiceDefs.h files=" + $sd.Count)
  foreach ($f in $sd) {
    L ("--- " + $f.FullName.Replace($clientRoot,''))
    $n = 0
    foreach ($line in (Get-Content $f.FullName -ErrorAction SilentlyContinue)) {
      if ($line -match 'SEED|TMaskValue|EKeyType|adwEterPackKey|EterPackKey') { L ("    " + $line.Trim()); $n++ }
      if ($n -ge 40) { break }
    }
  }
  $roots = @()
  foreach ($d in @('Srcs','Tools','Patcher')) {
    $p3 = Get-ChildItem -Recurse -Directory $clientRoot -ErrorAction SilentlyContinue | Where-Object { $_.Name -eq $d } | Select-Object -First 1
    if ($p3) { $roots += $p3.FullName }
  }
  $hits = @()
  foreach ($r in $roots) {
    $hits += @(Get-ChildItem -Recurse -File $r -Include *.h,*.cpp,*.c,*.py,*.json,*.ini,*.txt,*.bat -ErrorAction SilentlyContinue |
      Where-Object { $_.Length -lt 2000000 } |
      Select-String -Pattern 'adwEterPackKey|EterPackKey|XTEA_EIX_SEED|XTEA_EPK_SEED' -ErrorAction SilentlyContinue)
  }
  L ("dump: key symbol hits=" + $hits.Count)
  $i = 0
  foreach ($h in $hits) {
    if ($i -ge 60) { L "    (truncated)"; break }
    L ("    " + $h.Path.Replace($clientRoot,'') + ":" + $h.LineNumber + " " + $h.Line.Trim())
    $i++
  }
  foreach ($c in @(Get-ChildItem -Recurse -File $clientRoot -Filter 'PackMakerLite.json' -ErrorAction SilentlyContinue)) {
    L ("--- " + $c.FullName.Replace($clientRoot,''))
    Get-Content $c.FullName -ErrorAction SilentlyContinue | Select-Object -First 60 | ForEach-Object { L ("    " + $_) }
  }
  foreach ($rel in @('pack\root.eix','pack\locale.eix','pack\root.epk','pack\locale.epk','pack\Index')) {
    $fp = Join-Path $gameDir.FullName $rel
    if (Test-Path $fp) {
      $b = [System.IO.File]::ReadAllBytes($fp)
      $n = [Math]::Min(96, $b.Length)
      $hex = ($b[0..($n-1)] | ForEach-Object { $_.ToString('x2') }) -join ''
      L ("dump: " + $rel + " size=" + $b.Length + " head=" + $hex)
    } else { L ("dump: " + $rel + " missing") }
  }
  L "dump:packkeys done"
  exit 0
}

if ($DumpPySrc) {
  Step "dump:pysrc - the shipped python around the failing line, and where the missing name is used"
  $ci = @(Get-ChildItem -Recurse -File $clientRoot -Filter 'constInfo.py' -ErrorAction SilentlyContinue) | Select-Object -First 3
  foreach ($f in $ci) {
    L ("--- " + $f.FullName.Replace($clientRoot,'') + " " + $f.Length)
    $lines = Get-Content $f.FullName -ErrorAction SilentlyContinue
    for ($i = 100; $i -le [Math]::Min(130, $lines.Count); $i++) { L ("  ci|" + $i + " " + $lines[$i-1]) }
  }
  $pyHits = @(Get-ChildItem -Recurse -File $clientRoot -Include *.py -ErrorAction SilentlyContinue | Where-Object { $_.Length -lt 3000000 } | Select-String -Pattern 'GetCameraMode' -ErrorAction SilentlyContinue)
  L ("dump: GetCameraMode python hits=" + $pyHits.Count)
  $i2 = 0
  foreach ($h in $pyHits) { if ($i2 -ge 15) { break }; L ("  py| " + $h.Path.Replace($clientRoot,'') + ":" + $h.LineNumber + " " + $h.Line.Trim()); $i2++ }
  $cpHits = @(Get-ChildItem -Recurse -File $clientRoot -Include *.cpp,*.h -ErrorAction SilentlyContinue | Where-Object { $_.Length -lt 3000000 } | Select-String -Pattern 'GetCameraMode' -ErrorAction SilentlyContinue)
  L ("dump: GetCameraMode C++ hits=" + $cpHits.Count)
  $i3 = 0
  foreach ($h in $cpHits) {
    if ($i3 -ge 12) { break }
    L ("  cpp| " + $h.Path.Replace($clientRoot,'') + ":" + $h.LineNumber + " " + $h.Line.Trim())
    $arr = Get-Content $h.Path -ErrorAction SilentlyContinue
    for ($j = $h.LineNumber; $j -lt [Math]::Min($h.LineNumber + 6, $arr.Count); $j++) { L ("    ctx| " + $arr[$j].TrimEnd()) }
    $i3++
  }
  L "dump:pysrc done"
  exit 0
}

if ($AuditPyApi) {
  Step "audit:pyapi - module functions the shipped python calls"
  $pys = @(Get-ChildItem -Recurse -File $clientRoot -Include *.py -ErrorAction SilentlyContinue | Where-Object { $_.FullName -match '\\pack\\' -and $_.Length -lt 3000000 })
  L ("audit: python files=" + $pys.Count)
  foreach ($mod in @('app','net','chr','player','ui','systemSetting','wndMgr','grp','snd','event','eventMgr','mouseModule','ime','console','background','colorInfo','localeInfo','constInfo','networkModule','music','pack','dbg','grp','guild','exchange','shop','skill','item','chat','effect','quest','minimap','rank','safebox','mall','emotion','textTail','uiScriptLocale')) {
    $names = @{}
    foreach ($f in $pys) {
      $t = Get-Content $f.FullName -Raw -ErrorAction SilentlyContinue
      if (-not $t) { continue }
      foreach ($m in [regex]::Matches($t, '\b' + $mod + '\.([A-Za-z_][A-Za-z0-9_]*)')) { $names[$m.Groups[1].Value] = 1 }
    }
    if ($names.Count -gt 0) { L ("audit: " + $mod + " = " + (($names.Keys | Sort-Object) -join ", ")) }
  }
  L "audit:pyapi done"
}

if ($DumpPyConsts) {
  Step "dump:pyconsts - constants the archive's client modules add to python"
  $ui = Get-ChildItem -Recurse -Directory $clientRoot -ErrorAction SilentlyContinue | Where-Object { $_.FullName -match 'Srcs\\Client\\UserInterface$' } | Select-Object -First 1
  if (-not $ui) { L "dump: UserInterface source not found" } else {
    L ("dump: source=" + $ui.FullName)
    $files = Get-ChildItem -File $ui.FullName -Filter *.cpp -ErrorAction SilentlyContinue
    L ("dump: cpp files=" + $files.Count)
    foreach ($f in $files) {
      $n = 0
      foreach ($line in (Get-Content $f.FullName -ErrorAction SilentlyContinue)) {
        if ($line -match 'PyModule_AddIntConstant|PyModule_AddStringConstant') { L ("c| " + $f.Name + "| " + $line.Trim()); $n++ }
      }
      if ($n -gt 0) { L ("dump: " + $f.Name + " constants=" + $n) }
    }
  }
  L "dump:pyconsts done"
}

if ($DumpPyFile) {
  Step ("dump:py - " + $DumpPyFile)
  foreach ($want in ($DumpPyFile -split ',')) {
    $found = @(Get-ChildItem -Recurse -File $clientRoot -Filter $want -ErrorAction SilentlyContinue)
    L ("dump: " + $want + " matches=" + $found.Count)
    $f = $found | Where-Object { $_.FullName -match '\\pack\\' } | Select-Object -First 1
    if (-not $f) { $f = $found | Select-Object -First 1 }
    if ($f) {
      L ("--- " + $f.FullName.Replace($clientRoot,'') + " " + $f.Length)
      $lines = Get-Content $f.FullName -ErrorAction SilentlyContinue
      L ("dump: lines=" + $lines.Count)
      for ($i = 1; $i -le [Math]::Min(1400, $lines.Count); $i++) { L ("py|" + $i + " " + $lines[$i-1]) }
    } else { L "dump: file not found" }
  }
  L "dump:py done"
  exit 0
}

if ($DumpPyTree) {
  Step "dump:pytree - every python file the archive ships"
  $dst = Join-Path $shotDir 'pytree'
  New-Item -ItemType Directory -Force -Path $dst | Out-Null
  $roots = @()
  foreach ($pat in @('\\Pack$', '\\pack$')) {
    foreach ($d in (Get-ChildItem -Recurse -Directory $clientRoot -ErrorAction SilentlyContinue | Where-Object { $_.FullName -match $pat })) { $roots += $d.FullName }
  }
  $roots = $roots | Sort-Object -Unique
  L ("dump: roots=" + ($roots -join "; "))
  $n = 0
  foreach ($r in $roots) {
    foreach ($f in (Get-ChildItem -Recurse -File $r -Filter *.py -ErrorAction SilentlyContinue)) {
      $rel = $f.FullName.Substring($r.Length).TrimStart('\')
      $out = Join-Path $dst $rel
      $dir = Split-Path $out -Parent
      if (-not (Test-Path $dir)) { New-Item -ItemType Directory -Force -Path $dir | Out-Null }
      if (-not (Test-Path $out)) { Copy-Item $f.FullName $out -Force; $n++ }
    }
  }
  L ("dump: python files copied=" + $n)
  Get-ChildItem -Recurse -File $dst | Measure-Object -Property Length -Sum | ForEach-Object { L ("dump: pytree bytes=" + $_.Sum + " files=" + $_.Count) }
  L "dump:pytree done"
  exit 0
}

if ($PairRepack) {
  Step "pair:repack - rebuild the root pack from the loose tree with packtest/rootpatch on top"
  $srcRoot = Get-ChildItem -Recurse -Directory $clientRoot -ErrorAction SilentlyContinue | Where-Object { $_.FullName -match '\\pack\\root$' } | Select-Object -First 1
  if (-not $srcRoot) { $srcRoot = Get-ChildItem -Recurse -Directory $clientRoot -ErrorAction SilentlyContinue | Where-Object { $_.FullName -match '\\Pack\\root$' } | Select-Object -First 1 }
  if (-not $srcRoot) { L "pair:repack: loose Pack\\root not found" }
  else {
    $work = Join-Path $env:RUNNER_TEMP 'repackroot'
    if (Test-Path $work) { Remove-Item -Recurse -Force $work }
    New-Item -ItemType Directory -Force -Path $work | Out-Null
    $tree = Join-Path $work 'root'
    New-Item -ItemType Directory -Force -Path $tree | Out-Null
    Copy-Item -Path (Join-Path $srcRoot.FullName '*') -Destination $tree -Recurse -Force
    L ("pair:repack source=" + $srcRoot.FullName)
    # Overlay the patched pack scripts from this repository. The list comes from
    # packtest/rootpatch/manifest.txt (one filename per line, '#' comments), so adding a
    # patched script needs no edit here. Names are the archive's own, e.g. game.py,
    # interfacemodule.py, uizodiacwindow.py.
    $patchUrl = 'https://raw.githubusercontent.com/1500gb/win-render-probe/main/packtest/rootpatch/'
    $overlayNames = @('utils.py','uiscriptlocale.py')
    try {
      $manifest = (Invoke-WebRequest -Uri ($patchUrl + 'manifest.txt') -UseBasicParsing -TimeoutSec 60).Content
      $parsed = @()
      foreach ($line in ($manifest -split "`r?`n")) {
        $n = $line.Trim()
        if ($n -and -not $n.StartsWith('#')) { $parsed += $n }
      }
      if ($parsed.Count -gt 0) { $overlayNames = $parsed; L ("pair:repack manifest names=" + $parsed.Count) }
      else { L "pair:repack manifest empty, using built-in names" }
    } catch { L ("pair:repack manifest unavailable (" + $_.Exception.Message + "), using built-in names") }
    foreach ($name in $overlayNames) {
      try {
        Invoke-WebRequest -Uri ($patchUrl + $name) -OutFile (Join-Path $tree $name) -UseBasicParsing -TimeoutSec 120
        L ("pair:repack overlay " + $name + " bytes=" + (Get-Item (Join-Path $tree $name)).Length)
      } catch { L ("pair:repack overlay failed for " + $name + ": " + $_.Exception.Message) }
    }
    # the packer, its config and the tree it expects
    $pml = Get-ChildItem -Recurse -File $clientRoot -Filter 'PackMakerLite.exe' -ErrorAction SilentlyContinue | Select-Object -First 1
    $pmlJson = Get-ChildItem -Recurse -File $clientRoot -Filter 'PackMakerLite.json' -ErrorAction SilentlyContinue | Select-Object -First 1
    if (-not $pml) { L "pair:repack: PackMakerLite.exe not found" }
    else {
      Copy-Item $pml.FullName (Join-Path $work 'PackMakerLite.exe') -Force
      if ($pmlJson) { Copy-Item $pmlJson.FullName (Join-Path $work 'PackMakerLite.json') -Force }
      Push-Location $work
      try { $out = (& (Join-Path $work 'PackMakerLite.exe') --parallel --nolog -p root 2>&1 | Out-String); $rc = $LASTEXITCODE } finally { Pop-Location }
      L ("pair:repack rc=" + $rc)
      ($out -split "`n" | Select-Object -Last 10) | ForEach-Object { L ("  repack| " + $_) }
      $newEix = Join-Path $work 'root.eix'
      $newEpk = Join-Path $work 'root.epk'
      if ((Test-Path $newEix) -and (Test-Path $newEpk)) {
        $packDir = Get-ChildItem -Recurse -Directory $clientRoot -ErrorAction SilentlyContinue | Where-Object { $_.FullName -match 'full_client\\pack$' } | Select-Object -First 1
        if (-not $packDir) { $packDir = Get-ChildItem -Recurse -Directory $clientRoot -ErrorAction SilentlyContinue | Where-Object { $_.Name -eq 'pack' } | Select-Object -First 1 }
        Copy-Item $newEix (Join-Path $packDir.FullName 'root.eix') -Force
        Copy-Item $newEpk (Join-Path $packDir.FullName 'root.epk') -Force
        L ("pair:repack installed eix=" + (Get-Item (Join-Path $packDir.FullName 'root.eix')).Length + " epk=" + (Get-Item (Join-Path $packDir.FullName 'root.epk')).Length + " into " + $packDir.FullName)
        $hex = [System.IO.File]::ReadAllBytes($newEix)[0..15] | ForEach-Object { $_.ToString('x2') }
        L ("pair:repack eix head=" + ($hex -join ''))
      } else { L "pair:repack produced no root pair" }
    }
  }
}

if ($ProbePaths) {
  Step "probe:paths - do the login window scripts exist, loose and packed"
  $gameRoot = $gameDir.FullName
  $packDir = Join-Path $gameRoot 'pack'
  L ("probe: packDir=" + $packDir + " exists=" + (Test-Path $packDir))
  foreach ($rel in @('root\uiscript\loginwindow.py','uiscript\loginwindow.py','locale\tr\ui\loginwindow.py','locale\common\ui\loginwindow.py','locale\tr\ui\LoginWindow.py','patch\locale\common\ui\loginwindow.py','root\locale\tr\ui\loginwindow.py')) {
    $p1 = Join-Path $packDir $rel
    L ("probe: pack/" + $rel + " -> " + (Test-Path $p1))
  }
  foreach ($d in @(Get-ChildItem -Recurse -Directory $clientRoot -ErrorAction SilentlyContinue | Where-Object { $_.Name -eq 'locale' } | Select-Object -First 6)) {
    $kids = @(Get-ChildItem -Directory $d.FullName -ErrorAction SilentlyContinue | Select-Object -First 12 | ForEach-Object { $_.Name })
    L ("probe: dir " + $d.FullName.Replace($clientRoot,'') + " children=" + ($kids -join ","))
    $ui = Join-Path $d.FullName 'tr\ui'
    L ("probe:   tr\ui exists=" + (Test-Path $ui))
    if (Test-Path $ui) { $f = @(Get-ChildItem -File $ui -ErrorAction SilentlyContinue | Select-Object -First 8 | ForEach-Object { $_.Name }); L ("probe:   tr\ui files=" + ($f -join ",")) }
  }
  $lw = @(Get-ChildItem -Recurse -File $clientRoot -Filter 'loginwindow.py' -ErrorAction SilentlyContinue | Select-Object -First 10)
  foreach ($x in $lw) { L ("probe: loginwindow.py at " + $x.FullName.Replace($clientRoot,'') + " " + $x.Length) }
  L "probe:paths done"
}

if ($DumpPackName) {
  Step ("dump:pack - " + $DumpPackName)
  $pd = Join-Path $gameDir.FullName 'pack'
  foreach ($ext in @('eix','epk')) {
    $f = Join-Path $pd ($DumpPackName + '.' + $ext)
    if (Test-Path $f) {
      Copy-Item $f (Join-Path $shotDir ($DumpPackName + '.' + $ext)) -Force
      L ("dump:pack copied " + $f + " bytes=" + (Get-Item $f).Length)
    } else { L ("dump:pack missing " + $f) }
  }
  L "dump:pack done"
  exit 0
}

if ($DumpPackIndexName) {
  Step ("dump:packindex - " + $DumpPackIndexName)
  $pd = Join-Path $gameDir.FullName 'pack'
  $f = Join-Path $pd ($DumpPackIndexName + '.eix')
  if (Test-Path $f) {
    Copy-Item $f (Join-Path $shotDir ($DumpPackIndexName + '.eix')) -Force
    L ("dump:packindex copied " + $f + " bytes=" + (Get-Item $f).Length)
  } else { L ("dump:packindex missing " + $f) }
  L "dump:packindex done"
}

Step "launch"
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
  [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h, uint msg, IntPtr w, IntPtr l);
  [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h, ref RECT r);
  [DllImport("user32.dll")] public static extern bool ClientToScreen(IntPtr h, ref POINT p);
  [StructLayout(LayoutKind.Sequential)] public struct POINT { public int X, Y; }
  [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h, int c);
  [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
  [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h, IntPtr pid);
  [DllImport("user32.dll")] public static extern bool AttachThreadInput(uint idAttach, uint idAttachTo, bool fAttach);
  [DllImport("kernel32.dll")] public static extern uint GetCurrentThreadId();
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
      uint scan = MapVirtualKey((uint)(vk & 0xff), 0);
      INPUT[] a = new INPUT[2];
      a[0].type = 1; a[0].ki.wScan = (ushort)scan; a[0].ki.dwFlags = 0x0008;
      a[1].type = 1; a[1].ki.wScan = (ushort)scan; a[1].ki.dwFlags = 0x0008 | 0x0002;
      SendInput(2, a, Marshal.SizeOf(typeof(INPUT)));
      System.Threading.Thread.Sleep(60);
    }
  }
  // The client's hotkeys read DirectInput scan codes, not virtual-key codes: a
  // VK-only press reaches the window and does nothing in the game (the same lesson
  // shift taught in 6cf7c95, and the reason the basics C and I keys did nothing
  // while focus was already true). Enter and Esc are the two keys that have always
  // landed as plain virtual keys - the chat line and closing a window - so they keep
  // that path untouched and everything else goes out as a scan code.
  public static void Key(ushort vk) {
    INPUT[] a = new INPUT[2];
    if (vk == 0x0D || vk == 0x1B) {
      a[0].type = 1; a[0].ki.wVk = vk; a[0].ki.dwFlags = 0;
      a[1].type = 1; a[1].ki.wVk = vk; a[1].ki.dwFlags = 0x0002;
    } else {
      // Carry wVk as well as wScan. Scan-only presses rotate the character (the
      // DirectInput path) but still open no window, while a key that carries both
      // has never failed, so the hotkey path is the one that wants the virtual key.
      ushort sc = (ushort)MapVirtualKey((uint)vk, 0);
      a[0].type = 1; a[0].ki.wVk = vk; a[0].ki.wScan = sc; a[0].ki.dwFlags = 0x0008;
      a[1].type = 1; a[1].ki.wVk = vk; a[1].ki.wScan = sc; a[1].ki.dwFlags = 0x0008 | 0x0002;
    }
    SendInput(2, a, Marshal.SizeOf(typeof(INPUT)));
  }
  public static void Combo(ushort mod, ushort vk) {
    INPUT[] m = new INPUT[1];
    m[0].type = 1; m[0].ki.wVk = mod; m[0].ki.wScan = (ushort)MapVirtualKey((uint)mod, 0); m[0].ki.dwFlags = 0x0008;
    SendInput(1, m, Marshal.SizeOf(typeof(INPUT)));
    System.Threading.Thread.Sleep(70);
    Key(vk);
    System.Threading.Thread.Sleep(70);
    INPUT[] u = new INPUT[1];
    u[0].type = 1; u[0].ki.wVk = mod; u[0].ki.wScan = (ushort)MapVirtualKey((uint)mod, 0); u[0].ki.dwFlags = 0x0008 | 0x0002;
    SendInput(1, u, Marshal.SizeOf(typeof(INPUT)));
  }
}
"@

$script:gameHwnd = $hwnd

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
  Start-Sleep -Milliseconds 250
}
function RightHold([int]$x, [int]$y, [int]$ms) {
  [Win]::SetCursorPos($x, $y) | Out-Null
  Start-Sleep -Milliseconds 150
  [Win]::mouse_event(0x0008, 0, 0, 0, [IntPtr]::Zero)
  Start-Sleep -Milliseconds $ms
  [Win]::mouse_event(0x0010, 0, 0, 0, [IntPtr]::Zero)
  Start-Sleep -Milliseconds 250
}
function RightDrag([int]$x1, [int]$y1, [int]$x2, [int]$y2) {
  [Win]::SetCursorPos($x1, $y1) | Out-Null
  Start-Sleep -Milliseconds 200
  [Win]::mouse_event(0x0008, 0, 0, 0, [IntPtr]::Zero)
  Start-Sleep -Milliseconds 120
  for ($i = 1; $i -le 12; $i++) {
    $nx = [int]($x1 + ($x2 - $x1) * $i / 12)
    $ny = [int]($y1 + ($y2 - $y1) * $i / 12)
    [Win]::SetCursorPos($nx, $ny) | Out-Null
    Start-Sleep -Milliseconds 60
  }
  Start-Sleep -Milliseconds 120
  [Win]::mouse_event(0x0010, 0, 0, 0, [IntPtr]::Zero)
  Start-Sleep -Milliseconds 300
}
function KeyHold([int]$vk, [int]$ms) {
  # A held key needs the same scan-code path as Kbd::Key: a VK-only hold reaches the
  # window and the client ignores it, so a hold: step (the walk control in the basics
  # key test) would prove nothing even with delivery working.
  $n = [System.Runtime.InteropServices.Marshal]::SizeOf([type]'Kbd+INPUT')
  $sc = [uint16][Kbd]::MapVirtualKey([uint32]$vk, 0)
  $a = New-Object Kbd+INPUT[] 1
  $a[0].type = 1; $a[0].ki.wVk = [uint16]$vk; $a[0].ki.wScan = $sc; $a[0].ki.dwFlags = 0x0008
  [Kbd]::SendInput(1, $a, $n) | Out-Null
  Start-Sleep -Milliseconds $ms
  $b = New-Object Kbd+INPUT[] 1
  $b[0].type = 1; $b[0].ki.wVk = [uint16]$vk; $b[0].ki.wScan = $sc; $b[0].ki.dwFlags = 0x000A
  [Kbd]::SendInput(1, $b, $n) | Out-Null
  Start-Sleep -Milliseconds 150
}
function Wheel([int]$delta) {
  # mouse_event's delta parameter is a UInt32; a negative value must be passed
  # as its two's-complement form, otherwise PowerShell throws on the cast.
  $d = [uint32]0
  if ($delta -lt 0) { $d = [uint32]([int64]4294967296 + [int64]$delta) } else { $d = [uint32]$delta }
  [Win]::mouse_event(0x0800, 0, 0, $d, [IntPtr]::Zero)
  Start-Sleep -Milliseconds 250
}

Step "login"
if ($Mode -eq 'login' -and $AccountId -ne "") {
  Add-Type -AssemblyName System.Windows.Forms
  $proc.Refresh()
  $h = $proc.MainWindowHandle
  [Win]::ShowWindow($h, 9) | Out-Null
  Ensure-Focus $h | Out-Null
  Start-Sleep -Milliseconds 500
  Start-Sleep -Seconds 2
  L ("foreground=" + [Win]::GetForegroundWindow() + " target=" + $h)
  Shot "03-before-login"
  # the login window sits centred: click the id field, type, tab, type, enter
  $b = [System.Windows.Forms.SystemInformation]::VirtualScreen
  $cx = [int]($b.Width / 2); $cy = [int]($b.Height / 2)
  # server select: click the OK button, then wait for the login box. The button is
  # labelled "Tamam" in Turkish and "موافق" in Arabic, and it sits on the other side
  # of the dialog, so the position follows the UI language: 517,519 measured on the
  # Turkish server-select dialog, 281,527 on the Arabic one (run 53044905649,
  # 03-before-login).
  $okX = 517; $okY = 519
  $idX = 405; $idY = 249
  # Arabic (run 53078074461, 03a-after-server-ok): the OK button's centre is 284,519
  # and 281,527 landed in the 4px gap between "موافق" and "إنهاء", so the dialog never
  # advanced and nothing was ever typed. The login box's own fields sit in the same
  # place as the Turkish ones (measured on itb45 03a: id field centre 410,251), so the
  # field click is the same for both languages.
  if ($Lang -eq 'ae') { $okX = 284; $okY = 519; $idX = 405; $idY = 249 }
  # The server board refuses OK until a channel is picked: run 53300820557 clicked OK on a
  # fresh board and the client answered with a "Choose the channel" popup instead of the login
  # board. Click the first channel row (CH1, measured 525,209 on the 816x639 window at 0,0)
  # before OK; clicking an already-selected channel is harmless.
  $chanX = 525
  if ($Lang -eq 'ae') { $chanX = 505 }
  ClickAt $chanX 209
  Start-Sleep -Milliseconds 700
  Shot "03z-after-channel-pick"
  ClickAt $okX $okY
  Start-Sleep -Seconds 6
  Shot "03a-after-server-ok"
  # one click, then keyboard only: in loginwindow.py the ID field's Return moves focus
  # to the password field and the password's Return fires Login. Fewer blind clicks,
  # and no way to press "connect" with an empty field (which is what the client's own
  # "ID not entered" dialog was reporting).
  if ($idX -gt 0) {
    ClickAt $idX $idY
    Start-Sleep -Milliseconds 900
  } else {
    L "login: no field click (Arabic layout) - typing into the field the window focuses on open"
  }
  [Kbd]::Type($AccountId)
  Start-Sleep -Milliseconds 500
  [Kbd]::Key(0x0D)
  Start-Sleep -Milliseconds 700
  [Kbd]::Type($AccountPw)
  Start-Sleep -Milliseconds 500
  Shot "04-typed-credentials"
  # Enter inside the password field did not fire Login on this client (run 53300820557: no
  # socket opened, screen unchanged), so press the board's own Connect button too. Measured
  # 376,308 on the 816x639 window at 0,0.
  ClickAt 376 308
  Start-Sleep -Milliseconds 800
  Shot "04a-after-connect-click"
  [Kbd]::Key(0x0D)
  Start-Sleep -Milliseconds 800
  Start-Sleep -Seconds 2
  try {
    $conns = Get-NetTCPConnection -OwningProcess $proc.Id -ErrorAction SilentlyContinue | Where-Object { $_.RemoteAddress -ne '0.0.0.0' }
    if ($conns) { $conns | ForEach-Object { L ("client socket: dials_our_address=" + ($_.RemoteAddress -eq $ServerIp) + " port_offset_from_login=" + ([int]$_.RemotePort - [int]$LoginPort) + " state=" + $_.State) } }
    else { L "client opened no TCP connection after clicking connect" }
  } catch { L ("socket check failed: " + $_.Exception.Message) }
  # Sample the client's own sockets for 10s: a refused connect closes the socket before the
  # single check above runs, so the attempt is invisible unless it is watched.
  for ($si = 1; $si -le 10; $si++) {
    try {
      $sc2 = Get-NetTCPConnection -OwningProcess $proc.Id -ErrorAction SilentlyContinue | Where-Object { $_.RemoteAddress -ne '0.0.0.0' }
      if ($sc2) { $sc2 | ForEach-Object { L ("socket sample " + $si + "s: " + $_.RemoteAddress + ":" + $_.RemotePort + " state=" + $_.State) } }
      else { L ("socket sample " + $si + "s: none") }
    } catch { L ("socket sample " + $si + "s failed: " + $_.Exception.Message) }
    Start-Sleep -Milliseconds 1000
  }
  Start-Sleep -Seconds 1
  Shot "05a-connecting-3s"
  Start-Sleep -Seconds 3
  Shot "05b-connecting-6s"
  Start-Sleep -Seconds 4
  Shot "05c-connecting-10s"
  # character select: slot 1 is what Enter already picks. Other slots need the
  # select screen's own coordinates, which are only known once a run has reached it
  # and a frame has been measured - never guessed.
  # measured on the select screen (desktop pixels, 1024x768, game window at 0,0):
  # slot 1 is the default that Enter picks; the rest are clicked before the Enter.
  $slotX = 163
  if ($Lang -eq 'ae') { $slotX = 690 }
  $slotXY = @{ 1 = @($slotX,273); 2 = @($slotX,316); 3 = @($slotX,360); 4 = @($slotX,403) }
  # The client enters with whichever card was played last, so the slot must be pinned
  # by hand and the pick must be visible in the report: a frame of the select screen
  # before the click and one after it, plus the name we expect to find in the world.
  # The card order is NOT fixed: the client lists the character played last FIRST, so a
  # y value is a ROW and never a character. Read the order off the 05d frame and pass the
  # row in card:; a row guessed from a name pins whatever was played last. Arrows do
  # nothing on this screen - a staged run held Left x6 and Right x1 and the bright card
  # never moved - while a single click on the card itself selects it: basics-13 (run 14)
  # clicked 125,316 on row 2 and entered as AgentOne Lv.1, with 05d showing AgentTwo Lv.120
  # first and 05e showing AgentOne bright and its model loaded in the preview. The click
  # also has to land on the card, not the row: x=163 misses it, which is why six earlier
  # runs clicked at 163,316 and still entered the last-played character.
  $cardX = 125
  if ($Lang -eq 'ae') { $cardX = 690 }
  $cardY = @{ 1 = 273; 2 = 316; 3 = 360; 4 = 403 }
  if (-not $CardRow -and $CharacterSlot -gt 0) {
    $CardRow = $CharacterSlot
    L ("card row not given - falling back to row " + $CardRow + ", which is only right if the card order happens to match; check 05e")
  }
  Shot "05d-charselect"
  if ($SelectMode) {
    L "select mode: staying on the select screen - the step list below runs here"
  } else {
  if ($CardRow -gt 0) {
    $cy = $cardY[$CardRow]
    if ($cy) { L ("character select: single click " + $cardX + "," + $cy + " (row " + $CardRow + ") - which card enters is whatever 05e shows highlighted, not what this row number implies; the driver does not read the name, read it off 05e"); ClickAt $cardX $cy; Start-Sleep -Milliseconds 900 }
    else { L ("card row " + $CardRow + " does not exist on the select screen - entering with the last-played character") }
  } else { L "no card row and no character slot given - the client will enter with whichever card was played last" }
  Shot "05e-charpicked"
  [Kbd]::Key(0x0D)
  Start-Sleep -Seconds 8
  Shot "06-after-start"
  Start-Sleep -Seconds 8
  Shot "07-later"
  Start-Sleep -Seconds 10
  Shot "08-last"
  L ("hasExited after login attempt=" + $proc.HasExited)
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
  # A key cannot be the movement this sampler brackets: no hotkey has ever reached this
  # client (docs/KNOWN-LIMITATIONS.md), so a key press measures an idle screen under a
  # walking label - run 14 did exactly that and read 0.2 updates_per_second while the
  # character was walking on a click in the same run. Movement is a ground click, so the
  # click is the movement and the sampler spans it.
  [Kbd]::Key(0x27)
  Start-Sleep -Milliseconds 300
  Ensure-Focus $proc.MainWindowHandle | Out-Null
  # One click right after Ensure-Focus does not move the character: run 15 clicked once, the
  # sampler read 0.5 updates_per_second against 0.1 idle, and the world frame taken afterwards
  # shows the character had moved - so the walk happened at the step's own click, after the
  # sample. Click once to settle the focus, click again to walk, and sample the second click
  # for 8 seconds with no sleep in front of it.
  L "frame counter: right arrow pressed first, which this client ignores - the movement under test is the second ground click at 300,430"
  ClickAt 300 430
  Start-Sleep -Milliseconds 700
  ClickAt 300 430
  Measure-Frames 200 200 8 "walking-after-ground-click-200,200"
  [Kbd]::Key(0x25)
  Start-Sleep -Milliseconds 300
  Shot "09-world-a"
  Start-Sleep -Milliseconds 400
  Shot "10-world-b"
  Start-Sleep -Milliseconds 400
  Shot "11-world-c"

  # chat commands: Enter opens the chat line, type, Enter sends
  if ($ChatCommands) {
    $n = 0
    foreach ($cmd in ($ChatCommands -split ';')) {
      if (-not $cmd.Trim()) { continue }
      $n++
      $proc.Refresh()
      if ($proc.HasExited) { L ("client exited before chat command " + $cmd); break }
      Ensure-Focus $proc.MainWindowHandle | Out-Null
      Start-Sleep -Milliseconds 300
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
} else { L ("login skipped: mode=" + $Mode + " account='" + $AccountId + "'") }


Step "ui steps"
# The runner's console window sits over part of the desktop and lands in every
# screenshot. Minimise anything that is not the game before the first capture.
try {
  Get-Process | Where-Object { $_.MainWindowHandle -ne 0 -and $_.Id -ne $proc.Id } | ForEach-Object {
    try { [Win]::ShowWindow($_.MainWindowHandle, 6) | Out-Null; L ("minimised window: " + $_.ProcessName + " | " + $_.MainWindowTitle) } catch {}
  }
} catch { L ("minimise pass failed: " + $_.Exception.Message) }
Start-Sleep -Milliseconds 800

# Step list, semicolon separated. Every step shoots frames around itself, so the
# log and the screenshots say what each input actually did.
#   cmd:/level 40          type a chat command (Enter, type, Enter)
#   type:AgentOne          type text into the focused field (no Enter)
#   key:0x1B               press and release a key
#   hold:0x57,1400         hold a key down for ms
#   lclick:x,y  rclick:x,y  rhold:x,y,ms
#   rdrag:x1,y1,x2,y2      right-button drag (camera)
#   wheel:120              mouse wheel (zoom)
#   walk:x,y,ms            hold the LEFT button on the ground, shots at 0/1/2/3s
#   rwalk:x,y,ms           same with the RIGHT button
#   move:x,y   wait:ms   shot:name
$stepIdx = 0
foreach ($a in ($Steps -split ';')) {
  $a = $a.Trim()
  if (-not $a) { continue }
  $stepIdx++
  $proc.Refresh()
  if ($proc.HasExited) { L ("client exited before step " + $a); break }
  $fok = $false
  try { $fok = Ensure-Focus $proc.MainWindowHandle } catch {}
  Start-Sleep -Milliseconds 250
  $tag = ("s{0:d2}" -f $stepIdx)
  L ($tag + " focus=" + $fok + " foreground=" + [Win]::GetForegroundWindow() + " target=" + $proc.MainWindowHandle)
  try {
    if ($a -like 'cmd:*') {
      $c = $a.Substring(4).Trim()
      [Kbd]::Key(0x0D); Start-Sleep -Milliseconds 700
      [Kbd]::Type($c); Start-Sleep -Milliseconds 500
      Shot ($tag + "-typed")
      [Kbd]::Key(0x0D)
      L ($tag + " chat command: " + $c)
      Start-Sleep -Seconds 2; Shot ($tag + "-a")
      Start-Sleep -Seconds 2; Shot ($tag + "-b")
    } elseif ($a -like 'type:*') {
      # Type text into whatever field has focus (a mailbox compose box, not the chat
      # line): no Enter, so the run can wait and shoot before it submits.
      $t = $a.Substring(5)
      [Kbd]::Type($t)
      L ($tag + " type text: " + $t)
      Start-Sleep -Milliseconds 600; Shot ($tag + "-a")
    } elseif ($a -like 'hold:*') {
      $p = $a.Substring(5).Split(',')
      $vk = [Convert]::ToInt32($p[0], 16); $ms = [int]$p[1]
      KeyHold $vk $ms
      L ($tag + " hold key 0x" + $vk.ToString("X2") + " for " + $ms + "ms")
      Start-Sleep -Milliseconds 600; Shot ($tag + "-a")
    } elseif ($a -like 'walk:*' -or $a -like 'rwalk:*') {
      # A held mouse button on open ground, shot at 0, 1, 2 and 3 seconds, then after
      # release. walk: holds the left button (Metin2's move button), rwalk: holds the
      # right one, so one run can test both if the first produces no movement.
      $isRight = $a -like 'rwalk:*'
      $p = ($a.Substring($(if ($isRight) {6} else {5}))).Split(',')
      $x = [int]$p[0]; $y = [int]$p[1]
      $ms = 3000; if ($p.Count -gt 2) { $ms = [int]$p[2] }
      [Win]::SetCursorPos($x, $y) | Out-Null
      Start-Sleep -Milliseconds 250
      Shot ($tag + "-t0")
      if ($isRight) { [Win]::mouse_event(0x0008, 0, 0, 0, [IntPtr]::Zero) }
      else { [Win]::mouse_event(0x0002, 0, 0, 0, [IntPtr]::Zero) }
      L ($tag + $(if ($isRight) { " right" } else { " left" }) + " hold at " + $x + "," + $y + " for " + $ms + "ms")
      Start-Sleep -Milliseconds 1000; Shot ($tag + "-t1")
      Start-Sleep -Milliseconds 1000; Shot ($tag + "-t2")
      Start-Sleep -Milliseconds ($ms - 2000); Shot ($tag + "-t3")
      if ($isRight) { [Win]::mouse_event(0x0010, 0, 0, 0, [IntPtr]::Zero) }
      else { [Win]::mouse_event(0x0004, 0, 0, 0, [IntPtr]::Zero) }
      Start-Sleep -Milliseconds 600; Shot ($tag + "-after")
    } elseif ($a -like 'rdrag:*') {
      $p = $a.Substring(6).Split(',')
      RightDrag ([int]$p[0]) ([int]$p[1]) ([int]$p[2]) ([int]$p[3])
      L ($tag + " right drag " + $p[0] + "," + $p[1] + " -> " + $p[2] + "," + $p[3])
      Start-Sleep -Milliseconds 700; Shot ($tag + "-a")
    } elseif ($a -like 'wheel:*') {
      $d = [int]$a.Substring(6)
      Wheel $d
      L ($tag + " wheel " + $d)
      Start-Sleep -Milliseconds 600; Shot ($tag + "-a")
    } elseif ($a -like 'quit:*') {
      # close the client the way its own X button does, so the server sees a clean
      # logout and the character is offline for whatever happens next
      L ($tag + " quit: posting WM_CLOSE to the client window")
      [Win]::PostMessage($proc.MainWindowHandle, 0x0010, [IntPtr]::Zero, [IntPtr]::Zero) | Out-Null
      Start-Sleep -Milliseconds 2500; Shot ($tag + "-a")
      Start-Sleep -Milliseconds 2500; Shot ($tag + "-b")
      L ($tag + " client exited=" + $proc.HasExited)
    } elseif ($a -like 'size:*') {
      # resize the client window to an exact WxH and film the result twice, so a
      # capture can be taken at a chosen resolution without touching the desktop mode
      $p = $a.Substring(5).Split('x')
      $w2 = [int]$p[0]; $h2 = [int]$p[1]
      Ensure-Focus $proc.MainWindowHandle | Out-Null
      [Win]::MoveWindow($proc.MainWindowHandle, 0, 0, $w2, $h2, $true) | Out-Null
      L ($tag + " resize window to " + $w2 + "x" + $h2)
      Start-Sleep -Milliseconds 1500; Shot ($tag + "-a")
      Start-Sleep -Milliseconds 1200; Shot ($tag + "-b")
    } elseif ($a -like 'move:*') {
      $p = $a.Substring(5).Split(',')
      [Win]::SetCursorPos([int]$p[0], [int]$p[1]) | Out-Null
      L ($tag + " move " + $p[0] + "," + $p[1])
      Start-Sleep -Milliseconds 500; Shot ($tag + "-a")
    } elseif ($a -like 'dclick:*') {
      $p = $a.Substring(7).Split(',')
      $x = [int]$p[0]; $y = [int]$p[1]
      Shot ($tag + "-before")
      [Win]::SetCursorPos($x, $y) | Out-Null
      Start-Sleep -Milliseconds 150
      [Win]::mouse_event(0x0002, 0, 0, 0, [IntPtr]::Zero); Start-Sleep -Milliseconds 40
      [Win]::mouse_event(0x0004, 0, 0, 0, [IntPtr]::Zero); Start-Sleep -Milliseconds 120
      [Win]::mouse_event(0x0002, 0, 0, 0, [IntPtr]::Zero); Start-Sleep -Milliseconds 40
      [Win]::mouse_event(0x0004, 0, 0, 0, [IntPtr]::Zero)
      L ($tag + " double click " + $x + "," + $y)
      Start-Sleep -Milliseconds 700; Shot ($tag + "-a")
    } elseif ($a -like 'lclick:*' -or $a -like 'rclick:*' -or $a -like 'rhold:*') {
      $parts = $a.Split(':')
      $kind = $parts[0]
      $nums = $parts[1].Split(',')
      $x = [int]$nums[0]; $y = [int]$nums[1]
      Shot ($tag + "-before")
      if ($kind -eq 'lclick') { ClickAt $x $y; L ($tag + " left click " + $x + "," + $y) }
      elseif ($kind -eq 'rclick') { RightClickAt $x $y; L ($tag + " right click " + $x + "," + $y) }
      else {
        $ms = 3000
        if ($nums.Count -gt 2) { $ms = [int]$nums[2] }
        RightHold $x $y $ms
        L ($tag + " right hold " + $x + "," + $y + " " + $ms + "ms")
      }
      Start-Sleep -Milliseconds 700; Shot ($tag + "-a")
      Start-Sleep -Milliseconds 1500; Shot ($tag + "-b")
    } elseif ($a -like 'combo:*') {
      $p = $a.Substring(6).Split(',')
      $mod = [Convert]::ToInt32($p[0], 16); $vk = [Convert]::ToInt32($p[1], 16)
      Shot ($tag + "-before")
      [Kbd]::Combo([uint16]$mod, [uint16]$vk)
      L ($tag + " combo mod 0x" + $mod.ToString("X2") + " + key 0x" + $vk.ToString("X2"))
      Start-Sleep -Milliseconds 900; Shot ($tag + "-a")
      Start-Sleep -Milliseconds 900; Shot ($tag + "-b")
    } elseif ($a -like 'key:*') {
      $vk = [Convert]::ToInt32($a.Substring(4), 16)
      Shot ($tag + "-before")
      [Kbd]::Key([uint16]$vk)
      L ($tag + " key 0x" + $vk.ToString("X2"))
      Start-Sleep -Milliseconds 900; Shot ($tag + "-a")
      Start-Sleep -Milliseconds 900; Shot ($tag + "-b")
    } elseif ($a -like 'wait:*') {
      $ms = [int]$a.Substring(5)
      Start-Sleep -Milliseconds $ms
      L ($tag + " wait " + $ms + "ms")
    } elseif ($a -like 'shot:*') {
      Shot ($tag + "-" + $a.Substring(5))
    } else {
      L ($tag + " unknown step: " + $a)
    }
  } catch {
    L ($tag + " step failed: " + $a + " -> " + $_.Exception.Message)
  }
}
L ("ui steps done, client exited=" + $proc.HasExited)

Step "presentmon sample"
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

Step "post-run state"
Shot "02-after-sample"
$proc.Refresh()
L ("hasExited=" + $proc.HasExited)
Get-Process | Where-Object { $_.MainWindowTitle } | ForEach-Object { L ("window: " + $_.ProcessName + " | " + $_.MainWindowTitle) }
foreach ($f in @("syserr.txt","syslog.txt","log.txt")) {
  $p = Join-Path $workdir $f
  if (Test-Path $p) { L ("--- client " + $f); Get-Content $p -TotalCount 80 | ForEach-Object { L ("    " + $_) } }
}
$se = Get-ChildItem -Recurse -Directory $clientRoot -Filter 'syserr' -ErrorAction SilentlyContinue | Select-Object -First 1
if ($se) {
  $newest = Get-ChildItem -File $se.FullName | Sort-Object LastWriteTime -Descending | Select-Object -First 3
  foreach ($nf in $newest) {
    $seLines = @(Get-Content $nf.FullName -ErrorAction SilentlyContinue)
    L ("--- newest syserr " + $nf.Name + " (" + $nf.Length + " bytes on disk, " + $seLines.Count + " lines, " + $nf.LastWriteTime + ")")
    $shown = 0
    foreach ($ln in $seLines) {
      if ($shown -ge 600) { L ("    ... truncated at 600 lines"); break }
      L ("    " + (Mask $ln)); $shown++
    }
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
