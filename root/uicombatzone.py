# -*- coding: utf-8 -*-
"""Combat Zone - official battlefield window.

The window layout and all of its art come from the official client:
  UIScript/BattleFieldWindow.py
  d:/ymir work/ui/public/battle/*.sub  (+ ui/public_battle_001.dds)
Both are already part of the client pack, so nothing new has to be shipped
except this module.

Data path (official packets):
  HEADER_GC_SEND_COMBAT_ZONE    -> BINARY_CombatZone_Manager("OpenWindow"|"RefreshShop"|"StartFlashing")
  HEADER_GC_RANKING_COMBAT_ZONE -> BINARY_CombatZone_Manager("RegisterRank")
Requests: net.SendCombatZoneAction(action, value)
"""
import ui
import wndMgr
import player
import net
import app

CZ_ACTION_OPEN_RANKING			= 1
CZ_ACTION_CHANGE_PAGE_RANKING	= 2
CZ_ACTION_PARTICIPATE			= 3
CZ_ACTION_LEAVE					= 4
CZ_ACTION_REQUEST_POTION		= 5

CZ_RANKING_WEEKLY				= 1
CZ_RANKING_ALL					= 2

WINDOW_SCRIPT = "UIScript/BattleFieldWindow.py"

DAY_NAME = ("الاثنين", "الثلاثاء", "الأربعاء", "الخميس", "الجمعة", "السبت", "الأحد")

COLOR_TEXT = 0xFFE7D3A8
COLOR_GOOD = 0xFF7CE07C
COLOR_DIM  = 0xFF9A9A9A


def GetWeekDayIndex():
	import time
	return int(time.localtime().tm_wday)


def IsOpenNow():
	info = player.GetCombatZoneOpenTime(GetWeekDayIndex())
	if not info:
		return False
	sh, sm, eh, em = info
	import time
	now = time.localtime()
	cur = now.tm_hour * 60 + now.tm_min
	return (sh * 60 + sm) <= cur < (eh * 60 + em)


def GetTodayOpenText():
	info = player.GetCombatZoneOpenTime(GetWeekDayIndex())
	if not info:
		return ""
	return "%02d:%02d - %02d:%02d" % (info[0], info[1], info[2], info[3])


class CombatZoneWindow(ui.ScriptWindow):
	"""One window, two tabs - exactly like the official client."""

	def __init__(self):
		ui.ScriptWindow.__init__(self)
		self.page = CZ_RANKING_WEEKLY
		self.isLoaded = 0
		self.__LoadWindow()

	def __LoadWindow(self):
		if not self.LoadScript(WINDOW_SCRIPT):
			return

		self.isLoaded = 1

		self.titleName = self.GetChild("title_name")
		self.tabButtonCurrent = self.GetChild("tab_button_01")
		self.tabButtonAccum = self.GetChild("tab_button_02")
		self.myPoint = self.GetChild("my_point")
		self.notice = self.GetChild("notice")
		self.enterButton = self.GetChild("enter_button")
		self.prevButton = self.GetChild("prev_button")
		self.nextButton = self.GetChild("next_button")
		self.columnRank = self.GetChild("column_rank")
		self.columnName = self.GetChild("column_name")
		self.columnEmpire = self.GetChild("column_empire")
		self.columnPoint = self.GetChild("column_point")

		if self.tabButtonCurrent:
			self.tabButtonCurrent.SetEvent(ui.__mem_func__(self.__OnClickCurrent))
		if self.tabButtonAccum:
			self.tabButtonAccum.SetEvent(ui.__mem_func__(self.__OnClickAccum))
		if self.enterButton:
			self.enterButton.SetEvent(ui.__mem_func__(self.__OnClickEnter))
		if self.prevButton:
			self.prevButton.SetEvent(ui.__mem_func__(self.__OnClickLeave))
		if self.nextButton:
			self.nextButton.SetEvent(ui.__mem_func__(self.__OnClickPotion))

		# 11 ranking rows drawn under the official column headers
		self.rows = []
		for i in range(11):
			line = ui.TextLine()
			line.SetParent(self)
			line.SetPosition(30, 150 + i * 20)
			line.SetText("")
			line.SetFontColor(COLOR_TEXT)
			line.Show()
			self.rows.append(line)

		self.statusLine = ui.TextLine()
		self.statusLine.SetParent(self)
		self.statusLine.SetPosition(30, 118)
		self.statusLine.SetText("")
		self.statusLine.SetFontColor(COLOR_TEXT)
		self.statusLine.Show()

	def RefreshInfo(self):
		points, potionWait, kills, killLimit, running = player.GetCombatZoneInfo()

		if self.myPoint:
			self.myPoint.SetText("نقاطي: %d" % points)
		if self.notice:
			if potionWait > 0:
				self.notice.SetText("الجرعة بعد %d دقيقة" % (potionWait / 60))
			else:
				self.notice.SetText("الجرعة جاهزة")

		if running:
			text, color = "الإيفنت شغال دلوقتي", COLOR_GOOD
		elif IsOpenNow():
			text, color = "الدخول متاح (%s)" % GetTodayOpenText(), COLOR_GOOD
		else:
			text, color = "الدخول مقفول - موعد النهاردة %s" % GetTodayOpenText(), COLOR_DIM

		self.statusLine.SetText("%s   |   القتلات %d/%d" % (text, kills, killLimit))
		self.statusLine.SetFontColor(color)

	def RefreshRanking(self):
		data = player.GetCombatZoneRanking()
		for i in range(11):
			row = data[i] if (data and i < len(data)) else None
			if row:
				rank, name, empire, points = row
				self.rows[i].SetText("%2d.   %s      [%d]      %d" % (rank, name, empire, points))
			else:
				self.rows[i].SetText("%2d.   -" % (i + 1))
			self.rows[i].Show()

	def __OnClickCurrent(self):
		self.page = CZ_RANKING_WEEKLY
		net.SendCombatZoneAction(CZ_ACTION_CHANGE_PAGE_RANKING, CZ_RANKING_WEEKLY)

	def __OnClickAccum(self):
		self.page = CZ_RANKING_ALL
		net.SendCombatZoneAction(CZ_ACTION_CHANGE_PAGE_RANKING, CZ_RANKING_ALL)

	def __OnClickEnter(self):
		net.SendCombatZoneAction(CZ_ACTION_PARTICIPATE, 0)

	def __OnClickLeave(self):
		net.SendCombatZoneAction(CZ_ACTION_LEAVE, 0)

	def __OnClickPotion(self):
		net.SendCombatZoneAction(CZ_ACTION_REQUEST_POTION, 0)

	def OnPressEscapeKey(self):
		self.Close()
		return True

	def Close(self):
		self.Hide()


class CombatZoneMiniMapButton(ui.Button):
	"""Official B button. The event marker (E) is shown while the event runs."""

	def __init__(self):
		ui.Button.__init__(self)
		self.__SetState()
		self.SetEvent(self.__OnClick)
		self.Show()

		self.eventText = ui.TextLine()
		self.eventText.SetParent(self)
		self.eventText.SetPosition(9, -2)
		self.eventText.SetText("E")
		self.eventText.SetFontColor(0xFFFF4040)
		self.eventText.Hide()

	def __SetState(self):
		if player.GetCombatZoneInfo()[4] or IsOpenNow():
			self.SetUpVisual("d:/ymir work/ui/public/battle/buff_battle.sub")
			self.SetOverVisual("d:/ymir work/ui/public/battle/buff_battle.sub")
			self.SetDownVisual("d:/ymir work/ui/public/battle/buff_battle.sub")
		else:
			self.SetUpVisual("d:/ymir work/ui/public/battle/buff_battle_potion.sub")
			self.SetOverVisual("d:/ymir work/ui/public/battle/buff_battle_potion.sub")
			self.SetDownVisual("d:/ymir work/ui/public/battle/buff_battle_potion.sub")

	def Refresh(self):
		self.__SetState()
		if player.GetCombatZoneInfo()[4]:
			self.eventText.Show()
		else:
			self.eventText.Hide()

	def __OnClick(self):
		OpenWindow()


# ---------------------------------------------------------------------------
# module state used by BINARY_CombatZone_Manager
# ---------------------------------------------------------------------------
_window = None
_miniMapButton = None


def OpenWindow():
	global _window
	if not _window:
		_window = CombatZoneWindow()
	_window.RefreshInfo()
	_window.Show()


def CloseWindow():
	if _window:
		_window.Close()


def RefreshInfo():
	if _window:
		_window.RefreshInfo()
	if _miniMapButton:
		_miniMapButton.Refresh()


def RefreshRankingWindow():
	if _window:
		_window.RefreshRanking()


def AttachMiniMapButton(parent, x, y):
	global _miniMapButton
	if not _miniMapButton:
		_miniMapButton = CombatZoneMiniMapButton()
	_miniMapButton.SetParent(parent)
	_miniMapButton.SetPosition(x, y)
	_miniMapButton.Refresh()
	return _miniMapButton


def HandleManagerCommand(*args):
	"""Single entry point, mirrors the official client callbacks."""
	if not args:
		return

	cmd = args[0]

	if cmd == "OpenWindow":
		OpenWindow()
		RefreshInfo()
		net.SendCombatZoneAction(CZ_ACTION_OPEN_RANKING, 0)
		return

	if cmd == "RegisterRank":
		RefreshRankingWindow()
		return

	if cmd == "RefreshState":
		RefreshInfo()
		return

	if cmd == "StartFlashing":
		return

	if cmd == "RefreshShop":
		return
