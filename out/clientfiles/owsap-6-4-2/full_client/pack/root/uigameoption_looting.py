#
# Filename: uiGameOption_Looting.py
# Author: Owsap
# Description: Looting Options
#

import app
import grp
import wndMgr
import ui
import uiCommon
import uiToolTip
import uiScriptLocale
import localeInfo
import chr
import player
import item
import net
import os
import copy
import cPickle

from collections import OrderedDict

LOOTING_SYSTEM_IMG_PATH = "d:/ymir work/ui/game/looting/"

DEFAULT_ONOFF = True

REFINE_MIN = 0
REFINE_MAX = 200

WEARING_LEVEL_MIN = 0
WEARING_LEVEL_MAX = 120

MAIN_TOPIC_INDEX_WEAPON = 0
MAIN_TOPIC_INDEX_ARMOR = 1
MAIN_TOPIC_INDEX_HEAD = 2
MAIN_TOPIC_INDEX_COMMON = 3
MAIN_TOPIC_INDEX_DS = 4
MAIN_TOPIC_INDEX_UNIQUE = 5
MAIN_TOPIC_INDEX_COSTUME = 6
MAIN_TOPIC_INDEX_REFINE = 7
MAIN_TOPIC_INDEX_POTION = 8
MAIN_TOPIC_INDEX_FISH_MINING = 9
MAIN_TOPIC_INDEX_MOUNT_PET = 10
MAIN_TOPIC_INDEX_SKILL_BOOK = 11
MAIN_TOPIC_INDEX_ETC = 12
MAIN_TOPIC_INDEX_EVENT = 13
MAIN_TOPIC_INDEX_MAX = 14

SUB_TOPIC_INDEX_CATEGORY_JOB = 0
SUB_TOPIC_INDEX_CATEGORY_SKILL_JOB = 1
SUB_TOPIC_INDEX_REFINE = 2
SUB_TOPIC_INDEX_WEARING_LEVEL = 3
SUB_TOPIC_INDEX_CATEGORY_COMMON = 4
SUB_TOPIC_INDEX_CATEGORY_COSTUME = 5
SUB_TOPIC_INDEX_CATEGORY_DS = 6
SUB_TOPIC_INDEX_CATEGORY_UNIQUE = 7
SUB_TOPIC_INDEX_CATEGORY_REFINE = 8
SUB_TOPIC_INDEX_CATEGORY_POTION = 9
SUB_TOPIC_INDEX_CATEGORY_FISH_MINING = 10
SUB_TOPIC_INDEX_CATEGORY_MOUNT_PET = 11
SUB_TOPIC_INDEX_CATEGORY_ETC = 12
SUB_TOPIC_INDEX_MAX = 13

TOPIC_WIDTH = 270
MAIN_TOPIC_HEIGHT = 23
SUB_TOPIC_HEIGHT = 18

LOOTING_TOPIC_GAP = 6
MAIN_SUB_TOPIC_GAP = 6

SCROLL_STEP = 18

class MainTopic:
	def __init__(self, root_parent_window, parent_object, main_topic_index):
		self.root_parent_window = root_parent_window
		self.main_topic_index = main_topic_index

		self.title_text_window = None
		self.title_image_object = None
		self.title_text_object = None
		self.question_button_object = None
		self.onoff_button_object = None

		self.width = TOPIC_WIDTH
		self.height = MAIN_TOPIC_HEIGHT
		self.x = 0
		self.y = 0

		self.title_text = LootingSystemLoca.GetMainTopicTitleLoca(main_topic_index)
		self.is_on = DEFAULT_ONOFF

		self.__CreateObject()

	def __del__(self):
		self.root_parent_window = None
		self.main_topic_index = None

		self.title_text_window = None
		self.title_image_object = None
		self.title_text_object = None
		self.question_button_object = None
		self.onoff_button_object = None

		self.width = 0
		self.height = 0
		self.x = 0
		self.y = 0

		self.title_text = ""
		self.is_on = False

	def __CreateObject(self):
		self.title_text_window = ui.Window()
		self.title_text_window.SetParent(self.root_parent_window.object_area_window)
		self.title_text_window.SetSize(TOPIC_WIDTH, MAIN_TOPIC_HEIGHT)
		self.title_text_window.SetPosition(self.x, self.y)
		self.title_text_window.Show()

		self.title_image_object = ui.ImageBox()
		self.title_image_object.SetParent(self.title_text_window)
		self.title_image_object.AddFlag("not_pick")
		self.title_image_object.LoadImage(LOOTING_SYSTEM_IMG_PATH + "main_topic_title_bg.sub")
		if localeInfo.IsARABIC():
			self.title_image_object.SetWindowHorizontalAlignRight()
			self.title_image_object.SetPosition(self.title_image_object.GetWidth(), 0)
		self.title_image_object.Show()

		self.title_text_object = ui.TextLine()
		self.title_text_object.SetParent(self.title_image_object)
		self.title_text_object.SetPosition(self.title_image_object.GetWidth() / 2, self.title_image_object.GetHeight() / 2)
		self.title_text_object.SetVerticalAlignCenter()
		self.title_text_object.SetHorizontalAlignCenter()
		self.title_text_object.SetText(self.title_text)
		self.title_text_object.Show()

		self.question_button_object = ui.Button()
		self.question_button_object.SetParent(self.title_text_window)
		if localeInfo.IsARABIC():
			self.question_button_object.SetPosition(52, 3)
		else:
			self.question_button_object.SetPosition(TOPIC_WIDTH - 70, 3)
		self.question_button_object.SetShowToolTipEvent(ui.__mem_func__(self.root_parent_window.OverInQuestionButton), self.main_topic_index)
		self.question_button_object.SetHideToolTipEvent(ui.__mem_func__(self.root_parent_window.OverOutQuestionButton), self.main_topic_index)
		self.question_button_object.SetUpVisual("d:/ymir work/ui/pattern/q_mark_01.tga")
		self.question_button_object.SetOverVisual("d:/ymir work/ui/pattern/q_mark_02.tga")
		self.question_button_object.SetDownVisual("d:/ymir work/ui/pattern/q_mark_01.tga")
		self.question_button_object.Show()

		self.onoff_button_object = ui.ToggleButton()
		self.onoff_button_object.SetParent(self.title_text_window)
		if localeInfo.IsARABIC():
			self.onoff_button_object.SetPosition(self.x, 2)
		else:
			self.onoff_button_object.SetPosition(TOPIC_WIDTH - 47, 2)
		self.onoff_button_object.SetUpVisual("d:/ymir work/ui/public/small_button_01.sub")
		self.onoff_button_object.SetOverVisual("d:/ymir work/ui/public/small_button_02.sub")
		self.onoff_button_object.SetDownVisual("d:/ymir work/ui/public/small_button_03.sub")
		self.onoff_button_object.SetToggleUpEvent(ui.__mem_func__(self.__OnClickOn))
		self.onoff_button_object.SetToggleDownEvent(ui.__mem_func__(self.__OnClickOff))
		self.onoff_button_object.SetText(uiScriptLocale.LOOTING_SYSTEM_ON)
		self.onoff_button_object.Down()
		self.onoff_button_object.Show()

		if app.ENABLE_CLIP_MASK:
			self.title_text_window.SetClippingMaskWindow(self.root_parent_window.object_area_window)

	def __OnClickOn(self):
		self.onoff_button_object.SetText(uiScriptLocale.LOOTING_SYSTEM_OFF)
		self.is_on = True

	def __OnClickOff(self):
		self.onoff_button_object.SetText(uiScriptLocale.LOOTING_SYSTEM_ON)
		self.is_on = False

	def Record(self): pass
	def Reload(self): pass

class SubTopic:

	INNER_OBJECT_START_POSITION_X = 3

	class CheckObject:
		WIDTH = 122
		HEIGHT = 19

		WIDTH_GAP = 10
		START_POSITION_X = 4

		TEXT_WIDTH = 122
		TEXT_HEIGHT = 16

		def __init__(self, parent_object, text):
			self.textline_window = ui.Window()
			self.textline_window.SetParent(parent_object)
			self.textline_window.SetSize(self.WIDTH, self.HEIGHT)
			self.textline_window.SetPosition(self.START_POSITION_X, 0)
			self.textline_window.SetOnMouseLeftButtonUpEvent(ui.__mem_func__(self.__OnClick))
			self.textline_window.Show()

			self.base_image = ui.ImageBox()
			self.base_image.SetParent(self.textline_window)
			self.base_image.AddFlag("not_pick")
			self.base_image.LoadImage(LOOTING_SYSTEM_IMG_PATH + "select_sub_title_bg.sub")
			self.base_image.Show()

			self.textline = ui.TextLine()
			self.textline.SetParent(self.textline_window)
			self.textline.SetText(text)
			self.textline.SetPosition(self.base_image.GetWidth() / 2, self.base_image.GetHeight() / 2)
			self.textline.SetVerticalAlignCenter()
			self.textline.SetHorizontalAlignCenter()
			self.textline.Show()

			self.check_box_image = ui.ImageBox()
			self.check_box_image.SetParent(self.textline_window)
			self.check_box_image.AddFlag("not_pick")
			self.check_box_image.SetWindowHorizontalAlignRight()
			self.check_box_image.SetPosition(15, 0)
			self.check_box_image.LoadImage(LOOTING_SYSTEM_IMG_PATH + "check_box.sub")
			self.check_box_image.Show()

			self.uncheck_box_image = ui.ImageBox()
			self.uncheck_box_image.SetParent(self.textline_window)
			self.uncheck_box_image.AddFlag("not_pick")
			self.uncheck_box_image.SetWindowHorizontalAlignRight()
			self.uncheck_box_image.SetPosition(15, 0)
			self.uncheck_box_image.LoadImage(LOOTING_SYSTEM_IMG_PATH + "uncheck_box.sub")
			self.uncheck_box_image.Hide()

			if localeInfo.IsARABIC():
				self.check_box_image.SetWindowHorizontalAlignLeft()
				self.check_box_image.SetPosition(5, 0)
				self.uncheck_box_image.SetWindowHorizontalAlignLeft()
				self.uncheck_box_image.SetPosition(5, 0)
			else:
				self.check_box_image.SetWindowHorizontalAlignRight()
				self.check_box_image.SetPosition(15, 0)
				self.uncheck_box_image.SetWindowHorizontalAlignRight()
				self.uncheck_box_image.SetPosition(15, 0)

			self.SetChecked(True)

		def __del__(self):
			self.base_image = None
			self.textline_window = None
			self.textline = None
			self.uncheck_box_image = None
			self.check_box_image = None
			self.is_checked = None

		def __OnClick(self):
			self.SetChecked(not self.is_checked)

		def IsChecked(self):
			return self.is_checked

		def SetChecked(self, is_checked):
			self.is_checked = is_checked
			if is_checked:
				self.uncheck_box_image.Hide()
				self.check_box_image.Show()
			else:
				self.uncheck_box_image.Show()
				self.check_box_image.Hide()

	def __init__(self, root_parent_window, parent_object, main_topic_index, sub_topic_index):
		self.root_parent_window = root_parent_window
		self.main_topic_index = main_topic_index
		self.sub_topic_index = sub_topic_index
		self.select_area_window = None
		self.check_object_list = []

		self.width = TOPIC_WIDTH
		self.height = SUB_TOPIC_HEIGHT
		self.x = self.INNER_OBJECT_START_POSITION_X
		self.y = 0

		self.is_checked_assassin = False
		self.is_checked_shaman = False
		self.is_checked_sura = False
		self.is_checked_warrior = False
		self.is_checked_wolfman = False

		self.title_text_window = None
		self.title_image_object = None
		self.title_text_object = None
		self.title_text = LootingSystemLoca.GetSubTopicTitleLoca(sub_topic_index)

		self.range_value_image_object = None
		self.range_value_max_editline_object = None
		self.range_value_min_editline_object = None

		self.__CreateObject(root_parent_window, parent_object, main_topic_index, sub_topic_index)

	def __del__(self):
		self.root_parent_window = None
		self.main_topic_index = None
		self.sub_topic_index = None
		self.check_object_list = []

		self.width = 0
		self.height = 0
		self.x = 0
		self.y = 0

		self.is_checked_assassin = False
		self.is_checked_shaman = False
		self.is_checked_sura = False
		self.is_checked_warrior = False
		self.is_checked_wolfman = False

		self.title_text_window = None
		self.title_image_object = None
		self.title_text_object = None
		self.title_text = ""

		self.range_value_image_object = None
		self.range_value_max_editline_object = None
		self.range_value_min_editline_object = None

	def __CreateObject(self, root_parent_window, parent_object, main_topic_index, sub_topic_index):
		self.title_text_window = ui.Window()
		self.title_text_window.SetParent(parent_object)
		self.title_text_window.SetSize(TOPIC_WIDTH, SUB_TOPIC_HEIGHT)
		self.title_text_window.SetPosition(self.x, self.y)
		self.title_text_window.Show()

		self.title_image_object = ui.ImageBox()
		self.title_image_object.SetParent(self.title_text_window)
		self.title_image_object.AddFlag("not_pick")
		if sub_topic_index in (SUB_TOPIC_INDEX_REFINE, SUB_TOPIC_INDEX_WEARING_LEVEL):
			self.title_image_object.LoadImage(LOOTING_SYSTEM_IMG_PATH + "sub_topic_title_bg.sub")
			if localeInfo.IsARABIC():
				self.title_image_object.SetWindowHorizontalAlignRight()
				self.title_image_object.SetPosition(self.title_image_object.GetWidth(), 0)
		else:
			self.title_image_object.LoadImage(LOOTING_SYSTEM_IMG_PATH + "select_title_bg.sub")
		self.title_image_object.Show()

		self.title_text_object = ui.TextLine()
		self.title_text_object.SetParent(self.title_image_object)
		self.title_text_object.SetPosition(self.title_image_object.GetWidth() / 2, self.title_image_object.GetHeight() / 2)
		self.title_text_object.SetVerticalAlignCenter()
		self.title_text_object.SetHorizontalAlignCenter()
		self.title_text_object.SetText(self.title_text)
		self.title_text_object.Show()

		self.__CreateSelectObject()
		self.__ArrangeCheckObject()

		if app.ENABLE_CLIP_MASK:
			self.title_text_window.SetClippingMaskWindow(parent_object)

	def __CreateSelectObject(self):
		if self.sub_topic_index in (SUB_TOPIC_INDEX_CATEGORY_JOB, SUB_TOPIC_INDEX_CATEGORY_SKILL_JOB):
			self.check_object_list.append(self.CheckObject(self.title_text_window, uiScriptLocale.LOOTING_SYSTEM_CATEGORY_JOB_WARRIOR))
			self.check_object_list.append(self.CheckObject(self.title_text_window, uiScriptLocale.LOOTING_SYSTEM_CATEGORY_JOB_SURA))
			self.check_object_list.append(self.CheckObject(self.title_text_window, uiScriptLocale.LOOTING_SYSTEM_CATEGORY_JOB_ASSASSIN))
			self.check_object_list.append(self.CheckObject(self.title_text_window, uiScriptLocale.LOOTING_SYSTEM_CATEGORY_JOB_SHAMAN))
			self.check_object_list.append(self.CheckObject(self.title_text_window, uiScriptLocale.LOOTING_SYSTEM_CATEGORY_JOB_WOLFMAN))
			if self.sub_topic_index == SUB_TOPIC_INDEX_CATEGORY_SKILL_JOB:
				self.check_object_list.append(self.CheckObject(self.title_text_window, uiScriptLocale.LOOTING_SYSTEM_CATEGORY_JOB_PUBLIC))

		elif self.sub_topic_index in (SUB_TOPIC_INDEX_REFINE, SUB_TOPIC_INDEX_WEARING_LEVEL):
			self.range_value_image_object = ui.ImageBox()
			self.range_value_image_object.SetParent(self.title_text_window)
			self.range_value_image_object.AddFlag("not_pick")
			self.range_value_image_object.LoadImage(LOOTING_SYSTEM_IMG_PATH + "range_value_bg.sub")
			if localeInfo.IsARABIC():
				self.range_value_image_object.SetWindowHorizontalAlignRight()
				self.range_value_image_object.SetPosition(self.title_image_object.GetWidth() + self.range_value_image_object.GetWidth() + self.INNER_OBJECT_START_POSITION_X + self.INNER_OBJECT_START_POSITION_X, 0)
			else:
				self.range_value_image_object.SetPosition(self.title_image_object.GetWidth() + self.INNER_OBJECT_START_POSITION_X, 0)
			self.range_value_image_object.Show()

			self.range_value_min_editline_object = ui.EditLine()
			self.range_value_min_editline_object.SetParent(self.range_value_image_object)
			self.range_value_min_editline_object.SetSize(36, 15)
			self.range_value_min_editline_object.SetPosition(2, 3)
			self.range_value_min_editline_object.SetNumberMode()
			self.range_value_min_editline_object.SetMax(3)
			self.range_value_min_editline_object.SetText(0)
			self.range_value_min_editline_object.SetEscapeEvent(ui.__mem_func__(self.root_parent_window.SetEditLineEscapeEvent))
			self.range_value_min_editline_object.SetReturnEvent(ui.__mem_func__(self.__MinValueTabEnterFunc))
			self.range_value_min_editline_object.SetTabEvent(ui.__mem_func__(self.__MinValueTabEnterFunc))
			self.range_value_min_editline_object.Show()

			self.range_value_max_editline_object = ui.EditLine()
			self.range_value_max_editline_object.SetParent(self.range_value_image_object)
			self.range_value_max_editline_object.SetSize(36, 15)
			self.range_value_max_editline_object.SetPosition(50, 3)
			self.range_value_max_editline_object.SetNumberMode()
			self.range_value_max_editline_object.SetMax(3)
			self.range_value_max_editline_object.SetText(0)
			self.range_value_max_editline_object.SetEscapeEvent(ui.__mem_func__(self.root_parent_window.SetEditLineEscapeEvent))
			self.range_value_max_editline_object.SetReturnEvent(ui.__mem_func__(self.__MaxValueTabEnterFunc))
			self.range_value_max_editline_object.SetTabEvent(ui.__mem_func__(self.__MaxValueTabEnterFunc))
			self.range_value_max_editline_object.Show()

			if localeInfo.IsARABIC():
				self.range_value_max_editline_object.SetPosition(-31, 3)
				self.range_value_max_editline_object.SetSize(36, 15)
				self.range_value_max_editline_object.SetWindowHorizontalAlignCenter()

				self.range_value_min_editline_object.SetPosition(51, 3)
				self.range_value_min_editline_object.SetSize(-36, 15)
				self.range_value_min_editline_object.SetWindowHorizontalAlignCenter()
			else:
				self.range_value_min_editline_object.SetPosition(2, 3)
				self.range_value_max_editline_object.SetPosition(50, 3)

			self.__SetDefaultMinMaxValue()

		elif self.sub_topic_index == SUB_TOPIC_INDEX_CATEGORY_COMMON:
			self.check_object_list.append(self.CheckObject(self.title_text_window, uiScriptLocale.LOOTING_SYSTEM_CATEGORY_COMMON_FOOTS))
			self.check_object_list.append(self.CheckObject(self.title_text_window, uiScriptLocale.LOOTING_SYSTEM_CATEGORY_COMMON_BELT))
			self.check_object_list.append(self.CheckObject(self.title_text_window, uiScriptLocale.LOOTING_SYSTEM_CATEGORY_COMMON_WRIST))
			self.check_object_list.append(self.CheckObject(self.title_text_window, uiScriptLocale.LOOTING_SYSTEM_CATEGORY_COMMON_NECK))
			self.check_object_list.append(self.CheckObject(self.title_text_window, uiScriptLocale.LOOTING_SYSTEM_CATEGORY_COMMON_EAR))
			self.check_object_list.append(self.CheckObject(self.title_text_window, uiScriptLocale.LOOTING_SYSTEM_CATEGORY_COMMON_SHIELD))
			self.check_object_list.append(self.CheckObject(self.title_text_window, uiScriptLocale.LOOTING_SYSTEM_CATEGORY_COMMON_GLOVE))
			self.check_object_list.append(self.CheckObject(self.title_text_window, uiScriptLocale.LOOTING_SYSTEM_CATEGORY_COMMON_PENDANT))
			self.check_object_list.append(self.CheckObject(self.title_text_window, uiScriptLocale.LOOTING_SYSTEM_CATEGORY_COMMON_ROD))
			self.check_object_list.append(self.CheckObject(self.title_text_window, uiScriptLocale.LOOTING_SYSTEM_CATEGORY_COMMON_PICK))

		elif self.sub_topic_index == SUB_TOPIC_INDEX_CATEGORY_COSTUME:
			self.check_object_list.append(self.CheckObject(self.title_text_window, uiScriptLocale.LOOTING_SYSTEM_CATEGORY_COSTUME_WEAPON))
			self.check_object_list.append(self.CheckObject(self.title_text_window, uiScriptLocale.LOOTING_SYSTEM_CATEGORY_COSTUME_ARMOR))
			self.check_object_list.append(self.CheckObject(self.title_text_window, uiScriptLocale.LOOTING_SYSTEM_CATEGORY_COSTUME_HAIR))
			self.check_object_list.append(self.CheckObject(self.title_text_window, uiScriptLocale.LOOTING_SYSTEM_CATEGORY_COSTUME_ACCE))
			self.check_object_list.append(self.CheckObject(self.title_text_window, uiScriptLocale.LOOTING_SYSTEM_CATEGORY_COSTUME_AURA))
			self.check_object_list.append(self.CheckObject(self.title_text_window, uiScriptLocale.LOOTING_SYSTEM_CATEGORY_COSTUME_ETC))

		elif self.sub_topic_index == SUB_TOPIC_INDEX_CATEGORY_DS:
			self.check_object_list.append(self.CheckObject(self.title_text_window, uiScriptLocale.LOOTING_SYSTEM_CATEGORY_DS_DS))
			self.check_object_list.append(self.CheckObject(self.title_text_window, uiScriptLocale.LOOTING_SYSTEM_CATEGORY_DS_ETC))

		elif self.sub_topic_index == SUB_TOPIC_INDEX_CATEGORY_UNIQUE:
			self.check_object_list.append(self.CheckObject(self.title_text_window, uiScriptLocale.LOOTING_SYSTEM_CATEGORY_UNIQUE_ABILITY))
			self.check_object_list.append(self.CheckObject(self.title_text_window, uiScriptLocale.LOOTING_SYSTEM_CATEGORY_UNIQUE_ETC))

		elif self.sub_topic_index == SUB_TOPIC_INDEX_CATEGORY_REFINE:
			self.check_object_list.append(self.CheckObject(self.title_text_window, uiScriptLocale.LOOTING_SYSTEM_CATEGORY_REFINE_MATERIAL))
			self.check_object_list.append(self.CheckObject(self.title_text_window, uiScriptLocale.LOOTING_SYSTEM_CATEGORY_REFINE_STONE))
			self.check_object_list.append(self.CheckObject(self.title_text_window, uiScriptLocale.LOOTING_SYSTEM_CATEGORY_REFINE_ETC))
			#self.check_object_list.append(self.CheckObject(self.title_text_window, localeInfo.CATEGORY_TUNING_ALCHEMY))

		elif self.sub_topic_index == SUB_TOPIC_INDEX_CATEGORY_POTION:
			self.check_object_list.append(self.CheckObject(self.title_text_window, uiScriptLocale.LOOTING_SYSTEM_CATEGORY_POTION_ABILITY))
			self.check_object_list.append(self.CheckObject(self.title_text_window, uiScriptLocale.LOOTING_SYSTEM_CATEGORY_POTION_HAIRDYE))
			self.check_object_list.append(self.CheckObject(self.title_text_window, uiScriptLocale.LOOTING_SYSTEM_CATEGORY_POTION_ETC))

		elif self.sub_topic_index == SUB_TOPIC_INDEX_CATEGORY_FISH_MINING:
			self.check_object_list.append(self.CheckObject(self.title_text_window, uiScriptLocale.LOOTING_SYSTEM_CATEGORY_FISH_MINING_FOOD))
			self.check_object_list.append(self.CheckObject(self.title_text_window, uiScriptLocale.LOOTING_SYSTEM_CATEGORY_FISH_MINING_STONE))
			self.check_object_list.append(self.CheckObject(self.title_text_window, uiScriptLocale.LOOTING_SYSTEM_CATEGORY_FISH_MINING_ETC))

		elif self.sub_topic_index == SUB_TOPIC_INDEX_CATEGORY_MOUNT_PET:
			self.check_object_list.append(self.CheckObject(self.title_text_window, uiScriptLocale.LOOTING_SYSTEM_CATEGORY_MOUNT_PET_CHARGED_PET))
			self.check_object_list.append(self.CheckObject(self.title_text_window, uiScriptLocale.LOOTING_SYSTEM_CATEGORY_MOUNT_PET_MOUNT))
			self.check_object_list.append(self.CheckObject(self.title_text_window, uiScriptLocale.LOOTING_SYSTEM_CATEGORY_MOUNT_PET_FREE_PET))
			self.check_object_list.append(self.CheckObject(self.title_text_window, uiScriptLocale.LOOTING_SYSTEM_CATEGORY_MOUNT_PET_EGG))

		elif self.sub_topic_index == SUB_TOPIC_INDEX_CATEGORY_ETC:
			self.check_object_list.append(self.CheckObject(self.title_text_window, uiScriptLocale.LOOTING_SYSTEM_CATEGORY_ETC_GIFTBOX))
			self.check_object_list.append(self.CheckObject(self.title_text_window, uiScriptLocale.LOOTING_SYSTEM_CATEGORY_ETC_MATRIMONY))
			self.check_object_list.append(self.CheckObject(self.title_text_window, uiScriptLocale.LOOTING_SYSTEM_CATEGORY_ETC_SEAL))
			self.check_object_list.append(self.CheckObject(self.title_text_window, uiScriptLocale.LOOTING_SYSTEM_CATEGORY_ETC_PARTY))
			self.check_object_list.append(self.CheckObject(self.title_text_window, uiScriptLocale.LOOTING_SYSTEM_CATEGORY_ETC_POLYMORPH))
			self.check_object_list.append(self.CheckObject(self.title_text_window, uiScriptLocale.LOOTING_SYSTEM_CATEGORY_ETC_RECIPE))
			self.check_object_list.append(self.CheckObject(self.title_text_window, uiScriptLocale.LOOTING_SYSTEM_CATEGORY_ETC_WEAPON_ARROW))
			self.check_object_list.append(self.CheckObject(self.title_text_window, uiScriptLocale.LOOTING_SYSTEM_CATEGORY_ETC_ETC))

	def __ArrangeCheckObject(self):
		if not self.check_object_list:
			return

		x = self.x + self.INNER_OBJECT_START_POSITION_X
		y = self.y + SUB_TOPIC_HEIGHT

		count = 0

		if localeInfo.IsARABIC():
			for check_object in self.check_object_list:
				col = count % 2
				row = count // 2

				offset_x = TOPIC_WIDTH - (col + 1) * (check_object.WIDTH + check_object.WIDTH_GAP)
				check_object.textline_window.SetPosition(offset_x, y + row * (check_object.HEIGHT + 2))

				count += 1
		else:
			for check_object in self.check_object_list:
				check_object.textline_window.SetPosition(
					x + (count % 2) * (check_object.WIDTH + check_object.WIDTH_GAP),
					y + (count // 2) * (check_object.HEIGHT + 2)
				)
				count += 1

		rows = (len(self.check_object_list) + 1) // 2
		self.height = SUB_TOPIC_HEIGHT + rows * (self.CheckObject.HEIGHT + 2)
		self.title_text_window.SetSize(TOPIC_WIDTH, self.height)

	def __SetDefaultMinMaxValue(self):
		if self.sub_topic_index == SUB_TOPIC_INDEX_REFINE:
			if self.range_value_min_editline_object:
				self.range_value_min_editline_object.SetText(str(REFINE_MIN))

			if self.range_value_max_editline_object:
				self.range_value_max_editline_object.SetText(str(REFINE_MAX))

		elif self.sub_topic_index == SUB_TOPIC_INDEX_WEARING_LEVEL:
			if self.range_value_min_editline_object:
				self.range_value_min_editline_object.SetText(str(WEARING_LEVEL_MIN))

			if self.range_value_max_editline_object:
				self.range_value_max_editline_object.SetText(str(WEARING_LEVEL_MAX))

	def __AdjustMinMaxValue(self):
		if self.sub_topic_index == SUB_TOPIC_INDEX_REFINE:
			min_value = REFINE_MIN
			max_value = REFINE_MAX
		elif self.sub_topic_index == SUB_TOPIC_INDEX_WEARING_LEVEL:
			min_value = WEARING_LEVEL_MIN
			max_value = WEARING_LEVEL_MAX
		else:
			return

		try:
			min = int(self.range_value_min_editline_object.GetText())
		except:
			min = min_value

		try:
			max = int(self.range_value_max_editline_object.GetText())
		except:
			max = max_value

		if min < min_value:
			min = min_value

		if max > max_value:
			max = max_value

		if min >= max:
			min = max

			if min < min_value:
				min = min_value
				max = min

		self.range_value_min_editline_object.SetText(str(min))
		self.range_value_max_editline_object.SetText(str(max))

	def __MinValueTabEnterFunc(self):
		try:
			value = int(self.range_value_min_editline_object.GetText())
		except:
			value = 0

		self.range_value_min_editline_object.SetText(str(value))

		self.__AdjustMinMaxValue()

		if self.range_value_min_editline_object.IsFocus():
			self.range_value_min_editline_object.KillFocus()
			self.range_value_max_editline_object.SetFocus()

	def __MaxValueTabEnterFunc(self):
		try:
			value = int(self.range_value_max_editline_object.GetText())
		except:
			value = 0

		self.range_value_max_editline_object.SetText(str(value))

		self.__AdjustMinMaxValue()

		if self.range_value_max_editline_object.IsFocus():
			self.range_value_max_editline_object.KillFocus()
			self.range_value_min_editline_object.SetFocus()

	def EditLineKillFocus(self):
		if self.range_value_min_editline_object:
			self.range_value_min_editline_object.KillFocus()

		if self.range_value_max_editline_object:
			self.range_value_max_editline_object.KillFocus()

	def Record(self):
		self.__AdjustMinMaxValue()

		if self.range_value_min_editline_object:
			self.range_value_min_editline_object.KillFocus()

		if self.range_value_max_editline_object:
			self.range_value_max_editline_object.KillFocus()

	def Reload(self): pass
	def Hide(self): pass

class LootingTopic:
	def __init__(self, root_parent_window, parent_object, main_topic_index, sub_topic_index_list = None):
		self.root_parent_window = root_parent_window

		self.width = TOPIC_WIDTH
		self.height = 0
		self.x = 0
		self.y = 0

		self.main_topic_index = main_topic_index
		self.main_topic = MainTopic(root_parent_window, self, main_topic_index)
		self.sub_topic_list = []

		if sub_topic_index_list:
			for index in sub_topic_index_list:
				sub_topic = SubTopic(root_parent_window, parent_object, main_topic_index, index)
				self.sub_topic_list.append(sub_topic)

		self.data_dict = {}

	def __del__(self):
		self.root_parent_window = None

		self.width = 0
		self.height = 0
		self.x = 0
		self.y = 0

		self.main_topic_index = 0
		self.main_topic = None
		self.sub_topic_list = []

		self.data_dict = {}

	def ArrangeObject(self):
		if localeInfo.IsARABIC():
			self.main_topic.title_text_window.SetPosition(self.x + 24, self.y)
		else:
			self.main_topic.title_text_window.SetPosition(self.x, self.y)

		y = self.y + MAIN_TOPIC_HEIGHT + MAIN_SUB_TOPIC_GAP
		for sub_topic in self.sub_topic_list:
			if sub_topic.title_text_window:
				if localeInfo.IsARABIC():
					sub_topic.title_text_window.SetPosition(self.x + 30 + SubTopic.INNER_OBJECT_START_POSITION_X, y)
				else:
					sub_topic.title_text_window.SetPosition(self.x + SubTopic.INNER_OBJECT_START_POSITION_X, y)

			y += sub_topic.height

		self.height = y - self.y

	def Record(self):
		self.data_dict = {}
		self.data_dict["onoff"] = self.main_topic.onoff_button_object.IsDown()

		for sub_topic in self.sub_topic_list:
			sub_topic.Record() # force values to update

			if sub_topic.sub_topic_index == SUB_TOPIC_INDEX_REFINE:
				self.data_dict["refine_min"] = int(sub_topic.range_value_min_editline_object.GetText())
				self.data_dict["refine_max"] = int(sub_topic.range_value_max_editline_object.GetText())

			if sub_topic.sub_topic_index == SUB_TOPIC_INDEX_WEARING_LEVEL:
				self.data_dict["wearing_level_min"] = int(sub_topic.range_value_min_editline_object.GetText())
				self.data_dict["wearing_level_max"] = int(sub_topic.range_value_max_editline_object.GetText())

			if sub_topic.check_object_list:
				self.data_dict["select_data"] = [object.IsChecked() for object in sub_topic.check_object_list]

	def Reload(self):
		self.main_topic.is_on = self.data_dict.get("onoff", False)

		if self.main_topic.is_on:
			self.main_topic.onoff_button_object.OnToggleDown()
			self.main_topic.onoff_button_object.Down()
		else:
			self.main_topic.onoff_button_object.OnToggleUp()
			self.main_topic.onoff_button_object.SetUp()

		for sub_topic in self.sub_topic_list:
			if sub_topic.sub_topic_index == SUB_TOPIC_INDEX_REFINE:
				sub_topic.range_value_min_editline_object.SetText(str(self.data_dict.get("refine_min", REFINE_MIN)))
				sub_topic.range_value_max_editline_object.SetText(str(self.data_dict.get("refine_max", REFINE_MAX)))

			elif sub_topic.sub_topic_index == SUB_TOPIC_INDEX_WEARING_LEVEL:
				sub_topic.range_value_min_editline_object.SetText(str(self.data_dict.get("wearing_level_min", WEARING_LEVEL_MIN)))
				sub_topic.range_value_max_editline_object.SetText(str(self.data_dict.get("wearing_level_max", WEARING_LEVEL_MAX)))

			if sub_topic.check_object_list:
				select_data = self.data_dict.get("select_data", [True] * len(sub_topic.check_object_list))
				for object, checked in zip(sub_topic.check_object_list, select_data):
					object.SetChecked(checked)

	def SaveData(self, key, record_file):
		try:
			self.Record()

			cPickle.dump({ key : self.data_dict }, record_file)
		except Exception as e:
			import exception
			exception.Abort("LootingTopic.SaveData")

	def GetData(self, key, default = None): pass
	def SetData(self, key, value): pass

	def GetDict(self):
		return self.data_dict

	def SetDict(self, new_dict):
		self.data_dict = new_dict

	def SetPosition(self, x, y):
		self.x = x
		self.y = y

		self.main_topic.title_text_window.SetPosition(x, y)
		self.ArrangeObject()

	def Show(self): pass
	def Hide(self): pass

class LootingSystemLoca:
	@classmethod
	def GetMainTopicTitleLoca(cls, main_topic_index):
		if main_topic_index == MAIN_TOPIC_INDEX_WEAPON:
			return uiScriptLocale.LOOTING_SYSTEM_WEAPON
		elif main_topic_index == MAIN_TOPIC_INDEX_ARMOR:
			return uiScriptLocale.LOOTING_SYSTEM_ARMOR
		elif main_topic_index == MAIN_TOPIC_INDEX_HEAD:
			return uiScriptLocale.LOOTING_SYSTEM_HEAD
		elif main_topic_index == MAIN_TOPIC_INDEX_COMMON:
			return uiScriptLocale.LOOTING_SYSTEM_COMMON
		elif main_topic_index == MAIN_TOPIC_INDEX_COSTUME:
			return uiScriptLocale.LOOTING_SYSTEM_COSTUME
		elif main_topic_index == MAIN_TOPIC_INDEX_DS:
			return uiScriptLocale.LOOTING_SYSTEM_DS
		elif main_topic_index == MAIN_TOPIC_INDEX_UNIQUE:
			return uiScriptLocale.LOOTING_SYSTEM_UNIQUE
		elif main_topic_index == MAIN_TOPIC_INDEX_REFINE:
			return uiScriptLocale.LOOTING_SYSTEM_REFINE
		elif main_topic_index == MAIN_TOPIC_INDEX_POTION:
			return uiScriptLocale.LOOTING_SYSTEM_POTION
		elif main_topic_index == MAIN_TOPIC_INDEX_FISH_MINING:
			return uiScriptLocale.LOOTING_SYSTEM_FISH_MINING
		elif main_topic_index == MAIN_TOPIC_INDEX_MOUNT_PET:
			return uiScriptLocale.LOOTING_SYSTEM_CATEGORY_MOUNT_PET_MOUNT
		elif main_topic_index == MAIN_TOPIC_INDEX_SKILL_BOOK:
			return uiScriptLocale.LOOTING_SYSTEM_SKILL_BOOK
		elif main_topic_index == MAIN_TOPIC_INDEX_ETC:
			return uiScriptLocale.LOOTING_SYSTEM_ETC
		elif main_topic_index == MAIN_TOPIC_INDEX_EVENT:
			return uiScriptLocale.LOOTING_SYSTEM_EVENT
		else:
			return None

	@classmethod
	def GetSubTopicTitleLoca(cls, sub_topic_index):
		if sub_topic_index == SUB_TOPIC_INDEX_CATEGORY_JOB:
			return uiScriptLocale.LOOTING_SYSTEM_CATEGORY_JOB
		elif sub_topic_index == SUB_TOPIC_INDEX_CATEGORY_SKILL_JOB:
			return uiScriptLocale.LOOTING_SYSTEM_CATEGORY_JOB
		elif sub_topic_index == SUB_TOPIC_INDEX_REFINE:
			return uiScriptLocale.LOOTING_SYSTEM_REFINE
		elif sub_topic_index == SUB_TOPIC_INDEX_WEARING_LEVEL:
			return uiScriptLocale.LOOTING_SYSTEM_WEARING_LEVEL
		elif sub_topic_index == SUB_TOPIC_INDEX_CATEGORY_COMMON:
			return uiScriptLocale.LOOTING_SYSTEM_CATEGORY_COMMON
		elif sub_topic_index == SUB_TOPIC_INDEX_CATEGORY_COSTUME:
			return uiScriptLocale.LOOTING_SYSTEM_CATEGORY_COSTUME
		elif sub_topic_index == SUB_TOPIC_INDEX_CATEGORY_DS:
			return uiScriptLocale.LOOTING_SYSTEM_CATEGORY_DS
		elif sub_topic_index == SUB_TOPIC_INDEX_CATEGORY_UNIQUE:
			return uiScriptLocale.LOOTING_SYSTEM_CATEGORY_UNIQUE
		elif sub_topic_index == SUB_TOPIC_INDEX_CATEGORY_REFINE:
			return uiScriptLocale.LOOTING_SYSTEM_CATEGORY_REFINE
		elif sub_topic_index == SUB_TOPIC_INDEX_CATEGORY_POTION:
			return uiScriptLocale.LOOTING_SYSTEM_CATEGORY_POTION
		elif sub_topic_index == SUB_TOPIC_INDEX_CATEGORY_FISH_MINING:
			return uiScriptLocale.LOOTING_SYSTEM_CATEGORY_FISH_MINING
		elif sub_topic_index == SUB_TOPIC_INDEX_CATEGORY_MOUNT_PET:
			return uiScriptLocale.LOOTING_SYSTEM_CATEGORY_MOUNT_PET
		elif sub_topic_index == SUB_TOPIC_INDEX_CATEGORY_ETC:
			return uiScriptLocale.LOOTING_SYSTEM_CATEGORY_ETC
		else:
			return None

	@classmethod
	def GetQuestionTooltipDescList(cls, main_topic_index):
		if main_topic_index == MAIN_TOPIC_INDEX_WEAPON:
			return uiScriptLocale.LOOTING_SYSTEM_QUESTION_WEAPON
		elif main_topic_index == MAIN_TOPIC_INDEX_ARMOR:
			return uiScriptLocale.LOOTING_SYSTEM_QUESTION_ARMOR
		elif main_topic_index == MAIN_TOPIC_INDEX_HEAD:
			return uiScriptLocale.LOOTING_SYSTEM_QUESTION_HEAD
		elif main_topic_index == MAIN_TOPIC_INDEX_COMMON:
			return uiScriptLocale.LOOTING_SYSTEM_QUESTION_COMMON
		elif main_topic_index == MAIN_TOPIC_INDEX_COSTUME:
			return uiScriptLocale.LOOTING_SYSTEM_QUESTION_COSTUME
		elif main_topic_index == MAIN_TOPIC_INDEX_DS:
			return uiScriptLocale.LOOTING_SYSTEM_QUESTION_DS
		elif main_topic_index == MAIN_TOPIC_INDEX_UNIQUE:
			return uiScriptLocale.LOOTING_SYSTEM_QUESTION_UNIQUE
		elif main_topic_index == MAIN_TOPIC_INDEX_REFINE:
			return uiScriptLocale.LOOTING_SYSTEM_QUESTION_REFINE
		elif main_topic_index == MAIN_TOPIC_INDEX_POTION:
			return uiScriptLocale.LOOTING_SYSTEM_QUESTION_POTION
		elif main_topic_index == MAIN_TOPIC_INDEX_FISH_MINING:
			return uiScriptLocale.LOOTING_SYSTEM_QUESTION_FISH_MINING
		elif main_topic_index == MAIN_TOPIC_INDEX_MOUNT_PET:
			return uiScriptLocale.LOOTING_SYSTEM_QUESTION_MOUNT_PET
		elif main_topic_index == MAIN_TOPIC_INDEX_SKILL_BOOK:
			return uiScriptLocale.LOOTING_SYSTEM_QUESTION_SKILL_BOOK
		elif main_topic_index == MAIN_TOPIC_INDEX_ETC:
			return uiScriptLocale.LOOTING_SYSTEM_QUESTION_ETC
		elif main_topic_index == MAIN_TOPIC_INDEX_EVENT:
			return uiScriptLocale.LOOTING_SYSTEM_QUESTION_EVENT
		else:
			return None

class LootingSystem(ui.ScriptWindow):
	def __init__(self, parent):
		ui.ScriptWindow.__init__(self)

		self.SetParent(parent)

		from _weakref import proxy
		self.parent_window = proxy(parent)

		self.close_reason = None
		self.select_tab_index = None
		self.looting_topic_dict = {}
		self.ori_topic_data = None
		self.diff_height = None

		self.object_area_window = None
		self.scrollbar = None
		self.init_button = None
		self.save_button = None

		self.question_tooltip = None
		self.init_question_dialog = None
		self.save_question_dialog = None
		self.close_question_dialog = None

		self.__LoadWindow()

	def __del__(self):
		ui.ScriptWindow.__del__(self)
		self.parent_window = None

		self.close_reason = None
		self.select_tab_index = None
		self.looting_topic_dict = {}
		self.ori_topic_data = None
		self.diff_height = None

		self.object_area_window = None
		self.scrollbar = None
		self.init_button = None
		self.save_button = None

		self.question_tooltip = None
		self.init_question_dialog = None
		self.save_question_dialog = None
		self.close_question_dialog = None

	def __LoadWindow(self):
		try:
			loader = ui.PythonScriptLoader()
			loader.LoadScriptFile(self, "UIScript/GameOptionWindow_Looting.py")
		except Exception as e:
			import exception
			exception.Abort("LootingSystem.__LoadWindow.LoadScriptFile")

		try:
			self.__BindObject()
		except Exception as e:
			import exception
			exception.Abort("LootingSystem.__LoadWindow.__BindObject")

		try:
			self.__BindEvent()
		except Exception as e:
			import exception
			exception.Abort("LootingSystem.__LoadWindow.__BindEvent")

		try:
			self.__CreateObject()
		except Exception as e:
			import exception
			exception.Abort("LootingSystem.__LoadWindow.__CreateObject")

		try:
			self.__LoadFile()
		except Exception as e:
			import exception
			exception.Abort("LootingSystem.__LoadWindow.__LoadFile")

	def __BindObject(self):
		self.object_area_window = self.GetChild("object_area_window")
		self.scrollbar = self.GetChild("scroll_bar")
		self.init_button = self.GetChild("init_button")
		self.save_button = self.GetChild("save_button")

	def __BindEvent(self):
		self.scrollbar.SetScrollEvent(ui.__mem_func__(self.__ScrollEvent))
		self.scrollbar.SetScrollStep(1.0 / float(SCROLL_STEP))
		self.init_button.SetEvent(ui.__mem_func__(self.__OnClickInitButton))
		self.save_button.SetEvent(ui.__mem_func__(self.__OnClickSaveButton))

	def __CreateObject(self):
		self.looting_topic_dict = OrderedDict()
		self.looting_topic_dict["weapon"] = LootingTopic(self, self.object_area_window, MAIN_TOPIC_INDEX_WEAPON, [SUB_TOPIC_INDEX_CATEGORY_JOB, SUB_TOPIC_INDEX_REFINE, SUB_TOPIC_INDEX_WEARING_LEVEL])
		self.looting_topic_dict["armor"] = LootingTopic(self, self.object_area_window, MAIN_TOPIC_INDEX_ARMOR, [SUB_TOPIC_INDEX_CATEGORY_JOB, SUB_TOPIC_INDEX_REFINE, SUB_TOPIC_INDEX_WEARING_LEVEL])
		self.looting_topic_dict["head"] = LootingTopic(self, self.object_area_window, MAIN_TOPIC_INDEX_HEAD, [SUB_TOPIC_INDEX_CATEGORY_JOB, SUB_TOPIC_INDEX_REFINE, SUB_TOPIC_INDEX_WEARING_LEVEL])
		self.looting_topic_dict["common"] = LootingTopic(self, self.object_area_window, MAIN_TOPIC_INDEX_COMMON, [SUB_TOPIC_INDEX_CATEGORY_COMMON, SUB_TOPIC_INDEX_REFINE, SUB_TOPIC_INDEX_WEARING_LEVEL])
		self.looting_topic_dict["costume"] = LootingTopic(self, self.object_area_window, MAIN_TOPIC_INDEX_COSTUME, [SUB_TOPIC_INDEX_CATEGORY_COSTUME])
		self.looting_topic_dict["ds"] = LootingTopic(self, self.object_area_window, MAIN_TOPIC_INDEX_DS, [SUB_TOPIC_INDEX_CATEGORY_DS])
		self.looting_topic_dict["unique"] = LootingTopic(self, self.object_area_window, MAIN_TOPIC_INDEX_UNIQUE, [SUB_TOPIC_INDEX_CATEGORY_UNIQUE])
		self.looting_topic_dict["refine"] = LootingTopic(self, self.object_area_window, MAIN_TOPIC_INDEX_REFINE, [SUB_TOPIC_INDEX_CATEGORY_REFINE])
		self.looting_topic_dict["potion"] = LootingTopic(self, self.object_area_window, MAIN_TOPIC_INDEX_POTION, [SUB_TOPIC_INDEX_CATEGORY_POTION])
		self.looting_topic_dict["fish_mining"] = LootingTopic(self, self.object_area_window, MAIN_TOPIC_INDEX_FISH_MINING, [SUB_TOPIC_INDEX_CATEGORY_FISH_MINING])
		self.looting_topic_dict["mount_pet"] = LootingTopic(self, self.object_area_window, MAIN_TOPIC_INDEX_MOUNT_PET, [SUB_TOPIC_INDEX_CATEGORY_MOUNT_PET])
		self.looting_topic_dict["skill_book"] = LootingTopic(self, self.object_area_window, MAIN_TOPIC_INDEX_SKILL_BOOK, [SUB_TOPIC_INDEX_CATEGORY_SKILL_JOB])
		self.looting_topic_dict["etc"] = LootingTopic(self, self.object_area_window, MAIN_TOPIC_INDEX_ETC, [SUB_TOPIC_INDEX_CATEGORY_ETC])
		self.looting_topic_dict["event"] = LootingTopic(self, self.object_area_window, MAIN_TOPIC_INDEX_EVENT, [])

		self.question_tooltip = uiToolTip.ToolTip()
		self.question_tooltip.Hide()

		self.ArrangeObject()

	def __LoadFile(self):
		try:
			path = os.path.join("UserData", "looting")

			data_dict = {}
			file = open(os.path.join(path, player.GetName()))
			while True:
				try:
					data = cPickle.load(file)
					data_dict.update(data)
				except:
					break

			self.ori_topic_data = data_dict

			for key, looting_topic in self.looting_topic_dict.items():
				if key in data_dict:
					looting_topic.SetDict(data_dict[key])
					looting_topic.Reload()

		except Exception as e:
			self.__InitTopic()

	def __SaveFile(self):
		try:
			path = os.path.join("UserData", "looting")
			if not os.path.exists(path):
				os.makedirs(path)

			file = open(os.path.join(path, player.GetName()), "wb")
			for key, looting_topic in self.looting_topic_dict.items():
				looting_topic.SaveData(key, file)

		except Exception as e:
			import exception
			exception.Abort("LootingSystem.__SaveFile")

		self.ori_topic_data = { key: copy.deepcopy(topic.GetDict()) for key, topic in self.looting_topic_dict.items() }

		self.__SendLootingSettings()

	def __ScrollEvent(self):
		if not self.diff_height:
			return

		pos = self.scrollbar.GetPos()
		y_offset = int(pos * self.diff_height)

		y = -y_offset
		for topic in self.looting_topic_dict.values():
			topic.SetPosition(0, y)
			topic.ArrangeObject()

			y += topic.height + LOOTING_TOPIC_GAP

		for key, looting_topic in self.looting_topic_dict.items():
			for sub_topic in looting_topic.sub_topic_list:
				sub_topic.EditLineKillFocus()

	def ArrangeObject(self):
		y = 0
		for key, topic in self.looting_topic_dict.items():
			topic.SetPosition(0, y)
			topic.ArrangeObject()

			y += topic.height + LOOTING_TOPIC_GAP

		height = y
		view_height = self.object_area_window.GetHeight()

		self.diff_height = max(0, height - view_height)

	def LootingSystemProcess(self):
		self.__SendLootingSettings()

	def OverInQuestionButton(self, main_topic_index):
		text = LootingSystemLoca.GetQuestionTooltipDescList(main_topic_index)
		if not text:
			return

		if not self.question_tooltip:
			return

		self.question_tooltip.ClearToolTip()
		self.question_tooltip.SetThinBoardSize(app.GetTextWidth(text) + 30)
		self.question_tooltip.AppendTextLine(text)
		self.question_tooltip.Show()

	def OverOutQuestionButton(self, main_topic_index):
		if self.question_tooltip:
			self.question_tooltip.Hide()

	def SetEditLineEscapeEvent(self):
		if self.__IsChangeTopicData():
			self.select_tab_index = -1

			self.__OpenCloseQuestionDialog(uiScriptLocale.LOOTING_SYSTEM_EXIT_WITHOUT_SAVING)
			return

		if self.CheckEscapeKeyClose():
			self.parent_window.Close()

	def Show(self):
		ui.ScriptWindow.Show(self)

		if localeInfo.IsARABIC():
			self.SetWindowHorizontalAlignCenter()
			self.SetPosition(8, 32)

		self.__LoadFile()

	def Hide(self):
		ui.ScriptWindow.Hide(self)

	def Open(self):
		self.Show()

	def Close(self):
		for key, looting_topic in self.looting_topic_dict.items():
			for sub_topic in looting_topic.sub_topic_list:
				sub_topic.EditLineKillFocus()

		self.Hide()

	def SetTop(self):
		pass

	def CloseCheckWindow(self):
		if self.init_question_dialog:
			return False

		if self.save_question_dialog:
			return False

		if self.close_question_dialog:
			return False

		if self.__IsChangeTopicData():
			self.select_tab_index = -1

			self.__OpenCloseQuestionDialog(uiScriptLocale.LOOTING_SYSTEM_EXIT_WITHOUT_SAVING)
			return False

		return True

	def CheckEscapeKeyClose(self):
		return self.CloseCheckWindow()

	def SelectTabCheck(self, select_tab_index):
		if self.init_question_dialog:
			return

		if self.save_question_dialog:
			return

		if self.close_question_dialog:
			return

		if self.__IsChangeTopicData():
			self.select_tab_index = select_tab_index

			self.__OpenCloseQuestionDialog(uiScriptLocale.LOOTING_SYSTEM_EXIT_WITHOUT_SAVING)
			return

		self.parent_window.SelectTab(select_tab_index)

	def __OnClickSaveButton(self):
		if self.init_question_dialog:
			self.init_question_dialog.SetTop()
			return

		if self.save_question_dialog:
			self.save_question_dialog.SetTop()
			return

		if self.close_question_dialog:
			self.close_question_dialog.SetTop()
			return

		question_dialog = uiCommon.QuestionDialog()
		question_dialog.AddFlag("not_pick")
		question_dialog.SetAutoControlSize(question_dialog.GetWidth())
		question_dialog.SetText(uiScriptLocale.LOOTING_SYSTEM_SAVING)
		question_dialog.SetAcceptEvent(ui.__mem_func__(self.__SaveAccept))
		question_dialog.SetCancelEvent(ui.__mem_func__(self.__SaveCancel))
		question_dialog.Open()
		question_dialog.Lock()
		self.save_question_dialog = question_dialog

	def __SaveAccept(self):
		if not self.save_question_dialog:
			return

		self.__SaveCancel()
		self.__SaveFile()

	def __SaveCancel(self):
		if self.save_question_dialog:
			self.save_question_dialog.Close()
		self.save_question_dialog = None

	def __OnClickInitButton(self):
		if self.init_question_dialog:
			self.init_question_dialog.SetTop()
			return

		if self.save_question_dialog:
			self.save_question_dialog.SetTop()
			return

		if self.close_question_dialog:
			self.close_question_dialog.SetTop()
			return

		question_dialog = uiCommon.QuestionDialog()
		question_dialog.AddFlag("not_pick")
		question_dialog.SetAutoControlSize(question_dialog.GetWidth())
		question_dialog.SetText(uiScriptLocale.LOOTING_SYSTEM_INIT_QUESTION_DIALOG_TITLE)
		question_dialog.SetAcceptEvent(ui.__mem_func__(self.__InitAccept))
		question_dialog.SetCancelEvent(ui.__mem_func__(self.__InitCancel))
		question_dialog.Open()
		question_dialog.Lock()
		self.init_question_dialog = question_dialog

	def __InitAccept(self):
		if not self.init_question_dialog:
			return

		self.__InitCancel()
		self.__InitTopic()

	def __InitCancel(self):
		if self.init_question_dialog:
			self.init_question_dialog.Close()
		self.init_question_dialog = None

	def __InitTopic(self):
		topic_data_dict = {}

		for key, looting_topic in self.looting_topic_dict.items():
			data_dict = {}
			data_dict["onoff"] = DEFAULT_ONOFF

			for sub_topic in looting_topic.sub_topic_list:
				if sub_topic.sub_topic_index == SUB_TOPIC_INDEX_CATEGORY_REFINE:
					data_dict["refine_min"] = REFINE_MIN
					data_dict["refine_max"] = REFINE_MAX

				if sub_topic.sub_topic_index == SUB_TOPIC_INDEX_WEARING_LEVEL:
					data_dict["wearing_level_min"] = WEARING_LEVEL_MIN
					data_dict["wearing_level_max"] = WEARING_LEVEL_MAX

				if sub_topic.check_object_list:
					data_dict["select_data"] = [True] * len(sub_topic.check_object_list)

			looting_topic.SetDict(copy.deepcopy(data_dict))
			looting_topic.Reload()

			topic_data_dict[key] = copy.deepcopy(data_dict)

		self.ori_topic_data = topic_data_dict

		self.__SaveFile()

	def __OpenCloseQuestionDialog(self, close_reason):
		if self.init_question_dialog:
			self.init_question_dialog.SetTop()
			return

		if self.save_question_dialog:
			self.save_question_dialog.SetTop()
			return

		if self.close_question_dialog:
			self.close_question_dialog.SetTop()
			return

		question_dialog = uiCommon.QuestionDialog()
		question_dialog.AddFlag("not_pick")
		question_dialog.SetAutoControlSize(question_dialog.GetWidth())
		question_dialog.SetText(close_reason)
		question_dialog.SetAcceptEvent(ui.__mem_func__(self.__CloseAccept))
		question_dialog.SetCancelEvent(ui.__mem_func__(self.__CloseCancel))
		question_dialog.Open()
		question_dialog.Lock()
		self.close_question_dialog = question_dialog

	def __CloseAccept(self):
		if not self.close_question_dialog:
			return

		self.__CloseCancel()
		##self.__LoadFile()

		for key, looting_topic in self.looting_topic_dict.items():
			if key in self.ori_topic_data:
				looting_topic.SetDict(self.ori_topic_data[key])
				looting_topic.Reload()

		if self.parent_window:
			self.parent_window.SelectTab(self.select_tab_index)

	def __CloseCancel(self):
		if self.close_question_dialog:
			self.close_question_dialog.Close()
		self.close_question_dialog = None

	def __SendLootingSettings(self):
		net.SendLootingSettings(self.ori_topic_data)

	def __IsChangeTopicData(self):
		for key, looting_topic in self.looting_topic_dict.items():
			looting_topic.Record()

		data_dict = {}
		for key, looting_topic in self.looting_topic_dict.items():
			data_dict[key] = copy.deepcopy(looting_topic.GetDict())

		return data_dict != self.ori_topic_data

	if app.ENABLE_MOUSE_WHEEL_TOP_WINDOW:
		def OnMouseWheelButtonUp(self):
			self.scrollbar.OnUp()
		def OnMouseWheelButtonDown(self):
			self.scrollbar.OnDown()
