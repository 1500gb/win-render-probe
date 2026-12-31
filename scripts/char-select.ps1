# Character pin for every driver.
#
# The client enters with whichever character was played last, and that state is shared
# across every test agent on the same account. A bare Enter is therefore not a choice:
# it is whatever somebody else ran last. Items run 52935025590 played AgentOne Lv.1 for
# that reason and every click landed on the wrong character - a run that plays the wrong
# character does not fail, it quietly tests nothing.
#
# Two measured facts decide the pin:
#  1. The card order follows the last-played character - the one entered last is listed
#     FIRST. Basics 52943523710 shot 05e with AgentTwo Lv.120 as the top card right after
#     a run that entered AgentTwo; items r22's select crop had AgentOne on top after a run
#     that entered AgentOne. So a fixed y is a row, never a character.
#  2. A single click on the card selects it. x=163 misses the card and six basics runs
#     still entered the last-played character; x=125 (Turkish) hits it. Arrows do nothing
#     on this screen - a staged run held Left x6 and Right x1 and the bright card never
#     moved - so this helper clicks and never presses a key.
#
# So the pin is a ROW, chosen by the caller from the select frame it just read. The helper
# frames the select screen before and after the click and logs that the card which enters
# is whichever one 05e shows highlighted - no row is turned into a character name here,
# because that mapping is exactly what goes stale when somebody else plays last.
function Invoke-CharacterPin {
  param(
    [int]$Row = 0,             # 1-based card row; 0 = no row given
    [int]$Slot = 0,            # legacy character slot index: a row fallback only, it names no character
    [string]$Expect = "",      # optional explicit expectation, checked against 05e - never derived from the slot
    [string]$Lang = "",
    [scriptblock]$Click = $null,
    [scriptblock]$Shot = $null,
    [scriptblock]$Log = $null
  )
  $cardX = 125
  $rowY = @(273, 316, 360, 403)
  if ($Lang -eq 'ae') { $cardX = 690; $rowY = @(307, 350, 393, 436) }
  if ($Log) { & $Log ("character pin: the card order follows the last-played character, so a row is not a name - row " + $Row + " is whoever ran last unless the select frame says otherwise") }
  if ($Shot) { & $Shot '05d-charselect' }
  if ($Row -ge 1 -and $Row -le 4) {
    $cy = $rowY[$Row - 1]
    $msg = "character pin: single click row " + $Row + " at " + $cardX + "," + $cy + " - the card that enters is whichever one 05e shows highlighted; read the name and level off that frame"
    if ($Expect) { $msg = $msg + " (caller expected " + $Expect + " - check it against 05e)" }
    if ($Log) { & $Log $msg }
    if ($Click) { & $Click $cardX $cy }
    Start-Sleep -Milliseconds 900
  } elseif ($Log) {
    & $Log "character pin: NO CARD ROW GIVEN - this run enters with the last-played character and proves nothing about the pick"
  }
  if ($Shot) { & $Shot '05e-charpicked' }
}
