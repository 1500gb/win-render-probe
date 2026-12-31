# Character pin for every driver.
#
# The client enters with whichever card was played last, and that state is shared
# across every test agent on the same account. A bare Enter is therefore not a
# choice: it is whatever somebody else ran last. Items run 52935025590 played
# AgentOne Lv.1 for that reason and every click landed on the wrong character -
# a run that plays the wrong character does not fail, it quietly tests nothing.
#
# So every run pins its card by hand and proves it with a select-screen frame
# before it does anything else. The card order is measured, not assumed: the
# FIRST card is AgentTwo (Lv.120) and the SECOND is AgentOne (Lv.1) - six basics
# runs that clicked the second row came in as AgentOne.
#
# Left clamps the highlight to the first card and stops there, so the pin is
# "Left x6, then Right n times".
$script:CharCards = @{ 'AgentTwo' = 0; 'AgentOne' = 1 }
$script:CharNames = @{ 0 = 'AgentTwo Lv.120'; 1 = 'AgentOne Lv.1' }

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
