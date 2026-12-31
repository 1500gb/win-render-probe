# Trailer capture spec

Written 2026-12-31 from the trailer side's requirements and what tonight's runs
actually produced. A capture run is judged against this, not against "we got
frames".

## Per shot
- 2.5 to 3.5 seconds of usable motion. A trailer shot is 1.2 to 2.4 seconds cut
  out of that; a still cannot be animated into one.
- Real motion means the character moving, mobs moving, hits landing. Not a
  static frame with a cursor blinking.

## Framing
- The game window only. No desktop, no taskbar, no runner console in shot.
- 16:9. The client currently runs 800x600 (4:3) and the drivers crop to 816x639
  for the window frame, so a 16:9 shot needs the client itself at 16:9 first -
  a resolution change, not a crop. Decided: 1024x576 windowed, inside the capture
  run only. It is exactly 16:9 and fits the runner's 1024x768 desktop; a windowed
  1280x720 does not fit that desktop, and fullscreen 1280x720 depends on a
  Hyper-V display mode nobody has tested, so it is a second attempt only if the
  1024x576 frames come back visibly soft.
  The capture run therefore also needs: metin2.cfg WIDTH 1024 / HEIGHT 576 /
  WINDOWED 1, its own pin rect, recorder offsets for 1024x576, and a remap of the
  few clicks that matter (mob click, attack holds) from the 800x600 frame - at
  1024x576 that is x1.28 across and x0.96 down.
- Game UI is acceptable if it cannot be hidden. Say which UI is on screen so the
  edit can work around it.

## Content
- Arabic client, /full_set, as Mohamed asked.
- The character has to be able to win or at least survive: set the level first
  and take a frame that proves the level took, then pick mobs below it. The
  Lv.100 boss over a Lv.1 character killed it in the ar2 run - that is the shot
  we have, and it is unusable.
- A boss kill is not required. Any real exchange with hits and movement is
  enough.
- A death screen or a respawn dialog is unusable and will not appear.
- Variety: three or four different shots - a wide map, a dungeon interior, a
  confrontation - not four versions of the same corner.

## Motion
Stills are the current state of the art: the driver samples PNGs. Real motion
needs a recorder on the runner, and the runner has no video tool - the
executable inventory carries only the client's own tools and presentmon for
frame timings. The reachable path is a static ffmpeg build fetched in the
workflow and `ffmpeg -f gdigrab -i title=METIN2 -t <seconds> out.mp4`, which is
a workflow-file change.
