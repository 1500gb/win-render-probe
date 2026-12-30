param(
  [Parameter(Mandatory=$true)][string]$ClientUrl,
  [string]$Plan = "social-smoke",
  [string]$PlanDir = "",
  [string]$Mode = "login",
  [string]$ServerIp = "",
  [string]$LoginPort = "11150",
  [string]$GamePort = "12101",
  [string]$AccountId = "",
  [string]$AccountPw = "",
  [int]$SampleSeconds = 20,
  [int64]$ExpectedBytes = 2027069716,
  [string]$CfgJson = "",
  [string]$RootPairUrl = "",
  [string]$RootEixSha = "",
  [string]$RootEpkSha = "",
  [string]$ResultsBranch = "results-social"
)
# Social and systems test driver.
#
# Same client bring-up as scripts/client-test.ps1 (download, verify, extract,
# point the client at the test server, install the server's own root pack pair,
# log in as the game account). What is different: after login it runs a PLAN -
# a small text file under scripts/plans/ - so a test is a sequence of key
# presses, clicks, typed chat lines and screenshots instead of a single list of
# chat commands. A plan can also bring up a second client instance so the
# character has a real counterpart for party, whisper, friends, mail and trade.
#
# Plan step grammar (one step per line, '#' starts a comment):
#   wait <seconds>
#   log <text>
#   shot <name>
#   crop <name> <x> <y> <w> <h>
#   key <NAME|0xNN>            e.g. key P, key ENTER, key F1, key 0x50
#   hold <NAME|0xNN> <ms>
#   type <text>                literal text into the focused window
#   chat <text>                Enter, text, Enter
#   click <x> <y>              absolute screen coordinates (client 1)
#   dclick <x> <y>
#   rclick <x> <y>
#   move <x> <y>
#   drag <x1> <y1> <x2> <y2>
#   focus1 / focus2            which client receives the next input
#   pos1 <x> <y> <w> <h>       move/resize client 1's window
#   pos2 <x> <y> <w> <h>
#   start2                     launch a second client instance
#   login2                     run the login click-through on client 2
#   click2 <x> <y>             window-relative click on client 2
#   dclick2 <x> <y>
#   type2 <text>
#   key2 <NAME|0xNN>
#   chat2 <text>
#   shot2 <name>
#
# Every line is echoed to report.txt with the time it ran, so a screenshot can
# always be tied to the step that produced it.

$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
$rep = Join-Path $env:RUNNER_TEMP 'report.txt'
$shotDir = Join-Path $env:RUNNER_TEMP 'shots'
New-Item -ItemType Directory -Force -Path $shotDir | Out-Null
New-Item -ItemType File -Force -Path $rep | Out-Null
function L($s) { $s = [string]$s; Write-Host $s; Add-Content -Path $rep -Value $s -Encoding utf8 }
function Step($s) { L ""; L ("=== " + $s + " ===") }
function Mask($s) { return ([string]$s -replace '\b(?:\d{1,3}\.){3}\d{1,3}\b', '<addr>') }
function Now { return (Get-Date).ToString('HH:mm:ss') }

if ($CfgJson) {
  $c = $CfgJson | ConvertFrom-Json
  if ($c.ip) { $ServerIp = $c.ip }
  if ($c.login_port) { $LoginPort = [string]$c.login_port }
  if ($c.game_port) { $GamePort = [string]$c.game_port }
  if ($c.account) { $AccountId = $c.account }
  if ($c.password) { $AccountPw = $c.password }
  if ($c.root_url) { $RootPairUrl = $c.root_url }
  if ($c.eix_sha) { $RootEixSha = $c.eix_sha }
  if ($c.epk_sha) { $RootEpkSha = $c.epk_sha }
}

if (-not $ServerIp) { throw "server address not provided" }
if (-not $PlanDir) { $PlanDir = Join-Path (Get-Location) 'scripts/plans' }

$clientRoot = "C:\client"

Step "run info"
L ("mode=" + $Mode + " plan=" + $Plan + " branch=" + $ResultsBranch)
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
if ($len -ne $ExpectedBytes) { throw ("archive size mismatch: got " + $len + " expected " + $ExpectedBytes) }

Step "verify and extract"
$seven = "C:\Program Files\7-Zip\7z.exe"
if (-not (Test-Path $seven)) { $seven = "C:\Program Files (x86)\7-Zip\7z.exe" }
if (-not (Test-Path $seven)) {
  L "7-Zip missing, installing"
  choco install 7zip -y --no-progress | Select-Object -Last 3
  $seven = "C:\Program Files\7-Zip\7z.exe"
}
if (-not (Test-Path $seven)) { throw "7-Zip not available" }
& $seven t $arc | Select-Object -Last 4 | ForEach-Object { L $_ }
if ($LASTEXITCODE -ne 0) { throw "7z integrity test failed" }
if (-not (Test-Path $clientRoot)) {
  New-Item -ItemType Directory -Force -Path $clientRoot | Out-Null
  & $seven x $arc "-o$clientRoot" -y | Select-Object -Last 3 | ForEach-Object { L $_ }
  if ($LASTEXITCODE -ne 0) { throw "extract failed" }
} else { L "already extracted" }
$all = Get-ChildItem -Recurse -File $clientRoot -ErrorAction SilentlyContinue
L ("extracted files=" + $all.Count + " bytes=" + ($all | Measure-Object Length -Sum).Sum)

Step "client inventory"
# Path list of everything in the archive, plus a copy of every small text file
# and python file. The client's own .py is where the UI, the keybinds and the
# chat command names live, so this is how the report can be grounded in the
# client instead of in memory.
$inv = Join-Path $env:RUNNER_TEMP 'inventory.txt'
$files = Get-ChildItem -Recurse -File $clientRoot -ErrorAction SilentlyContinue
$lines = @()
$lines += ("files=" + $files.Count + " bytes=" + ($files | Measure-Object Length -Sum).Sum)
$files | Sort-Object FullName | ForEach-Object { $lines += ($_.FullName.Replace($clientRoot,'') + " " + $_.Length) }
$lines | Select-Object -First 6000 | Set-Content -Path $inv -Encoding utf8
L ("inventory written: " + $files.Count + " files, " + ([math]::Min($lines.Count,6000)) + " lines")
$cf = Join-Path $env:RUNNER_TEMP 'clientfiles'
New-Item -ItemType Directory -Force -Path $cf | Out-Null
$copied = 0; $copiedBytes = 0
foreach ($f in $files) {
  if ($f.Extension -notmatch '^\.(py|txt|cfg|ini|xml|json|eix|pyc|mse|epk)$') { continue }
  if ($f.Length -gt 300000) { continue }
  if ($copiedBytes -gt 20000000) { break }
  $rel = $f.FullName.Replace($clientRoot,'').TrimStart('\')
  $dst = Join-Path $cf $rel
  $dir = Split-Path $dst -Parent
  if (-not (Test-Path $dir)) { New-Item -ItemType Directory -Force -Path $dir | Out-Null }
  try { Copy-Item $f.FullName $dst -Force; $copied++; $copiedBytes += $f.Length } catch {}
}
L ("client text/py files copied for the report: " + $copied + " (" + $copiedBytes + " bytes)")

Step "display"
Get-CimInstance Win32_VideoController | ForEach-Object { L ($_.Name + " | " + $_.VideoModeDescription) }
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
# The login click coordinates are fixed to a 1280x720 screen, so set it.
$target = New-Object DEVMODE
$target.dmSize = [System.Runtime.InteropServices.Marshal]::SizeOf($target)
if ([Disp]::EnumDisplaySettings($null, -1, [ref]$target) -ne 0) {
  $target.dmPelsWidth = 1280; $target.dmPelsHeight = 720; $target.dmBitsPerPel = 32
  $target.dmFields = 0x80000 -bor 0x100000 -bor 0x40000
  L ("ChangeDisplaySettings 1280x720 -> " + [Disp]::ChangeDisplaySettings([ref]$target, 0))
}

Add-Type @"
using System;
using System.Runtime.InteropServices;
public class Win {
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h, int c);
  [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
  [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
  [DllImport("user32.dll")] public static extern void mouse_event(uint f, uint dx, uint dy, uint d, IntPtr e);
  [DllImport("user32.dll")] public static extern bool MoveWindow(IntPtr h, int x, int y, int w, int hh, bool r);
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
  static void Tap(ushort vk) {
    INPUT[] a = new INPUT[2];
    a[0].type = 1; a[0].ki.wVk = vk; a[0].ki.dwFlags = 0;
    a[1].type = 1; a[1].ki.wVk = vk; a[1].ki.dwFlags = 0x0002;
    SendInput(2, a, Marshal.SizeOf(typeof(INPUT)));
  }
  public static void Type(string s) {
    foreach (char c in s) {
      short vk = VkKeyScanA((byte)c);
      if (vk == -1) { continue; }
      ushort key = (ushort)(vk & 0xff);
      bool shift = (vk & 0x100) != 0;
      bool ctrl  = (vk & 0x200) != 0;
      if (shift) { Tap(0x10); System.Threading.Thread.Sleep(20); }
      if (ctrl)  { Tap(0x11); System.Threading.Thread.Sleep(20); }
      Tap(key);
      System.Threading.Thread.Sleep(40);
      if (ctrl)  { Tap(0x11); System.Threading.Thread.Sleep(20); }
      if (shift) { Tap(0x10); System.Threading.Thread.Sleep(20); }
      System.Threading.Thread.Sleep(30);
    }
  }
  public static void Key(ushort vk) { Tap(vk); }
  public static void Hold(ushort vk, int ms) {
    INPUT[] a = new INPUT[1];
    a[0].type = 1; a[0].ki.wVk = vk; a[0].ki.dwFlags = 0;
    SendInput(1, a, Marshal.SizeOf(typeof(INPUT)));
    System.Threading.Thread.Sleep(ms);
    INPUT[] b = new INPUT[1];
    b[0].type = 1; b[0].ki.wVk = vk; b[0].ki.dwFlags = 0x0002;
    SendInput(1, b, Marshal.SizeOf(typeof(INPUT)));
  }
}
"@

$VK = @{
  'ENTER'=0x0D; 'RETURN'=0x0D; 'TAB'=0x09; 'ESC'=0x1B; 'ESCAPE'=0x1B; 'SPACE'=0x20
  'BACK'=0x08; 'BACKSPACE'=0x08; 'DELETE'=0x2E; 'INSERT'=0x2D; 'HOME'=0x24; 'END'=0x23
  'UP'=0x26; 'DOWN'=0x28; 'LEFT'=0x25; 'RIGHT'=0x27; 'PGUP'=0x21; 'PGDN'=0x22
  'SHIFT'=0x10; 'CTRL'=0x11; 'ALT'=0x12
}
for ($i = 1; $i -le 12; $i++) { $VK["F$i"] = 0x70 + ($i - 1) }
foreach ($ch in [char[]]'ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789') { $VK[[string]$ch] = [int][char]$ch }

function Resolve-Vk([string]$name) {
  $n = $name.Trim().ToUpper()
  if ($VK.ContainsKey($n)) { return [ushort]$VK[$n] }
  if ($n -match '^0X([0-9A-F]{1,2})$') { return [Convert]::ToUInt16($Matches[1], 16) }
  if ($n -match '^\d{1,3}$') { return [ushort][int]$n }
  throw ("unknown key name: " + $name)
}

function Shot($name) {
  $b = [System.Windows.Forms.SystemInformation]::VirtualScreen
  $bmp = New-Object System.Drawing.Bitmap $b.Width, $b.Height
  $g = [System.Drawing.Graphics]::FromImage($bmp)
  $g.CopyFromScreen($b.Left, $b.Top, 0, 0, $bmp.Size)
  $p = Join-Path $shotDir ($name + ".png")
  $bmp.Save($p, [System.Drawing.Imaging.ImageFormat]::Png)
  $g.Dispose(); $bmp.Dispose()
  L ("  shot " + $name + " " + (Get-Item $p).Length + "B")
}

function Crop($name, $x, $y, $w, $h) {
  $bmp = New-Object System.Drawing.Bitmap $w, $h
  $g = [System.Drawing.Graphics]::FromImage($bmp)
  $g.CopyFromScreen([int]$x, [int]$y, 0, 0, $bmp.Size)
  $p = Join-Path $shotDir ($name + ".png")
  $bmp.Save($p, [System.Drawing.Imaging.ImageFormat]::Png)
  $g.Dispose(); $bmp.Dispose()
  L ("  crop " + $name + " " + $w + "x" + $h + " at " + $x + "," + $y)
}

function ClickAt([int]$x, [int]$y, [string]$button = 'left') {
  [Win]::SetCursorPos($x, $y) | Out-Null
  Start-Sleep -Milliseconds 150
  if ($button -eq 'right') { [Win]::mouse_event(0x0008, 0, 0, 0, [IntPtr]::Zero); Start-Sleep -Milliseconds 80; [Win]::mouse_event(0x0010, 0, 0, 0, [IntPtr]::Zero) }
  else { [Win]::mouse_event(0x0002, 0, 0, 0, [IntPtr]::Zero); Start-Sleep -Milliseconds 80; [Win]::mouse_event(0x0004, 0, 0, 0, [IntPtr]::Zero) }
  Start-Sleep -Milliseconds 200
}

function DoubleClickAt([int]$x, [int]$y) {
  [Win]::SetCursorPos($x, $y) | Out-Null
  Start-Sleep -Milliseconds 120
  foreach ($i in 1..2) {
    [Win]::mouse_event(0x0002, 0, 0, 0, [IntPtr]::Zero)
    Start-Sleep -Milliseconds 40
    [Win]::mouse_event(0x0004, 0, 0, 0, [IntPtr]::Zero)
    Start-Sleep -Milliseconds 90
  }
  Start-Sleep -Milliseconds 200
}

function DragTo([int]$x1, [int]$y1, [int]$x2, [int]$y2) {
  [Win]::SetCursorPos($x1, $y1) | Out-Null
  Start-Sleep -Milliseconds 200
  [Win]::mouse_event(0x0002, 0, 0, 0, [IntPtr]::Zero)
  Start-Sleep -Milliseconds 150
  $steps = 12
  for ($i = 1; $i -le $steps; $i++) {
    $x = [int]($x1 + ($x2 - $x1) * $i / $steps); $y = [int]($y1 + ($y2 - $y1) * $i / $steps)
    [Win]::SetCursorPos($x, $y) | Out-Null
    Start-Sleep -Milliseconds 60
  }
  [Win]::mouse_event(0x0004, 0, 0, 0, [IntPtr]::Zero)
  Start-Sleep -Milliseconds 250
}

function Wait-Window($proc, [int]$seconds) {
  $deadline = (Get-Date).AddSeconds($seconds)
  while ((Get-Date) -lt $deadline) {
    Start-Sleep -Seconds 2
    $proc.Refresh()
    if ($proc.HasExited) { return [IntPtr]::Zero }
    if ($proc.MainWindowHandle -ne 0) { return $proc.MainWindowHandle }
  }
  return [IntPtr]::Zero
}

Step "client bring-up"
$exe = $null
$gameDir = Get-ChildItem -Recurse -Directory $clientRoot | Where-Object { $_.Name -match '^(full_client|game|Client)$' } | Select-Object -First 1
if (-not $gameDir) { $gameDir = Get-Item $clientRoot }
$cands = @(Get-ChildItem -Recurse -File -Include *.exe $clientRoot | Sort-Object Length -Descending)
$pick = $cands | Where-Object { $_.Name -match '(?i)metin2(Release|Client)?\.exe$' } | Select-Object -First 1
if (-not $pick) { $pick = $cands | Where-Object { $_.Name -match '(?i)metin|client' } | Select-Object -First 1 }
if (-not $pick) { $pick = $cands | Select-Object -First 1 }
$exe = $pick
$workdir = $exe.DirectoryName
L ("exe=" + $exe.Name + " size=" + $exe.Length + " workdir=" + $workdir)

$si = Get-ChildItem -Recurse -File $clientRoot -Filter 'serverinfo.py' -ErrorAction SilentlyContinue | Select-Object -First 1
if ($si -and $Mode -ne 'recon') {
  $orig = Get-Content $si.FullName -Raw
  $new = [regex]::Replace($orig, '\b(?:\d{1,3}\.){3}\d{1,3}\b', $ServerIp)
  if ($new -ne $orig) { Set-Content -Path $si.FullName -Value $new -Encoding ascii -NoNewline; L "rewrote serverinfo.py addresses" }
}
if ($Mode -ne 'recon') {
  "$ServerIp $LoginPort" | Set-Content -Path (Join-Path $workdir 'serverinfo.txt') -Encoding ascii
  L "wrote serverinfo.txt"
}
$epks = Get-ChildItem -Recurse -File $clientRoot -Include root.epk -ErrorAction SilentlyContinue
if ($si -and $epks) {
  $txt = Get-Content $si.FullName -Raw
  $m = [regex]::Match($txt, '\b(?:\d{1,3}\.){3}\d{1,3}\b')
  if ($m.Success -and $m.Value.Length -eq $ServerIp.Length) {
    $from = [System.Text.Encoding]::ASCII.GetBytes($m.Value)
    $to = [System.Text.Encoding]::ASCII.GetBytes($ServerIp)
    foreach ($f in $epks) {
      $bytes = [System.IO.File]::ReadAllBytes($f.FullName); $hits = 0
      for ($i = 0; $i -le $bytes.Length - $from.Length; $i++) {
        if ($bytes[$i] -eq $from[0]) {
          $ok = $true
          for ($j = 1; $j -lt $from.Length; $j++) { if ($bytes[$i + $j] -ne $from[$j]) { $ok = $false; break } }
          if ($ok) { for ($j = 0; $j -lt $to.Length; $j++) { $bytes[$i + $j] = $to[$j] }; $hits++; $i += $from.Length - 1 }
        }
      }
      if ($hits -gt 0) { [System.IO.File]::WriteAllBytes($f.FullName, $bytes); L ("patched " + $hits + " address(es) in " + $f.Name) }
    }
  }
}
$rootPack = Get-ChildItem -Recurse -File $clientRoot -Filter 'root.eix' -ErrorAction SilentlyContinue | Select-Object -First 1
if ($rootPack -and $RootPairUrl) {
  $packDir = $rootPack.DirectoryName
  $eixUrl = $RootPairUrl.TrimEnd('/') + '/root.eix'
  $epkUrl = $RootPairUrl.TrimEnd('/') + '/root.epk'
  $eix = Join-Path $env:RUNNER_TEMP 'root.eix'; $epk = Join-Path $env:RUNNER_TEMP 'root.epk'
  try {
    Invoke-WebRequest -Uri $eixUrl -OutFile $eix -UseBasicParsing -TimeoutSec 180
    Invoke-WebRequest -Uri $epkUrl -OutFile $epk -UseBasicParsing -TimeoutSec 180
    $tEpk = Join-Path $packDir 'root.epk'
    if (Test-Path $tEpk) { Copy-Item $tEpk ($tEpk + '.orig') -Force }
    Copy-Item $eix $rootPack.FullName -Force
    Copy-Item $epk $tEpk -Force
    L ("installed root pair eix=" + (Get-Item $rootPack.FullName).Length + " epk=" + (Get-Item $tEpk).Length)
  } catch { L ("root pair download failed: " + (Mask $_.Exception.Message)) }
}

Step "launch client 1"
Shot "00-desktop-before"
$proc1 = Start-Process -FilePath $exe.FullName -WorkingDirectory $workdir -PassThru
$hwnd1 = Wait-Window $proc1 75
L ("client1 pid=" + $proc1.Id + " hwnd=" + $hwnd1)
Start-Sleep -Seconds 6
Shot "01-after-launch"

$proc2 = $null; $hwnd2 = [IntPtr]::Zero
$pos2 = @(0, 0)
$focused = 1

function Focus1 { if ($hwnd1 -ne [IntPtr]::Zero) { [Win]::ShowWindow($hwnd1, 9) | Out-Null; [Win]::SetForegroundWindow($hwnd1) | Out-Null; Start-Sleep -Milliseconds 400 } }
function Focus2 { if ($hwnd2 -ne [IntPtr]::Zero) { [Win]::ShowWindow($hwnd2, 9) | Out-Null; [Win]::SetForegroundWindow($hwnd2) | Out-Null; Start-Sleep -Milliseconds 400 } }

function Login1 {
  Focus1
  Shot "02-login-before"
  ClickAt 517 519
  Start-Sleep -Seconds 6
  Shot "02a-server-ok"
  ClickAt 405 249
  Start-Sleep -Milliseconds 600
  [Kbd]::Type($AccountId)
  Start-Sleep -Milliseconds 400
  ClickAt 405 284
  Start-Sleep -Milliseconds 600
  [Kbd]::Type($AccountPw)
  Start-Sleep -Milliseconds 400
  Shot "02b-typed"
  ClickAt 369 309
  Start-Sleep -Seconds 10
  Shot "02c-after-connect"
  # character select: Enter takes the first character into the world
  [Kbd]::Key(0x0D)
  Start-Sleep -Seconds 10
  Shot "02d-in-world"
}

function Login2 {
  Focus2
  Shot "02e-client2-before"
  ClickAt 517 519
  Start-Sleep -Seconds 6
  Shot "02f-client2-server-ok"
  ClickAt 405 249
  Start-Sleep -Milliseconds 600
  [Kbd]::Type($AccountId)
  Start-Sleep -Milliseconds 400
  ClickAt 405 284
  Start-Sleep -Milliseconds 600
  [Kbd]::Type($AccountPw)
  Start-Sleep -Milliseconds 400
  ClickAt 369 309
  Start-Sleep -Seconds 10
  Shot "02g-client2-after-connect"
}

if ($Mode -eq 'login' -and $AccountId -ne "") {
  Step "login"
  Login1
} else {
  L ("login skipped: mode=" + $Mode)
}

Step "plan"
$planPath = Join-Path $PlanDir ($Plan + '.txt')
L ("plan file=" + $planPath)
if (-not (Test-Path $planPath)) {
  L "PLAN MISSING - nothing to run"
} else {
  Get-Content $planPath | ForEach-Object { L ("  | " + $_) }
  L ""
  $n = 0
  foreach ($raw in Get-Content $planPath) {
    $line = $raw.Trim()
    if (-not $line -or $line.StartsWith('#')) { continue }
    $n++
    $parts = $line -split '\s+', 2
    $verb = $parts[0].ToLower()
    $rest = ""
    if ($parts.Count -gt 1) { $rest = $parts[1] }
    L ("[" + $n + "] " + (Now) + " " + $line)
    switch ($verb) {
      'wait'   { Start-Sleep -Seconds ([double]$rest) }
      'log'    { L ("  note: " + $rest) }
      'shot'   { Shot $rest.Trim() }
      'crop'   { $a = $rest -split '\s+'; Crop $a[0] ([int]$a[1]) ([int]$a[2]) ([int]$a[3]) ([int]$a[4]) }
      'key'    { Focus1; [Kbd]::Key((Resolve-Vk $rest)); Start-Sleep -Milliseconds 250 }
      'hold'   { $a = $rest -split '\s+'; Focus1; [Kbd]::Hold((Resolve-Vk $a[0]), [int]$a[1]) }
      'type'   { Focus1; [Kbd]::Type($rest) }
      'chat'   { Focus1; [Kbd]::Key(0x0D); Start-Sleep -Milliseconds 500; [Kbd]::Type($rest); Start-Sleep -Milliseconds 400; [Kbd]::Key(0x0D); Start-Sleep -Milliseconds 600 }
      'click'  { $a = $rest -split '\s+'; Focus1; ClickAt ([int]$a[0]) ([int]$a[1]) }
      'dclick' { $a = $rest -split '\s+'; Focus1; DoubleClickAt ([int]$a[0]) ([int]$a[1]) }
      'rclick' { $a = $rest -split '\s+'; Focus1; ClickAt ([int]$a[0]) ([int]$a[1]) 'right' }
      'move'   { $a = $rest -split '\s+'; [Win]::SetCursorPos([int]$a[0], [int]$a[1]) | Out-Null; Start-Sleep -Milliseconds 200 }
      'drag'   { $a = $rest -split '\s+'; Focus1; DragTo ([int]$a[0]) ([int]$a[1]) ([int]$a[2]) ([int]$a[3]) }
      'focus1' { Focus1; $focused = 1 }
      'focus2' { Focus2; $focused = 2 }
      'pos1'   { $a = $rest -split '\s+'; if ($hwnd1 -ne [IntPtr]::Zero) { [Win]::MoveWindow($hwnd1, [int]$a[0], [int]$a[1], [int]$a[2], [int]$a[3], $true) | Out-Null }; Start-Sleep -Milliseconds 500 }
      'pos2'   { $a = $rest -split '\s+'; if ($hwnd2 -ne [IntPtr]::Zero) { [Win]::MoveWindow($hwnd2, [int]$a[0], [int]$a[1], [int]$a[2], [int]$a[3], $true) | Out-Null }; $pos2 = @([int]$a[0], [int]$a[1]); Start-Sleep -Milliseconds 500 }
      'start2' {
        $proc2 = Start-Process -FilePath $exe.FullName -WorkingDirectory $workdir -PassThru
        $hwnd2 = Wait-Window $proc2 60
        L ("  client2 pid=" + $proc2.Id + " hwnd=" + $hwnd2 + " exited=" + $proc2.HasExited)
        Start-Sleep -Seconds 6
      }
      'login2' { Login2 }
      'click2' { $a = $rest -split '\s+'; Focus2; ClickAt ([int]$a[0] + $pos2[0]) ([int]$a[1] + $pos2[1]) }
      'dclick2'{ $a = $rest -split '\s+'; Focus2; DoubleClickAt ([int]$a[0] + $pos2[0]) ([int]$a[1] + $pos2[1]) }
      'type2'  { Focus2; [Kbd]::Type($rest) }
      'key2'   { Focus2; [Kbd]::Key((Resolve-Vk $rest)); Start-Sleep -Milliseconds 250 }
      'chat2'  { Focus2; [Kbd]::Key(0x0D); Start-Sleep -Milliseconds 500; [Kbd]::Type($rest); Start-Sleep -Milliseconds 400; [Kbd]::Key(0x0D); Start-Sleep -Milliseconds 600 }
      'shot2'  { Focus2; Shot $rest.Trim() }
      default  { L ("  UNKNOWN STEP: " + $verb) }
    }
    if ($proc1.HasExited) { L ("  client1 exited during step " + $n); break }
  }
  L ""
  L ("plan steps executed=" + $n)
  Start-Sleep -Seconds 2
  Shot "90-plan-end"
}

Step "state"
foreach ($p in @($proc1, $proc2)) {
  if ($p) { $p.Refresh(); L ("pid=" + $p.Id + " exited=" + $p.HasExited + " title='" + $p.MainWindowTitle + "'") }
}
Get-Process | Where-Object { $_.MainWindowTitle } | ForEach-Object { L ("window: " + $_.ProcessName + " | " + $_.MainWindowTitle) }
foreach ($f in @("syserr.txt","syslog.txt","log.txt")) {
  $p = Join-Path $workdir $f
  if (Test-Path $p) { L ("--- " + $f); Get-Content $p -TotalCount 30 | ForEach-Object { L ("    " + (Mask $_)) } }
}
foreach ($p in @($proc1, $proc2)) { if ($p) { try { if (-not $p.HasExited) { Stop-Process -Id $p.Id -Force } } catch {} } }

Step "publish"
$pub = Join-Path $env:RUNNER_TEMP 'pub'
if (Test-Path $pub) { Remove-Item -Recurse -Force $pub }
New-Item -ItemType Directory -Force -Path $pub | Out-Null
Set-Location $pub
git init -q
git config user.email "actions@github.com"
git config user.name "social test"
git checkout -q -b $ResultsBranch
New-Item -ItemType Directory -Force -Path 'out' | Out-Null
Copy-Item $rep 'out/report.txt' -Force
if (Test-Path (Join-Path $env:RUNNER_TEMP 'inventory.txt')) { Copy-Item (Join-Path $env:RUNNER_TEMP 'inventory.txt') 'out/inventory.txt' -Force }
if (Test-Path (Join-Path $env:RUNNER_TEMP 'clientfiles')) { Copy-Item (Join-Path $env:RUNNER_TEMP 'clientfiles') 'out/clientfiles' -Recurse -Force }
Get-ChildItem $shotDir -File -ErrorAction SilentlyContinue | ForEach-Object { Copy-Item $_.FullName ('out/' + $_.Name) -Force }
git add -A
git commit -q -m ("social test " + $Plan + " " + (Get-Date -Format o))
# auth: reuse the credential actions/checkout already installed on the workspace repo.
# GITHUB_TOKEN is not an environment variable by default, so the old remote URL was
# "https://x-access-token:@github.com/..." and every push was rejected - silently,
# because PowerShell does not throw on a non-zero exit from git.
$auth = ""
try { $auth = (git -C $env:GITHUB_WORKSPACE config --get http.https://github.com/.extraheader) } catch { }
if ($auth) { git config http.https://github.com/.extraheader $auth }
elseif ($env:GITHUB_TOKEN) { git config http.https://github.com/.extraheader ("AUTHORIZATION: basic " + [Convert]::ToBase64String([Text.Encoding]::ASCII.GetBytes("x-access-token:" + $env:GITHUB_TOKEN))) }
else { L "publish: no git credential available from the checkout and no GITHUB_TOKEN" }
git remote add origin ("https://github.com/" + $env:GITHUB_REPOSITORY + ".git")
$pushOut = (git push -f origin $ResultsBranch 2>&1 | Out-String)
L ("git push output: " + $pushOut.Trim())
if ($LASTEXITCODE -ne 0) {
  L ("PUBLISH FAILED rc=" + $LASTEXITCODE)
  Add-Content -Path $rep -Value ("PUBLISH FAILED rc=" + $LASTEXITCODE + " " + $pushOut)
  L "done with a failed publish"
  exit 1
}
L ("pushed results to https://github.com/" + $env:GITHUB_REPOSITORY + "/tree/" + $ResultsBranch + "/out")

L "done"
exit 0
