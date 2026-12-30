#
# Filename: uiStatusEffectShower.py
# Author: Owsap
# Description: Status Effect Shower (Target Affect Shower)
#

import app
import math
import wndMgr
import ui
import uiToolTip
import uiTarget
import uiAffectShower

import chr
import player
import nonplayer
import statusEffectManager

import localeInfo

from _weakref import proxy

class Util:
	if app.ENABLE_ELEMENT_ADD:
		ELEMENT_ENCHANT_IMG_PATH = {
			0 : "d:/ymir work/ui/game/12zi/element/elect.sub",
			1 : "d:/ymir work/ui/game/12zi/element/fire.sub",
			2 : "d:/ymir work/ui/game/12zi/element/ice.sub",
			3 : "d:/ymir work/ui/game/12zi/element/wind.sub",
			4 : "d:/ymir work/ui/game/12zi/element/earth.sub",
			5 : "d:/ymir work/ui/game/12zi/element/dark.sub",
		}

		ELEMENT_ENCHANT_TOOLTIP = {
			0: localeInfo.TOOLTIP_STATUS_EFFECT_SHOWER_ELEMENT_ENCHANT_ELECT,
			1: localeInfo.TOOLTIP_STATUS_EFFECT_SHOWER_ELEMENT_ENCHANT_FIRE,
			2: localeInfo.TOOLTIP_STATUS_EFFECT_SHOWER_ELEMENT_ENCHANT_ICE,
			3: localeInfo.TOOLTIP_STATUS_EFFECT_SHOWER_ELEMENT_ENCHANT_WIND,
			4: localeInfo.TOOLTIP_STATUS_EFFECT_SHOWER_ELEMENT_ENCHANT_EARTH,
			5: localeInfo.TOOLTIP_STATUS_EFFECT_SHOWER_ELEMENT_ENCHANT_DARK,
		}

		ELEMENT_BUFF_IMG_PATH = "d:/ymir work/ui/game/sungmahee_gate/element_buff.sub"
		ELEMENT_BUFF_TOOLTIP = {
			25 : localeInfo.ELEMENT_BUFF_NONE_TOOLTIP,
			26 : localeInfo.ELEMENT_BUFF_FIRE_TOOLTIP,
			27 : localeInfo.ELEMENT_BUFF_ICE_TOOLTIP,
			28 : localeInfo.ELEMENT_BUFF_ELECT_TOOLTIP,
			29 : localeInfo.ELEMENT_BUFF_WIND_TOOLTIP,
			30 : localeInfo.ELEMENT_BUFF_EARTH_TOOLTIP,
			31 : localeInfo.ELEMENT_BUFF_DARK_TOOLTIP,
		}

	@classmethod
	def InitializeLoca(cls):
		if app.ENABLE_ELEMENT_ADD:
			cls.ELEMENT_ENCHANT_TOOLTIP[0] = localeInfo.TOOLTIP_STATUS_EFFECT_SHOWER_ELEMENT_ENCHANT_ELECT
			cls.ELEMENT_ENCHANT_TOOLTIP[1] = localeInfo.TOOLTIP_STATUS_EFFECT_SHOWER_ELEMENT_ENCHANT_FIRE
			cls.ELEMENT_ENCHANT_TOOLTIP[2] = localeInfo.TOOLTIP_STATUS_EFFECT_SHOWER_ELEMENT_ENCHANT_ICE
			cls.ELEMENT_ENCHANT_TOOLTIP[3] = localeInfo.TOOLTIP_STATUS_EFFECT_SHOWER_ELEMENT_ENCHANT_WIND
			cls.ELEMENT_ENCHANT_TOOLTIP[4] = localeInfo.TOOLTIP_STATUS_EFFECT_SHOWER_ELEMENT_ENCHANT_EARTH
			cls.ELEMENT_ENCHANT_TOOLTIP[5] = localeInfo.TOOLTIP_STATUS_EFFECT_SHOWER_ELEMENT_ENCHANT_DARK

			cls.ELEMENT_BUFF_TOOLTIP[25] = localeInfo.ELEMENT_BUFF_NONE_TOOLTIP
			cls.ELEMENT_BUFF_TOOLTIP[26] = localeInfo.ELEMENT_BUFF_FIRE_TOOLTIP
			cls.ELEMENT_BUFF_TOOLTIP[27] = localeInfo.ELEMENT_BUFF_ICE_TOOLTIP
			cls.ELEMENT_BUFF_TOOLTIP[28] = localeInfo.ELEMENT_BUFF_ELECT_TOOLTIP
			cls.ELEMENT_BUFF_TOOLTIP[29] = localeInfo.ELEMENT_BUFF_WIND_TOOLTIP
			cls.ELEMENT_BUFF_TOOLTIP[30] = localeInfo.ELEMENT_BUFF_EARTH_TOOLTIP
			cls.ELEMENT_BUFF_TOOLTIP[31] = localeInfo.ELEMENT_BUFF_DARK_TOOLTIP
		else:
			pass

class StatusEffectShower(ui.Window):

	UPDATE_TIME_INTERVAL_MS = 500
	IS_ALMOST_END_TIME_NOTIFICATION_TIME = 3
	STATUS_EFFECT_ICON_SIZE = 22.0
	STATUS_EFFECT_IN_ONE_LINE_MAX = 26

	def __init__(self):
		ui.Window.__init__(self)
		statusEffectManager.SetStatusEffectShowerHandler(self)

		self.__Initialize()
		self.__LoadWindow()

	def __del__(self):
		ui.Window.__del__(self)
		statusEffectManager.SetStatusEffectShowerHandler(None)

	def __Initialize(self):
		self.affect_shower = None

		self.affect_buff_list = []
		self.buff_height = 0
		self.buff_index = 0

		self.affect_debuff_list = []
		self.debuff_height = 0
		self.debuff_index = 0

		if app.ENABLE_ELEMENT_ADD:
			self.element_enchant_img_dict = {}
			self.ordered_element_enchant_list = []
			self.element_buff_image = None

		self.has_poisoned_image = False
		self.has_bleed_image = False

		self.image_alha_value = {}
		self.is_image_alpha_filled = {}
		self.last_update_time = 0

		self.tooltip = None
		if app.ENABLE_ELEMENT_ADD:
			self.tooltip_element_enchant_img = None

	def __LoadWindow(self):
		try:
			self.AddFlag("not_pick")
			self.SetPosition(wndMgr.GetScreenWidth() / 2 - self.GetWidth() / 2, 10)

			self.tooltip = uiToolTip.ToolTip()
			if app.ENABLE_ELEMENT_ADD:
				self.tooltip_element_enchant_img = uiToolTip.ToolTip()
		except:
			import exception
			exception.Abort("uiStatusEffectShower.StatusEffectShower.__LoadWindow")

	if app.ENABLE_ELEMENT_ADD:
		def __ElementEnchantImgOverInEvent(self, event_type, element):
			if "mouse_over_in" == str(event_type):
				element_enchant_text = Util.ELEMENT_ENCHANT_TOOLTIP[element]
				width = app.GetTextWidth(element_enchant_text)

				self.tooltip_element_enchant_img.ClearToolTip()
				self.tooltip_element_enchant_img.SetThinBoardSize(width + 30)
				self.tooltip_element_enchant_img.AppendTextLine(element_enchant_text)
				self.tooltip_element_enchant_img.Show()
			else:
				self.__ElementEnchantImgOverOutEvent()

		def __ElementEnchantImgOverOutEvent(self):
			if self.tooltip_element_enchant_img:
				self.tooltip_element_enchant_img.Hide()

		def SetElementEnchantPC(self, element_enchants_dict):
			self.element_enchant_img_dict = {}
			self.ordered_element_enchant_list = []

			if not element_enchants_dict:
				return

			self.ordered_element_enchant_list = sorted(
				element_enchants_dict.items(),
				key = lambda pair : pair[1],
				reverse = True
			)

			for element, value in self.ordered_element_enchant_list:
				if value <= 0:
					continue

				image = ui.ExpandedImageBox()
				image.SetParent(self)
				image.LoadImage(Util.ELEMENT_ENCHANT_IMG_PATH[element])
				image.SetEvent(ui.__mem_func__(self.__ElementEnchantImgOverInEvent), "mouse_over_in", element)
				image.SetEvent(ui.__mem_func__(self.__ElementEnchantImgOverOutEvent), "mouse_over_out")
				image.SetScale(0.55, 0.56)
				image.Show()

				self.element_enchant_img_dict[element] = image

		def SetElementEnchantNPC(self, target_vid):
			element_enchants_dict = nonplayer.GetElementEnchantsByVID(target_vid) or {}

			self.element_enchant_img_dict = {}
			self.ordered_element_enchant_list = []

			if not element_enchants_dict:
				return

			self.ordered_element_enchant_list = sorted(
				element_enchants_dict.items(),
				key = lambda pair : pair[1],
				reverse = True
			)

			for element, value in self.ordered_element_enchant_list:
				if value <= 0:
					continue

				image = ui.ExpandedImageBox()
				image.SetParent(self)
				image.LoadImage(Util.ELEMENT_ENCHANT_IMG_PATH[element])
				image.SetEvent(ui.__mem_func__(self.__ElementEnchantImgOverInEvent), "mouse_over_in", element)
				image.SetEvent(ui.__mem_func__(self.__ElementEnchantImgOverOutEvent), "mouse_over_out")
				image.SetScale(0.55, 0.56)
				image.Show()

				self.element_enchant_img_dict[element] = image

	def ConvertIconImgToStandardSize(self, icon_image):
		pass

	def ShowStatusEffectImage(self, img, is_buff):
		img.Show()

		if is_buff:
			self.affect_buff_list.append(img)
		else:
			self.affect_debuff_list.append(img)

	def BindAffectShower(self, affect_shower):
		self.affect_shower = affect_shower

	def ClearStatusEffects(self):
		self.affect_buff_list = []
		self.affect_debuff_list = []

		self.has_poisoned_image = False
		self.has_bleed_image = False

		self.image_alha_value = {}
		self.is_image_alpha_filled = {}

	def ClearStatusEffectAffects(self):
		self.affect_buff_list = []
		self.affect_debuff_list = []

		if app.ENABLE_ELEMENT_ADD:
			self.element_enchant_img_dict = {}
			self.ordered_element_enchant_list = []

		self.has_poisoned_image = False
		self.has_bleed_image = False

		self.image_alha_value = {}
		self.is_image_alpha_filled = {}

	def AddAffect(self, status_effect_type, is_buff, affect_type, point_type, point_value, duration, flag):
		if not self.affect_shower:
			return

		if status_effect_type == statusEffectManager.STATUS_EFFECT_TYPE_AFFECT_TYPE:
			affect = affect_type
		elif status_effect_type == statusEffectManager.STATUS_EFFECT_TYPE_AFFECT_FLAG:
			affect = flag
		else:
			return

		description, filename = self.affect_shower.GetAffectData(affect)
		try:
			description = description(float(point_value))
		except:
			description = description

		affect_list = self.affect_buff_list if is_buff else self.affect_debuff_list
		for image in affect_list:
			if image.GetAffect() == affect:
				image.SetDescription(description)
				image.SetDuration(duration)
				return

		try:
			image = uiAffectShower.AffectImage()
			image.SetParent(self)
			image.LoadImage(filename)
			image.SetScale(0.69, 0.69)
			image.SetAffect(affect)
			image.SetDuration(duration)
			image.SetClock(True)
			image.SetDescription(description)
			image.UpdateDescription()
			image.SetSkillAffectFlag(False)

			self.ShowStatusEffectImage(image, is_buff)

		except Exception, e:
			print("StatusEffectShower::AddAffect error : %s" % e)

	def RemoveAffect(self, key, is_buff):
		affect_list = self.affect_buff_list if is_buff else self.affect_debuff_list
		for image in affect_list:
			affect_type = image.GetAffect()

			if affect_type == key:
				if chr.GetInstanceType(player.GetTargetVID()) != chr.INSTANCE_TYPE_PLAYER:
					if affect_type == chr.AFF_POISON:
						image.LoadImage("d:/ymir work/ui/skill/common/affect/has_poisoned.sub")
						image.SetScale(0.69, 0.69)
						image.SetClock(False)
						image.SetDescription(localeInfo.SKILL_TOXICDIE)
						image.UpdateDescription()

						self.has_poisoned_image = True
						continue

					elif affect_type == chr.AFF_BLEEDING:
						image.LoadImage("d:/ymir work/ui/skill/common/affect/has_bleed.sub")
						image.SetScale(0.69, 0.69)
						image.SetClock(False)
						image.SetDescription(localeInfo.SKILL_BLEEDING)
						image.UpdateDescription()

						self.has_bleed_image = True
						continue

				affect_list.remove(image)
				del image

	def RefreshAffectBuff(self):
		if app.ENABLE_ELEMENT_ADD:
			element_enchant_count = len(self.element_enchant_img_dict)
		else:
			element_enchant_count = 0

		buff_count = len(self.affect_buff_list)

		self.buff_index = buff_count

		for i, image in enumerate(self.affect_buff_list):
			j = element_enchant_count + i

			x = (j % self.STATUS_EFFECT_IN_ONE_LINE_MAX) * (self.STATUS_EFFECT_ICON_SIZE + 1)
			y = (j // self.STATUS_EFFECT_IN_ONE_LINE_MAX) * self.STATUS_EFFECT_ICON_SIZE + 1

			image.SetPosition(x, y)

		total_buff_count = element_enchant_count + buff_count
		rows = int(math.ceil(total_buff_count / float(self.STATUS_EFFECT_IN_ONE_LINE_MAX))) if total_buff_count else 0
		self.buff_height = rows * self.STATUS_EFFECT_ICON_SIZE if rows else 0

	def RefreshAffectDebuff(self):
		if app.ENABLE_ELEMENT_ADD:
			element_enchant_count = len(self.element_enchant_img_dict)
		else:
			element_enchant_count = 0

		buff_count = self.buff_index
		debuff_count = len(self.affect_debuff_list)

		self.debuff_index = debuff_count

		total_buff_count = element_enchant_count + buff_count
		buff_row = int(math.ceil(total_buff_count / float(self.STATUS_EFFECT_IN_ONE_LINE_MAX))) if total_buff_count else 0

		for i, image in enumerate(self.affect_debuff_list):
			x = (i % self.STATUS_EFFECT_IN_ONE_LINE_MAX) * (self.STATUS_EFFECT_ICON_SIZE + 1)
			y = (buff_row + (i // self.STATUS_EFFECT_IN_ONE_LINE_MAX)) * self.STATUS_EFFECT_ICON_SIZE + 1
			image.SetPosition(x, y)

		row = int(math.ceil(debuff_count / float(self.STATUS_EFFECT_IN_ONE_LINE_MAX))) if debuff_count else 0
		self.debuff_height = row * self.STATUS_EFFECT_ICON_SIZE if row else 0

	def RefreshHasPoisonedAndHasBleed(self):
		if chr.GetInstanceType(player.GetTargetVID()) == chr.INSTANCE_TYPE_PLAYER:
			return

		if nonplayer.HasPoisoned(player.GetTargetVID()) and not self.has_poisoned_image:
			for image in self.affect_debuff_list:
				if image.GetAffect() == chr.AFF_POISON and image.GetAffectRemainTimeSeconds() > 0:
					return

			image = uiAffectShower.AffectImage()
			image.SetParent(self)
			image.LoadImage("d:/ymir work/ui/skill/common/affect/has_poisoned.sub")
			image.SetScale(0.69, 0.69)
			image.SetAffect(chr.AFF_POISON)
			image.SetClock(False)
			image.SetDescription(localeInfo.SKILL_TOXICDIE)
			image.UpdateDescription()

			self.ShowStatusEffectImage(image, False)
			self.has_poisoned_image = True

		if nonplayer.HasBleed(player.GetTargetVID()) and not self.has_bleed_image:
			for image in self.affect_debuff_list:
				if image.GetAffect() == chr.AFF_BLEEDING and image.GetAffectRemainTimeSeconds() > 0:
					return

			image = uiAffectShower.AffectImage()
			image.SetParent(self)
			image.LoadImage("d:/ymir work/ui/skill/common/affect/has_bleed.sub")
			image.SetScale(0.69, 0.69)
			image.SetAffect(chr.AFF_BLEEDING)
			image.SetClock(False)
			image.SetDescription(localeInfo.SKILL_BLEEDING)
			image.UpdateDescription()

			self.ShowStatusEffectImage(image, False)
			self.has_bleed_image = True

	if app.ENABLE_ELEMENT_ADD:
		def RefreshElementEnchant(self):
			for idx, (key, _) in enumerate(self.ordered_element_enchant_list):
				x = (idx % self.STATUS_EFFECT_IN_ONE_LINE_MAX) * (self.STATUS_EFFECT_ICON_SIZE + 1)
				y = (idx // self.STATUS_EFFECT_IN_ONE_LINE_MAX) * self.STATUS_EFFECT_ICON_SIZE + 1
				image = self.element_enchant_img_dict.get(key)
				if image:
					image.SetPosition(x, y)

		def RefreshElementBuff(self):
			## [UNIMPLEMENTED] : Offers bonus in the Sung Mahi Invasion map.
			## Provides +20% <element power> for 2 minutes if you stand on it for a few seconds and are within its animation range.
			pass

	def RefreshStatusEffects(self):
		self.RefreshStatusEffectsBuff()
		self.RefreshStatusEffectsDebuff()

		if app.ENABLE_ELEMENT_ADD:
			total_buffs = len(self.element_enchant_img_dict) + len(self.affect_buff_list)
		else:
			total_buffs = len(self.affect_buff_list)

		total_debuffs = len(self.affect_debuff_list)

		cols_buffs = min(total_buffs, self.STATUS_EFFECT_IN_ONE_LINE_MAX)
		cols_debuffs = min(total_debuffs, self.STATUS_EFFECT_IN_ONE_LINE_MAX)

		max_cols = max(cols_buffs, cols_debuffs)

		new_width = max_cols * (self.STATUS_EFFECT_ICON_SIZE + 1)
		new_height = self.buff_height + self.debuff_height 

		self.SetSize(new_width, new_height)

	def RefreshStatusEffectsBuff(self):
		self.RefreshAffectBuff()
		if app.ENABLE_ELEMENT_ADD:
			self.RefreshElementEnchant()
			self.RefreshElementBuff()

	def RefreshStatusEffectsDebuff(self):
		self.RefreshAffectDebuff()

	def Open(self):
		self.Show()

	def Close(self):
		self.ClearStatusEffectAffects()

		if self.tooltip:
			self.tooltip.Hide()

		if app.ENABLE_ELEMENT_ADD:
			if self.tooltip_element_enchant_img:
				self.tooltip_element_enchant_img.Hide()

		self.Hide()

	def OnUpdate(self):
		try:
			if app.GetGlobalTime() - self.last_update_time < self.UPDATE_TIME_INTERVAL_MS:
				return

			self.last_update_time = app.GetGlobalTime()

			for is_buff, affect_list in [(True, self.affect_buff_list), (False, self.affect_debuff_list)]:
				for image in affect_list:

					affect_type = image.GetAffect()
					affect_remain_time = image.GetAffectRemainTimeSeconds()

					if not image.IsSkillAffect():
						image.UpdateDescription()

					if affect_remain_time <= self.IS_ALMOST_END_TIME_NOTIFICATION_TIME:
						if chr.GetInstanceType(player.GetTargetVID()) != chr.INSTANCE_TYPE_PLAYER:
							if affect_type == chr.AFF_POISON and self.has_poisoned_image:
								continue
							elif affect_type == chr.AFF_BLEEDING and self.has_bleed_image:
								continue

						if affect_type not in self.is_image_alpha_filled:
							self.is_image_alpha_filled[affect_type] = False
							self.image_alha_value[affect_type] = 1.0

						self.is_image_alpha_filled[affect_type] = not self.is_image_alpha_filled[affect_type]
						self.image_alha_value[affect_type] = 1.0 if self.is_image_alpha_filled[affect_type] else 0.3
						image.SetAlpha(self.image_alha_value[affect_type])

					else:
						image.SetAlpha(1.0)
						self.is_image_alpha_filled.pop(affect_type, None)
						self.image_alha_value.pop(affect_type, None)

		except Exception, e:
			print("StatusEffectShower::OnUpdate error : %s" % e)
