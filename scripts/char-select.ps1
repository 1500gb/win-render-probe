# Character pin for every driver.
#
# The client enters with whichever card was played last, and that state is shared
# across every test agent on the same account. A bare Enter is therefore not a
# choice: it is whatever somebody else ran last. Items run 52935025590 played
# AgentOne Lv.1 for that reason and every click landed on the wrong character -
# a run that plays the wrong character does not fail, it quietly tests nothing.
#
# So every run pins its card by hand and proves it with a select-screen frame
# before it does anything else. The card order is measured, not assumed: run
# 52937614659's 05e frame shows AgentOne Lv.1 as the FIRST card (bright) and
# AgentTwo Lv.120 as the SECOND (dark). A click on a card does not select it -
# six basics runs clicked the right row and still entered whatever was played
# last - so the pin is arrows plus a frame, never a click.
#
# Left clamps the highlight to the first card and stops there, so the pin is
# "Left x6, then Right n times".
$script:CharCards = @{ 'AgentOne' = 0; 'AgentTwo' = 1 }
$script:CharNames = @{ 0 = 'AgentOne Lv.1'; 1 = 'AgentTwo Lv.120' }

function Invoke-CharacterPin {
  param(
    [string]$Target = 'AgentTwo',
    [int]$Slot = 0,          # legacy: 1 = AgentTwo, 2 = AgentOne
    [scriptblock]$Shot = $null,
    [scriptblock]$Log = $null
  )
  if ($Slot -gt 0) {
    if ($Slot -eq 1) { $Target = 'AgentTwo' } else { $Target = 'AgentOne' }
  }
  $idx = 0
  if ($script:CharCards.ContainsKey($Target)) { $idx = $script:CharCards[$Target] }
  else { $Target = 'AgentTwo'; $idx = 0 }
  if ($Log) { & $Log ("character pin: target=" + $Target + " (" + $script:CharNames[$idx] + ") card index=" + $idx + " - Left x6 then Right x" + $idx + "; the pick must be visible in 05e-charpicked") }
  if ($Shot) { & $Shot '05d-charselect' }
  for ($i = 0; $i -lt 6; $i++) { [Kbd]::Key(0x25); Start-Sleep -Milliseconds 250 }
  for ($i = 0; $i -lt $idx; $i++) { [Kbd]::Key(0x27); Start-Sleep -Milliseconds 250 }
  Start-Sleep -Milliseconds 400
  if ($Shot) { & $Shot '05e-charpicked' }
  return $idx
}
