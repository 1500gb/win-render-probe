import app
import ui
import player
import chr
import textTail
import math
import dbg
if app.ENABLE_GAME_OPTION_RENEWAL:
	import systemSetting

class PlayerGauge(ui.Gauge):
	def __init__(self, parent):
		ui.Gauge.__init__(self)

		self.SetParent(parent)
		self.AddFlag("not_pick")
		self.MakeGauge(100, "red")

		self.is_show_gauge = False

	def __del__(self):
		ui.Gauge.__del__(self)

	def Hide(self):
		self.SetPosition(-100, -100)
		ui.Gauge.Hide(self)

	def OnUpdate(self):
		playerIndex = player.GetMainCharacterIndex()

		(x, y, z) = textTail.GetPosition(playerIndex)

		isChat = textTail.IsChat(playerIndex)
		if math.isnan(x - self.GetWidth() / 2) or math.isnan(y + 5):
			dbg.TraceError("playerIndex = %d, x = %f, y = %f, width = %f, isChat = %d" % (playerIndex, x, y, self.GetWidth(), isChat))
			return

		ui.Gauge.SetPosition(self, int(x - self.GetWidth() / 2), int(y + 5) + isChat * 17)

	def RefreshGauge(self):
		cur_hp = player.GetStatus(player.HP)
		max_hp = player.GetStatus(player.MAX_HP)
		self.SetPercentage(cur_hp, max_hp)

		if self.is_show_gauge or (app.ENABLE_GAME_OPTION_RENEWAL and systemSetting.IsShowHpBar()):
			self.Show()
		else:
			if self.IsShow():
				if cur_hp > max_hp / 2:
					self.Hide()
			else:
				if cur_hp < max_hp / 2:
					self.OnUpdate()
					self.Show()

	if app.ENABLE_GAME_OPTION_RENEWAL:
		def HpBarOnOff(self, is_on):
			self.is_show_gauge = is_on
			self.RefreshGauge()

		def UpdateGauge(self):
			self.RefreshGauge()
	else:
		def EnableShowAlways(self):
			self.is_show_gauge = True
			self.RefreshGauge()

		def DisableShowAlways(self):
			self.is_show_gauge = False
			self.RefreshGauge()
