#
# Filename: uiGameOption_System.py
# Author: Owsap
# Description: System Options
#

import app
import snd
if app.ENABLE_GRAPHIC_ON_OFF:
	import grp
import wndMgr
import ui
import uiCommon
import uiToolTip
import uiSelectMusic
if app.ENABLE_ENVIRONMENT_EFFECT_OPTION:
	import uiPhaseCurtain
import uiScriptLocale
import systemSetting
import localeInfo
import musicInfo
import constInfo
import background
import net

class GameOptionWindowSystem(ui.ScriptWindow):

	MUSIC_FILENAME_MAX_LEN = 25
	SCROLL_STEP = 4

	#CHECK_BOX_IMAGE_PATH = "d:/ymir work/ui/game/looting/check_box.sub"
	#UNCHECK_BOX_IMAGE_PATH = "d:/ymir work/ui/game/looting/uncheck_box.sub"

	if app.ENABLE_LOCALE_CLIENT:
		LANGUAGE_SELECT_UI_SHOW_MAX = 5

	def __init__(self, parent):
		ui.ScriptWindow.__init__(self)

		self.SetParent(parent)

		self.__Initialize()

		from _weakref import proxy
		self.parent = proxy(parent)

		if app.ENABLE_LOCALE_CLIENT:
			self.__LoadLocaSettingFile()
			self.__LoadLocaleListFile()

		self.__LoadDialog()

		if app.ENABLE_LOCALE_CLIENT:
			self.__CreateLanguageSelectWindow()

		if app.ENABLE_ENVIRONMENT_EFFECT_OPTION:
			self.curtain = uiPhaseCurtain.PhaseCurtain()
			self.curtain.speed = 0.03
			self.curtain.Hide()

		self.tooltip = uiToolTip.ToolTip()
		self.tooltip.HideToolTip()

		self.ReSettingAllSystemOptionData()

	def __del__(self):
		ui.ScriptWindow.__del__(self)
		self.__Initialize()

	def __Initialize(self):
		self.parent = None
		self.list_window = None
		self.list_window_masking = None
		self.scrollbar = None
		self.tooltip = None
		self.show_tooltip = False

		if app.ENABLE_ENVIRONMENT_EFFECT_OPTION:
			self.curtain = None

		self.music_volume_controller = None
		self.sound_volume_controller = None

		self.bgm_button = None
		self.bgm_file_name = None
		self.bgm_list_window = None
		self.bgm_file_back_image = None

		self.camera_mode_button_list = []
		if app.ENABLE_VIEW_DISTANCE:
			self.view_distance_button_list = []

		if app.ENABLE_FOV_OPTION:
			self.fov_controller = None

		if app.ENABLE_FOG_FIX:
			self.fog_mode_button_list = []

		if app.ENABLE_ENVIRONMENT_EFFECT_OPTION:
			self.night_mode_button_list = []
			self.snow_mode_button_list = []
			self.snow_texture_mode_button_list = []

		if app.ENABLE_SHADOW_RENDER_QUALITY_OPTION:
			self.shadow_target_button_list = []
			self.shadow_quality_button_list = []

		if app.ENABLE_GRAPHIC_ON_OFF:
			self.effect_on_off_button_list = []
			self.private_shop_on_off_button_list = []
			self.dropItem_on_off_button_list = []
			#self.dropItem_yang_checkbox_img = None
			#self.dropItem_level_index = 0

		if app.ENABLE_LOCALE_CLIENT:
			self.locale_list = []

			self.cur_code_page = app.GetDefaultCodePage()
			self.cur_locale = app.GetLocaleName()
			self.cur_key = ""

			self.language_select_window = None
			self.language_select_window_width = 0
			self.language_select_window_height = 0
			self.language_select_window_open = False

			self.language_mouse_over_img = None

			self.language_button_list = []

			self.language_change_window = None
			self.cur_language_text_window = None
			self.cur_language_text = None
			self.language_select_button = None
			self.language_change_button = None
			self.language_select_pivot_window = None

			self.language_select_scroll = None
			self.language_select_scroll_diff = 0
			self.language_select_scroll_pos = 0

		self.init_question_dialog = None

	def __LoadDialog(self):
		try:
			loader = ui.PythonScriptLoader()
			loader.LoadScriptFile(self, "UIScript/GameOptionWindow_System.py")
		except:
			import exception
			exception.Abort("GameOptionWindowSystem.__LoadDialog.BindObject")

		self.list_window = self.GetChild("list_window")
		self.list_window_masking = self.GetChild("list_window_masking")
		self.list_window.SetClippingMaskWindow(self.list_window_masking)
		if localeInfo.IsARABIC():
			self.list_window.SetWindowHorizontalAlignCenter()
			self.list_window.SetPosition(0, 0)

		self.scrollbar = self.GetChild("scroll_bar")
		self.scrollbar.SetScrollEvent(ui.__mem_func__(self.__ScrollEvent))
		self.scrollbar.SetScrollStep(1.0 / float(self.SCROLL_STEP))

		self.music_volume_controller = self.GetChild("music_volume_controller")
		self.music_volume_controller.SetEvent(ui.__mem_func__(self.OnChangeMusicVolume))
		self.sound_volume_controller = self.GetChild("sound_volume_controller")
		self.sound_volume_controller.SetEvent(ui.__mem_func__(self.OnChangeSoundVolume))

		self.bgm_button = self.GetChild("bgm_button")
		self.bgm_button.SetEvent(ui.__mem_func__(self.__OnClickChangeMusicButton))
		self.bgm_file_name = self.GetChild("bgm_file")

		self.bgm_file_back_image = self.GetChild("bgm_file_back_image")
		self.bgm_file_back_image.SetEvent(ui.__mem_func__(self.__OnBgmFileNameMouseOver), "mouse_over_in")
		self.bgm_file_back_image.SetEvent(ui.__mem_func__(self.__OnBgmFileNameMouseOver), "mouse_over_out")

		self.camera_mode_button_list.append(self.GetChild("camera_short"))
		self.camera_mode_button_list.append(self.GetChild("camera_long"))
		self.camera_mode_button_list[0].SetEvent(ui.__mem_func__(self.__OnClickCameraMode), 0)
		self.camera_mode_button_list[1].SetEvent(ui.__mem_func__(self.__OnClickCameraMode), 1)

		if app.ENABLE_VIEW_DISTANCE:
			for i in range(background.VIEW_DISTANCE_MAX):
				self.view_distance_button_list.append(self.GetChild("view_distance_level%d" % (i + 1)))
				self.view_distance_button_list[i].SetEvent(ui.__mem_func__(self.__OnClickViewDistanceLevelButton), i)

		if app.ENABLE_FOV_OPTION:
			self.fov_controller = self.GetChild("fov_controller")
			self.fov_controller.SetEvent(ui.__mem_func__(self.OnChangeFOV))
			self.fov_controller.SetButtonMouseLeftButtonDoubleClickEvent(ui.__mem_func__(self.OnDoubleClickChangeFOV))
			self.fov_controller.SetButtonOverEvent(ui.__mem_func__(self.ShowGameOptionToolTip), localeInfo.FOV_RESET_OPTION_TOOLTIP)
			self.fov_controller.SetButtonOverOutEvent(ui.__mem_func__(self.CloseGameOptionToolTip))

		if app.ENABLE_FOG_FIX:
			self.fog_mode_button_list.append(self.GetChild("fog_mode_off"))
			self.fog_mode_button_list.append(self.GetChild("fog_mode_on"))
			self.fog_mode_button_list[0].SetEvent(ui.__mem_func__(self.__OnClickFogModeButton), 0)
			self.fog_mode_button_list[1].SetEvent(ui.__mem_func__(self.__OnClickFogModeButton), 1)

		if app.ENABLE_ENVIRONMENT_EFFECT_OPTION:
			self.night_mode_button_list.append(self.GetChild("night_mode_off"))
			self.night_mode_button_list.append(self.GetChild("night_mode_on"))
			self.night_mode_button_list[0].SetEvent(ui.__mem_func__(self.__OnClickNightModeButton), 0)
			self.night_mode_button_list[1].SetEvent(ui.__mem_func__(self.__OnClickNightModeButton), 1)

			self.snow_mode_button_list.append(self.GetChild("snow_mode_off"))
			self.snow_mode_button_list.append(self.GetChild("snow_mode_on"))
			self.snow_mode_button_list[0].SetEvent(ui.__mem_func__(self.__OnClickSnowModeButton), 0)
			self.snow_mode_button_list[1].SetEvent(ui.__mem_func__(self.__OnClickSnowModeButton), 1)

			self.snow_texture_mode_button_list.append(self.GetChild("snow_texture_mode_off"))
			self.snow_texture_mode_button_list.append(self.GetChild("snow_texture_mode_on"))
			self.snow_texture_mode_button_list[0].SetEvent(ui.__mem_func__(self.__OnClickSnowTextureModeButton), 0)
			self.snow_texture_mode_button_list[1].SetEvent(ui.__mem_func__(self.__OnClickSnowTextureModeButton), 1)

		if app.ENABLE_SHADOW_RENDER_QUALITY_OPTION:
			self.shadow_target_button_list.append(self.GetChild("shadow_target_none"))
			self.shadow_target_button_list.append(self.GetChild("shadow_target_ground"))
			self.shadow_target_button_list.append(self.GetChild("shadow_target_ground_and_solo"))
			self.shadow_target_button_list.append(self.GetChild("shadow_target_all"))

			self.shadow_target_button_list[background.SHADOW_TARGET_NONE].SAFE_SetEvent(self.__OnClickChangeShadowTarget, background.SHADOW_TARGET_NONE)
			self.shadow_target_button_list[background.SHADOW_TARGET_NONE].SetShowToolTipEvent(ui.__mem_func__(self.ShowGameOptionToolTip), uiScriptLocale.OPTION_SHADOW_TARGET_NONE_TOOLTIP)
			self.shadow_target_button_list[background.SHADOW_TARGET_NONE].SetHideToolTipEvent(ui.__mem_func__(self.CloseGameOptionToolTip))

			self.shadow_target_button_list[background.SHADOW_TARGET_GROUND].SAFE_SetEvent(self.__OnClickChangeShadowTarget, background.SHADOW_TARGET_GROUND)
			self.shadow_target_button_list[background.SHADOW_TARGET_GROUND].SetShowToolTipEvent(ui.__mem_func__(self.ShowGameOptionToolTip), uiScriptLocale.OPTION_SHADOW_TARGET_GROUND_TOOLTIP)
			self.shadow_target_button_list[background.SHADOW_TARGET_GROUND].SetHideToolTipEvent(ui.__mem_func__(self.CloseGameOptionToolTip))

			self.shadow_target_button_list[background.SHADOW_TARGET_GROUND_AND_SOLO].SAFE_SetEvent(self.__OnClickChangeShadowTarget, background.SHADOW_TARGET_GROUND_AND_SOLO)
			self.shadow_target_button_list[background.SHADOW_TARGET_GROUND_AND_SOLO].SetShowToolTipEvent(ui.__mem_func__(self.ShowGameOptionToolTip), uiScriptLocale.OPTION_SHADOW_TARGET_GROUND_AND_SOLO_TOOLTIP)
			self.shadow_target_button_list[background.SHADOW_TARGET_GROUND_AND_SOLO].SetHideToolTipEvent(ui.__mem_func__(self.CloseGameOptionToolTip))

			self.shadow_target_button_list[background.SHADOW_TARGET_ALL].SAFE_SetEvent(self.__OnClickChangeShadowTarget, background.SHADOW_TARGET_ALL)
			self.shadow_target_button_list[background.SHADOW_TARGET_ALL].SetShowToolTipEvent(ui.__mem_func__(self.ShowGameOptionToolTip), uiScriptLocale.OPTION_SHADOW_TARGET_ALL_TOOLTIP)
			self.shadow_target_button_list[background.SHADOW_TARGET_ALL].SetHideToolTipEvent(ui.__mem_func__(self.CloseGameOptionToolTip))

			self.shadow_quality_button_list.append(self.GetChild("shadow_quality_bad"))
			self.shadow_quality_button_list.append(self.GetChild("shadow_quality_average"))
			self.shadow_quality_button_list.append(self.GetChild("shadow_quality_good"))

			self.shadow_quality_button_list[background.SHADOW_QUALITY_BAD].SAFE_SetEvent(self.__OnClickChangeShadowQuality, background.SHADOW_QUALITY_BAD)
			self.shadow_quality_button_list[background.SHADOW_QUALITY_BAD].SetShowToolTipEvent(ui.__mem_func__(self.ShowGameOptionToolTip), uiScriptLocale.OPTION_SHADOW_QUALITY_BAD_TOOLTIP)
			self.shadow_quality_button_list[background.SHADOW_QUALITY_BAD].SetHideToolTipEvent(ui.__mem_func__(self.CloseGameOptionToolTip))

			self.shadow_quality_button_list[background.SHADOW_QUALITY_AVERAGE].SAFE_SetEvent(self.__OnClickChangeShadowQuality, background.SHADOW_QUALITY_AVERAGE)
			self.shadow_quality_button_list[background.SHADOW_QUALITY_AVERAGE].SetShowToolTipEvent(ui.__mem_func__(self.ShowGameOptionToolTip), uiScriptLocale.OPTION_SHADOW_QUALITY_AVERAGE_TOOLTIP)
			self.shadow_quality_button_list[background.SHADOW_QUALITY_AVERAGE].SetHideToolTipEvent(ui.__mem_func__(self.CloseGameOptionToolTip))

			self.shadow_quality_button_list[background.SHADOW_QUALITY_GOOD].SAFE_SetEvent(self.__OnClickChangeShadowQuality, background.SHADOW_QUALITY_GOOD)
			self.shadow_quality_button_list[background.SHADOW_QUALITY_GOOD].SetShowToolTipEvent(ui.__mem_func__(self.ShowGameOptionToolTip), uiScriptLocale.OPTION_SHADOW_QUALITY_GOOD_TOOLTIP)
			self.shadow_quality_button_list[background.SHADOW_QUALITY_GOOD].SetHideToolTipEvent(ui.__mem_func__(self.CloseGameOptionToolTip))

		if app.ENABLE_GRAPHIC_ON_OFF:
			self.effect_on_off_button_list.append(self.GetChild("effect_level1"))
			self.effect_on_off_button_list.append(self.GetChild("effect_level2"))
			self.effect_on_off_button_list.append(self.GetChild("effect_level3"))
			self.effect_on_off_button_list.append(self.GetChild("effect_level4"))
			self.effect_on_off_button_list.append(self.GetChild("effect_level5"))

			self.effect_on_off_button_list[0].SAFE_SetEvent(self.__OnClickEffectLevelButton, 0)
			self.effect_on_off_button_list[0].SetShowToolTipEvent(ui.__mem_func__(self.ShowGameOptionToolTip), uiScriptLocale.GRAPHICONOFF_EFFECT_LEVEL1_TOOLTIP)
			self.effect_on_off_button_list[0].SetHideToolTipEvent(ui.__mem_func__(self.CloseGameOptionToolTip))

			self.effect_on_off_button_list[1].SAFE_SetEvent(self.__OnClickEffectLevelButton, 1)
			self.effect_on_off_button_list[1].SetShowToolTipEvent(ui.__mem_func__(self.ShowGameOptionToolTip), uiScriptLocale.GRAPHICONOFF_EFFECT_LEVEL2_TOOLTIP)
			self.effect_on_off_button_list[1].SetHideToolTipEvent(ui.__mem_func__(self.CloseGameOptionToolTip))

			self.effect_on_off_button_list[2].SAFE_SetEvent(self.__OnClickEffectLevelButton, 2)
			self.effect_on_off_button_list[2].SetShowToolTipEvent(ui.__mem_func__(self.ShowGameOptionToolTip), uiScriptLocale.GRAPHICONOFF_EFFECT_LEVEL3_TOOLTIP)
			self.effect_on_off_button_list[2].SetHideToolTipEvent(ui.__mem_func__(self.CloseGameOptionToolTip))

			self.effect_on_off_button_list[3].SAFE_SetEvent(self.__OnClickEffectLevelButton, 3)
			self.effect_on_off_button_list[3].SetShowToolTipEvent(ui.__mem_func__(self.ShowGameOptionToolTip), uiScriptLocale.GRAPHICONOFF_EFFECT_LEVEL4_TOOLTIP)
			self.effect_on_off_button_list[3].SetHideToolTipEvent(ui.__mem_func__(self.CloseGameOptionToolTip))

			self.effect_on_off_button_list[4].SAFE_SetEvent(self.__OnClickEffectLevelButton, 4)
			self.effect_on_off_button_list[4].SetShowToolTipEvent(ui.__mem_func__(self.ShowGameOptionToolTip), uiScriptLocale.GRAPHICONOFF_EFFECT_LEVEL5_TOOLTIP)
			self.effect_on_off_button_list[4].SetHideToolTipEvent(ui.__mem_func__(self.CloseGameOptionToolTip))

			self.private_shop_on_off_button_list.append(self.GetChild("privateShop_level1"))
			self.private_shop_on_off_button_list.append(self.GetChild("privateShop_level2"))
			self.private_shop_on_off_button_list.append(self.GetChild("privateShop_level3"))
			self.private_shop_on_off_button_list.append(self.GetChild("privateShop_level4"))
			self.private_shop_on_off_button_list.append(self.GetChild("privateShop_level5"))

			self.private_shop_on_off_button_list[0].SAFE_SetEvent(self.__OnClickPrivateShopLevelButton, 0)
			self.private_shop_on_off_button_list[0].SetShowToolTipEvent(ui.__mem_func__(self.ShowGameOptionToolTip), uiScriptLocale.GRAPHICONOFF_PRIVATE_SHOP_LEVEL1_TOOLTIP)
			self.private_shop_on_off_button_list[0].SetHideToolTipEvent(ui.__mem_func__(self.CloseGameOptionToolTip))

			self.private_shop_on_off_button_list[1].SAFE_SetEvent(self.__OnClickPrivateShopLevelButton, 1)
			self.private_shop_on_off_button_list[1].SetShowToolTipEvent(ui.__mem_func__(self.ShowGameOptionToolTip), uiScriptLocale.GRAPHICONOFF_PRIVATE_SHOP_LEVEL2_TOOLTIP)
			self.private_shop_on_off_button_list[1].SetHideToolTipEvent(ui.__mem_func__(self.CloseGameOptionToolTip))

			self.private_shop_on_off_button_list[2].SAFE_SetEvent(self.__OnClickPrivateShopLevelButton, 2)
			self.private_shop_on_off_button_list[2].SetShowToolTipEvent(ui.__mem_func__(self.ShowGameOptionToolTip), uiScriptLocale.GRAPHICONOFF_PRIVATE_SHOP_LEVEL3_TOOLTIP)
			self.private_shop_on_off_button_list[2].SetHideToolTipEvent(ui.__mem_func__(self.CloseGameOptionToolTip))

			self.private_shop_on_off_button_list[3].SAFE_SetEvent(self.__OnClickPrivateShopLevelButton, 3)
			self.private_shop_on_off_button_list[3].SetShowToolTipEvent(ui.__mem_func__(self.ShowGameOptionToolTip), uiScriptLocale.GRAPHICONOFF_PRIVATE_SHOP_LEVEL4_TOOLTIP)
			self.private_shop_on_off_button_list[3].SetHideToolTipEvent(ui.__mem_func__(self.CloseGameOptionToolTip))

			self.private_shop_on_off_button_list[4].SAFE_SetEvent(self.__OnClickPrivateShopLevelButton, 4)
			self.private_shop_on_off_button_list[4].SetShowToolTipEvent(ui.__mem_func__(self.ShowGameOptionToolTip), uiScriptLocale.GRAPHICONOFF_PRIVATE_SHOP_LEVEL5_TOOLTIP)
			self.private_shop_on_off_button_list[4].SetHideToolTipEvent(ui.__mem_func__(self.CloseGameOptionToolTip))

			self.dropItem_on_off_button_list.append(self.GetChild("dropItem_level1"))
			self.dropItem_on_off_button_list.append(self.GetChild("dropItem_level2"))
			self.dropItem_on_off_button_list.append(self.GetChild("dropItem_level3"))
			self.dropItem_on_off_button_list.append(self.GetChild("dropItem_level4"))
			self.dropItem_on_off_button_list.append(self.GetChild("dropItem_level5"))

			self.GetChild("dropItem_yang_text").Hide()
			self.GetChild("dropItem_yang_checkbox_uncheck_img").Hide()

			self.dropItem_on_off_button_list[0].SAFE_SetEvent(self.__OnClickDropItemLevelButton, 0)
			self.dropItem_on_off_button_list[0].SetShowToolTipEvent(ui.__mem_func__(self.ShowGameOptionToolTip), uiScriptLocale.GRAPHICONOFF_DROP_ITEM_LEVEL1_TOOLTIP)
			self.dropItem_on_off_button_list[0].SetHideToolTipEvent(ui.__mem_func__(self.CloseGameOptionToolTip))

			self.dropItem_on_off_button_list[1].SAFE_SetEvent(self.__OnClickDropItemLevelButton, 1)
			self.dropItem_on_off_button_list[1].SetShowToolTipEvent(ui.__mem_func__(self.ShowGameOptionToolTip), uiScriptLocale.GRAPHICONOFF_DROP_ITEM_LEVEL2_TOOLTIP)
			self.dropItem_on_off_button_list[1].SetHideToolTipEvent(ui.__mem_func__(self.CloseGameOptionToolTip))

			self.dropItem_on_off_button_list[2].SAFE_SetEvent(self.__OnClickDropItemLevelButton, 2)
			self.dropItem_on_off_button_list[2].SetShowToolTipEvent(ui.__mem_func__(self.ShowGameOptionToolTip), uiScriptLocale.GRAPHICONOFF_DROP_ITEM_LEVEL3_TOOLTIP)
			self.dropItem_on_off_button_list[2].SetHideToolTipEvent(ui.__mem_func__(self.CloseGameOptionToolTip))

			self.dropItem_on_off_button_list[3].SAFE_SetEvent(self.__OnClickDropItemLevelButton, 3)
			self.dropItem_on_off_button_list[3].SetShowToolTipEvent(ui.__mem_func__(self.ShowGameOptionToolTip), uiScriptLocale.GRAPHICONOFF_DROP_ITEM_LEVEL4_TOOLTIP)
			self.dropItem_on_off_button_list[3].SetHideToolTipEvent(ui.__mem_func__(self.CloseGameOptionToolTip))

			self.dropItem_on_off_button_list[4].SAFE_SetEvent(self.__OnClickDropItemLevelButton, 4)
			self.dropItem_on_off_button_list[4].SetShowToolTipEvent(ui.__mem_func__(self.ShowGameOptionToolTip), uiScriptLocale.GRAPHICONOFF_DROP_ITEM_LEVEL5_TOOLTIP)
			self.dropItem_on_off_button_list[4].SetHideToolTipEvent(ui.__mem_func__(self.CloseGameOptionToolTip))

		if app.ENABLE_LOCALE_CLIENT:
			self.language_change_window = self.GetChild("language_change_window")
			if localeInfo.IsARABIC():
				x, y = self.language_change_window.GetLocalPosition()

				self.language_change_window.SetWindowHorizontalAlignCenter()
				self.language_change_window.SetPosition(x - 60, y)

			self.cur_language_text_window = self.GetChild("cur_language_text_window")
			self.cur_language_text_window.SetOnMouseLeftButtonUpEvent(ui.__mem_func__(self.__OnClickLanguageSelectButton))
			self.cur_language_text = self.GetChild("cur_language_text")
			self.language_select_button = self.GetChild("language_select_button")
			self.language_select_button.SetEvent(ui.__mem_func__(self.__OnClickLanguageSelectButton))
			self.language_change_button = self.GetChild("language_change_button")
			self.language_change_button.SetEvent(ui.__mem_func__(self.__OnClickLanguageChangeButton))
			self.language_select_pivot_window = self.GetChild("language_select_pivot_window")

	def __ClickRadioButton(self, button_list, button_index):
		try:
			radio_button = button_list[button_index]
		except IndexError:
			return

		for button in button_list:
			button.SetUp()

		radio_button.Down()

	def __ScrollEvent(self):
		diff = self.list_window.GetHeight() - self.list_window_masking.GetHeight()
		if diff <= 0:
			return

		pos = self.scrollbar.GetPos()
		y = -int(pos * diff)
		self.list_window.SetPosition(self.list_window.GetLocalPosition()[0], y)

		if app.ENABLE_LOCALE_CLIENT:
			self.__AdjustLanguageSelectWindowPosition()
			if pos < 1.0:
				self.__LanguageSelectShowHide(False)

	def OnChangeMusicVolume(self, is_save = True):
		systemSetting.SetMusicVolume(self.music_volume_controller.GetSliderPos())
		if is_save:
			systemSetting.SaveConfig()

		self.RefreshMusicVolume(False)

	def RefreshMusicVolume(self, is_set_sliderbar):
		if is_set_sliderbar:
			self.music_volume_controller.SetSliderPos(float(systemSetting.GetMusicVolume()))

		snd.SetMusicVolume(self.music_volume_controller.GetSliderPos() * net.GetFieldMusicVolume())

		if musicInfo.fieldMusic == musicInfo.METIN2THEMA:
			self.bgm_file_name.SetText(uiSelectMusic.DEFAULT_THEMA)
		else:
			self.bgm_file_name.SetText(musicInfo.fieldMusic[:self.MUSIC_FILENAME_MAX_LEN])

	def OnChangeSoundVolume(self, is_save = True):
		systemSetting.SetSoundVolume(self.sound_volume_controller.GetSliderPos())
		if is_save:
			systemSetting.SaveConfig()

		self.RefreshSoundVolume(False)

	def RefreshSoundVolume(self, is_set_sliderbar):
		if is_set_sliderbar:
			self.sound_volume_controller.SetSliderPos(float(systemSetting.GetSoundVolume()))

		snd.SetSoundVolume(self.sound_volume_controller.GetSliderPos())

	def __OnClickChangeMusicButton(self):
		if not self.bgm_list_window:
			self.bgm_list_window = uiSelectMusic.FileListDialog()
			self.bgm_list_window.SAFE_SetSelectEvent(self.__OnChangeMusic)

		self.bgm_list_window.Open()

	def __OnChangeMusic(self, fileName):
		self.bgm_file_name.SetText(fileName[:self.MUSIC_FILENAME_MAX_LEN])

		if musicInfo.fieldMusic != "":
			snd.FadeOutMusic("BGM/"+ musicInfo.fieldMusic)

		if fileName == uiSelectMusic.DEFAULT_THEMA:
			musicInfo.fieldMusic = musicInfo.METIN2THEMA
		else:
			musicInfo.fieldMusic = fileName

		musicInfo.SaveLastPlayFieldMusic()

		if musicInfo.fieldMusic != "":
			snd.FadeInMusic("BGM/" + musicInfo.fieldMusic)

	def __OnBgmFileNameMouseOver(self, event_type):
		if "mouse_over_in" == event_type:
			self.ShowGameOptionToolTip(self.bgm_file_name.GetText())
		elif "mouse_over_out" == event_type:
			self.CloseGameOptionToolTip()

	def __OnClickCameraMode(self, on_off, is_save = True):
		systemSetting.SetCameraMode(on_off)
		if is_save:
			systemSetting.SaveConfig()

		self.RefreshCameraMode()

	def RefreshCameraMode(self):
		on_off = systemSetting.GetCameraMode()
		constInfo.SET_CAMERA_MAX_DISTANCE_INDEX(on_off)
		self.__ClickRadioButton(self.camera_mode_button_list, on_off)

	if app.ENABLE_VIEW_DISTANCE:
		def __OnClickViewDistanceLevelButton(self, view_distance_level, is_save = True):
			systemSetting.SetViewDistanceSet(view_distance_level)
			if is_save:
				systemSetting.SaveConfig()

			self.RefreshViewDistanceLevel()

		def RefreshViewDistanceLevel(self):
			view_distance_level = systemSetting.GetViewDistanceSet()
			self.__ClickRadioButton(self.view_distance_button_list, view_distance_level)

	if app.ENABLE_FOV_OPTION:
		def OnChangeFOV(self, is_save = True):
			systemSetting.SetFOV(self.fov_controller.GetSliderPos() * float(app.MAX_CAMERA_PERSPECTIVE))
			systemSetting.SaveConfig()

			self.RefreshFOV(False)

		def OnDoubleClickChangeFOV(self):
			systemSetting.SetFOV(float(app.DEFAULT_CAMERA_PERSPECTIVE))
			systemSetting.SaveConfig()

			self.RefreshFOV(True)

		def RefreshFOV(self, is_set_sliderbar):
			if is_set_sliderbar:
				self.fov_controller.SetSliderPos(float(systemSetting.GetFOV()) / float(app.MAX_CAMERA_PERSPECTIVE))

	if app.ENABLE_FOG_FIX:
		def __OnClickFogModeButton(self, on_off):
			systemSetting.SetFogOnOff(on_off)
			systemSetting.SaveConfig()

			self.RefreshFogModeOption()

		def RefreshFogModeOption(self):
			on_off = systemSetting.GetFogOnOff()
			self.__ClickRadioButton(self.fog_mode_button_list, on_off)
			background.SetFogMode(on_off)

	if app.ENABLE_ENVIRONMENT_EFFECT_OPTION:
		def __OnClickNightModeButton(self, index, is_save = True, is_fade_out = True):
			background.SetNightModeOption(index)
			systemSetting.SetNightModeOption(index)

			if is_save:
				systemSetting.SaveConfig()

			self.RefreshNightModeOption(is_fade_out)

		def __DayMode_OnCompleteChangeToLight(self):
			background.ChangeEnvironmentData(background.DAY_MODE_LIGHT)
			self.curtain.FadeIn()

		def __DayMode_OnCompleteChangeToDark(self):
			background.RegisterEnvironmentData(background.DAY_MODE_DARK, constInfo.ENVIRONMENT_NIGHT)
			background.ChangeEnvironmentData(background.DAY_MODE_DARK)
			self.curtain.FadeIn()

		def RefreshNightModeOption(self, is_fade_out):
			night_mode = systemSetting.GetNightModeOption()
			self.__ClickRadioButton(self.night_mode_button_list, night_mode)

			if not background.GetDayMode():
				return

			if not background.IsBoomMap():
				return

			if is_fade_out:
				if night_mode:
					self.curtain.SAFE_FadeOut(self.__DayMode_OnCompleteChangeToDark)
				else:
					self.curtain.SAFE_FadeOut(self.__DayMode_OnCompleteChangeToLight)
			else:
				if night_mode:
					background.RegisterEnvironmentData(background.DAY_MODE_DARK, constInfo.ENVIRONMENT_NIGHT)
					background.ChangeEnvironmentData(background.DAY_MODE_DARK)
				else:
					background.ChangeEnvironmentData(background.DAY_MODE_LIGHT)

		def __OnClickSnowModeButton(self, on_off, is_save = True):
			background.SetSnowModeOption(on_off)
			background.EnableSnowMode(on_off)

			systemSetting.SetSnowModeOption(on_off)
			if is_save:
				systemSetting.SaveConfig()

			self.RefreshSnowModeOption()

		def RefreshSnowModeOption(self):
			on_off = systemSetting.GetSnowModeOption()
			self.__ClickRadioButton(self.snow_mode_button_list, on_off)

			background.SetSnowModeOption(on_off)
			background.EnableSnowMode(on_off)

		def __OnClickSnowTextureModeButton(self, on_off, is_save = True):
			background.SetSnowTextureModeOption(on_off)
			background.EnableSnowTextureMode()

			systemSetting.SetSnowTextureModeOption(on_off)
			if is_save:
				systemSetting.SaveConfig()

			self.RefreshSnowTextureModeOption()

		def RefreshSnowTextureModeOption(self):
			on_off = systemSetting.GetSnowTextureModeOption()
			self.__ClickRadioButton(self.snow_texture_mode_button_list, on_off)

			background.SetSnowTextureModeOption(on_off)
			background.EnableSnowTextureMode()

	if app.ENABLE_SHADOW_RENDER_QUALITY_OPTION:
		def __OnClickChangeShadowTarget(self, shadow_target, is_save = True):
			systemSetting.SetShadowTargetLevel(shadow_target)
			if is_save:
				systemSetting.SaveConfig()

			self.RefreshShadowTarget()

		def RefreshShadowTarget(self):
			shadow_target = systemSetting.GetShadowTargetLevel()
			self.__ClickRadioButton(self.shadow_target_button_list, shadow_target)
			background.SetShadowTargetLevel(shadow_target)

		def __OnClickChangeShadowQuality(self, shadow_quality, is_save = True):
			systemSetting.SetShadowQualityLevel(shadow_quality)
			if is_save:
				systemSetting.SaveConfig()

			self.RefreshShadowQuality()

		def RefreshShadowQuality(self):
			shadow_quality = systemSetting.GetShadowQualityLevel()

			self.__ClickRadioButton(self.shadow_quality_button_list, shadow_quality)
			background.SetShadowQualityLevel(shadow_quality)

	if app.ENABLE_GRAPHIC_ON_OFF:
		def __OnClickEffectLevelButton(self, effect_level_index, is_save = True):
			grp.SetEffectOnOffLevel(effect_level_index)
			self.RefreshEffectLevel()

		def RefreshEffectLevel(self):
			self.__ClickRadioButton(self.effect_on_off_button_list, grp.GetEffectOnOffLevel())

		def __OnClickPrivateShopLevelButton(self, private_shop_level_index, is_save = True):
			grp.SetPrivateShopOnOffLevel(private_shop_level_index)
			self.RefreshPrivateShopLevel()

		def RefreshPrivateShopLevel(self):
			self.__ClickRadioButton(self.private_shop_on_off_button_list, grp.GetPrivateShopOnOffLevel())

		def __OnClickDropItemLevelButton(self, drop_item_level_index, is_save = True):
			grp.SetDropItemOnOffLevel(drop_item_level_index)
			self.RefreshDropItemLevel()

		def RefreshDropItemLevel(self):
			self.__ClickRadioButton(self.dropItem_on_off_button_list, grp.GetDropItemOnOffLevel())

	if app.ENABLE_LOCALE_CLIENT:
		def __LoadLocaSettingFile(self):
			try:
				lines = open("loca.cfg", "r").readlines()
			except:
				import dbg
				dbg.LogBox("LoadLocaSettingFile(loca.cfg)")
				app.Abort()

			try:
				line = lines[0]
				tokens = line.split()

				if len(tokens) == 2:
					code_page_str, locale = tokens
					code_page = int(code_page_str)

					self.cur_code_page = code_page
					self.cur_locale = locale
				else:
					raise RuntimeError, "Unknown TokenSize"

			except:
				import dbg
				dbg.LogBox("%s: %s" % ("loca.cfg", line), "Error")
				raise

		def __LoadLocaleListFile(self):
			try:
				lines = open("locale_list.txt", "r").readlines()
			except:
				import dbg
				dbg.LogBox("LoadLocaleListFile(locale_list.txt)")
				app.Abort()

			lineIndex = 1

			for line in lines:
				try:
					line = line.strip()
					tokens = line.split(" ")

					if len(tokens) == 3:
						language, code_page_str, locale = tokens
						code_page = int(code_page_str)

						language_name = getattr(uiScriptLocale, "LANGUAGE_" + locale.upper(), None)
						if language_name:
							language = language_name

						self.locale_list.append({ "language" : language, "code_page" : code_page, "locale" : locale })
					else:
						raise RuntimeError, "Unknown TokenSize"

					lineIndex += 1

				except:
					import dbg
					dbg.LogBox("%s: line(%d): %s" % ("locale_list.txt", lineIndex, line), "Error")
					raise

		def __CreateLanguageSelectWindow(self):
			if self.language_button_list:
				return

			self.cur_language_text.SetText(self.__GetStringCurLanguage())

			button_height = 15
			button_count = min(self.LANGUAGE_SELECT_UI_SHOW_MAX, len(self.locale_list))

			self.language_select_window_width = self.language_select_pivot_window.GetWidth()
			self.language_select_window_height = button_count * button_height

			self.language_select_window = ui.Window()
			self.language_select_window.AddFlag("float")
			self.language_select_window.SetSize(self.language_select_window_width, self.language_select_window_height)
			self.language_select_window.Hide()

			(x, y) = self.language_change_window.GetGlobalPosition()
			self.language_select_window.SetPosition(x, y)

			for index in range(button_count):
				button = ui.Button()
				button.SetParent(self.language_select_window)
				button.SetPosition(0, button_height * index)

				if index == 0:
					button.SetUpVisual("d:/ymir work/ui/quest_re/button_top.sub")
					button.SetDownVisual("d:/ymir work/ui/quest_re/button_top.sub")
					button.SetOverVisual("d:/ymir work/ui/quest_re/button_top.sub")
				elif index == (button_count - 1):
					button.SetUpVisual("d:/ymir work/ui/quest_re/button_bottom.sub")
					button.SetDownVisual("d:/ymir work/ui/quest_re/button_bottom.sub")
					button.SetOverVisual("d:/ymir work/ui/quest_re/button_bottom.sub")
				else:
					button.SetUpVisual("d:/ymir work/ui/quest_re/button_middle.sub")
					button.SetDownVisual("d:/ymir work/ui/quest_re/button_middle.sub")
					button.SetOverVisual("d:/ymir work/ui/quest_re/button_middle.sub")

				button.SetEvent(ui.__mem_func__(self.__OnClickLanguageSelect), index)
				button.SetOverEvent(ui.__mem_func__(self.__OnClickLanguageButtonOver), index)
				button.SetOverOutEvent(ui.__mem_func__(self.__OnClickLanguageButtonOverOut), index)
				button.SetText(self.locale_list[index]["language"])
				button.Show()

				self.language_button_list.append(button)

			self.language_mouse_over_img = ui.ImageBox()
			self.language_mouse_over_img.SetParent(self.language_select_window)
			self.language_mouse_over_img.AddFlag("not_pick")
			self.language_mouse_over_img.LoadImage("d:/ymir work/ui/quest_re/button_over.sub")
			self.language_mouse_over_img.Show()

			self.language_select_scroll = ui.ScrollBar()
			self.language_select_scroll.SetParent(self.language_select_window)
			self.language_select_scroll.AddFlag("float")
			self.language_select_scroll.SetScrollBarSize(self.language_select_window_height)
			self.language_select_scroll.SetPosition(self.language_select_window_width - 16, 0)
			self.language_select_scroll.SetScrollEvent(ui.__mem_func__(self.__OnLanguageSelectScroll))
			self.language_select_scroll.Hide()

			self.language_select_scroll_diff = len(self.locale_list) - self.LANGUAGE_SELECT_UI_SHOW_MAX
			if self.language_select_scroll_diff > 0:
				scroll_step_size = 1.0 / self.language_select_scroll_diff
				self.language_select_scroll.SetScrollStep(scroll_step_size)

			if button_count >= self.LANGUAGE_SELECT_UI_SHOW_MAX:
				self.language_select_scroll.Show()
			else:
				self.language_select_scroll.Hide()

			self.__AdjustLanguageSelectWindowPosition()

		def __OnClickLanguageSelect(self, index):
			if index >= len(self.locale_list):
				return

			self.__LanguageSelectShowHide(False)

			if self.cur_language_text:
				self.cur_language_text.SetText(self.locale_list[index]["language"])

			self.language_select_index = index

		def __OnClickLanguageButtonOver(self, index):
			if index >= len(self.language_button_list):
				return

			button = self.language_button_list[index]
			(x, y) = button.GetLocalPosition()

			self.language_mouse_over_img.SetPosition(x, y)
			self.language_mouse_over_img.Show()

		def __OnClickLanguageButtonOverOut(self, index):
			self.language_mouse_over_img.Hide()

		def __OnLanguageSelectScroll(self):
			self.language_select_scroll_pos = int(self.language_select_scroll.GetPos() * self.language_select_scroll_diff)

			for index in xrange(len(self.language_button_list)):
				pos = index + self.language_select_scroll_pos
				if pos >= len(self.locale_list):
					return

				self.language_button_list[index].SetText(self.locale_list[pos]["language"])
				self.language_button_list[index].SetEvent(ui.__mem_func__(self.__OnClickLanguageSelect), pos)
				self.language_button_list[index].SetOverEvent(ui.__mem_func__(self.__OnClickLanguageButtonOver), index)
				self.language_button_list[index].SetOverOutEvent(ui.__mem_func__(self.__OnClickLanguageButtonOverOut), index)

		def __AdjustLanguageSelectWindowPosition(self):
			if self.language_select_window and self.language_select_pivot_window:
				(x, y) = self.language_select_pivot_window.GetGlobalPosition()
				self.language_select_window.SetPosition(x, y)

		def __OnClickLanguageSelectButton(self):
			self.__CreateLanguageSelectWindow()

			if self.language_select_window_open:
				self.__LanguageSelectShowHide(False)
			else:
				self.__LanguageSelectShowHide(True)

			self.__AdjustLanguageSelectWindowPosition()

		def __OnClickLanguageChangeButton(self):
			if self.__GetStringCurLanguage() == self.cur_language_text.GetText():
				return

			if self.language_select_index != -1:
				net.ExitGameLanguageChange()

		def __LanguageSelectShowHide(self, is_show):
			self.language_select_window_open = is_show

			if True == is_show:
				self.language_select_window.Show()
			else:
				self.language_select_window.Hide()

		def __GetCurLanguageKey(self):
			for index, lang in enumerate(self.locale_list):
				if lang["locale"] == self.cur_locale and lang["code_page"] == self.cur_code_page:
					return index
			return -1

		def __GetStringCurLanguage(self):
			for lang in self.locale_list:
				if lang["locale"] == self.cur_locale and lang["code_page"] == self.cur_code_page:
					return lang["language"]
			return "-"

		def __SaveLoca(self, code_page, locale):
			try:
				with open("loca.cfg", "wt") as file:
					file.write("%d %s" % (code_page, locale))
			except:
				import dbg
				dbg.LogBox("SaveLoca(loca.cfg)")
				app.Abort()

		def LanguageChange(self):
			if self.language_select_index == -1:
				return

			if self.language_select_index >= len(self.locale_list):
				return

			loca = self.locale_list[self.language_select_index]
			self.__SaveLoca(loca["code_page"], loca["locale"])

			app.SetReloadLocale(True)

		##def SetTop(self):
		##	if self.language_select_window:
		##		self.language_select_window.SetTop()

		def OnMoveWindow(self, x, y):
			self.__AdjustLanguageSelectWindowPosition()

	def Show(self):
		ui.ScriptWindow.Show(self)

		if localeInfo.IsARABIC():
			self.SetWindowHorizontalAlignCenter()
			self.SetPosition(8, 32)

		self.RefreshMusicVolume(False)

	def Close(self):
		ui.ScriptWindow.Hide(self)

		self.__InitCancel()

		if app.ENABLE_LOCALE_CLIENT:
			self.__LanguageSelectShowHide(False)

	def SetTop(self):
		if app.ENABLE_LOCALE_CLIENT:
			if self.language_select_window:
				self.language_select_window.SetTop()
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

	def ReSettingAllSystemOptionData(self, is_change_night_mode = False):
		self.RefreshMusicVolume(True)
		self.RefreshSoundVolume(True)

		self.RefreshCameraMode()
		if app.ENABLE_VIEW_DISTANCE:
			self.RefreshViewDistanceLevel()

		if app.ENABLE_FOV_OPTION:
			self.RefreshFOV(True)

		if app.ENABLE_FOG_FIX:
			self.RefreshFogModeOption()

		if app.ENABLE_ENVIRONMENT_EFFECT_OPTION:
			self.RefreshNightModeOption(False)
			self.RefreshSnowModeOption()
			self.RefreshSnowTextureModeOption()

		if app.ENABLE_SHADOW_RENDER_QUALITY_OPTION:
			self.RefreshShadowTarget()
			self.RefreshShadowQuality()

		if app.ENABLE_GRAPHIC_ON_OFF:
			self.RefreshEffectLevel()
			self.RefreshPrivateShopLevel()
			self.RefreshDropItemLevel()
			#self.RefreshDropItemYangCheckBox()

		if app.ENABLE_VIEW_DISTANCE:
			systemSetting.SetViewDistanceSet(systemSetting.GetViewDistanceSet())

	def __InitAccept(self):
		if not self.init_question_dialog:
			return

		systemSetting.SetDefaultConfig()
		systemSetting.SaveConfig()

		self.ReSettingAllSystemOptionData(True)

		self.__InitCancel()

	def __InitCancel(self):
		if self.init_question_dialog:
			self.init_question_dialog.Close()

		self.init_question_dialog = None

	def ShowGameOptionToolTip(self, text):
		(x, y) = wndMgr.GetMousePosition()

		self.tooltip.ClearToolTip()
		self.tooltip.SetThinBoardSize(app.GetTextWidth(text) + 30)
		self.tooltip.SetToolTipPosition(x, y - 3)
		self.tooltip.AppendTextLine(text)
		self.tooltip.Show()
		self.show_tooltip = True

	def CloseGameOptionToolTip(self):
		self.tooltip.Hide()
		self.show_tooltip = False

	def ToolTipProgress(self):
		if self.show_tooltip:
			(x, y) = wndMgr.GetMousePosition()
			self.tooltip.SetToolTipPosition(x, y - 3)

	def OnUpdate(self):
		self.ToolTipProgress()

	if app.ENABLE_MOUSE_WHEEL_TOP_WINDOW:
		def OnMouseWheelButtonDown(self):
			return self.scrollbar.OnDown()
		def OnMouseWheelButtonUp(self):
			return self.scrollbar.OnUp()
