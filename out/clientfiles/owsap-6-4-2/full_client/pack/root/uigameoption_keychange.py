#
# Filename: uiGameOption_KeyChange.py
# Author: Owsap
# Description: Key Change Options
#

import os
import app
import grp
import wndMgr
import ui
import uiCommon
import uiToolTip
import uiScriptLocale
import localeInfo
import constInfo
import chat
import chr
import player
import systemSetting
import copy

class GameOptionWindowKeyChange(ui.ScriptWindow):

	CLIENT_KEY_SAVE_FILE_NAME = "keyinfo.cfg"
	#OLD_KEY_SAVE_FILE_NAME = "keysave"
	SCROLL_STEP = 25

	def __init__(self, parent):
		ui.ScriptWindow.__init__(self)

		self.SetParent(parent)

		self.__Initialize()

		from _weakref import proxy
		self.parent = proxy(parent)

		self.__LoadDialog()

		self.__BuildKeySettingInfo()
		self.__BuildKeyInfoText()
		self.__BuildLocaleKeyInfo()
		self.__BuildUsableKeyInfo()

	def __del__(self):
		ui.ScriptWindow.__del__(self)
		self.__Initialize()

	def __Initialize(self):
		self.list_window = None
		self.list_window_masking = None
		self.scrollbar = None
		self.tooltip = None
		self.is_show_tooltip = False
		self.question_dialog = None

		self.slot_list = []

		self.key_text_info = {}
		self.default_key_setting_info = {}
		self.locale_key_setting_info = {}
		self.using_key_setting_info = {}
		self.useable_key_list = {}

		self.select_slot_data = None
		self.slot_blink_check_second = 0
		self.is_save_character_only = False

		#self.old_save_key_list = None
		#self.old_using_key_setting_info = None

	def __BuildLocaleKeyInfo(self):
		self.locale_key_setting_info = {}

		i = -1
		key = {}

		## Standard Keys
		i += 1; key[i] = player.KEY_MOVE_UP_1
		i += 1; key[i] = player.KEY_MOVE_DOWN_1
		i += 1; key[i] = player.KEY_MOVE_LEFT_1
		i += 1; key[i] = player.KEY_MOVE_RIGHT_1
		i += 1; key[i] = player.KEY_MOVE_UP_2
		i += 1; key[i] = player.KEY_MOVE_DOWN_2
		i += 1; key[i] = player.KEY_MOVE_LEFT_2
		i += 1; key[i] = player.KEY_MOVE_RIGHT_2
		i += 1; key[i] = player.KEY_SCREENSHOT # screenshot
		i += 1; key[i] = player.KEY_AUTO_RUN
		i += 1; key[i] = player.KEY_ATTACK
		i += 1; key[i] = player.KEY_NEXT_TARGET
		i += 1; key[i] = player.KEY_ROOTING_1
		i += 1; key[i] = player.KEY_ROOTING_2

		## Mounts
		i += 1; key[i] = player.KEY_RIDEHORS
		i += 1; key[i] = player.KEY_RIDEMYHORS
		i += 1; key[i] = player.KEY_BYEMYHORS
		i += 1; key[i] = player.KEY_FEEDMYHORS

		## Window
		i += 1; key[i] = player.KEY_OPEN_STATE
		i += 1; key[i] = player.KEY_OPEN_SKILL
		i += 1; key[i] = player.KEY_OPEN_QUEST
		i += 1; key[i] = player.KEY_OPEN_INVENTORY
		if app.ENABLE_DRAGON_SOUL_SYSTEM:
			i += 1; key[i] = player.KEY_OPEN_DDS
		i += 1; key[i] = player.KEY_OPEN_MINIMAP
		i += 1; key[i] = player.KEY_OPEN_LOGCHAT
		i += 1; key[i] = player.KEY_SCROLL_ONOFF
		i += 1; key[i] = player.KEY_OPEN_GUILD
		i += 1; key[i] = player.KEY_OPEN_MESSENGER
		i += 1; key[i] = player.KEY_OPEN_HELP
		i += 1; key[i] = player.KEY_OPEN_ACTION
		i += 1; key[i] = player.KEY_PLUS_MINIMAP
		i += 1; key[i] = player.KEY_MIN_MINIMAP
		#i += 1; key[i] = 0 # use_prism
		i += 1; key[i] = player.KEY_SHOW_NAME_BAR # FIX THIS
		#if app.ENABLE_GROWTH_PET_SYSTEM:
		#	i += 1; key[i] = player.KEY_OPEN_PET
		#if app.ENABLE_AUTO_HUNTING:
		#	i += 1; key[i] = player.KEY_OPEN_AUTO
		#if app.ENABLE_MONSTER_CARD:
		#	i += 1; key[i] = player.KEY_MONSTER_CARD
		#if app.ENABLE_PARTY_MATCH:
		#	i += 1; key[i] = player.KEY_PARTY_MATCH
		#i += 1; key[i] = 0 # system
		#if app.ENABLE_DRAGON_GATE:
		#	i += 1; key[i] = player.KEY_DRAGON_GATE
		#if app.ENABLE_MERCENARY_SYSTEM:
		#	i += 1; key[i] = player.KEY_MERCENARY
		if app.ENABLE_EVENT_BANNER:
			i += 1; key[i] = player.KEY_OPEN_IN_GAME_EVENT

		## Camera
		i += 1; key[i] = player.KEY_CAMERA_ROTATE_POSITIVE_1
		i += 1; key[i] = player.KEY_CAMERA_ROTATE_NEGATIVE_1
		i += 1; key[i] = player.KEY_CAMERA_ZOOM_POSITIVE_1
		i += 1; key[i] = player.KEY_CAMERA_ZOOM_NEGATIVE_1
		i += 1; key[i] = player.KEY_CAMERA_PITCH_POSITIVE_1
		i += 1; key[i] = player.KEY_CAMERA_PITCH_NEGATIVE_1
		i += 1; key[i] = player.KEY_CAMERA_ROTATE_POSITIVE_2
		i += 1; key[i] = player.KEY_CAMERA_ROTATE_NEGATIVE_2
		i += 1; key[i] = player.KEY_CAMERA_ZOOM_POSITIVE_2
		i += 1; key[i] = player.KEY_CAMERA_ZOOM_NEGATIVE_2
		i += 1; key[i] = player.KEY_CAMERA_PITCH_POSITIVE_2
		i += 1; key[i] = player.KEY_CAMERA_PITCH_NEGATIVE_2

		## Quickslots
		i += 1; key[i] = player.KEY_SLOT_1
		i += 1; key[i] = player.KEY_SLOT_2
		i += 1; key[i] = player.KEY_SLOT_3
		i += 1; key[i] = player.KEY_SLOT_4
		i += 1; key[i] = player.KEY_SLOT_5
		i += 1; key[i] = player.KEY_SLOT_6
		i += 1; key[i] = player.KEY_SLOT_7
		i += 1; key[i] = player.KEY_SLOT_8
		i += 1; key[i] = player.KEY_SLOT_CHANGE_1
		i += 1; key[i] = player.KEY_SLOT_CHANGE_2
		i += 1; key[i] = player.KEY_SLOT_CHANGE_3
		i += 1; key[i] = player.KEY_SLOT_CHANGE_4

		## Emotions
		i += 1; key[i] = player.KEY_EMOTION1
		i += 1; key[i] = player.KEY_EMOTION2
		i += 1; key[i] = player.KEY_EMOTION3
		i += 1; key[i] = player.KEY_EMOTION4
		i += 1; key[i] = player.KEY_EMOTION5
		i += 1; key[i] = player.KEY_EMOTION6
		i += 1; key[i] = player.KEY_EMOTION7
		i += 1; key[i] = player.KEY_EMOTION8
		i += 1; key[i] = player.KEY_EMOTION9

		## Other
		if app.ENABLE_DSS_KEY_SELECT:
			i += 1; key[i] = player.KEY_SELECT_DSS_1
			i += 1; key[i] = player.KEY_SELECT_DSS_2
		#if app.ENABLE_PASSIVE_ATTR_SYSTEM:
		#	i += 1; key[i] = player.KEY_PASSIVE_ATTR1
		#	i += 1; key[i] = player.KEY_PASSIVE_ATTR2

		self.locale_key_setting_info = key

	def __BuildKeySettingInfo(self):
		self.default_key_setting_info = {}

		i = -1
		key = {}

		## Standard Keys
		i += 1; key[i] = app.DIK_W
		i += 1; key[i] = app.DIK_S
		i += 1; key[i] = app.DIK_A
		i += 1; key[i] = app.DIK_D
		i += 1; key[i] = app.DIK_UP
		i += 1; key[i] = app.DIK_DOWN
		i += 1; key[i] = app.DIK_LEFT
		i += 1; key[i] = app.DIK_RIGHT
		i += 1; key[i] = app.DIK_SYSRQ # screenshot
		i += 1; key[i] = app.DIK_NUMLOCK
		i += 1; key[i] = app.DIK_SPACE
		i += 1; key[i] = app.DIK_TAB
		i += 1; key[i] = app.DIK_GRAVE
		i += 1; key[i] = app.DIK_Z

		## Mounts
		i += 1; key[i] = app.DIK_G + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		i += 1; key[i] = app.DIK_H + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		i += 1; key[i] = app.DIK_B + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		i += 1; key[i] = app.DIK_F + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL

		## Window
		i += 1; key[i] = app.DIK_C
		i += 1; key[i] = app.DIK_V
		i += 1; key[i] = app.DIK_N
		i += 1; key[i] = app.DIK_I
		if app.ENABLE_DRAGON_SOUL_SYSTEM:
			i += 1; key[i] = app.DIK_O
		i += 1; key[i] = app.DIK_M
		i += 1; key[i] = app.DIK_L
		i += 1; key[i] = app.DIK_Q + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		i += 1; key[i] = app.DIK_G + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		i += 1; key[i] = app.DIK_M + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		i += 1; key[i] = app.DIK_H
		i += 1; key[i] = app.DIK_B
		i += 1; key[i] = app.DIK_ADD
		i += 1; key[i] = app.DIK_SUBTRACT
		#i += 1; key[i] = app.DIK_LALT # use_prism
		i += 1; key[i] = app.DIK_X
		#if app.ENABLE_GROWTH_PET_SYSTEM:
		#	i += 1; key[i] = app.DIK_P
		#if app.ENABLE_AUTO_HUNTING:
		#	i += 1; key[i] = app.DIK_K
		#if app.ENABLE_MONSTER_CARD:
		#	i += 1; key[i] = app.DIK_J
		#if app.ENABLE_PARTY_MATCH:
		#	i += 1; key[i] = app.DIK_J + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		#i += 1; key[i] = app.DIK_ESCAPE # system
		#if app.ENABLE_DRAGON_GATE:
		#	i += 1; key[i] = app.DIK_Y
		#if app.ENABLE_MERCENARY_SYSTEM:
		#	i += 1; key[i] = app.DIK_U
		if app.ENABLE_EVENT_BANNER:
			i += 1; key[i] = app.DIK_E + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL

		## Camera
		i += 1; key[i] = app.DIK_E
		i += 1; key[i] = app.DIK_Q
		i += 1; key[i] = app.DIK_F
		i += 1; key[i] = app.DIK_R
		i += 1; key[i] = app.DIK_G
		i += 1; key[i] = app.DIK_T
		i += 1; key[i] = app.DIK_NUMPAD6
		i += 1; key[i] = app.DIK_NUMPAD4
		i += 1; key[i] = app.DIK_PGDN
		i += 1; key[i] = app.DIK_PGUP
		i += 1; key[i] = app.DIK_NUMPAD2
		i += 1; key[i] = app.DIK_NUMPAD8

		## Quickslots
		i += 1; key[i] = app.DIK_1
		i += 1; key[i] = app.DIK_2
		i += 1; key[i] = app.DIK_3
		i += 1; key[i] = app.DIK_4
		i += 1; key[i] = app.DIK_F1
		i += 1; key[i] = app.DIK_F2
		i += 1; key[i] = app.DIK_F3
		i += 1; key[i] = app.DIK_F4
		i += 1; key[i] = app.DIK_1 + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		i += 1; key[i] = app.DIK_2 + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		i += 1; key[i] = app.DIK_3 + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		i += 1; key[i] = app.DIK_4 + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT

		## Emotions
		i += 1; key[i] = app.DIK_1 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		i += 1; key[i] = app.DIK_2 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		i += 1; key[i] = app.DIK_3 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		i += 1; key[i] = app.DIK_4 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		i += 1; key[i] = app.DIK_5 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		i += 1; key[i] = app.DIK_6 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		i += 1; key[i] = app.DIK_7 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		i += 1; key[i] = app.DIK_8 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		i += 1; key[i] = app.DIK_9 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL

		## Other
		if app.ENABLE_DSS_KEY_SELECT:
			i += 1; key[i] = app.DIK_C + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
			i += 1; key[i] = app.DIK_V + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		#if app.ENABLE_PASSIVE_ATTR_SYSTEM:
		#	i += 1; key[i] = app.DIK_O + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		#	i += 1; key[i] = app.DIK_P + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL

		self.default_key_setting_info = key
		self.using_key_setting_info = copy.copy(key) # copy default keys to using keys

	def __OldBuildKeyFunction(self):
		pass

	def __BuildKeyInfoText(self):
		key_text = {}
		key_text[0] = ""
		key_text[app.DIK_GRAVE] = localeInfo.KEY_GRAVE
		key_text[app.DIK_0] = localeInfo.KEY_0
		key_text[app.DIK_1] = localeInfo.KEY_1
		key_text[app.DIK_2] = localeInfo.KEY_2
		key_text[app.DIK_3] = localeInfo.KEY_3
		key_text[app.DIK_4] = localeInfo.KEY_4
		key_text[app.DIK_5] = localeInfo.KEY_5
		key_text[app.DIK_6] = localeInfo.KEY_6
		key_text[app.DIK_7] = localeInfo.KEY_7
		key_text[app.DIK_8] = localeInfo.KEY_8
		key_text[app.DIK_9] = localeInfo.KEY_9
		key_text[app.DIK_GRAVE + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_GRAVE_LCONTROL
		key_text[app.DIK_0 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_0_LCONTROL
		key_text[app.DIK_1 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_1_LCONTROL
		key_text[app.DIK_2 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_2_LCONTROL
		key_text[app.DIK_3 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_3_LCONTROL
		key_text[app.DIK_4 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_4_LCONTROL
		key_text[app.DIK_5 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_5_LCONTROL
		key_text[app.DIK_6 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_6_LCONTROL
		key_text[app.DIK_7 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_7_LCONTROL
		key_text[app.DIK_8 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_8_LCONTROL
		key_text[app.DIK_9 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_9_LCONTROL
		key_text[app.DIK_GRAVE + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_GRAVE_LALT
		key_text[app.DIK_0 + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_0_LALT
		key_text[app.DIK_1 + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_1_LALT
		key_text[app.DIK_2 + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_2_LALT
		key_text[app.DIK_3 + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_3_LALT
		key_text[app.DIK_4 + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_4_LALT
		key_text[app.DIK_5 + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_5_LALT
		key_text[app.DIK_6 + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_6_LALT
		key_text[app.DIK_7 + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_7_LALT
		key_text[app.DIK_8 + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_8_LALT
		key_text[app.DIK_9 + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_9_LALT
		key_text[app.DIK_GRAVE + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_GRAVE_LSHIFT
		key_text[app.DIK_0 + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_0_LSHIFT
		key_text[app.DIK_1 + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_1_LSHIFT
		key_text[app.DIK_2 + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_2_LSHIFT
		key_text[app.DIK_3 + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_3_LSHIFT
		key_text[app.DIK_4 + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_4_LSHIFT
		key_text[app.DIK_5 + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_5_LSHIFT
		key_text[app.DIK_6 + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_6_LSHIFT
		key_text[app.DIK_7 + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_7_LSHIFT
		key_text[app.DIK_8 + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_8_LSHIFT
		key_text[app.DIK_9 + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_9_LSHIFT
		key_text[app.DIK_F1] = localeInfo.KEY_F1
		key_text[app.DIK_F2] = localeInfo.KEY_F2
		key_text[app.DIK_F3] = localeInfo.KEY_F3
		key_text[app.DIK_F4] = localeInfo.KEY_F4
		key_text[app.DIK_F5] = localeInfo.KEY_F5
		key_text[app.DIK_F6] = localeInfo.KEY_F6
		key_text[app.DIK_F7] = localeInfo.KEY_F7
		key_text[app.DIK_F8] = localeInfo.KEY_F8
		key_text[app.DIK_F9] = localeInfo.KEY_F9
		key_text[app.DIK_F10] = localeInfo.KEY_F10
		key_text[app.DIK_F1 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_F1_LCONTROL
		key_text[app.DIK_F2 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_F2_LCONTROL
		key_text[app.DIK_F3 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_F3_LCONTROL
		key_text[app.DIK_F4 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_F4_LCONTROL
		key_text[app.DIK_F5 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_F5_LCONTROL
		key_text[app.DIK_F6 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_F6_LCONTROL
		key_text[app.DIK_F7 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_F7_LCONTROL
		key_text[app.DIK_F8 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_F8_LCONTROL
		key_text[app.DIK_F9 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_F9_LCONTROL
		key_text[app.DIK_F10 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_F10_LCONTROL
		key_text[app.DIK_F1 + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_F1_LALT
		key_text[app.DIK_F2 + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_F2_LALT
		key_text[app.DIK_F3 + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_F3_LALT
		key_text[app.DIK_F4 + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_F4_LALT
		key_text[app.DIK_F5 + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_F5_LALT
		key_text[app.DIK_F6 + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_F6_LALT
		key_text[app.DIK_F7 + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_F7_LALT
		key_text[app.DIK_F8 + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_F8_LALT
		key_text[app.DIK_F9 + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_F9_LALT
		key_text[app.DIK_F10 + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_F10_LALT
		key_text[app.DIK_F1 + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_F1_LSHIFT
		key_text[app.DIK_F2 + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_F2_LSHIFT
		key_text[app.DIK_F3 + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_F3_LSHIFT
		key_text[app.DIK_F4 + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_F4_LSHIFT
		key_text[app.DIK_F5 + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_F5_LSHIFT
		key_text[app.DIK_F6 + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_F6_LSHIFT
		key_text[app.DIK_F7 + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_F7_LSHIFT
		key_text[app.DIK_F8 + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_F8_LSHIFT
		key_text[app.DIK_F9 + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_F9_LSHIFT
		key_text[app.DIK_F10 + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_F10_LSHIFT
		key_text[app.DIK_LCONTROL] = localeInfo.KEY_LCONTROL
		key_text[app.DIK_LALT] = localeInfo.KEY_LALT
		key_text[app.DIK_LSHIFT] = localeInfo.KEY_LSHIFT
		key_text[app.DIK_SYSRQ] = localeInfo.KEY_SYSRQ
		key_text[app.DIK_SPACE] = localeInfo.KEY_SPACE
		key_text[app.DIK_TAB] = localeInfo.KEY_TAB
		key_text[app.DIK_UP] = localeInfo.KEY_UP
		key_text[app.DIK_DOWN] = localeInfo.KEY_DOWN
		key_text[app.DIK_LEFT] = localeInfo.KEY_LEFT
		key_text[app.DIK_RIGHT] = localeInfo.KEY_RIGHT
		key_text[app.DIK_Q] = localeInfo.KEY_Q
		key_text[app.DIK_W] = localeInfo.KEY_W
		key_text[app.DIK_E] = localeInfo.KEY_E
		key_text[app.DIK_R] = localeInfo.KEY_R
		key_text[app.DIK_T] = localeInfo.KEY_T
		key_text[app.DIK_Y] = localeInfo.KEY_Y
		key_text[app.DIK_U] = localeInfo.KEY_U
		key_text[app.DIK_I] = localeInfo.KEY_I
		key_text[app.DIK_O] = localeInfo.KEY_O
		key_text[app.DIK_P] = localeInfo.KEY_P
		key_text[app.DIK_A] = localeInfo.KEY_A
		key_text[app.DIK_S] = localeInfo.KEY_S
		key_text[app.DIK_D] = localeInfo.KEY_D
		key_text[app.DIK_F] = localeInfo.KEY_F
		key_text[app.DIK_G] = localeInfo.KEY_G
		key_text[app.DIK_H] = localeInfo.KEY_H
		key_text[app.DIK_J] = localeInfo.KEY_J
		key_text[app.DIK_K] = localeInfo.KEY_K
		key_text[app.DIK_L] = localeInfo.KEY_L
		key_text[app.DIK_Z] = localeInfo.KEY_Z
		key_text[app.DIK_X] = localeInfo.KEY_X
		key_text[app.DIK_C] = localeInfo.KEY_C
		key_text[app.DIK_V] = localeInfo.KEY_V
		key_text[app.DIK_B] = localeInfo.KEY_B
		key_text[app.DIK_N] = localeInfo.KEY_N
		key_text[app.DIK_M] = localeInfo.KEY_M
		key_text[app.DIK_COMMA] = localeInfo.KEY_COMMA
		key_text[app.DIK_PERIOD] = localeInfo.KEY_PERIOD
		key_text[app.DIK_Q + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_Q_LCONTROL
		key_text[app.DIK_W + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_W_LCONTROL
		key_text[app.DIK_E + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_E_LCONTROL
		key_text[app.DIK_R + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_R_LCONTROL
		key_text[app.DIK_T + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_T_LCONTROL
		key_text[app.DIK_Y + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_Y_LCONTROL
		key_text[app.DIK_U + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_U_LCONTROL
		key_text[app.DIK_I + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_I_LCONTROL
		key_text[app.DIK_O + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_O_LCONTROL
		key_text[app.DIK_P + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_P_LCONTROL
		key_text[app.DIK_A + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_A_LCONTROL
		key_text[app.DIK_S + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_S_LCONTROL
		key_text[app.DIK_D + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_D_LCONTROL
		key_text[app.DIK_F + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_F_LCONTROL
		key_text[app.DIK_G + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_G_LCONTROL
		key_text[app.DIK_H + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_H_LCONTROL
		key_text[app.DIK_J + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_J_LCONTROL
		key_text[app.DIK_K + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_K_LCONTROL
		key_text[app.DIK_L + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_L_LCONTROL
		key_text[app.DIK_Z + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_Z_LCONTROL
		key_text[app.DIK_X + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_X_LCONTROL
		key_text[app.DIK_C + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_C_LCONTROL
		key_text[app.DIK_V + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_V_LCONTROL
		key_text[app.DIK_B + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_B_LCONTROL
		key_text[app.DIK_N + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_N_LCONTROL
		key_text[app.DIK_M + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_M_LCONTROL
		key_text[app.DIK_COMMA + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_COMMA_LCONTROL
		key_text[app.DIK_PERIOD + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL] = localeInfo.KEY_PERIOD_LCONTROL
		key_text[app.DIK_Q + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_Q_LALT
		key_text[app.DIK_W + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_W_LALT
		key_text[app.DIK_E + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_E_LALT
		key_text[app.DIK_R + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_R_LALT
		key_text[app.DIK_T + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_T_LALT
		key_text[app.DIK_Y + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_Y_LALT
		key_text[app.DIK_U + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_U_LALT
		key_text[app.DIK_I + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_I_LALT
		key_text[app.DIK_O + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_O_LALT
		key_text[app.DIK_P + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_P_LALT
		key_text[app.DIK_A + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_A_LALT
		key_text[app.DIK_S + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_S_LALT
		key_text[app.DIK_D + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_D_LALT
		key_text[app.DIK_F + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_F_LALT
		key_text[app.DIK_G + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_G_LALT
		key_text[app.DIK_H + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_H_LALT
		key_text[app.DIK_J + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_J_LALT
		key_text[app.DIK_K + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_K_LALT
		key_text[app.DIK_L + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_L_LALT
		key_text[app.DIK_Z + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_Z_LALT
		key_text[app.DIK_X + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_X_LALT
		key_text[app.DIK_C + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_C_LALT
		key_text[app.DIK_V + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_V_LALT
		key_text[app.DIK_B + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_B_LALT
		key_text[app.DIK_N + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_N_LALT
		key_text[app.DIK_M + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_M_LALT
		key_text[app.DIK_COMMA + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_COMMA_LALT
		key_text[app.DIK_PERIOD + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT] = localeInfo.KEY_PERIOD_LALT
		key_text[app.DIK_Q + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_Q_LSHIFT
		key_text[app.DIK_W + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_W_LSHIFT
		key_text[app.DIK_E + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_E_LSHIFT
		key_text[app.DIK_R + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_R_LSHIFT
		key_text[app.DIK_T + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_T_LSHIFT
		key_text[app.DIK_Y + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_Y_LSHIFT
		key_text[app.DIK_U + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_U_LSHIFT
		key_text[app.DIK_I + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_I_LSHIFT
		key_text[app.DIK_O + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_O_LSHIFT
		key_text[app.DIK_P + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_P_LSHIFT
		key_text[app.DIK_A + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_A_LSHIFT
		key_text[app.DIK_S + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_S_LSHIFT
		key_text[app.DIK_D + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_D_LSHIFT
		key_text[app.DIK_F + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_F_LSHIFT
		key_text[app.DIK_G + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_G_LSHIFT
		key_text[app.DIK_H + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_H_LSHIFT
		key_text[app.DIK_J + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_J_LSHIFT
		key_text[app.DIK_K + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_K_LSHIFT
		key_text[app.DIK_L + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_L_LSHIFT
		key_text[app.DIK_Z + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_Z_LSHIFT
		key_text[app.DIK_X + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_X_LSHIFT
		key_text[app.DIK_C + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_C_LSHIFT
		key_text[app.DIK_V + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_V_LSHIFT
		key_text[app.DIK_B + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_B_LSHIFT
		key_text[app.DIK_N + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_N_LSHIFT
		key_text[app.DIK_M + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_M_LSHIFT
		key_text[app.DIK_COMMA + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_COMMA_LSHIFT
		key_text[app.DIK_PERIOD + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT] = localeInfo.KEY_PERIOD_LSHIFT
		key_text[app.DIK_NUMPAD0] = localeInfo.KEY_NUMPAD0
		key_text[app.DIK_NUMPAD1] = localeInfo.KEY_NUMPAD1
		key_text[app.DIK_NUMPAD2] = localeInfo.KEY_NUMPAD2
		key_text[app.DIK_NUMPAD3] = localeInfo.KEY_NUMPAD3
		key_text[app.DIK_NUMPAD4] = localeInfo.KEY_NUMPAD4
		key_text[app.DIK_NUMPAD5] = localeInfo.KEY_NUMPAD5
		key_text[app.DIK_NUMPAD6] = localeInfo.KEY_NUMPAD6
		key_text[app.DIK_NUMPAD7] = localeInfo.KEY_NUMPAD7
		key_text[app.DIK_NUMPAD8] = localeInfo.KEY_NUMPAD8
		key_text[app.DIK_NUMPAD9] = localeInfo.KEY_NUMPAD9
		key_text[app.DIK_ADD] = localeInfo.KEY_ADD
		key_text[app.DIK_SUBTRACT] = localeInfo.KEY_SUBTRACT
		key_text[app.DIK_PGUP] = localeInfo.KEY_PGUP
		key_text[app.DIK_PGDN] = localeInfo.KEY_PGDN
		key_text[app.DIK_NUMLOCK] = localeInfo.KEY_NUMLOCK
		key_text[app.DIK_ESCAPE] = "ESC"

		self.key_text_info = key_text

	def __BuildUsableKeyInfo(self):
		useable_key = {}
		useable_key[0] = app.DIK_GRAVE
		useable_key[1] = app.DIK_0
		useable_key[2] = app.DIK_1
		useable_key[3] = app.DIK_2
		useable_key[4] = app.DIK_3
		useable_key[5] = app.DIK_4
		useable_key[6] = app.DIK_5
		useable_key[7] = app.DIK_6
		useable_key[8] = app.DIK_7
		useable_key[9] = app.DIK_8
		useable_key[10] = app.DIK_9
		useable_key[11] = app.DIK_GRAVE + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[12] = app.DIK_0 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[13] = app.DIK_1 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[14] = app.DIK_2 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[15] = app.DIK_3 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[16] = app.DIK_4 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[17] = app.DIK_5 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[18] = app.DIK_6 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[19] = app.DIK_7 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[20] = app.DIK_8 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[21] = app.DIK_9 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[22] = app.DIK_GRAVE + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[23] = app.DIK_0 + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[24] = app.DIK_1 + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[25] = app.DIK_2 + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[26] = app.DIK_3 + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[27] = app.DIK_4 + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[28] = app.DIK_5 + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[29] = app.DIK_6 + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[30] = app.DIK_7 + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[31] = app.DIK_8 + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[32] = app.DIK_9 + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[33] = app.DIK_GRAVE + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[34] = app.DIK_0 + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[35] = app.DIK_1 + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[36] = app.DIK_2 + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[37] = app.DIK_3 + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[38] = app.DIK_4 + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[39] = app.DIK_5 + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[40] = app.DIK_6 + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[41] = app.DIK_7 + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[42] = app.DIK_8 + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[43] = app.DIK_9 + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[44] = app.DIK_F1
		useable_key[45] = app.DIK_F2
		useable_key[46] = app.DIK_F3
		useable_key[47] = app.DIK_F4
		useable_key[48] = app.DIK_F5
		useable_key[49] = app.DIK_F6
		useable_key[50] = app.DIK_F7
		useable_key[51] = app.DIK_F8
		useable_key[52] = app.DIK_F9
		useable_key[53] = app.DIK_F10
		useable_key[54] = app.DIK_F1 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[55] = app.DIK_F2 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[56] = app.DIK_F3 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[57] = app.DIK_F4 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[58] = app.DIK_F5 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[59] = app.DIK_F6 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[60] = app.DIK_F7 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[61] = app.DIK_F8 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[62] = app.DIK_F9 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[63] = app.DIK_F10 + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[64] = app.DIK_F1 + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[65] = app.DIK_F2 + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[66] = app.DIK_F3 + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[67] = app.DIK_F4 + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[68] = app.DIK_F5 + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[69] = app.DIK_F6 + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[70] = app.DIK_F7 + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[71] = app.DIK_F8 + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[72] = app.DIK_F9 + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[73] = app.DIK_F10 + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[74] = app.DIK_F1 + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[75] = app.DIK_F2 + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[76] = app.DIK_F3 + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[77] = app.DIK_F4 + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[78] = app.DIK_F5 + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[79] = app.DIK_F6 + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[80] = app.DIK_F7 + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[81] = app.DIK_F8 + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[82] = app.DIK_F9 + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[83] = app.DIK_F10 + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[84] = app.DIK_LCONTROL
		useable_key[85] = app.DIK_LALT
		useable_key[86] = app.DIK_LSHIFT
		useable_key[87] = app.DIK_SYSRQ
		useable_key[88] = app.DIK_SPACE
		useable_key[89] = app.DIK_TAB
		useable_key[90] = app.DIK_UP
		useable_key[91] = app.DIK_DOWN
		useable_key[92] = app.DIK_LEFT
		useable_key[93] = app.DIK_RIGHT
		useable_key[94] = app.DIK_Q
		useable_key[95] = app.DIK_W
		useable_key[96] = app.DIK_E
		useable_key[97] = app.DIK_R
		useable_key[98] = app.DIK_T
		useable_key[99] = app.DIK_Y
		useable_key[100] = app.DIK_U
		useable_key[101] = app.DIK_I
		useable_key[102] = app.DIK_O
		useable_key[103] = app.DIK_P
		useable_key[104] = app.DIK_A
		useable_key[105] = app.DIK_S
		useable_key[106] = app.DIK_D
		useable_key[107] = app.DIK_F
		useable_key[108] = app.DIK_G
		useable_key[109] = app.DIK_H
		useable_key[110] = app.DIK_J
		useable_key[111] = app.DIK_K
		useable_key[112] = app.DIK_L
		useable_key[113] = app.DIK_Z
		useable_key[114] = app.DIK_X
		useable_key[115] = app.DIK_C
		useable_key[116] = app.DIK_V
		useable_key[117] = app.DIK_B
		useable_key[118] = app.DIK_N
		useable_key[119] = app.DIK_M
		useable_key[120] = app.DIK_COMMA
		useable_key[121] = app.DIK_PERIOD
		useable_key[122] = app.DIK_Q + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[123] = app.DIK_W + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[124] = app.DIK_E + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[125] = app.DIK_R + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[126] = app.DIK_T + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[127] = app.DIK_Y + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[128] = app.DIK_U + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[129] = app.DIK_I + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[130] = app.DIK_O + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[131] = app.DIK_P + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[132] = app.DIK_A + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[133] = app.DIK_S + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[134] = app.DIK_D + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[135] = app.DIK_F + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[136] = app.DIK_G + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[137] = app.DIK_H + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[138] = app.DIK_J + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[139] = app.DIK_K + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[140] = app.DIK_L + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[141] = app.DIK_Z + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[142] = app.DIK_X + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[143] = app.DIK_C + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[144] = app.DIK_V + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[145] = app.DIK_B + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[146] = app.DIK_N + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[147] = app.DIK_M + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[148] = app.DIK_COMMA + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL 
		useable_key[149] = app.DIK_PERIOD + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
		useable_key[150] = app.DIK_Q + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[151] = app.DIK_W + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[152] = app.DIK_E + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[153] = app.DIK_R + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[154] = app.DIK_T + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[155] = app.DIK_Y + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[156] = app.DIK_U + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[157] = app.DIK_I + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[158] = app.DIK_O + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[159] = app.DIK_P + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[160] = app.DIK_A + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[161] = app.DIK_S + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[162] = app.DIK_D + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[163] = app.DIK_F + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[164] = app.DIK_G + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[165] = app.DIK_H + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[166] = app.DIK_J + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[167] = app.DIK_K + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[168] = app.DIK_L + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[169] = app.DIK_Z + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[170] = app.DIK_X + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[171] = app.DIK_C + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[172] = app.DIK_V + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[173] = app.DIK_B + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[174] = app.DIK_N + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[175] = app.DIK_M + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[176] = app.DIK_COMMA + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT 
		useable_key[177] = app.DIK_PERIOD + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
		useable_key[178] = app.DIK_Q + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[179] = app.DIK_W + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[180] = app.DIK_E + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[181] = app.DIK_R + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[182] = app.DIK_T + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[183] = app.DIK_Y + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[184] = app.DIK_U + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[185] = app.DIK_I + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[186] = app.DIK_O + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[187] = app.DIK_P + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[188] = app.DIK_A + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[189] = app.DIK_S + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[190] = app.DIK_D + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[191] = app.DIK_F + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[192] = app.DIK_G + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[193] = app.DIK_H + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[194] = app.DIK_J + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[195] = app.DIK_K + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[196] = app.DIK_L + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[197] = app.DIK_Z + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[198] = app.DIK_X + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[199] = app.DIK_C + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[200] = app.DIK_V + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[201] = app.DIK_B + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[202] = app.DIK_N + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[203] = app.DIK_M + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[204] = app.DIK_COMMA + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT 
		useable_key[205] = app.DIK_PERIOD + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
		useable_key[206] = app.DIK_NUMPAD0
		useable_key[207] = app.DIK_NUMPAD1
		useable_key[208] = app.DIK_NUMPAD2
		useable_key[209] = app.DIK_NUMPAD3
		useable_key[210] = app.DIK_NUMPAD4
		useable_key[211] = app.DIK_NUMPAD5
		useable_key[212] = app.DIK_NUMPAD6
		useable_key[213] = app.DIK_NUMPAD7
		useable_key[214] = app.DIK_NUMPAD8
		useable_key[215] = app.DIK_NUMPAD9
		useable_key[216] = app.DIK_ADD
		useable_key[217] = app.DIK_SUBTRACT
		useable_key[218] = app.DIK_PGUP
		useable_key[219] = app.DIK_PGDN
		useable_key[220] = app.DIK_NUMLOCK

		self.useable_key_list = useable_key

	def __LoadDialog(self):
		try:
			loader = ui.PythonScriptLoader()
			loader.LoadScriptFile(self, "UIScript/GameOptionWindow_KeyChange.py")
		except:
			import exception
			exception.Abort("GameOptionWindowKeyChange.__LoadDialog.BindObject")

		self.list_window = self.GetChild("list_window")
		self.list_window_masking = self.GetChild("list_window_masking")
		self.list_window.SetClippingMaskWindow(self.list_window_masking)
		if localeInfo.IsARABIC():
			self.list_window.SetWindowHorizontalAlignCenter()
			self.list_window.SetPosition(0, 0)

		self.scrollbar = self.GetChild("scroll_bar")
		self.scrollbar.SetScrollEvent(ui.__mem_func__(self.__ScrollEvent))
		self.scrollbar.SetScrollStep(1.0 / float(self.SCROLL_STEP))

		self.slot_list.append((self.GetChild("up1"), KeyChangeTextSlot(self.GetChild("up1_img"), self.GetChild("up1_text"))))
		self.slot_list.append((self.GetChild("down1"), KeyChangeTextSlot(self.GetChild("down1_img"), self.GetChild("down1_text"))))
		self.slot_list.append((self.GetChild("left1"), KeyChangeTextSlot(self.GetChild("left1_img"), self.GetChild("left1_text"))))
		self.slot_list.append((self.GetChild("right1"), KeyChangeTextSlot(self.GetChild("right1_img"), self.GetChild("right1_text"))))
		self.slot_list.append((self.GetChild("up2"), KeyChangeTextSlot(self.GetChild("up2_img"), self.GetChild("up2_text"))))
		self.slot_list.append((self.GetChild("down2"), KeyChangeTextSlot(self.GetChild("down2_img"), self.GetChild("down2_text"))))
		self.slot_list.append((self.GetChild("left2"), KeyChangeTextSlot(self.GetChild("left2_img"), self.GetChild("left2_text"))))
		self.slot_list.append((self.GetChild("right2"), KeyChangeTextSlot(self.GetChild("right2_img"), self.GetChild("right2_text"))))
		self.slot_list.append((None, None)) # screenshot
		self.slot_list.append((self.GetChild("autorun"), KeyChangeTextSlot(self.GetChild("autorun_img"), self.GetChild("autorun_text"))))
		self.slot_list.append((self.GetChild("attack"), KeyChangeTextSlot(self.GetChild("attack_img"), self.GetChild("attack_text"))))
		self.slot_list.append((self.GetChild("next_target"), KeyChangeTextSlot(self.GetChild("next_target_img"), self.GetChild("next_target_text"))))
		self.slot_list.append((self.GetChild("root1"), KeyChangeTextSlot(self.GetChild("root1_img"), self.GetChild("root1_text"))))
		self.slot_list.append((self.GetChild("root2"), KeyChangeTextSlot(self.GetChild("root2_img"), self.GetChild("root2_text"))))
		self.slot_list.append((self.GetChild("ride"), KeyChangeTextSlot(self.GetChild("ride_img"), self.GetChild("ride_text"))))
		self.slot_list.append((self.GetChild("keychange_ride_horse"), KeyChangeTextSlot(self.GetChild("keychange_ride_horse_img"), self.GetChild("keychange_ride_horse_text"))))
		self.slot_list.append((self.GetChild("ride_bye"), KeyChangeTextSlot(self.GetChild("ride_bye_img"), self.GetChild("ride_bye_text"))))
		self.slot_list.append((self.GetChild("ride_peed"), KeyChangeTextSlot(self.GetChild("ride_peed_img"), self.GetChild("ride_peed_text"))))
		self.slot_list.append((self.GetChild("status_window"), KeyChangeTextSlot(self.GetChild("status_window_img"), self.GetChild("status_window_text"))))
		self.slot_list.append((self.GetChild("skill_window"), KeyChangeTextSlot(self.GetChild("skill_window_img"), self.GetChild("skill_window_text"))))
		self.slot_list.append((self.GetChild("quest_window"), KeyChangeTextSlot(self.GetChild("quest_window_img"), self.GetChild("quest_window_text"))))
		self.slot_list.append((self.GetChild("inventory_window"), KeyChangeTextSlot(self.GetChild("inventory_window_img"), self.GetChild("inventory_window_text"))))
		if app.ENABLE_DRAGON_SOUL_SYSTEM:
			self.slot_list.append((self.GetChild("dds_window"), KeyChangeTextSlot(self.GetChild("dds_window_img"), self.GetChild("dds_window_text"))))
		self.slot_list.append((self.GetChild("minimap_window"), KeyChangeTextSlot(self.GetChild("minimap_window_img"), self.GetChild("minimap_window_text"))))
		self.slot_list.append((self.GetChild("chat_window"), KeyChangeTextSlot(self.GetChild("chat_window_img"), self.GetChild("chat_window_text"))))
		self.slot_list.append((self.GetChild("quest_scroll_onoff"), KeyChangeTextSlot(self.GetChild("quest_scroll_onoff_img"), self.GetChild("quest_scroll_onoff_text"))))
		self.slot_list.append((self.GetChild("guild_window"), KeyChangeTextSlot(self.GetChild("guild_window_img"), self.GetChild("guild_window_text"))))
		self.slot_list.append((self.GetChild("messenger_window"), KeyChangeTextSlot(self.GetChild("messenger_window_img"), self.GetChild("messenger_window_text"))))
		self.slot_list.append((self.GetChild("help_window"), KeyChangeTextSlot(self.GetChild("help_window_img"), self.GetChild("help_window_text"))))
		self.slot_list.append((self.GetChild("action_window"), KeyChangeTextSlot(self.GetChild("action_window_img"), self.GetChild("action_window_text"))))
		self.slot_list.append((self.GetChild("minimap_plus"), KeyChangeTextSlot(self.GetChild("minimap_plus_img"), self.GetChild("minimap_plus_text"))))
		self.slot_list.append((self.GetChild("minimap_miner"), KeyChangeTextSlot(self.GetChild("minimap_miner_img"), self.GetChild("minimap_miner_text"))))
		#self.slot_list.append((self.GetChild("use_prism"), KeyChangeTextSlot(self.GetChild("use_prism_img"), self.GetChild("use_prism_text"))))
		self.slot_list.append((self.GetChild("show_name_bar"), KeyChangeTextSlot(self.GetChild("show_name_bar_img"), self.GetChild("show_name_bar_text"))))
		#if app.ENABLE_GROWTH_PET_SYSTEM:
		#	self.slot_list.append((self.GetChild("pet_window"), KeyChangeTextSlot(self.GetChild("pet_window_img"), self.GetChild("pet_window_text"))))
		#if app.ENABLE_AUTO_HUNTING:
		#	self.slot_list.append((self.GetChild("auto_window"), KeyChangeTextSlot(self.GetChild("auto_window_img"), self.GetChild("auto_window_text"))))
		#if app.ENABLE_MONSTER_CARD:
		#	self.slot_list.append((self.GetChild("monster_card_window"), KeyChangeTextSlot(self.GetChild("monster_card_window_img"), self.GetChild("monster_card_window_text"))))
		#if app.ENABLE_PARTY_MATCH:
		#	self.slot_list.append((self.GetChild("party_match_window"), KeyChangeTextSlot(self.GetChild("party_match_window_img"), self.GetChild("party_match_window_text"))))
		#self.slot_list.append((self.GetChild("system"), KeyChangeTextSlot(self.GetChild("system_img"), self.GetChild("system_text"))))
		#if app.ENABLE_DRAGON_GATE:
		#	self.slot_list.append((self.GetChild("dragon_gate"), KeyChangeTextSlot(self.GetChild("dragon_gate_img"), self.GetChild("dragon_gate_text"))))
		#if app.ENABLE_MERCENARY_SYSTEM:
		#	self.slot_list.append((self.GetChild("mercenary"), KeyChangeTextSlot(self.GetChild("mercenary_img"), self.GetChild("mercenary_text"))))
		if app.ENABLE_EVENT_BANNER:
			self.slot_list.append((self.GetChild("ingameevent"), KeyChangeTextSlot(self.GetChild("ingameevent_img"), self.GetChild("ingameevent_text"))))
		self.slot_list.append((self.GetChild("cam_right1"), KeyChangeTextSlot(self.GetChild("cam_right1_img"), self.GetChild("cam_right1_text"))))
		self.slot_list.append((self.GetChild("cam_left1"), KeyChangeTextSlot(self.GetChild("cam_left1_img"), self.GetChild("cam_left1_text"))))
		self.slot_list.append((self.GetChild("cam_zoom_in1"), KeyChangeTextSlot(self.GetChild("cam_zoom_in1_img"), self.GetChild("cam_zoom_in1_text"))))
		self.slot_list.append((self.GetChild("cam_zoom_out1"), KeyChangeTextSlot(self.GetChild("cam_zoom_out1_img"), self.GetChild("cam_zoom_out1_text"))))
		self.slot_list.append((self.GetChild("cam_down1"), KeyChangeTextSlot(self.GetChild("cam_down1_img"), self.GetChild("cam_down1_text"))))
		self.slot_list.append((self.GetChild("cam_up1"), KeyChangeTextSlot(self.GetChild("cam_up1_img"), self.GetChild("cam_up1_text"))))
		self.slot_list.append((self.GetChild("cam_right2"), KeyChangeTextSlot(self.GetChild("cam_right2_img"), self.GetChild("cam_right2_text"))))
		self.slot_list.append((self.GetChild("cam_left2"), KeyChangeTextSlot(self.GetChild("cam_left2_img"), self.GetChild("cam_left2_text"))))
		self.slot_list.append((self.GetChild("cam_zoom_in2"), KeyChangeTextSlot(self.GetChild("cam_zoom_in2_img"), self.GetChild("cam_zoom_in2_text"))))
		self.slot_list.append((self.GetChild("cam_zoom_out2"), KeyChangeTextSlot(self.GetChild("cam_zoom_out2_img"), self.GetChild("cam_zoom_out2_text"))))
		self.slot_list.append((self.GetChild("cam_down2"), KeyChangeTextSlot(self.GetChild("cam_down2_img"), self.GetChild("cam_down2_text"))))
		self.slot_list.append((self.GetChild("cam_up2"), KeyChangeTextSlot(self.GetChild("cam_up2_img"), self.GetChild("cam_up2_text"))))
		self.slot_list.append((self.GetChild("slot1"), KeyChangeTextSlot(self.GetChild("slot1_img"), self.GetChild("slot1_text"))))
		self.slot_list.append((self.GetChild("slot2"), KeyChangeTextSlot(self.GetChild("slot2_img"), self.GetChild("slot2_text"))))
		self.slot_list.append((self.GetChild("slot3"), KeyChangeTextSlot(self.GetChild("slot3_img"), self.GetChild("slot3_text"))))
		self.slot_list.append((self.GetChild("slot4"), KeyChangeTextSlot(self.GetChild("slot4_img"), self.GetChild("slot4_text"))))
		self.slot_list.append((self.GetChild("slot5"), KeyChangeTextSlot(self.GetChild("slot5_img"), self.GetChild("slot5_text"))))
		self.slot_list.append((self.GetChild("slot6"), KeyChangeTextSlot(self.GetChild("slot6_img"), self.GetChild("slot6_text"))))
		self.slot_list.append((self.GetChild("slot7"), KeyChangeTextSlot(self.GetChild("slot7_img"), self.GetChild("slot7_text"))))
		self.slot_list.append((self.GetChild("slot8"), KeyChangeTextSlot(self.GetChild("slot8_img"), self.GetChild("slot8_text"))))
		self.slot_list.append((self.GetChild("quickslot1"), KeyChangeTextSlot(self.GetChild("quickslot1_img"), self.GetChild("quickslot1_text"))))
		self.slot_list.append((self.GetChild("quickslot2"), KeyChangeTextSlot(self.GetChild("quickslot2_img"), self.GetChild("quickslot2_text"))))
		self.slot_list.append((self.GetChild("quickslot3"), KeyChangeTextSlot(self.GetChild("quickslot3_img"), self.GetChild("quickslot3_text"))))
		self.slot_list.append((self.GetChild("quickslot4"), KeyChangeTextSlot(self.GetChild("quickslot4_img"), self.GetChild("quickslot4_text"))))
		self.slot_list.append((self.GetChild("emotion1"), KeyChangeTextSlot(self.GetChild("emotion1_img"), self.GetChild("emotion1_text"))))
		self.slot_list.append((self.GetChild("emotion2"), KeyChangeTextSlot(self.GetChild("emotion2_img"), self.GetChild("emotion2_text"))))
		self.slot_list.append((self.GetChild("emotion3"), KeyChangeTextSlot(self.GetChild("emotion3_img"), self.GetChild("emotion3_text"))))
		self.slot_list.append((self.GetChild("emotion4"), KeyChangeTextSlot(self.GetChild("emotion4_img"), self.GetChild("emotion4_text"))))
		self.slot_list.append((self.GetChild("emotion5"), KeyChangeTextSlot(self.GetChild("emotion5_img"), self.GetChild("emotion5_text"))))
		self.slot_list.append((self.GetChild("emotion6"), KeyChangeTextSlot(self.GetChild("emotion6_img"), self.GetChild("emotion6_text"))))
		self.slot_list.append((self.GetChild("emotion7"), KeyChangeTextSlot(self.GetChild("emotion7_img"), self.GetChild("emotion7_text"))))
		self.slot_list.append((self.GetChild("emotion8"), KeyChangeTextSlot(self.GetChild("emotion8_img"), self.GetChild("emotion8_text"))))
		self.slot_list.append((self.GetChild("emotion9"), KeyChangeTextSlot(self.GetChild("emotion9_img"), self.GetChild("emotion9_text"))))
		if app.ENABLE_DSS_KEY_SELECT:
			self.slot_list.append((self.GetChild("dss1"), KeyChangeTextSlot(self.GetChild("dss1_img"), self.GetChild("dss1_text"))))
			self.slot_list.append((self.GetChild("dss2"), KeyChangeTextSlot(self.GetChild("dss2_img"), self.GetChild("dss2_text"))))
		#if app.ENABLE_PASSIVE_ATTR_SYSTEM:
		#	self.slot_list.append((self.GetChild("passive_attr1"), KeyChangeTextSlot(self.GetChild("passive_attr1_img"), self.GetChild("passive_attr1_text"))))
		#	self.slot_list.append((self.GetChild("passive_attr2"), KeyChangeTextSlot(self.GetChild("passive_attr2_img"), self.GetChild("passive_attr2_text"))))

		for i, (label, slot) in enumerate(self.slot_list):
			if slot is None:
				continue

			slot.SetSlotClickEvent(ui.__mem_func__(self.SetSlotClickEvent))
			slot.select_slot_index = i

	def __ClickRadioButton(self, button_list, button_index):
		try:
			current_button = button_list[button_index]
		except IndexError:
			return

		for button in button_list:
			button.SetUp()

		current_button.Down()

	def __ScrollEvent(self):
		diff = self.list_window.GetHeight() - self.list_window_masking.GetHeight()
		if diff <= 0:
			return

		y = -int(self.scrollbar.GetPos() * diff)
		self.list_window.SetPosition(self.list_window.GetLocalPosition()[0], y)

	def __IsUseableKey(self, key):
		for i in xrange(len(self.useable_key_list)):
			if self.useable_key_list[i] == key:
				if key == app.DIK_SYSRQ:
					return False
				else:
					return True
		return False

	def __CanChangeCombinationKey(self, key_type):
		blocked_keys = (
			player.KEY_MOVE_UP_1,
			player.KEY_MOVE_DOWN_1,
			player.KEY_MOVE_LEFT_1,
			player.KEY_MOVE_RIGHT_1,
			player.KEY_CAMERA_ROTATE_POSITIVE_1,
			player.KEY_CAMERA_ROTATE_NEGATIVE_1,
			player.KEY_CAMERA_ZOOM_NEGATIVE_1,
			player.KEY_CAMERA_ZOOM_POSITIVE_1,
			player.KEY_CAMERA_PITCH_NEGATIVE_1,
			player.KEY_CAMERA_PITCH_POSITIVE_1,
			player.KEY_ATTACK,
			player.KEY_MOVE_UP_2,
			player.KEY_MOVE_DOWN_2,
			player.KEY_MOVE_LEFT_2,
			player.KEY_MOVE_RIGHT_2,
			player.KEY_CAMERA_ROTATE_POSITIVE_2,
			player.KEY_CAMERA_ROTATE_NEGATIVE_2,
			player.KEY_CAMERA_ZOOM_NEGATIVE_2,
			player.KEY_CAMERA_ZOOM_POSITIVE_2,
			player.KEY_CAMERA_PITCH_NEGATIVE_2,
			player.KEY_CAMERA_PITCH_POSITIVE_2,
		)
		if key_type in blocked_keys:
			return False
		return True

	def ReadFile(self, fileName):
		try:
			f = open(fileName, "r")
			data = f.read()
			return data
		except:
			return ""

	def LoadKeySaveOldFile(self, filename):
		pass

	def LoadKeyInfo(self):
		try:
			path = os.path.join("UserData", "keysave")
			filename = os.path.join(path, player.GetName())

			if os.path.exists(filename):
				file = open(filename, "r")
				for line in file.readlines():
					tokens = line.strip().split("\t")
					if len(tokens) == 2:
						i = int(tokens[0])
						key = int(tokens[1])
						if key in self.useable_key_list:
							self.using_key_setting_info[i - 1] = key
				return

			if os.path.exists(self.CLIENT_KEY_SAVE_FILE_NAME):
				file = open(self.CLIENT_KEY_SAVE_FILE_NAME, "r")
				for line in file.readlines():
					tokens = line.strip().split("\t")
					if len(tokens) == 2:
						i = int(tokens[0])
						key = int(tokens[1])
						if key in self.useable_key_list:
							self.using_key_setting_info[i - 1] = key
				return

			self.using_key_setting_info = copy.copy(self.default_key_setting_info)

		except Exception as e:
			self.using_key_setting_info = copy.copy(self.default_key_setting_info)

	def SaveKeyInfoToCharacterFile(self):
		try:
			path = os.path.join("UserData", "keysave")
			if not os.path.exists(path):
				os.makedirs(path)

			filename = os.path.join(path, player.GetName())
			file = open(filename, "w")
			for i, key in self.using_key_setting_info.items():
				file.write("%d\t%d\n" % (i + 1, key))
		except Exception as e:
			self.SaveKeyInfoToClientFile()
			print(e)

	def SaveKeyInfoToClientFile(self):
		try:
			file = open(self.CLIENT_KEY_SAVE_FILE_NAME, "w")
			for i, key in self.using_key_setting_info.items():
				file.write("%d\t%d\n" % (i + 1, key))
		except Exception as e:
			print(e)

	def SetSaveCharacterOnly(self, is_only):
		self.is_save_character_only = is_only

	def SaveKeyInfo(self, is_save_character_only):
		if is_save_character_only:
			self.SaveKeyInfoToCharacterFile()
		else:
			self.SaveKeyInfoToClientFile()
			self.SaveKeyInfoToCharacterFile()

	def SettingKey(self):
		player.KeySettingClear()
		for i, key in self.using_key_setting_info.items():
			try:
				code = self.locale_key_setting_info[i]
				player.KeySetting(key, code)
			except:
				continue

	def IsDontSettingKey(self):
		return False

	def KeyChange(self, key):
		if not self.select_slot_data:
			return

		if not self.select_slot_data.IsKeyChangePossibleState():
			return

		if key == app.DIK_ESCAPE:
			self.select_slot_data.Clear()
			self.select_slot_data = None
			self.slot_blink_check_second = 0
			return

		cur_idx = self.select_slot_data.select_slot_index
		if cur_idx < 0:
			return

		key_type = self.locale_key_setting_info.get(cur_idx, None)

		if app.IsPressed(app.DIK_LCONTROL) or app.IsPressed(app.DIK_RCONTROL):
			if self.__CanChangeCombinationKey(key_type):
				key = key + app.DIK_LCONTROL + player.KEY_ADDKEYBUFFERCONTROL
			else:
				chat.AppendChat(chat.CHAT_TYPE_INFO, localeInfo.KEYCHANGE_IMPOSSIBLE_CHANGE)
				return
		elif app.IsPressed(app.DIK_LALT) or app.IsPressed(app.DIK_RALT):
			if self.__CanChangeCombinationKey(key_type):
				key = key + app.DIK_LALT + player.KEY_ADDKEYBUFFERALT
			else:
				chat.AppendChat(chat.CHAT_TYPE_INFO, localeInfo.KEYCHANGE_IMPOSSIBLE_CHANGE)
				return
		elif app.IsPressed(app.DIK_LSHIFT) or app.IsPressed(app.DIK_RSHIFT):
			if self.__CanChangeCombinationKey(key_type):
				key = key + app.DIK_LSHIFT + player.KEY_ADDKEYBUFFERSHIFT
			else:
				chat.AppendChat(chat.CHAT_TYPE_INFO, localeInfo.KEYCHANGE_IMPOSSIBLE_CHANGE)
				return

		if not self.__IsUseableKey(key):
			return

		before_idx = -1
		for i, v in self.using_key_setting_info.items():
			if v == key:
				before_idx = i
				break

		if before_idx == cur_idx:
			return

		if before_idx >= 0 and before_idx != cur_idx:
			self.__OpenKeyChangeQuestionDialog(key, cur_idx, before_idx)
			return

		self.using_key_setting_info[cur_idx] = key

		self.SettingKey()
		self.RefreshSlotKeyText()

		self.SaveKeyInfo(self.is_save_character_only)

		self.select_slot_data.Clear()
		self.select_slot_data = None
		self.slot_blink_check_second = 0

	def SetSlotClickEvent(self, select_slot_data):
		for label, slot in self.slot_list:
			if slot is None:
				continue

			if slot != select_slot_data:
				slot.Clear()

		self.select_slot_data = select_slot_data
		self.slot_blink_check_second = app.GetTime()

	def RefreshSlotKeyText(self):
		for i, (label, slot) in enumerate(self.slot_list):
			if slot is None:
				continue

			key = self.using_key_setting_info.get(i, 0)
			slot.SetText(self.key_text_info.get(key, ""))

	def __OpenKeyChangeQuestionDialog(self, change_key, change_key_slot_index, before_key_slot_index):
		if self.question_dialog:
			return

		self.question_dialog = uiCommon.QuestionDialog()
		self.question_dialog.AddFlag("not_pick")
		self.question_dialog.SetAutoControlSize(self.question_dialog.GetWidth())
		self.question_dialog.SetText(localeInfo.GAME_OPTION_KEYSETTING_KEY_CHANGE_CHECK % self.slot_list[before_key_slot_index][0].GetText())
		self.question_dialog.SetAcceptEvent(lambda arg1 = change_key, arg2 = change_key_slot_index, arg3 = before_key_slot_index : self.__KeyChangeAccept(arg1, arg2, arg3))
		self.question_dialog.SetCancelEvent(ui.__mem_func__(self.__CloseQuestionDialog))
		self.question_dialog.Open()
		self.question_dialog.Lock()

	def __KeyChangeAccept(self, change_key, change_key_slot_index, before_key_slot_index):
		if before_key_slot_index >= 0:
			self.using_key_setting_info[before_key_slot_index] = 0

		self.using_key_setting_info[change_key_slot_index] = change_key

		self.SettingKey()
		self.RefreshSlotKeyText()

		self.SaveKeyInfo(self.is_save_character_only)

		self.select_slot_data.Clear()
		self.select_slot_data = None
		self.slot_blink_check_second = 0

		self.__CloseQuestionDialog()

	def __CloseQuestionDialog(self):
		if self.question_dialog:
			self.question_dialog.Close()
		self.question_dialog = None

	def Show(self):
		ui.ScriptWindow.Show(self)

		if localeInfo.IsARABIC():
			self.SetWindowHorizontalAlignCenter()
			self.SetPosition(8, 32)

		self.LoadKeyInfo()

		self.RefreshSlotKeyText()
		self.SettingKey()

	def Close(self):
		ui.ScriptWindow.Hide(self)

	def SetTop(self): pass

	def SelectTabCheck(self, select_tab_index):
		if self.question_dialog:
			return

		self.parent.SelectTab(select_tab_index)

	def CloseCheckWindow(self):
		if self.question_dialog:
			return False
		return True

	def CheckEscapeKeyClose(self):
		if self.select_slot_data and self.select_slot_data.IsKeyChangePossibleState():
			return False

		return self.CloseCheckWindow()

	def OnClickInitButton(self):
		if self.question_dialog:
			return

		self.question_dialog = uiCommon.QuestionDialog()
		self.question_dialog.AddFlag("not_pick")
		self.question_dialog.SetAutoControlSize(self.question_dialog.GetWidth())
		self.question_dialog.SetText(uiScriptLocale.LOOTING_SYSTEM_INIT_QUESTION_DIALOG_TITLE)
		self.question_dialog.SetAcceptEvent(ui.__mem_func__(self.__InitAccept))
		self.question_dialog.SetCancelEvent(ui.__mem_func__(self.__CloseQuestionDialog))
		self.question_dialog.Open()
		self.question_dialog.Lock()

	def __InitAccept(self):
		self.using_key_setting_info = copy.copy(self.default_key_setting_info)

		self.RefreshSlotKeyText()
		self.SettingKey()

		self.SaveKeyInfo(self.is_save_character_only)

		self.__CloseQuestionDialog()

	def ShowGameOptionToolTip(self, text):
		(x, y) = wndMgr.GetMousePosition()

		self.tooltip.ClearToolTip()
		self.tooltip.SetThinBoardSize(app.GetTextWidth(text) + 30)
		self.tooltip.SetToolTipPosition(x, y)
		self.tooltip.AppendTextLine(text)
		self.tooltip.Show()
		self.is_show_tooltip = True

	def CloseGameOptionToolTip(self):
		self.tooltip.Hide()
		self.is_show_tooltip = False

	def ToolTipProgress(self):
		if self.is_show_tooltip:
			(x, y) = wndMgr.GetMousePosition()
			self.tooltip.SetToolTipPosition(x, y)

	def OnUpdate(self):
		if self.select_slot_data and self.select_slot_data.IsKeyChangePossibleState():
			if app.GetTime() - self.slot_blink_check_second >= 0.50:
				self.slot_blink_check_second = app.GetTime()
				self.select_slot_data.BlinkSlot()

		self.ToolTipProgress()

	if app.ENABLE_MOUSE_WHEEL_TOP_WINDOW:
		def OnMouseWheelButtonDown(self):
			return self.scrollbar.OnDown()
		def OnMouseWheelButtonUp(self):
			return self.scrollbar.OnUp()

class KeyChangeTextSlot(ui.Window):

	SLOT_NOTHING_IMG_PATH = "d:/ymir work/ui/gameoption/keychange_button_nothing.sub"
	SLOT_DEFAULT_IMG_PATH = "d:/ymir work/ui/public/Parameter_Slot_03.sub"
	SLOT_DOWN01_IMG_PATH = "d:/ymir work/ui/gameoption/keychange_button_down01.sub"
	SLOT_DOWN02_IMG_PATH = "d:/ymir work/ui/gameoption/keychange_button_down02.sub"
	SLOT_OVER_IMG_PATH = "d:/ymir work/ui/gameoption/keychange_button_over.sub"

	def __init__(self, img, text):
		ui.Window.__init__(self)

		self.slot_img = img
		self.slot_text = text

		self.slot_click_event_func = lambda *arg: None
		self.is_key_change_state = False
		self.select_slot_index = 0

		img.SetEvent(ui.__mem_func__(self.KeyChangeSlotProgress), "mouse_click")
		img.SetEvent(ui.__mem_func__(self.KeyChangeSlotProgress), "mouse_over_in")
		img.SetEvent(ui.__mem_func__(self.KeyChangeSlotProgress), "mouse_over_out")

		self.__SetSlotDefaultImg()

	def __del__(self):
		ui.Window.__del__(self)
		self.slot_img = None
		self.slot_text = None
		self.slot_click_event_func = lambda *arg: None
		self.is_key_change_state = False
		self.select_slot_index = 0

	def GetImage(self):
		return self.slot_img

	def SetText(self, text):
		if not text:
			self.slot_img.LoadImage(self.SLOT_NOTHING_IMG_PATH)
			self.slot_text.SetText("")
		else:
			self.slot_img.LoadImage(self.SLOT_DEFAULT_IMG_PATH)
			self.slot_text.SetText(text)

	def SetSlotClickEvent(self, event):
		self.slot_click_event_func = event

	def Clear(self):
		self.is_key_change_state = False
		self.__SetSlotDefaultImg()

	def IsKeyChangePossibleState(self):
		return self.is_key_change_state

	def BlinkSlot(self):
		if not self.is_key_change_state:
			return

		if self.slot_img.GetImageName() == self.SLOT_DOWN01_IMG_PATH:
			self.slot_img.LoadImage(self.SLOT_DOWN02_IMG_PATH)
		else:
			self.slot_img.LoadImage(self.SLOT_DOWN01_IMG_PATH)

	def KeyChangeSlotProgress(self, event_type):
		if event_type == "mouse_click":
			self.MouseButtonClick()
		elif event_type == "mouse_over_in":
			self.OnMouseOverIn()
		elif event_type == "mouse_over_out":
			self.OnMouseOverOut()

	def MouseButtonClick(self):
		self.is_key_change_state = True
		self.slot_click_event_func(self)
		self.slot_img.LoadImage(self.SLOT_DOWN01_IMG_PATH)

	def OnMouseOverIn(self):
		if self.is_key_change_state:
			return

		self.slot_img.LoadImage(self.SLOT_OVER_IMG_PATH)

	def OnMouseOverOut(self):
		if self.is_key_change_state:
			return

		if self.slot_text.GetText():
			self.slot_img.LoadImage(self.SLOT_DEFAULT_IMG_PATH)
		else:
			self.slot_img.LoadImage(self.SLOT_NOTHING_IMG_PATH)

	def __SetSlotDefaultImg(self):
		if self.slot_text.GetText():
			self.slot_img.LoadImage(self.SLOT_DEFAULT_IMG_PATH)
		else:
			self.slot_img.LoadImage(self.SLOT_NOTHING_IMG_PATH)
