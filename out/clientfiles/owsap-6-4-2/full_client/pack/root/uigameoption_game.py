#
# Filename: uiGameOption_Game.py
# Author: Owsap
# Description: Game Options
#

import app
if app.ENABLE_LEFT_SEAT:
	import os
import app
if app.ENABLE_GRAPHIC_ON_OFF:
	import grp
import wndMgr
import ui
import uiCommon
import uiToolTip
import uiPrivateShopBuilder
import uiScriptLocale
import systemSetting
import constInfo
import localeInfo
import background
import player
import chat
import net

class GameOptionWindowGame(ui.ScriptWindow):

	SHOW_TARGET_INFO = 0
	SHOW_CHATTING_WINDOW = 1
	SHOW_SALES_TEXT = 2
	SHOW_DAMAGE_TEXT = 3
	SHOW_NPC_NAME = 4
	SHOW_PET = 5
	SHOW_STRUCTURE_VIEW = 6
	SHOW_HP_BAR = 7
	SHOW_MONSTER_NAME = 8
	#SHOW_PLAYER_TITLE = 9

	ATTACKED_MOTION_SELF = 0
	ATTACKED_MOTION_ALL = 1

	if app.ENABLE_LEFT_SEAT:
		LEFT_SEAT_TIME_DATA = {
			player.LEFT_SEAT_TIME_10_MIN : uiScriptLocale.LEFT_SEAT_10_MIN,
			player.LEFT_SEAT_TIME_30_MIN : uiScriptLocale.LEFT_SEAT_30_MIN,
			player.LEFT_SEAT_TIME_90_MIN : uiScriptLocale.LEFT_SEAT_90_MIN,
		}

		LEFT_SEAT_LOGOUT_TIME_DATA = {
			player.LEFT_SEAT_LOGOUT_TIME_30_MIN : uiScriptLocale.LEFT_SEAT_30_MIN,
			player.LEFT_SEAT_LOGOUT_TIME_60_MIN : uiScriptLocale.LEFT_SEAT_60_MIN,
			player.LEFT_SEAT_LOGOUT_TIME_120_MIN : uiScriptLocale.LEFT_SEAT_120_MIN,
			player.LEFT_SEAT_LOGOUT_TIME_180_MIN : uiScriptLocale.LEFT_SEAT_180_MIN,
			player.LEFT_SEAT_LOGOUT_TIME_OFF : uiScriptLocale.LEFT_SEAT_OFF,
		}

		LEFT_SEAT_WAIT_TIME_INDEX = 0
		LEFT_SEAT_LOGOUT_WAIT_TIME_INDEX = 1
		LEFT_SEAT_WAIT_TIME_INDEX_MAX = 2

	SCROLL_STEP = 4

	def __init__(self, parent):
		ui.ScriptWindow.__init__(self)

		self.SetParent(parent)

		self.__Initialize()
		if app.ENABLE_LEFT_SEAT:
			self.__InitLeftSeat()

		from _weakref import proxy
		self.parent = proxy(parent)

		self.__LoadDialog()

		if app.ENABLE_LEFT_SEAT:
			self.left_seat_time_list_window = LeftSeatWaitTimeSelectWindow()
			self.left_seat_time_list_window.SetGameOptionWindow(self)

			self.left_seat_logout_list_window = LeftSeatLogoutTimeSelectWindow()
			self.left_seat_logout_list_window.SetGameOptionWindow(self)

	def __del__(self):
		ui.ScriptWindow.__del__(self)
		self.__Initialize()
		if app.ENABLE_LEFT_SEAT:
			self.__InitLeftSeat()

	def __Initialize(self):
		self.parent = None
		self.scrollbar = None
		self.list_window = None
		self.list_window_masking = None
		self.tooltip = None
		self.is_show_tooltip = False

		self.pvp_mode_button_dict = {}
		self.block_mode_button_list = []
		self.block_mode = 0
		self.name_color_mode_button_list = []
		self.always_show_name_button_list = []
		if app.ENABLE_MULTI_LANGUAGE_SYSTEM:
			self.always_show_country_button_list = []
		if app.WJ_SHOW_MOB_INFO:
			self.show_mob_info_button_list = []
		if app.ENABLE_OPTIMIZATION:
			self.other_char_attacked_button_list = []
		self.show_info_button_dict = {}
		if app.ENABLE_SLOT_CHAR_ENLARGEMENT:
			self.slot_char_enlarge_button_dict = {}

		self.init_question_dialog = None

	def __LoadDialog(self):
		loader = ui.PythonScriptLoader()
		loader.LoadScriptFile(self, "UIScript/GameOptionWindow_Game.py")

		self.list_window = self.GetChild("list_window")
		self.list_window_masking = self.GetChild("list_window_masking")
		self.list_window.SetClippingMaskWindow(self.list_window_masking)
		if localeInfo.IsARABIC():
			self.list_window.SetWindowHorizontalAlignCenter()
			self.list_window.SetPosition(0, 0)

		self.scrollbar = self.GetChild("scroll_bar")
		self.scrollbar.SetScrollEvent(ui.__mem_func__(self.__ScrollEvent))
		self.scrollbar.SetScrollStep(1.0 / float(self.SCROLL_STEP))

		self.pvp_mode_button_dict[player.PK_MODE_PEACE] = self.GetChild("pvp_peace")
		self.pvp_mode_button_dict[player.PK_MODE_REVENGE] = self.GetChild("pvp_revenge")
		self.pvp_mode_button_dict[player.PK_MODE_GUILD] = self.GetChild("pvp_guild")
		self.pvp_mode_button_dict[player.PK_MODE_FREE] = self.GetChild("pvp_free")

		self.pvp_mode_button_dict[player.PK_MODE_PEACE].SAFE_SetEvent(self.__OnClickPvPModePeaceButton)
		self.pvp_mode_button_dict[player.PK_MODE_PEACE].SetShowToolTipEvent(ui.__mem_func__(self.ShowGameOptionToolTip), uiScriptLocale.OPTION_PVPMODE_PEACE_TOOLTIP)
		self.pvp_mode_button_dict[player.PK_MODE_PEACE].SetHideToolTipEvent(ui.__mem_func__(self.CloseGameOptionToolTip))

		self.pvp_mode_button_dict[player.PK_MODE_REVENGE].SAFE_SetEvent(self.__OnClickPvPModeRevengeButton)
		self.pvp_mode_button_dict[player.PK_MODE_REVENGE].SetShowToolTipEvent(ui.__mem_func__(self.ShowGameOptionToolTip), uiScriptLocale.OPTION_PVPMODE_REVENGE_TOOLTIP)
		self.pvp_mode_button_dict[player.PK_MODE_REVENGE].SetHideToolTipEvent(ui.__mem_func__(self.CloseGameOptionToolTip))

		self.pvp_mode_button_dict[player.PK_MODE_GUILD].SAFE_SetEvent(self.__OnClickPvPModeGuildButton)
		self.pvp_mode_button_dict[player.PK_MODE_GUILD].SetShowToolTipEvent(ui.__mem_func__(self.ShowGameOptionToolTip), uiScriptLocale.OPTION_PVPMODE_GUILD_TOOLTIP)
		self.pvp_mode_button_dict[player.PK_MODE_GUILD].SetHideToolTipEvent(ui.__mem_func__(self.CloseGameOptionToolTip))

		self.pvp_mode_button_dict[player.PK_MODE_FREE].SAFE_SetEvent(self.__OnClickPvPModeFreeButton)
		self.pvp_mode_button_dict[player.PK_MODE_FREE].SetShowToolTipEvent(ui.__mem_func__(self.ShowGameOptionToolTip), uiScriptLocale.OPTION_PVPMODE_FREE_TOOLTIP)
		self.pvp_mode_button_dict[player.PK_MODE_FREE].SetHideToolTipEvent(ui.__mem_func__(self.CloseGameOptionToolTip))

		self.block_mode_button_list.append(self.GetChild("block_exchange_button"))
		self.block_mode_button_list.append(self.GetChild("block_party_button"))
		self.block_mode_button_list.append(self.GetChild("block_guild_button"))
		self.block_mode_button_list.append(self.GetChild("block_whisper_button"))
		self.block_mode_button_list.append(self.GetChild("block_friend_button"))
		self.block_mode_button_list.append(self.GetChild("block_party_request_button"))

		self.block_mode_button_list[0].SetToggleUpEvent(self.__OnClickBlockExchangeButton)
		self.block_mode_button_list[0].SetToggleDownEvent(self.__OnClickBlockExchangeButton)
		self.block_mode_button_list[1].SetToggleUpEvent(self.__OnClickBlockPartyButton)
		self.block_mode_button_list[1].SetToggleDownEvent(self.__OnClickBlockPartyButton)
		self.block_mode_button_list[2].SetToggleUpEvent(self.__OnClickBlockGuildButton)
		self.block_mode_button_list[2].SetToggleDownEvent(self.__OnClickBlockGuildButton)
		self.block_mode_button_list[3].SetToggleUpEvent(self.__OnClickBlockWhisperButton)
		self.block_mode_button_list[3].SetToggleDownEvent(self.__OnClickBlockWhisperButton)
		self.block_mode_button_list[4].SetToggleUpEvent(self.__OnClickBlockFriendButton)
		self.block_mode_button_list[4].SetToggleDownEvent(self.__OnClickBlockFriendButton)
		self.block_mode_button_list[5].SetToggleUpEvent(self.__OnClickBlockPartyRequest)
		self.block_mode_button_list[5].SetToggleDownEvent(self.__OnClickBlockPartyRequest)

		self.name_color_mode_button_list.append(self.GetChild("name_color_normal"))
		self.name_color_mode_button_list.append(self.GetChild("name_color_empire"))
		self.name_color_mode_button_list[0].SAFE_SetEvent(self.__OnClickNameColorModeButton, 0)
		self.name_color_mode_button_list[1].SAFE_SetEvent(self.__OnClickNameColorModeButton, 1)

		self.always_show_name_button_list.append(self.GetChild("always_show_name_on_button"))
		self.always_show_name_button_list[0].SAFE_SetEvent(self.__OnClickAlwaysShowNameButton, 1)
		self.always_show_name_button_list.append(self.GetChild("always_show_name_off_button"))
		self.always_show_name_button_list[1].SAFE_SetEvent(self.__OnClickAlwaysShowNameButton, 0)

		if app.ENABLE_MULTI_LANGUAGE_SYSTEM:
			self.always_show_country_button_list.append(self.GetChild("always_show_country_on_button"))
			self.always_show_country_button_list[0].SAFE_SetEvent(self.__OnClickAlwaysShowCountryButton, 1)
			self.always_show_country_button_list.append(self.GetChild("always_show_country_off_button"))
			self.always_show_country_button_list[1].SAFE_SetEvent(self.__OnClickAlwaysShowCountryButton, 0)

		if app.WJ_SHOW_MOB_INFO:
			self.show_mob_info_button_list.append(self.GetChild("show_mob_level_button"))
			self.show_mob_info_button_list[0].SetToggleUpEvent(self.__OnClickShowMobLevelButton)
			self.show_mob_info_button_list[0].SetToggleDownEvent(self.__OnClickShowMobLevelButton)
			self.show_mob_info_button_list.append(self.GetChild("show_mob_AI_flag_button"))
			self.show_mob_info_button_list[1].SetToggleUpEvent(self.__OnClickShowMobAIFlagButton)
			self.show_mob_info_button_list[1].SetToggleDownEvent(self.__OnClickShowMobAIFlagButton)

		if app.ENABLE_OPTIMIZATION:
			self.other_char_attacked_button_list.append(self.GetChild("other_char_attacked_all"))
			self.other_char_attacked_button_list[0].SAFE_SetEvent(self.__OnClickOtherCharAttacked, self.ATTACKED_MOTION_ALL)
			self.other_char_attacked_button_list[0].SetShowToolTipEvent(ui.__mem_func__(self.ShowGameOptionToolTip), uiScriptLocale.OPTION_ATTACKED_MOTION_ALL_DESC)
			self.other_char_attacked_button_list[0].SetHideToolTipEvent(ui.__mem_func__(self.CloseGameOptionToolTip))

			self.other_char_attacked_button_list.append(self.GetChild("other_char_attacked_self"))
			self.other_char_attacked_button_list[1].SAFE_SetEvent(self.__OnClickOtherCharAttacked, self.ATTACKED_MOTION_SELF)
			self.other_char_attacked_button_list[1].SetShowToolTipEvent(ui.__mem_func__(self.ShowGameOptionToolTip), uiScriptLocale.OPTION_ATTACKED_MOTION_SELF_DESC)
			self.other_char_attacked_button_list[1].SetHideToolTipEvent(ui.__mem_func__(self.CloseGameOptionToolTip))

		self.show_info_button_dict[self.SHOW_TARGET_INFO] = self.GetChild("show_target_info_button")
		self.show_info_button_dict[self.SHOW_CHATTING_WINDOW] = self.GetChild("show_chatting_window_button")
		self.show_info_button_dict[self.SHOW_SALES_TEXT] = self.GetChild("show_sales_text_button")
		self.show_info_button_dict[self.SHOW_DAMAGE_TEXT] = self.GetChild("show_damage_text_button")
		self.show_info_button_dict[self.SHOW_MONSTER_NAME] = self.GetChild("show_monster_name_text_button")
		self.show_info_button_dict[self.SHOW_STRUCTURE_VIEW] = self.GetChild("show_structure_view_mode_button")
		self.show_info_button_dict[self.SHOW_HP_BAR] = self.GetChild("show_hp_bar_text_button")
		if app.WJ_SHOW_MOB_INFO:
			self.show_info_button_dict[self.SHOW_NPC_NAME] = self.GetChild("show_npc_name_text_button")
			self.show_info_button_dict[self.SHOW_PET] = self.GetChild("show_pet_text_button")

		self.show_info_button_dict[self.SHOW_TARGET_INFO].SetToggleUpEvent(ui.__mem_func__(self.__OnClickShowTargetInfo), 0)
		self.show_info_button_dict[self.SHOW_TARGET_INFO].SetToggleDownEvent(ui.__mem_func__(self.__OnClickShowTargetInfo), 1)
		self.show_info_button_dict[self.SHOW_CHATTING_WINDOW].SetToggleUpEvent(ui.__mem_func__(self.__OnClickShowChattingWindow), 0)
		self.show_info_button_dict[self.SHOW_CHATTING_WINDOW].SetToggleDownEvent(ui.__mem_func__(self.__OnClickShowChattingWindow), 1)
		self.show_info_button_dict[self.SHOW_SALES_TEXT].SetToggleUpEvent(ui.__mem_func__(self.__OnClickShowSalesText), 0)
		self.show_info_button_dict[self.SHOW_SALES_TEXT].SetToggleDownEvent(ui.__mem_func__(self.__OnClickShowSalesText), 1)
		self.show_info_button_dict[self.SHOW_DAMAGE_TEXT].SetToggleUpEvent(ui.__mem_func__(self.__OnClickShowDamageText), 0)
		self.show_info_button_dict[self.SHOW_DAMAGE_TEXT].SetToggleDownEvent(ui.__mem_func__(self.__OnClickShowDamageText), 1)
		self.show_info_button_dict[self.SHOW_STRUCTURE_VIEW].SetToggleUpEvent(ui.__mem_func__(self.__OnClickStructViewMode), 0)
		self.show_info_button_dict[self.SHOW_STRUCTURE_VIEW].SetToggleDownEvent(ui.__mem_func__(self.__OnClickStructViewMode), 1)
		self.show_info_button_dict[self.SHOW_HP_BAR].SetToggleUpEvent(ui.__mem_func__(self.__OnClickShowHpBar), 0)
		self.show_info_button_dict[self.SHOW_HP_BAR].SetToggleDownEvent(ui.__mem_func__(self.__OnClickShowHpBar), 1)

		if app.ENABLE_GRAPHIC_ON_OFF:
			self.show_info_button_dict[self.SHOW_NPC_NAME].SetToggleUpEvent(ui.__mem_func__(self.__OnClickShowNpcName), 1)
			self.show_info_button_dict[self.SHOW_NPC_NAME].SetToggleDownEvent(ui.__mem_func__(self.__OnClickShowNpcName), 0)
			self.show_info_button_dict[self.SHOW_PET].SetToggleUpEvent(ui.__mem_func__(self.__OnClickShowPet), 1)
			self.show_info_button_dict[self.SHOW_PET].SetToggleDownEvent(ui.__mem_func__(self.__OnClickShowPet), 0)
			self.show_info_button_dict[self.SHOW_MONSTER_NAME].SetToggleUpEvent(ui.__mem_func__(self.__OnClickShowMonsterName), 1)
			self.show_info_button_dict[self.SHOW_MONSTER_NAME].SetToggleDownEvent(ui.__mem_func__(self.__OnClickShowMonsterName), 0)

		if app.ENABLE_SLOT_CHAR_ENLARGEMENT:
			self.slot_char_enlarge_button_dict[systemSetting.SLOT_CHAR_ENLARGE_MODE_ON] = self.GetChild("slot_char_enlarge_on_button")
			self.slot_char_enlarge_button_dict[systemSetting.SLOT_CHAR_ENLARGE_MODE_OFF] = self.GetChild("slot_char_enlarge_off_button")
			self.slot_char_enlarge_button_dict[systemSetting.SLOT_CHAR_ENLARGE_MODE_KEY] = self.GetChild("slot_char_enlarge_key_button")

			for mode, button in self.slot_char_enlarge_button_dict.items():
				button.SetEvent(ui.__mem_func__(self.__OnClickSlotCharModeButton), mode)

		if app.ENABLE_LEFT_SEAT:
			## left_seat_time
			self.left_seat_time_list_button = self.GetChild("left_seat_time_list_button")
			self.left_seat_time_list_button.SetEvent(ui.__mem_func__(self.__OnClickLeftSeatTimeOpenButton))
			self.left_seat_time_list_button.SetShowToolTipEvent(ui.__mem_func__(self.ShowGameOptionToolTip), localeInfo.LEFT_SEAT_WAIT_TIME_TOOLTIP)
			self.left_seat_time_list_button.SetHideToolTipEvent(ui.__mem_func__(self.CloseGameOptionToolTip))

			self.left_seat_list_time_arrow_button = self.GetChild("left_seat_list_time_arrow_button")
			self.left_seat_list_time_arrow_button.SetEvent(ui.__mem_func__(self.__OnClickLeftSeatTimeOpenButton))

			## left_seat_logout
			self.left_seat_logout_list_button = self.GetChild("left_seat_logout_list_button")
			self.left_seat_logout_list_button.SetEvent(ui.__mem_func__(self.__OnClickLeftSeatLogoutTimeOpenButton))
			self.left_seat_logout_list_button.SetShowToolTipEvent(ui.__mem_func__(self.ShowGameOptionToolTip), localeInfo.LEFT_SEAT_LOGOUT_WAIT_TIME_TOOLTIP)
			self.left_seat_logout_list_button.SetHideToolTipEvent(ui.__mem_func__(self.CloseGameOptionToolTip))

			self.left_seat_logout_list_arrow_button = self.GetChild("left_seat_logout_list_arrow_button")
			self.left_seat_logout_list_arrow_button.SetEvent(ui.__mem_func__(self.__OnClickLeftSeatLogoutTimeOpenButton))

		self.__SetPeacePKMode()

		self.tooltip = uiToolTip.ToolTip()
		self.tooltip.Hide()

	def __ScrollEvent(self):
		diff = self.list_window.GetHeight() - self.list_window_masking.GetHeight()
		if diff <= 0:
			return

		y = -int(self.scrollbar.GetPos() * diff)
		self.list_window.SetPosition(self.list_window.GetLocalPosition()[0], y)

		if app.ENABLE_LEFT_SEAT:
			self.__AdjustLeftSeatSelectWindowPosition()
			if y < 1.0:
				self.__LeftSeatListWindowAllHide()

	def __ClickRadioButton(self, button_list, button_index):
		try:
			selected_button = button_list[button_index]
		except IndexError:
			return

		for button in button_list:
			button.SetUp()

		selected_button.Down()

	def __CheckPvPProtectedLevelPlayer(self):
		if player.GetStatus(player.LEVEL) < constInfo.PVPMODE_PROTECTED_LEVEL:
			self.__SetPeacePKMode()
			chat.AppendChat(chat.CHAT_TYPE_INFO, localeInfo.OPTION_PVPMODE_PROTECT % (constInfo.PVPMODE_PROTECTED_LEVEL))
			return True

		return False

	def __SetPKMode(self, mode):
		if mode == player.PK_MODE_PROTECT:
			mode = player.PK_MODE_PEACE

		for button in self.pvp_mode_button_dict.values():
			button.SetUp()

		if self.pvp_mode_button_dict.has_key(mode):
			self.pvp_mode_button_dict[mode].Down()

	def __SetPeacePKMode(self):
		self.__SetPKMode(player.PK_MODE_PEACE)

	def __SetFreePKMode(self):
		self.__SetPKMode(player.PK_MODE_FREE)

	def __RefreshPVPButtonList(self):
		self.__SetPKMode(player.GetPKMode())

	def __OnClickPvPModePeaceButton(self):
		if self.__CheckPvPProtectedLevelPlayer():
			return

		self.__RefreshPVPButtonList()

		if constInfo.PVPMODE_ENABLE:
			net.SendCommandPacket("/pkmode 0")
		else:
			chat.AppendChat(chat.CHAT_TYPE_INFO, localeInfo.OPTION_PVPMODE_NOT_SUPPORT)

	def __OnClickPvPModeRevengeButton(self):
		if self.__CheckPvPProtectedLevelPlayer():
			return

		self.__RefreshPVPButtonList()

		if constInfo.PVPMODE_ENABLE:
			net.SendCommandPacket("/pkmode 1")
		else:
			chat.AppendChat(chat.CHAT_TYPE_INFO, localeInfo.OPTION_PVPMODE_NOT_SUPPORT)

	def __OnClickPvPModeGuildButton(self):
		if self.__CheckPvPProtectedLevelPlayer():
			return

		self.__RefreshPVPButtonList()

		if 0 == player.GetGuildID():
			chat.AppendChat(chat.CHAT_TYPE_INFO, localeInfo.OPTION_PVPMODE_CANNOT_SET_GUILD_MODE)
			return

		if constInfo.PVPMODE_ENABLE:
			net.SendCommandPacket("/pkmode 4")
		else:
			chat.AppendChat(chat.CHAT_TYPE_INFO, localeInfo.OPTION_PVPMODE_NOT_SUPPORT)

	def __OnClickPvPModeFreeButton(self):
		if self.__CheckPvPProtectedLevelPlayer():
			return

		self.__RefreshPVPButtonList()

		if constInfo.PVPMODE_ENABLE:
			net.SendCommandPacket("/pkmode 2")
		else:
			chat.AppendChat(chat.CHAT_TYPE_INFO, localeInfo.OPTION_PVPMODE_NOT_SUPPORT)

	def OnChangePKMode(self):
		self.__RefreshPVPButtonList()

	def OnBlockMode(self, mode):
		self.block_mode = mode
		self.RefreshBlock()

	def RefreshBlock(self):
		for i in xrange(len(self.block_mode_button_list)):
			if 0 != (self.block_mode & (1 << i)):
				self.block_mode_button_list[i].Down()
			else:
				self.block_mode_button_list[i].SetUp()

	def __OnClickBlockExchangeButton(self):
		self.RefreshBlock()
		net.SendCommandPacket("/setblockmode " + str(self.block_mode ^ player.BLOCK_EXCHANGE))

	def __OnClickBlockPartyButton(self):
		self.RefreshBlock()
		net.SendCommandPacket("/setblockmode " + str(self.block_mode ^ player.BLOCK_PARTY))

	def __OnClickBlockGuildButton(self):
		self.RefreshBlock()
		net.SendCommandPacket("/setblockmode " + str(self.block_mode ^ player.BLOCK_GUILD))

	def __OnClickBlockWhisperButton(self):
		self.RefreshBlock()
		net.SendCommandPacket("/setblockmode " + str(self.block_mode ^ player.BLOCK_WHISPER))

	def __OnClickBlockFriendButton(self):
		self.RefreshBlock()
		net.SendCommandPacket("/setblockmode " + str(self.block_mode ^ player.BLOCK_FRIEND))

	def __OnClickBlockPartyRequest(self):
		self.RefreshBlock()
		net.SendCommandPacket("/setblockmode " + str(self.block_mode ^ player.BLOCK_PARTY_REQUEST))

	def __SetNameColorMode(self, index):
		constInfo.SET_CHRNAME_COLOR_INDEX(index)

		systemSetting.SetEmpireNameColor(index)
		systemSetting.SaveCharConfig()

		self.__RefreshEmpireNameColorMode()

	def __OnClickNameColorModeButton(self, index):
		self.__SetNameColorMode(index)

	def __RefreshEmpireNameColorMode(self):
		index = systemSetting.IsShowEmpireNameColor()
		constInfo.SET_CHRNAME_COLOR_INDEX(index)
		self.__ClickRadioButton(self.name_color_mode_button_list, index)

	def RefreshAlwaysShowName(self):
		if systemSetting.IsAlwaysShowName():
			self.always_show_name_button_list[0].Down()
			self.always_show_name_button_list[1].SetUp()
		else:
			self.always_show_name_button_list[0].SetUp()
			self.always_show_name_button_list[1].Down()

	def __OnClickAlwaysShowNameButton(self, on_off):
		systemSetting.SetAlwaysShowNameFlag(on_off)
		systemSetting.SaveCharConfig()
		self.RefreshAlwaysShowName()

	if app.ENABLE_MULTI_LANGUAGE_SYSTEM:
		def RefreshAlwaysShowCountry(self):
			if systemSetting.IsAlwaysShowCountry():
				self.always_show_country_button_list[0].Down()
				self.always_show_country_button_list[1].SetUp()
			else:
				self.always_show_country_button_list[0].SetUp()
				self.always_show_country_button_list[1].Down()

		def __OnClickAlwaysShowCountryButton(self, on_off):
			systemSetting.SetAlwaysShowCountryFlag(on_off)
			systemSetting.SaveCharConfig()
			self.RefreshAlwaysShowCountry()

	if app.WJ_SHOW_MOB_INFO:
		def RefreshShowMobInfo(self):
			if systemSetting.IsShowMobLevel():
				self.show_mob_info_button_list[0].Down()
			else:
				self.show_mob_info_button_list[0].SetUp()

			if systemSetting.IsShowMobAIFlag():
				self.show_mob_info_button_list[1].Down()
			else:
				self.show_mob_info_button_list[1].SetUp()

		def __OnClickShowMobLevelButton(self):
			if systemSetting.IsShowMobLevel():
				systemSetting.SetShowMobLevel(False)
			else:
				systemSetting.SetShowMobLevel(True)
			systemSetting.SaveCharConfig()

			self.RefreshShowMobInfo()

		def __OnClickShowMobAIFlagButton(self):
			if systemSetting.IsShowMobAIFlag():
				systemSetting.SetShowMobAIFlag(False)
			else:
				systemSetting.SetShowMobAIFlag(True)
			systemSetting.SaveCharConfig()

			self.RefreshShowMobInfo()

	if app.ENABLE_OPTIMIZATION:
		def __RefreshOtherCharAttacked(self):
			if systemSetting.IsShowOtherCharAttacked():
				self.other_char_attacked_button_list[0].Down()
				self.other_char_attacked_button_list[1].SetUp()
			else:
				self.other_char_attacked_button_list[0].SetUp()
				self.other_char_attacked_button_list[1].Down()

		def __OnClickOtherCharAttacked(self, attacked_motion):
			systemSetting.SetShowOtherCharAttacked(attacked_motion)
			systemSetting.SaveCharConfig()
			self.__RefreshOtherCharAttacked()

	def __RefreshShowTargetInfo(self):
		on_off = systemSetting.IsShowTargetBoard()
		constInfo.SET_VIEW_OTHER_EMPIRE_PLAYER_TARGET_BOARD(on_off)

		if on_off:
			self.show_info_button_dict[self.SHOW_TARGET_INFO].Down()
		else:
			self.show_info_button_dict[self.SHOW_TARGET_INFO].SetUp()

	def __OnClickShowTargetInfo(self, on_off):
		constInfo.SET_VIEW_OTHER_EMPIRE_PLAYER_TARGET_BOARD(on_off)
		systemSetting.SetShowTargetBoard(on_off)
		systemSetting.SaveCharConfig()

		self.__RefreshShowTargetInfo()

	def __RefreshShowChatting(self):
		if systemSetting.IsViewChat():
			self.show_info_button_dict[self.SHOW_CHATTING_WINDOW].Down()
		else:
			self.show_info_button_dict[self.SHOW_CHATTING_WINDOW].SetUp()

	def __OnClickShowChattingWindow(self, on_off):
		systemSetting.SetViewChatFlag(on_off)
		systemSetting.SaveCharConfig()

		self.__RefreshShowChatting()

	def __RefreshShowSalesText(self):
		if systemSetting.IsShowSalesText():
			self.show_info_button_dict[self.SHOW_SALES_TEXT].Down()
		else:
			self.show_info_button_dict[self.SHOW_SALES_TEXT].SetUp()

	def __OnClickShowSalesText(self, on_off):
		systemSetting.SetShowSalesTextFlag(on_off)
		systemSetting.SaveCharConfig()

		self.__RefreshShowSalesText()
		uiPrivateShopBuilder.UpdateADBoard()

	def __RefreshShowDamageText(self):
		if systemSetting.IsShowDamage():
			self.show_info_button_dict[self.SHOW_DAMAGE_TEXT].Down()
		else:
			self.show_info_button_dict[self.SHOW_DAMAGE_TEXT].SetUp()

	def __OnClickShowDamageText(self, on_off):
		systemSetting.SetShowDamageFlag(on_off)
		systemSetting.SaveCharConfig()

		self.__RefreshShowDamageText()

	if app.ENABLE_GRAPHIC_ON_OFF:
		def __RefreshShowNpcName(self):
			if grp.GetNPCNameOnOffStatus():
				self.show_info_button_dict[self.SHOW_NPC_NAME].SetUp()
			else:
				self.show_info_button_dict[self.SHOW_NPC_NAME].Down()

		def __OnClickShowNpcName(self, is_show):
			grp.SetNPCNameOnOffStatus(is_show)
			systemSetting.SaveCharConfig()

			self.__RefreshShowNpcName()

		def __RefreshShowPet(self):
			if grp.GetPetOnOffStatus():
				self.show_info_button_dict[self.SHOW_PET].SetUp()
			else:
				self.show_info_button_dict[self.SHOW_PET].Down()

		def __OnClickShowPet(self, is_show):
			grp.SetPetOnOffStatus(is_show)
			systemSetting.SaveCharConfig()

			self.__RefreshShowPet()

		def __RefreshShowMonsterName(self):
			if grp.IsMonsterNameShow():
				self.show_info_button_dict[self.SHOW_MONSTER_NAME].SetUp()
			else:
				self.show_info_button_dict[self.SHOW_MONSTER_NAME].Down()

		def __OnClickShowMonsterName(self, is_show):
			grp.SetMonsterNameShow(is_show)
			systemSetting.SaveCharConfig()

			self.__RefreshShowMonsterName()

	def __RefreshStructViewMode(self):
		if systemSetting.GetStructureViewMode():
			self.show_info_button_dict[self.SHOW_STRUCTURE_VIEW].Down()
		else:
			self.show_info_button_dict[self.SHOW_STRUCTURE_VIEW].SetUp()

	def __OnClickStructViewMode(self, on_off):
		systemSetting.SetStructureViewMode(on_off)
		systemSetting.SaveCharConfig()

		self.__RefreshStructViewMode()

	def __RefreshShowHpBar(self):
		if systemSetting.IsShowHpBar():
			self.show_info_button_dict[self.SHOW_HP_BAR].Down()
		else:
			self.show_info_button_dict[self.SHOW_HP_BAR].SetUp()

	def __OnClickShowHpBar(self, is_show):
		systemSetting.SetShowHpBar(is_show)
		systemSetting.SaveCharConfig()

		self.__RefreshShowHpBar()

	if app.ENABLE_SLOT_CHAR_ENLARGEMENT:
		def __RefreshSlotCharMode(self):
			currentMode = systemSetting.GetSlotCharEnlargeMode()
			for mode, button in self.slot_char_enlarge_button_dict.items():
				if mode == currentMode:
					button.Down()
				else:
					button.SetUp()

		def __OnClickSlotCharModeButton(self, mode):
			systemSetting.SetSlotCharEnlargeMode(mode)
			systemSetting.SaveCharConfig()

			self.__RefreshSlotCharMode()

	if app.ENABLE_LEFT_SEAT:
		def __InitLeftSeat(self):
			self.is_load_left_seat_wait_time_data = False

			self.left_seat_time_index = -1
			self.left_seat_time_list_window = None
			self.left_seat_list_time_arrow_button = None
			self.left_seat_time_list_button = None

			self.left_seat_logout_time_index = -1
			self.left_seat_logout_list_window = None
			self.left_seat_logout_list_arrow_button = None
			self.left_seat_logout_list_button = None

		def __AdjustLeftSeatSelectWindowPosition(self):
			if self.left_seat_time_list_window:
				(x, y) = self.left_seat_time_list_button.GetGlobalPosition()
				self.left_seat_time_list_window.SetPosition(x, y)

			if self.left_seat_logout_list_window:
				(x, y) = self.left_seat_logout_list_button.GetGlobalPosition()
				self.left_seat_logout_list_window.SetPosition(x, y)

		def __LeftSeatListWindowAllHide(self):
			if self.left_seat_time_list_window:
				self.left_seat_time_list_window.Hide()

			if self.left_seat_logout_list_window:
				self.left_seat_logout_list_window.Hide()

		def __OnClickLeftSeatTimeOpenButton(self):
			if not self.left_seat_time_list_window.IsShow():
				self.left_seat_time_list_window.Show()
			else:
				self.left_seat_time_list_window.Hide()

		def __OnClickLeftSeatLogoutTimeOpenButton(self):
			if not self.left_seat_logout_list_window.IsShow():
				self.left_seat_logout_list_window.Show()
			else:
				self.left_seat_logout_list_window.Hide()

		def __CheckLeftSeatWaitTimeDataPath(self):
			try:
				path = os.path.join("UserData", "leftseat")
				if not os.path.exists(path):
					os.makedirs(path)
				return os.path.join(path, player.GetName())
			except Exception as e:
				import dbg
				dbg.TraceError("OptionDialog.CheckLeftSeatWaitTimeDataPath - %s" % (e))
				app.Abort()

		def __SaveLeftSeatData(self):
			try:
				path = self.__CheckLeftSeatWaitTimeDataPath()
				with open(path, "wt") as file:
					file.write("%d %d" % (self.left_seat_time_index, self.left_seat_logout_time_index))
			except Exception as e:
				import dbg
				dbg.TraceError("OptionDialog.SaveLeftSeatData - %s" % (e))
				app.Abort()

		def LoadLeftSeatWaitTimeIndexData(self):
			if self.is_load_left_seat_wait_time_data:
				return

			try:
				path = self.__CheckLeftSeatWaitTimeDataPath()

				if not os.path.exists(path):
					with open(path, "wt") as file:
						file.write("%d\t%d\n" % (player.LEFT_SEAT_TIME_10_MIN, player.LEFT_SEAT_LOGOUT_TIME_180_MIN))

					self.SetLeftSeatTime(player.LEFT_SEAT_TIME_10_MIN, True)
					self.SetLeftSeatLogoutTime(player.LEFT_SEAT_LOGOUT_TIME_180_MIN, True)

					self.is_load_left_seat_wait_time_data = True
					return

				with open(path, "rt") as file:
					line = file.readline().strip()

				if not line:
					self.SetLeftSeatTime(0, False)
					self.SetLeftSeatLogoutTime(0, False)
					return

				tokens = line.split()
				if len(tokens) == 2:
					seat_time, logout_time = map(int, tokens)

					self.SetLeftSeatTime(seat_time, True)
					self.SetLeftSeatLogoutTime(logout_time, True)

					self.is_load_left_seat_wait_time_data = True
				else:
					self.SetLeftSeatTime(0, False)
					self.SetLeftSeatLogoutTime(0, False)

			except Exception as e:
				import dbg
				dbg.TraceError("OptionDialog.LoadLeftSeatWaitTimeIndexData - %s" % (e))
				app.Abort()

		def SetLeftSeatTime(self, time_index, is_save = True):
			if self.left_seat_time_list_window.IsShow():
				self.left_seat_time_list_window.Hide()

			if time_index == self.left_seat_time_index:
				return

			text = self.LEFT_SEAT_TIME_DATA.get(time_index)
			if text is None:
				return

			self.left_seat_time_index = time_index
			self.left_seat_time_list_button.SetText(text)

			net.SendLeftSeatWaitTimeIndexPacket(time_index)

			if is_save:
				self.__SaveLeftSeatData()

		def SetLeftSeatLogoutTime(self, time_index, is_save = True):
			if self.left_seat_logout_list_window.IsShow():
				self.left_seat_logout_list_window.Hide()

			if time_index == self.left_seat_logout_time_index:
				return

			text = self.LEFT_SEAT_LOGOUT_TIME_DATA.get(time_index)
			if text is None:
				return

			self.left_seat_logout_time_index = time_index
			self.left_seat_logout_list_button.SetText(text)

			net.SendLeftSeatOffPacket(time_index)

			if is_save:
				self.__SaveLeftSeatData()

		#def SetTop(self):
		#	if self.left_seat_time_list_window:
		#		self.left_seat_time_list_window.SetTop()
		#
		#	if self.left_seat_logout_list_window:
		#		self.left_seat_logout_list_window.SetTop()

		def OnMoveWindow(self, x, y):
			self.__AdjustLeftSeatSelectWindowPosition()

	def Show(self):
		ui.ScriptWindow.Show(self)

		if localeInfo.IsARABIC():
			self.SetWindowHorizontalAlignCenter()
			self.SetPosition(8, 32)

	def Close(self):
		ui.ScriptWindow.Hide(self)

		if app.ENABLE_LEFT_SEAT:
			self.__LeftSeatListWindowAllHide()

	def SetTop(self):
		if app.ENABLE_LEFT_SEAT:
			if self.left_seat_time_list_window:
				self.left_seat_time_list_window.SetTop()

			if self.left_seat_logout_list_window:
				self.left_seat_logout_list_window.SetTop()
		else:
			pass

	def SelectTabCheck(self, select_tab_index):
		if self.init_question_dialog:
			return

		self.parent.SelectTab(select_tab_index)

	def CloseCheckWindow(self):
		if self.init_question_dialog:
			return False
		return True

	def CheckEscapeKeyClose(self):
		return self.CloseCheckWindow()

	def OnClickInitButton(self):
		if self.init_question_dialog:
			return

		self.init_question_dialog = uiCommon.QuestionDialog()
		self.init_question_dialog.AddFlag("not_pick")
		self.init_question_dialog.SetAutoControlSize(self.init_question_dialog.GetWidth())
		self.init_question_dialog.SetText(uiScriptLocale.LOOTING_SYSTEM_INIT_QUESTION_DIALOG_TITLE)
		self.init_question_dialog.SetAcceptEvent(ui.__mem_func__(self.__InitAccept))
		self.init_question_dialog.SetCancelEvent(ui.__mem_func__(self.__InitCancel))
		self.init_question_dialog.Open()
		self.init_question_dialog.Lock()

	def __InitAccept(self):
		if not self.init_question_dialog:
			return

		self.__SetPeacePKMode()

		systemSetting.SetDefaultCharConfig()
		systemSetting.SaveCharConfig()

		self.RefreshAllGameOptionData()

		self.__InitCancel()

	def __InitCancel(self):
		if self.init_question_dialog:
			self.init_question_dialog.Close()

		self.init_question_dialog = None

	def RefreshAllGameOptionData(self):
		self.__RefreshEmpireNameColorMode()
		if app.ENABLE_OPTIMIZATION:
			self.__RefreshOtherCharAttacked()

		self.__RefreshShowTargetInfo()
		self.__RefreshShowChatting()
		self.__RefreshShowSalesText()
		self.__RefreshShowDamageText()
		if app.ENABLE_GRAPHIC_ON_OFF:
			self.__RefreshShowNpcName()
			self.__RefreshShowPet()
			self.__RefreshShowMonsterName()
		self.__RefreshStructViewMode()
		self.__RefreshShowHpBar()

		if app.ENABLE_SLOT_CHAR_ENLARGEMENT:
			self.__RefreshSlotCharMode()

		self.RefreshBlock()
		self.RefreshAlwaysShowName()
		if app.ENABLE_MULTI_LANGUAGE_SYSTEM:
			self.RefreshAlwaysShowCountry()
		if app.WJ_SHOW_MOB_INFO:
			self.RefreshShowMobInfo()

	def ShowGameOptionToolTip(self, text):
		(mouse_x, mouse_y) = wndMgr.GetMousePosition()

		self.tooltip.ClearToolTip()
		self.tooltip.SetThinBoardSize(app.GetTextWidth(text) + 30)
		self.tooltip.SetToolTipPosition(mouse_x, mouse_y - 3)
		self.tooltip.AppendTextLine(text)
		self.tooltip.Show()
		self.is_show_tooltip = True

	def CloseGameOptionToolTip(self):
		self.tooltip.Hide()
		self.is_show_tooltip = False

	def ToolTipProgress(self):
		if self.is_show_tooltip:
			(mouse_x, mouse_y) = wndMgr.GetMousePosition()
			self.tooltip.SetToolTipPosition(mouse_x, mouse_y - 3)

	def OnUpdate(self):
		self.ToolTipProgress()

	if app.ENABLE_MOUSE_WHEEL_TOP_WINDOW:
		def OnMouseWheelButtonDown(self):
			return self.scrollbar.OnDown()
		def OnMouseWheelButtonUp(self):
			return self.scrollbar.OnUp()

if app.ENABLE_LEFT_SEAT:
	class LeftSeatWaitTimeSelectWindow(ui.ScriptWindow):
		def __init__(self):
			ui.ScriptWindow.__init__(self)
			self.__Initialize()
			self.__LoadDialog()

		def __del__(self):
			ui.ScriptWindow.__del__(self)

		def __Initialize(self):
			self.game_option_window = None
			self.left_seat_time_10_min = None
			self.left_seat_time_30_min = None
			self.left_seat_time_90_min = None
			self.left_seat_list_time_mouse_over_image = None

		def __LoadDialog(self):
			try:
				loader = ui.PythonScriptLoader()
				loader.LoadScriptFile(self, "UIScript/GameOptionWindow_Game_LeftSeatWaitTime.py")
			except:
				import exception
				exception.Abort("LeftSeatWaitTimeSelectWindow.__LoadDialog.LoadObject")

			try:
				self.left_seat_time_10_min = self.GetChild("left_seat_time_10_min")
				self.left_seat_time_10_min.SetEvent(ui.__mem_func__(self.__SetLeftSeatTime), player.LEFT_SEAT_TIME_10_MIN)
				self.left_seat_time_10_min.SetOverEvent(ui.__mem_func__(self.__LeftSeatTimeListMouseOver), self.left_seat_time_10_min)
				self.left_seat_time_10_min.SetOverOutEvent(ui.__mem_func__(self.__LeftSeatTimeListMouseOverOut))

				self.left_seat_time_30_min = self.GetChild("left_seat_time_30_min")
				self.left_seat_time_30_min.SetEvent(ui.__mem_func__(self.__SetLeftSeatTime), player.LEFT_SEAT_TIME_30_MIN)
				self.left_seat_time_30_min.SetOverEvent(ui.__mem_func__(self.__LeftSeatTimeListMouseOver), self.left_seat_time_30_min)
				self.left_seat_time_30_min.SetOverOutEvent(ui.__mem_func__(self.__LeftSeatTimeListMouseOverOut))

				self.left_seat_time_90_min = self.GetChild("left_seat_time_90_min")
				self.left_seat_time_90_min.SetEvent(ui.__mem_func__(self.__SetLeftSeatTime), player.LEFT_SEAT_TIME_90_MIN)
				self.left_seat_time_90_min.SetOverEvent(ui.__mem_func__(self.__LeftSeatTimeListMouseOver), self.left_seat_time_90_min)
				self.left_seat_time_90_min.SetOverOutEvent(ui.__mem_func__(self.__LeftSeatTimeListMouseOverOut))

				self.left_seat_list_time_mouse_over_image = self.GetChild("left_seat_list_time_mouse_over_image")
			except:
				import exception
				exception.Abort("LeftSeatWaitTimeSelectWindow.__LoadDialog.BindObject")

		def __SetLeftSeatTime(self, time_index, is_save = True):
			if self.game_option_window:
				self.game_option_window.SetLeftSeatTime(time_index, is_save)

		def __LeftSeatTimeListMouseOver(self, button):
			if self.left_seat_list_time_mouse_over_image:
				self.left_seat_list_time_mouse_over_image.SetParent(button)
				self.left_seat_list_time_mouse_over_image.SetPosition(0, 0)
				if localeInfo.IsARABIC():
					self.left_seat_list_time_mouse_over_image.SetWindowHorizontalAlignLeft()
				self.left_seat_list_time_mouse_over_image.Show()

		def __LeftSeatTimeListMouseOverOut(self):
			if self.left_seat_list_time_mouse_over_image:
				self.left_seat_list_time_mouse_over_image.Hide()

		def SetGameOptionWindow(self, window):
			self.game_option_window = window

		def Show(self):
			ui.ScriptWindow.Show(self)

		def Close(self):
			self.Hide()

	class LeftSeatLogoutTimeSelectWindow(ui.ScriptWindow):
		def __init__(self):
			ui.ScriptWindow.__init__(self)
			self.__Initialize()
			self.__LoadDialog()

		def __del__(self):
			ui.ScriptWindow.__del__(self)

		def __Initialize(self):
			self.game_option_window = None
			self.left_seat_logout_30_min = None
			self.left_seat_logout_60_min = None
			self.left_seat_logout_120_min = None
			self.left_seat_logout_180_min = None
			self.left_seat_logout_off = None
			self.left_seat_logout_list_mouse_over_image = None

		def __LoadDialog(self):
			try:
				loader = ui.PythonScriptLoader()
				loader.LoadScriptFile(self, "UIScript/GameOptionWindow_Game_LeftSeatLogoutTime.py")
			except:
				import exception
				exception.Abort("LeftSeatLogoutTimeSelectWindow.__LoadDialog.LoadObject")

			try:
				self.left_seat_logout_30_min = self.GetChild("left_seat_logout_30_min")
				self.left_seat_logout_30_min.SetEvent(ui.__mem_func__(self.__SetLeftSeatLogoutTime), player.LEFT_SEAT_LOGOUT_TIME_30_MIN)
				self.left_seat_logout_30_min.SetOverEvent(ui.__mem_func__(self.__LeftSeatLogoutTimeListMouseOver), self.left_seat_logout_30_min)
				self.left_seat_logout_30_min.SetOverOutEvent(ui.__mem_func__(self.__LeftSeatLogoutTimeListMouseOverOut))

				self.left_seat_logout_60_min = self.GetChild("left_seat_logout_60_min")
				self.left_seat_logout_60_min.SetEvent(ui.__mem_func__(self.__SetLeftSeatLogoutTime), player.LEFT_SEAT_LOGOUT_TIME_60_MIN)
				self.left_seat_logout_60_min.SetOverEvent(ui.__mem_func__(self.__LeftSeatLogoutTimeListMouseOver), self.left_seat_logout_60_min)
				self.left_seat_logout_60_min.SetOverOutEvent(ui.__mem_func__(self.__LeftSeatLogoutTimeListMouseOverOut))

				self.left_seat_logout_120_min = self.GetChild("left_seat_logout_120_min")
				self.left_seat_logout_120_min.SetEvent(ui.__mem_func__(self.__SetLeftSeatLogoutTime), player.LEFT_SEAT_LOGOUT_TIME_120_MIN)
				self.left_seat_logout_120_min.SetOverEvent(ui.__mem_func__(self.__LeftSeatLogoutTimeListMouseOver), self.left_seat_logout_120_min)
				self.left_seat_logout_120_min.SetOverOutEvent(ui.__mem_func__(self.__LeftSeatLogoutTimeListMouseOverOut))

				self.left_seat_logout_180_min = self.GetChild("left_seat_logout_180_min")
				self.left_seat_logout_180_min.SetEvent(ui.__mem_func__(self.__SetLeftSeatLogoutTime), player.LEFT_SEAT_LOGOUT_TIME_180_MIN)
				self.left_seat_logout_180_min.SetOverEvent(ui.__mem_func__(self.__LeftSeatLogoutTimeListMouseOver), self.left_seat_logout_180_min)
				self.left_seat_logout_180_min.SetOverOutEvent(ui.__mem_func__(self.__LeftSeatLogoutTimeListMouseOverOut))

				self.left_seat_logout_off = self.GetChild("left_seat_logout_off")
				self.left_seat_logout_off.SetEvent(ui.__mem_func__(self.__SetLeftSeatLogoutTime), player.LEFT_SEAT_LOGOUT_TIME_OFF)
				self.left_seat_logout_off.SetOverEvent(ui.__mem_func__(self.__LeftSeatLogoutTimeListMouseOver), self.left_seat_logout_off)
				self.left_seat_logout_off.SetOverOutEvent(ui.__mem_func__(self.__LeftSeatLogoutTimeListMouseOverOut))

				self.left_seat_logout_list_mouse_over_image = self.GetChild("left_seat_logout_list_mouse_over_image")
			except:
				import exception
				exception.Abort("LeftSeatLogoutTimeSelectWindow.__LoadDialog.BindObject")

		def __SetLeftSeatLogoutTime(self, time_index, is_save = True):
			if self.game_option_window:
				self.game_option_window.SetLeftSeatLogoutTime(time_index, is_save)

		def __LeftSeatLogoutTimeListMouseOver(self, button):
			if self.left_seat_logout_list_mouse_over_image:
				self.left_seat_logout_list_mouse_over_image.SetParent(button)
				self.left_seat_logout_list_mouse_over_image.SetPosition(0, 0)
				if localeInfo.IsARABIC():
					self.left_seat_logout_list_mouse_over_image.SetWindowHorizontalAlignLeft()
				self.left_seat_logout_list_mouse_over_image.Show()

		def __LeftSeatLogoutTimeListMouseOverOut(self):
			if self.left_seat_logout_list_mouse_over_image:
				self.left_seat_logout_list_mouse_over_image.Hide()

		def SetGameOptionWindow(self, window):
			self.game_option_window = window

		def Show(self):
			ui.ScriptWindow.Show(self)

		def Close(self):
			self.Hide()
