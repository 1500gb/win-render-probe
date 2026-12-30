# Windows on GitHub Actions as a game box - what was actually measured

Probe work done on 2026-12-29 on the `1500gb` GitHub account, answering one question:
can a GitHub-hosted Windows runner stand in for a Windows machine (join a tailnet, run a
Direct3D 9 game client, be filmed)? This branch holds the workflow as it ran, the probe
source, and the measured output.

**Short answer: yes, it draws, and at a usable speed - with two hard limits (6-hour
lifetime, no GPU) and one unmeasured thing (the real client's frame rate).**

## What works, proven on the runner

| Thing | Result |
|---|---|
| Actions on a public repo | Works, and standard runners are free/unlimited on public repos. The account's old billing problem only affects private repos. |
| Windows runner | `windows-latest` = **Windows Server 2025 Datacenter**, 4 vCPU / 16 GB / 14 GB SSD, x64 |
| Interactive desktop | Session **2**, not session 0. A window can be created, shown, captured |
| Display adapter | **Microsoft Hyper-V Video**, WDDM 1.3, DDI 12, "Display Memory" 8189 MB reported |
| Sound | **None.** dxdiag: "No sound card was found" |
| Direct3D 9 | `Direct3DCreate9` OK; HAL device (hardware and software vertex processing) OK; REF device OK; `Present` OK; front-buffer read-back shows the clear colour, so pixels really reach the screen |
| Direct3D 11 | WARP device OK at feature level 11_0 |
| Resolution | modes from 640x480 to **1920x1080**; `ChangeDisplaySettings` to 1920x1080, 1600x900, 1280x720, 1366x768 all return success |
| Toolchain | Visual Studio **18** Enterprise at `C:\Program Files\Microsoft Visual Studio\18\Enterprise`; `cl.exe` usable after `VC\Auxiliary\Build\vcvars64.bat` |
| Job lifetime | 6 hours is the documented per-job cap for hosted runners (docs: Actions limits). Everything on the box dies with the job |
| Tailscale | Proven in this same account on 2026-12-05 by `gate-ci-scratch/.github/workflows/rdp-manual.yml`: `tailscale/github-action` joined with a tagged ephemeral auth key, the step succeeded, it pulled a hash-checked file from a tailnet peer over the tunnel, and enabled RDP restricted to `100.64.0.0/10` |

## Measured speed (1280x720, software vertex processing, no GPU)

| Load | Result |
|---|---|
| clear + present only | ~1050-1200 fps |
| 2,000 triangles/frame | 482 fps |
| 10,000 triangles/frame | 143 fps |
| 40,000 triangles/frame | 38 fps |
| textured full-screen fill | ~280-375 Mpix/s (32 full-screen passes = 12.7 fps) |

That is roughly **1.5M triangles/sec and ~370 Mpix/s**. A town scene in a Metin2-era
client is tens of thousands of triangles, which lands in the "30-40 fps at 720p,
probably usable" range. **This is synthetic geometry, not the client.** The client's own
frame rate was never measured here.

**Trap worth remembering:** the first version of this probe reported ~900 fps for 2,000,
10,000 *and* 40,000 triangles. That was not speed, it was `D3DERR_INVALIDCALL`
(`0x8876086c`): `DrawPrimitiveUP` was called without `SetFVF`, so nothing was rasterised
and every frame cost the same. Always print the HRESULT of the draw call.

## What does not work / is unknown

- **No GPU.** Everything above is software rasterisation. GitHub's GPU runners are
  "larger runners", paid, and not on the free plan.
- **The box exists only while the job runs.** 6-hour cap, then it is gone with everything
  on it. No persistent Windows machine comes out of this.
- **Real client frame rate: unmeasured.** Needs the client archive, an account, and a
  session. Not done here.
- **No sound device.** Metin2-era clients sometimes refuse to start without one. Fix, if
  needed, is a signed virtual audio driver installed in the workflow. Untried.
- **First-run input.** A client that needs a server picked in a launcher needs scripted
  keystrokes (SendInput against the client window, same session). Untried here.

## First real obstacle

Not rendering - that works. The first practical obstacle was **knowing where the client
archive lives** (2.7 GB, on the game server, pulled at runtime; it must never go in the
repo). After that, the binding constraint is the 6-hour lifetime: a session is a
recording window, not a server.

## Files on this branch

- `probe.yml` - the workflow exactly as it ran (`workflow_dispatch`, `windows-latest`,
  20-minute timeout, `contents: write` so the output can be published to a branch)
- `probe.cpp` - the Direct3D probe source (device creation, front-buffer check, mode
  enumeration, triangle and fill load tests). It is embedded in `probe.yml` as a
  PowerShell here-string; this copy is the same text, standalone
- `measured-output.txt` - the observed output, transcribed from the run logs

## How it was driven

Everything was done through the browser on the signed-in account: create the public repo,
commit the workflow through the web editor, dispatch it from the Actions tab, read the
result. No token, no CLI, nothing pushed to any existing repo. The only thing that needed
a token was reading logs directly, which is why the workflow publishes its output to a
branch instead.
