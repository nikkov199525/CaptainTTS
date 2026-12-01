# -*- coding: UTF-8 -*-
# Copyright (C) 2019-2021 Nikita Tseykovets <tseikovets@rambler.ru>
#
# This program is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation, either version 2 of the License, or
# (at your option) any later version.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program; if not, see <http://www.gnu.org/licenses/>.

import os
import shutil
import threading

import addonHandler
import config
import globalPluginHandler
import globalVars
import gui
import scriptHandler
import synthDriverHandler
import tones
import ui
import wx

addonHandler.initTranslation()

addonDir = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
thisAddon = addonHandler.getCodeAddon()
default_captaintts_data = os.path.join(addonDir, 'synthDrivers', 'captain', 'defaults')
configNames = {
	# Translators: The title of the config.txt configuration file. This is the label for an item of submenus in the Captain synthesizer submenu in Tools submenu in the NVDA menu.
	'config.txt': _("Configuration file (config.txt)"),
	# Translators: The title of the ru_dict.txt configuration file. This is the label for an item of submenus in the Captain synthesizer submenu in Tools submenu in the NVDA menu.
	'ru_dict.txt': _("Russian dictionary by default (ru_dict.txt)"),
	# Translators: The title of the en_ru_dict.txt configuration file. This is the label for an item of submenus in the Captain synthesizer submenu in Tools submenu in the NVDA menu.
	'en_ru_dict.txt': _("Russian dictionary for pseudo-English (en_ru_dict.txt)"),
	# Translators: The title of the ru_letters.txt configuration file. This is the label for an item of submenus in the Captain synthesizer submenu in Tools submenu in the NVDA menu.
	'ru_letters.txt': _("Russian description of letters by default (ru_letters.txt)"),
	# Translators: The title of the en_ru_letters.txt configuration file. This is the label for an item of submenus in the Captain synthesizer submenu in Tools submenu in the NVDA menu.
	'en_ru_letters.txt': _("Russian description of letters for pseudo-English (en_ru_letters.txt)"),
	# Translators: The title of the ru_symbols.txt configuration file. This is the label for an item of submenus in the Captain synthesizer submenu in Tools submenu in the NVDA menu.
	'ru_symbols.txt': _("Russian description of symbols (ru_symbols.txt)"),
	# Translators: The title of the uk_dict.txt configuration file. This is the label for an item of submenus in the Captain synthesizer submenu in Tools submenu in the NVDA menu.
	'uk_dict.txt': _("Ukrainian dictionary by default (uk_dict.txt)"),
	# Translators: The title of the en_uk_dict.txt configuration file. This is the label for an item of submenus in the Captain synthesizer submenu in Tools submenu in the NVDA menu.
	'en_uk_dict.txt': _("Ukrainian dictionary for pseudo-English (en_uk_dict.txt)"),
	# Translators: The title of the uk_letters.txt configuration file. This is the label for an item of submenus in the Captain synthesizer submenu in Tools submenu in the NVDA menu.
	'uk_letters.txt': _("Ukrainian description of letters by default (uk_letters.txt)"),
	# Translators: The title of the en_uk_letters.txt configuration file. This is the label for an item of submenus in the Captain synthesizer submenu in Tools submenu in the NVDA menu.
	'en_uk_letters.txt': _("Ukrainian description of letters for pseudo-English (en_uk_letters.txt)"),
	# Translators: The title of the uk_symbols.txt configuration file. This is the label for an item of submenus in the Captain synthesizer submenu in Tools submenu in the NVDA menu.
	'uk_symbols.txt': _("Ukrainian description of symbols (uk_symbols.txt)")
}
captaintts_data = os.path.join(addonDir, 'synthDrivers', 'captain', 'captaintts_data')
userLog = os.path.join(os.getenv('tmp'), 'captain_nvda_log.txt')
systemLog = os.path.join(os.getenv('systemroot'), 'Temp', 'captain_nvda_log.txt')


class GlobalPlugin(globalPluginHandler.GlobalPlugin):

	def __init__(self):
		super(GlobalPlugin, self).__init__()
		if globalVars.appArgs.secure:
			return
		self.createAdditionalMenu()

	def createAdditionalMenu(self):
		# The condition for compatibility with NVDA below 2012.3.
		try:
			self.toolsMenu = gui.mainFrame.sysTrayIcon.toolsMenu
		except:
			self.toolsMenu = gui.mainFrame.sysTrayIcon.menu.GetMenuItems()[1].GetSubMenu()
		# Create main menu "Captain synthesizer"
		menu = wx.Menu()
		# Create submenu "View configuration files" in main menu
		submenu = wx.Menu()
		# Create item "All files" in submenu
		# Translators: The title of all configuration files. This is the label for an item of submenus in the Captain synthesizer submenu in Tools submenu in the NVDA menu.
		item = submenu.Append(wx.ID_ANY, _("&All files"))
		gui.mainFrame.sysTrayIcon.Bind(wx.EVT_MENU, lambda evt: viewConfigurationFiles(), item)
		# Create item for config.txt in submenu
		if os.path.exists(os.path.join(captaintts_data, 'config.txt')):
			item = submenu.Append(wx.ID_ANY, configNames['config.txt'])
			gui.mainFrame.sysTrayIcon.Bind(wx.EVT_MENU, lambda evt: viewConfigurationFiles('config.txt'), item)
		# Create item for ru_dict.txt in submenu
		if os.path.exists(os.path.join(captaintts_data, 'ru_dict.txt')):
			item = submenu.Append(wx.ID_ANY, configNames['ru_dict.txt'])
			gui.mainFrame.sysTrayIcon.Bind(wx.EVT_MENU, lambda evt: viewConfigurationFiles('ru_dict.txt'), item)
		# Create item for en_ru_dict.txt in submenu
		if os.path.exists(os.path.join(captaintts_data, 'en_ru_dict.txt')):
			item = submenu.Append(wx.ID_ANY, configNames['en_ru_dict.txt'])
			gui.mainFrame.sysTrayIcon.Bind(wx.EVT_MENU, lambda evt: viewConfigurationFiles('en_ru_dict.txt'), item)
		# Create item for ru_letters.txt in submenu
		if os.path.exists(os.path.join(captaintts_data, 'ru_letters.txt')):
			item = submenu.Append(wx.ID_ANY, configNames['ru_letters.txt'])
			gui.mainFrame.sysTrayIcon.Bind(wx.EVT_MENU, lambda evt: viewConfigurationFiles('ru_letters.txt'), item)
		# Create item for en_ru_letters.txt in submenu
		if os.path.exists(os.path.join(captaintts_data, 'en_ru_letters.txt')):
			item = submenu.Append(wx.ID_ANY, configNames['en_ru_letters.txt'])
			gui.mainFrame.sysTrayIcon.Bind(wx.EVT_MENU, lambda evt: viewConfigurationFiles('en_ru_letters.txt'), item)
		# Create item for ru_symbols.txt in submenu
		if os.path.exists(os.path.join(captaintts_data, 'ru_symbols.txt')):
			item = submenu.Append(wx.ID_ANY, configNames['ru_symbols.txt'])
			gui.mainFrame.sysTrayIcon.Bind(wx.EVT_MENU, lambda evt: viewConfigurationFiles('ru_symbols.txt'), item)
		# Create item for uk_dict.txt in submenu
		if os.path.exists(os.path.join(captaintts_data, 'uk_dict.txt')):
			item = submenu.Append(wx.ID_ANY, configNames['uk_dict.txt'])
			gui.mainFrame.sysTrayIcon.Bind(wx.EVT_MENU, lambda evt: viewConfigurationFiles('uk_dict.txt'), item)
		# Create item for en_uk_dict.txt in submenu
		if os.path.exists(os.path.join(captaintts_data, 'en_uk_dict.txt')):
			item = submenu.Append(wx.ID_ANY, configNames['en_uk_dict.txt'])
			gui.mainFrame.sysTrayIcon.Bind(wx.EVT_MENU, lambda evt: viewConfigurationFiles('en_uk_dict.txt'), item)
		# Create item for uk_letters.txt in submenu
		if os.path.exists(os.path.join(captaintts_data, 'uk_letters.txt')):
			item = submenu.Append(wx.ID_ANY, configNames['uk_letters.txt'])
			gui.mainFrame.sysTrayIcon.Bind(wx.EVT_MENU, lambda evt: viewConfigurationFiles('uk_letters.txt'), item)
		# Create item for en_uk_letters.txt in submenu
		if os.path.exists(os.path.join(captaintts_data, 'en_uk_letters.txt')):
			item = submenu.Append(wx.ID_ANY, configNames['en_uk_letters.txt'])
			gui.mainFrame.sysTrayIcon.Bind(wx.EVT_MENU, lambda evt: viewConfigurationFiles('en_uk_letters.txt'), item)
		# Create item for uk_symbols.txt in submenu
		if os.path.exists(os.path.join(captaintts_data, 'uk_symbols.txt')):
			item = submenu.Append(wx.ID_ANY, configNames['uk_symbols.txt'])
			gui.mainFrame.sysTrayIcon.Bind(wx.EVT_MENU, lambda evt: viewConfigurationFiles('uk_symbols.txt'), item)
		# Translators: The label for the "View configuration files" submenu in the Captain synthesizer submenu in Tools submenu in the NVDA menu.
		menu.AppendSubMenu(submenu, _("&View configuration files"))
		# Create submenu "Restore configuration files" in main menu
		submenu = wx.Menu()
		# Create item "All files" in submenu
		item = submenu.Append(wx.ID_ANY, _("&All files"))
		gui.mainFrame.sysTrayIcon.Bind(wx.EVT_MENU, lambda evt: restoreConfigurationFiles(), item)
		# Create item for config.txt in submenu
		if os.path.exists(os.path.join(default_captaintts_data, 'config.txt')):
			item = submenu.Append(wx.ID_ANY, configNames['config.txt'])
			gui.mainFrame.sysTrayIcon.Bind(wx.EVT_MENU, lambda evt: restoreConfigurationFiles('config.txt'), item)
		# Create item for ru_dict.txt in submenu
		if os.path.exists(os.path.join(default_captaintts_data, 'ru_dict.txt')):
			item = submenu.Append(wx.ID_ANY, configNames['ru_dict.txt'])
			gui.mainFrame.sysTrayIcon.Bind(wx.EVT_MENU, lambda evt: restoreConfigurationFiles('ru_dict.txt'), item)
		# Create item for en_ru_dict.txt in submenu
		if os.path.exists(os.path.join(default_captaintts_data, 'en_ru_dict.txt')):
			item = submenu.Append(wx.ID_ANY, configNames['en_ru_dict.txt'])
			gui.mainFrame.sysTrayIcon.Bind(wx.EVT_MENU, lambda evt: restoreConfigurationFiles('en_ru_dict.txt'), item)
		# Create item for ru_letters.txt in submenu
		if os.path.exists(os.path.join(default_captaintts_data, 'ru_letters.txt')):
			item = submenu.Append(wx.ID_ANY, configNames['ru_letters.txt'])
			gui.mainFrame.sysTrayIcon.Bind(wx.EVT_MENU, lambda evt: restoreConfigurationFiles('ru_letters.txt'), item)
		# Create item for en_ru_letters.txt in submenu
		if os.path.exists(os.path.join(default_captaintts_data, 'en_ru_letters.txt')):
			item = submenu.Append(wx.ID_ANY, configNames['en_ru_letters.txt'])
			gui.mainFrame.sysTrayIcon.Bind(wx.EVT_MENU, lambda evt: restoreConfigurationFiles('en_ru_letters.txt'), item)
		# Create item for ru_symbols.txt in submenu
		if os.path.exists(os.path.join(default_captaintts_data, 'ru_symbols.txt')):
			item = submenu.Append(wx.ID_ANY, configNames['ru_symbols.txt'])
			gui.mainFrame.sysTrayIcon.Bind(wx.EVT_MENU, lambda evt: restoreConfigurationFiles('ru_symbols.txt'), item)
		# Create item for uk_dict.txt in submenu
		if os.path.exists(os.path.join(default_captaintts_data, 'uk_dict.txt')):
			item = submenu.Append(wx.ID_ANY, configNames['uk_dict.txt'])
			gui.mainFrame.sysTrayIcon.Bind(wx.EVT_MENU, lambda evt: restoreConfigurationFiles('uk_dict.txt'), item)
		# Create item for en_uk_dict.txt in submenu
		if os.path.exists(os.path.join(default_captaintts_data, 'en_uk_dict.txt')):
			item = submenu.Append(wx.ID_ANY, configNames['en_uk_dict.txt'])
			gui.mainFrame.sysTrayIcon.Bind(wx.EVT_MENU, lambda evt: restoreConfigurationFiles('en_uk_dict.txt'), item)
		# Create item for uk_letters.txt in submenu
		if os.path.exists(os.path.join(default_captaintts_data, 'uk_letters.txt')):
			item = submenu.Append(wx.ID_ANY, configNames['uk_letters.txt'])
			gui.mainFrame.sysTrayIcon.Bind(wx.EVT_MENU, lambda evt: restoreConfigurationFiles('uk_letters.txt'), item)
		# Create item for en_uk_letters.txt in submenu
		if os.path.exists(os.path.join(default_captaintts_data, 'en_uk_letters.txt')):
			item = submenu.Append(wx.ID_ANY, configNames['en_uk_letters.txt'])
			gui.mainFrame.sysTrayIcon.Bind(wx.EVT_MENU, lambda evt: restoreConfigurationFiles('en_uk_letters.txt'), item)
		# Create item for uk_symbols.txt in submenu
		if os.path.exists(os.path.join(default_captaintts_data, 'uk_symbols.txt')):
			item = submenu.Append(wx.ID_ANY, configNames['uk_symbols.txt'])
			gui.mainFrame.sysTrayIcon.Bind(wx.EVT_MENU, lambda evt: restoreConfigurationFiles('uk_symbols.txt'), item)
		# Translators: The label for the "Restore configuration files" submenu in the Captain synthesizer submenu in Tools submenu in the NVDA menu.
		menu.AppendSubMenu(submenu, _("&Restore configuration files"))
		# View system log is relevant only for an installed copy
		if config.isInstalledCopy():
			# Create submenu "View log" in main menu
			submenu = wx.Menu()
			# Create item "User" in submenu
			item = submenu.Append(wx.ID_ANY, _("&User"))
			gui.mainFrame.sysTrayIcon.Bind(wx.EVT_MENU, lambda evt: viewLog(GUI=True, log=userLog), item)
			# Create item "System" in submenu
			item = submenu.Append(wx.ID_ANY, _("&System"))
			gui.mainFrame.sysTrayIcon.Bind(wx.EVT_MENU, lambda evt: viewLog(GUI=True, log=systemLog), item)
			# Translators: The label for the "View log" submenu in the Captain synthesizer submenu in Tools submenu in the NVDA menu.
			menu.AppendSubMenu(submenu, _("View &log"))
		else:
			# Create item "View log" in main menu
			# Translators: The label for the "View log" item in the Captain synthesizer submenu in Tools submenu in the NVDA menu.
			item = menu.Append(wx.ID_ANY, _("View &log"))
			gui.mainFrame.sysTrayIcon.Bind(wx.EVT_MENU, lambda evt: viewLog(GUI=True, log=userLog), item)
		# Create item "Help" in main menu
		# Translators: The label for the "Help" item in the Captain synthesizer submenu in Tools submenu in the NVDA menu.
		item = menu.Append(wx.ID_ANY, _("&Help"))
		gui.mainFrame.sysTrayIcon.Bind(wx.EVT_MENU, lambda evt: viewHelp(), item)
		# Create item "Add-on web page" in main menu
		# Translators: The label for the "Add-on web page" item in the Captain synthesizer submenu in Tools submenu in the NVDA menu.
		item = menu.Append(wx.ID_ANY, _("Add-on &web page"))
		gui.mainFrame.sysTrayIcon.Bind(wx.EVT_MENU, lambda evt: os.startfile(thisAddon.manifest['url']), item)
		self.additionalMenu = self.toolsMenu.AppendSubMenu(menu, _("Captain synthesizer"))

	def terminate(self):
		try:
			self.toolsMenu.DestroyItem(self.additionalMenu)
		except:
			pass

	def refreshAdditionalMenu(self):
		self.terminate()
		self.createAdditionalMenu()

	# Translators: The label for the category of Captain synthesizer in the Input Gestures dialog.
	scriptCategory = _("Captain synthesizer")

	def script_viewConfigurationFiles(self, gesture):
		if isSecureMode(): return
		if scriptHandler.getLastScriptRepeatCount():
			tones.beep(440, 50)
			return
		thread = threading.Thread(target=viewConfigurationFiles)
		thread.start()

	# Translators: The command to view all configuration files of Captain synthesizer. This is label for the "Opens configuration files directory of Captain synthesizer" command in the Input Gestures dialog.
	script_viewConfigurationFiles.__doc__ = _("Opens configuration files directory of Captain synthesizer")

	def script_viewUserLog(self, gesture):
		if isSecureMode(): return
		if scriptHandler.getLastScriptRepeatCount():
			tones.beep(440, 50)
			return
		thread = threading.Thread(target=viewLog, kwargs={'log': userLog})
		thread.start()

	# Translators: The command to view user log of Captain synthesizer. This is label for the "Opens user log of Captain synthesizer" command in the Input Gestures dialog.
	script_viewUserLog.__doc__ = _("Opens user log of Captain synthesizer")

	def script_viewSystemLog(self, gesture):
		if isSecureMode(): return
		if not config.isInstalledCopy():
			# Translators: The message shown when a command is called during NVDA is running as portable copy.
			ui.message(_("Action cannot be performed because NVDA is running as portable copy."))
			return
		if scriptHandler.getLastScriptRepeatCount():
			tones.beep(440, 50)
			return
		thread = threading.Thread(target=viewLog, kwargs={'log': systemLog})
		thread.start()

	# Translators: The command to view system log of Captain synthesizer. This is label for the "Opens system log of Captain synthesizer" command in the Input Gestures dialog.
	script_viewSystemLog.__doc__ = _("Opens system log of Captain synthesizer")

	def script_toggleUseDict(self, gesture):
		if isSecureMode(): return
		if not isSynthSelected(): return
		config.conf['speech']['captain']['useDict'] = not config.conf['speech']['captain']['useDict']
		synthDriverHandler.getSynth().loadSettings()
		if config.conf['speech']['captain']['useDict']:
			# Translators: The message shown when the Use synthesizer dictionaries option is enabled.
			ui.message(_("Use of synthesizer dictionaries on"))
		else:
			# Translators: The message shown when the Use synthesizer dictionaries option is disabled.
			ui.message(_("Use of synthesizer dictionaries off"))

	# Translators: The command to toggle use of Captain synthesizer dictionaries. This is label for the "Toggles on and off use of Captain synthesizer dictionaries" command in the Input Gestures dialog.
	script_toggleUseDict.__doc__ = _("Toggles on and off use of Captain synthesizer dictionaries")

	def script_toggleAutomaticLanguageSwitchingBasedOnMarkup(self, gesture):
		if isSecureMode(): return
		config.conf['speech']['autoLanguageSwitching'] = not config.conf['speech']['autoLanguageSwitching']
		if config.conf['speech']['autoLanguageSwitching']:
			# Translators: The message shown when the Automatic language switching option is enabled.
			ui.message(_("Automatic language switching on"))
		else:
			# Translators: The message shown when the Automatic language switching option is disabled.
			ui.message(_("Automatic language switching off"))

	# Translators: The command to toggle automatic language switching based on markup. This is label for the "Toggles on and off automatic language switching based on markup" command in the Input Gestures dialog.
	script_toggleAutomaticLanguageSwitchingBasedOnMarkup.__doc__ = _("Toggles on and off automatic language switching based on markup")


def isSecureMode():
	"""Return True or False depending on whether NVDA is running in secure mode."""
	if globalVars.appArgs.secure:
		# Translators: The message shown when a command is called during NVDA is running in secure mode.
		ui.message(_("Action cannot be performed because NVDA is running in secure mode."))
		return True
	else:
		return False


def isSynthSelected():
	"""Return True or False depending on whether synthesizer is selected."""
	if synthDriverHandler.getSynth().name == 'captain':
		return True
	else:
		# Translators: The message shown when a command is called when the synthesizer is not selected.
		ui.message(_("Captain synthesizer is not selected"))
		return False


def viewConfigurationFiles(file=False):
	if file:
		config = os.path.join(captaintts_data, file)
		if os.path.exists(config):
			os.startfile(config)
		else:
			# Translators: The message box shown when an user tries to view a previously deleted configuration file.
			if gui.messageBox(_("Cannot open {} because the corresponding file was previously deleted.\nDo you want to restore this file to default?").format(configNames[file]), _("Warning"), style=wx.YES | wx.NO | wx.CANCEL | wx.ICON_WARNING) == wx.YES:
				restoreConfigurationFiles(file)
			#else:
				#GlobalPlugin().refreshAdditionalMenu()
		return
	if not os.path.exists(captaintts_data):
		# Translators: The message box shown when an user tries to open a nonexistent directory of configuration files.
		if gui.messageBox(_("The directory of configuration files not found.\nDo you want to create it and restore all files to default?"), _("Warning"), style=wx.YES | wx.NO | wx.CANCEL | wx.ICON_WARNING) == wx.YES:
			restoreConfigurationFiles()
		return
	os.startfile(captaintts_data)


def restoreConfigurationFiles(file=False):
	if file:
		default_config = os.path.join(default_captaintts_data, file)
	if os.path.exists(captaintts_data):
		if file:
			default_config = os.path.join(default_captaintts_data, file)
			config = os.path.join(captaintts_data, file)
			if os.path.exists(config):
				# Translators: The message box shown when an user tries to restore the configuration file.
				if gui.messageBox(_("Are you sure you want to restore the {} to default?\nAs a result of this procedure, all user changes to this file will be lost.").format(configNames[file]), _("Warning"), style=wx.YES | wx.NO | wx.CANCEL | wx.ICON_WARNING) != wx.YES:
					return
			shutil.copy2(default_config, captaintts_data)
		else:
			# Translators: The message box shown when a user tries to restore all configuration files.
			if gui.messageBox(_("Are you sure you want to restore all configuration files to default?\nAs a result of this procedure, all user changes to these files will be lost."), _("Warning"), style=wx.YES | wx.NO | wx.CANCEL | wx.ICON_WARNING) != wx.YES:
				return
			else:
				# Copy only files (without subdirectories).
				for i in os.listdir(default_captaintts_data):
					if os.path.isfile(os.path.join(default_captaintts_data, i)):
						shutil.copy2(os.path.join(default_captaintts_data, i) , captaintts_data)
	else:
		if file:
			os.mkdir(captaintts_data)
			shutil.copy2(default_config, captaintts_data)
		else:
			shutil.copytree(default_captaintts_data, captaintts_data)
	#GlobalPlugin().refreshAdditionalMenu()
	viewConfigurationFiles(file)


def viewLog(GUI=False, log=userLog):
	if os.path.exists(log):
		os.startfile(log)
	else:
		if GUI:
			gui.messageBox(_("The log file is not found."), _("Warning"), style=wx.OK | wx.ICON_WARNING)
		else:
			# Translators: The message shown when the log of Captain synthesizer can not be viewed because the file was not found.
			ui.message(_("The log file is not found."))


def viewHelp():
	docFile = thisAddon.getDocFilePath()
	if not docFile:
		docFile = os.path.join(addonDir, 'doc', 'en', thisAddon.manifest['docFileName'])
	os.startfile(docFile)
