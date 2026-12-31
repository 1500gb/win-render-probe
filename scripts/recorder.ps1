# Screen recorder for capture runs: real motion, not stills.
#
# The runner has no video tool, but it does have working network egress (every run
# downloads a 2GB client), and the driver already fetches PresentMon the same way.
# So the recorder fetches a static ffmpeg build on first use and captures the game
# window region with gdigrab.
#
# Used by a step token: record:<seconds> starts a capture of the pinned client
# region; the run carries on, and the file is collected with the rest of the
# output. Nothing here runs unless a step asks for it.
function Get-Ffmpeg {
  $ff = Join-Path $env:RUNNER_TEMP 'ffmpeg.exe'
  if ((Test-Path $ff) -and ((Get-Item $ff).Length -gt 20000000)) { return $ff }
  $zip = Join-Path $env:RUNNER_TEMP 'ffmpeg.zip'
  $url = 'https://github.com/BtbN/FFmpeg-Builds/releases/download/latest/ffmpeg-master-latest-win64-gpl.zip'
  L ("recorder: fetching ffmpeg from " + $url)
  try { curl.exe -L --fail --silent --show-error -o $zip $url } catch { L ("recorder: ffmpeg download threw: " + $_.Exception.Message); return $null }
  if (-not (Test-Path $zip)) { L "recorder: ffmpeg download produced no file"; return $null }
  L ("recorder: ffmpeg zip bytes=" + (Get-Item $zip).Length)
  $ex = Join-Path $env:RUNNER_TEMP 'ffx'
  if (Test-Path $ex) { Remove-Item -Recurse -Force $ex }
  try { Expand-Archive -Path $zip -DestinationPath $ex -Force } catch { L ("recorder: unzip threw: " + $_.Exception.Message); return $null }
  $found = Get-ChildItem -Recurse -File $ex -Filter 'ffmpeg.exe' -ErrorAction SilentlyContinue | Select-Object -First 1
  if (-not $found) { L "recorder: no ffmpeg.exe inside the zip"; return $null }
  Copy-Item $found.FullName $ff -Force
  L ("recorder: ffmpeg ready at " + $ff + " size=" + (Get-Item $ff).Length)
  return $ff
}

# Starts a capture of the client's client-area on the desktop, for $Seconds.
# $ClientX/$ClientY/$ClientW/$ClientH are the pinned client origin and size.
function Start-Recorder {
  param(
    [Parameter(Mandatory=$true)][int]$Seconds,
    [int]$ClientX = 8, [int]$ClientY = 31,
    [int]$ClientW = 800, [int]$ClientH = 600,
    [string]$OutPath = ""
  )
  $ff = Get-Ffmpeg
  if (-not $ff) { return $null }
  if (-not $OutPath) { $OutPath = Join-Path $env:RUNNER_TEMP 'capture.mp4' }
  $args = @(
    '-hide_banner','-loglevel','error','-y',
    '-f','gdigrab','-framerate','30',
    '-offset_x',("" + $ClientX),'-offset_y',("" + $ClientY),
    '-video_size',("" + $ClientW + "x" + $ClientH),
    '-i','desktop',
    '-t',("" + $Seconds),
    '-c:v','libx264','-preset','veryfast','-pix_fmt','yuv420p',
    $OutPath
  )
  L ("recorder: start " + $Seconds + "s region=" + $ClientX + "," + $ClientY + " " + $ClientW + "x" + $ClientH + " out=" + $OutPath)
  try {
    $p = Start-Process -FilePath $ff -ArgumentList $args -PassThru -WindowStyle Hidden -RedirectStandardError (Join-Path $env:RUNNER_TEMP 'ffmpeg_err.txt')
    return @{ proc = $p; path = $OutPath; started = (Get-Date) }
  } catch { L ("recorder: start threw: " + $_.Exception.Message); return $null }
}

function Stop-Recorder {
  param($Handle)
  if (-not $Handle) { return "" }
  $p = $Handle.proc
  try { if (-not $p.HasExited) { $p.WaitForExit(60000) | Out-Null } } catch { }
  try { if (-not $p.HasExited) { Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue; L "recorder: killed ffmpeg after the wait" } } catch { }
  $err = Join-Path $env:RUNNER_TEMP 'ffmpeg_err.txt'
  if (Test-Path $err) { Get-Content $err -ErrorAction SilentlyContinue | Select-Object -First 10 | ForEach-Object { L ("  ffmpeg-err| " + $_) } }
  if (Test-Path $Handle.path) {
    $len = (Get-Item $Handle.path).Length
    L ("recorder: wrote " + $Handle.path + " bytes=" + $len + " seconds=" + [int]((Get-Date) - $Handle.started).TotalSeconds)
    if ($len -lt 20000) { L "recorder: file is suspiciously small, the capture probably failed" }
    return $Handle.path
  }
  L "recorder: no output file"
  return ""
}
