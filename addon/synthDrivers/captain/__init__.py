# -*- coding: UTF-8 -*-
# Copyright (C) 2019, 2020 Anatol Kamynin <ak@tiflocomp.ru>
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

from ctypes import c_int, c_char, c_void_p, sizeof, string_at, POINTER, WinDLL, WINFUNCTYPE, c_wchar_p
from _ctypes import FreeLibrary
import os
from collections import OrderedDict

from synthDriverHandler import SynthDriver, LanguageInfo, getSynth
from autoSettingsUtils.driverSetting import DriverSetting, BooleanDriverSetting
from autoSettingsUtils.utils import StringParameterInfo
import config
import addonHandler
import nvwave
from speech.commands import IndexCommand, PitchCommand, LangChangeCommand, SpeechCommand
from logHandler import log
from ._text import TextProcessor

addonHandler.initTranslation()

from synthDriverHandler import synthIndexReached, synthDoneSpeaking

file_path = os.path.dirname(os.path.abspath(__file__))
isSpeaking = False
player = None
# DLL architecture must match the NVDA process, including x86 NVDA on x64 Windows.
architecture = "x64" if sizeof(c_void_p) == 8 else "x86"
lib_path = os.path.join(file_path, "lib", architecture)
dll_path = os.path.join(lib_path, "captaintts4nvda.dll")
sonic_path = os.path.join(lib_path, "sonic.dll")
conf_path = os.path.join(file_path, "captaintts_data", "")
latin_names = {
	# Translators: The mode which specifies that the Captain synthesizer will read the Latin text as Russian transliteration of Latin. This is the label for an item of the Processing of Latin combo box in the Speech category in the NVDA Settings dialog.
	"latin" : _("Transliteration"),
	# Translators: The mode which specifies that the Captain synthesizer will read the Latin text as English with a strong Russian accent. This is the label for an item of the Processing of Latin combo box in the Speech category in the NVDA Settings dialog.
	"pseudo" : _("Pseudo-English")
}
OnAudioDataCallback = WINFUNCTYPE(c_int, POINTER(c_char), c_int, POINTER(c_char))
@OnAudioDataCallback
def OnAudioData(buffer, length, udata):
	if not isSpeaking or player is None: return 1
	player.feed(string_at(buffer, length))
	return 0

OnIndexCallback = WINFUNCTYPE(None, c_int)
@OnIndexCallback
def onIndex(index):
	synth = getSynth()
	if not isSpeaking or synth is None or synth.name != "captain":
		return
	if index == -1:
		synthDoneSpeaking.notify(synth=synth)
	else:
		player.sync()
		if not isSpeaking:
			return
		synthIndexReached.notify(synth=synth, index=index)
		synth.lastIndex = index

OnDoneAudioCallback = WINFUNCTYPE(None)
@OnDoneAudioCallback
def OndoneAudio():
	if isSpeaking:
		player.idle()


def configureLibrary(lib):
	"""Types match native/captain_api.h, including pointer widths on x64."""
	lib.CaptainTts_Init.argtypes = [c_wchar_p] * 4
	lib.CaptainTts_Init.restype = c_int
	lib.CaptainTts_SetCallbacks.argtypes = [
		OnAudioDataCallback, OnIndexCallback, OnDoneAudioCallback,
	]
	lib.CaptainTts_AddFragment.argtypes = [c_wchar_p, c_int]
	lib.CaptainTts_SetLang.argtypes = [c_wchar_p, c_wchar_p]
	for name in ("Close", "Cancel", "Flush"):
		getattr(lib, "CaptainTts_" + name).argtypes = []
	for name in ("SetSpeed", "SetPitch", "SetVolume", "SetDictionary", "Pause"):
		getattr(lib, "CaptainTts_" + name).argtypes = [c_int]
	lib.CaptainTts_SetPauses.argtypes = [c_int] * 4
	lib.CaptainTts_GetLastError.argtypes = []
	lib.CaptainTts_GetLastError.restype = c_wchar_p
	for name in ("SetCallbacks", "AddFragment", "Flush", "SetLang", "Close", "Cancel", "SetSpeed", "SetPitch", "SetVolume", "SetDictionary", "Pause", "SetPauses"):
		getattr(lib, "CaptainTts_" + name).restype = None



class SynthDriver(SynthDriver):
	name = "captain"
	description = "Captain"

	supportedSettings = (
		SynthDriver.LanguageSetting(),
		SynthDriver.RateSetting(),
		SynthDriver.PitchSetting(),
#		SynthDriver.InflectionSetting(10),
		SynthDriver.VolumeSetting(),
		# Translators: The label for the "Processing of Latin" combo box in the Speech category in the NVDA Settings dialog.
		DriverSetting("lvariant", _("Processing of &non-cyrillic text"), True),
		# Translators: The label for the "Use synthesizer dictionaries" checkbox in the Speech category in the NVDA Settings dialog.
		BooleanDriverSetting("useDict", _("Use synthesizer &dictionaries"), True),
		# Translators: The label for the "Pause between words" combo box in the Speech category in the NVDA Settings dialog.
		DriverSetting("wordPause", _("P&ause between words"), True),
		# Translators: The label for the "Pause between parts of sentences" combo box in the Speech category in the NVDA Settings dialog.
		DriverSetting("commaPause", _("P&ause between parts of sentences"), True),
		# Translators: The label for the "Pause between sentences" combo box in the Speech category in the NVDA Settings dialog.
		DriverSetting("dotPause", _("P&ause between sentences"), True)
	)

	supportedCommands = {IndexCommand, PitchCommand, LangChangeCommand}
	supportedNotifications = {synthIndexReached, synthDoneSpeaking}

	@classmethod
	def check(cls):
		return os.path.isfile(dll_path) and os.path.isfile(sonic_path)

	def __init__(self):
		global player
		self._textProcessor = TextProcessor(conf_path)
		self._sonic = None
		self.lib = None
		try:
			self._sonic = WinDLL(sonic_path)
			with os.add_dll_directory(lib_path):
				self.lib = WinDLL(dll_path)
			configureLibrary(self.lib)
			if self.lib.CaptainTts_Init(conf_path, sonic_path, None, None):
				raise RuntimeError("CaptainTts_Init failed")
			player = nvwave.WavePlayer(channels=1, samplesPerSec=22050, bitsPerSample=16,
				outputDevice=config.conf["audio"]["outputDevice"])
			self.lib.CaptainTts_SetCallbacks(OnAudioData, onIndex, OndoneAudio)
			self._lvariant = "latin"
			self._set_useDict(True)
			self._set_rate(50)
			self._set_volume(50)
			self._set_pitch(50)
			self._set_language("ru")
			self._set_dotPause(100)
			self._set_commaPause(50)
			self._set_wordPause(10)
			self.lastIndex = None
		except Exception:
			self.terminate()
			raise

	def terminate(self):
		global player, isSpeaking
		isSpeaking = False
		if player is not None:
			player.stop()
		if self.lib is not None:
			self.lib.CaptainTts_Close()
			FreeLibrary(self.lib._handle)
			self.lib = None
		if player is not None:
			player.close()
			player = None
		if self._sonic is not None:
			FreeLibrary(self._sonic._handle)
			self._sonic = None

	def speak(self, speechSequence):
		global isSpeaking
		isSpeaking = True
		self._sequenceLanguage = self._language
		self.lib.CaptainTts_SetPitch(int(self._pitch))
		textList = []
		for item in speechSequence:
			if isinstance(item, str):
				textList.append(item)
			elif isinstance(item, IndexCommand):
				self._speak(textList, item.index)
				textList = []
			elif isinstance(item, PitchCommand):
				if textList:
					self._speak(textList)
					textList = []
				self.lib.CaptainTts_SetPitch(int(max(0, min(100, self._pitch + item.offset))))
			elif isinstance(item, LangChangeCommand):
				if textList:
					self._speak(textList)
					textList = []
				self._sequenceLanguage = item.lang or self._language
			elif isinstance(item, SpeechCommand):
				log.debugWarning("Unsupported speech command: %s" % item)
			else:
				log.error("Unknown speech: %s" % item)
		self._speak(textList)
		self.lib.CaptainTts_Flush()

	def _speak(self, textList, index=-1):
		text = self._textProcessor.prepare("".join(textList), self._sequenceLanguage, self._lvariant, self._useDict)
		self.lib.CaptainTts_AddFragment(text, index)

	def cancel(self):
		global isSpeaking
		isSpeaking = False
		player.stop()
		self.lib.CaptainTts_Cancel()

	def _set_volume(self, value):
		self._volume = value
		self.lib.CaptainTts_SetVolume(value)

	def _get_volume(self):
		return self._volume

	def _set_rate(self, value):
		self._rate = value
		self.lib.CaptainTts_SetSpeed(int(value))

	def _get_rate(self):
		return self._rate

	def _set_pitch(self, value):
		self._pitch = value
		self.lib.CaptainTts_SetPitch(int(value))

	def _get_pitch(self):
		return self._pitch

	def pause(self, switch):
		player.pause(switch)
		self.lib.CaptainTts_Pause(switch)

	def _set_language(self, language):
		self.cancel()
		self._language = language
		self.lib.CaptainTts_SetLang(language, self._lvariant)

	def _get_language(self):
		return self._language

	def _get_availableLanguages(self):
		return OrderedDict((
			("ru", LanguageInfo("ru")),
			("uk", LanguageInfo("uk")),
		))

	def _set_lvariant(self, value):
		self.cancel()
		self._lvariant = value if value in ("latin", "pseudo") else "latin"
		self.lib.CaptainTts_SetLang(self._language, value)

	def _get_lvariant(self):
		return self._lvariant

	def _get_availableLvariants(self):
		return OrderedDict((key, StringParameterInfo(key, label)) for key, label in latin_names.items())

	def _set_dotPause(self, value):
		self.cancel()
		self._dotPause= value
		self.lib.CaptainTts_SetPauses(-1,-1,int(value),-1)

	def _get_dotPause(self):
		return str(self._dotPause)

	def _get_availableDotpauses(self):
		pauses = OrderedDict()
		for i in range(0, 420, 20):
			s = str(i)
			pauses[s] =  StringParameterInfo(s,s)
		return pauses

	def _set_wordPause(self, value):
		self.cancel()
		self._wordPause= value
		self.lib.CaptainTts_SetPauses(int(value),-1, -1, -1)

	def _get_wordPause(self):
		return str(self._wordPause)

	def _get_availableWordpauses(self):
		pauses = OrderedDict()
		for i in range(0, 105, 5):
			s = str(i)
			pauses[s] =  StringParameterInfo(s,s)
		return pauses

	def _set_commaPause(self, value):
		self.cancel()
		self._commaPause= value
		self.lib.CaptainTts_SetPauses(-1,-1,-1, int(value))

	def _get_commaPause(self):
		return str(self._commaPause)

	def _get_availableCommapauses(self):
		pauses = OrderedDict()
		for i in range(0, 210, 10):
			s = str(i)
			pauses[s] =  StringParameterInfo(s,s)
		return pauses

	def _set_useDict(self, value):
		self._useDict = value
		self.lib.CaptainTts_SetDictionary(value)

	def _get_useDict(self):
		return self._useDict

