#!/usr/local/bin/python
# -*- coding: 949 -*-

__author__ = "Owsap"
__copyright__ = "Copyright 2026, Owsap Development"

import os
import sys
import json
import subprocess
import pre_qc
import re

import codecs
import warnings
warnings.simplefilter("ignore", DeprecationWarning)

LUA_FUNCTION_PATTERN = re.compile(
	r"\b([\w.]+)\s*=\s*function\s*|\bfunction\s+([\w.]+)\s*\("
)

class QuestCompiler(object):
	def __init__(self, target=None):
		self.is_windows = sys.platform.startswith("win")
		self.target = target

		self.base_dir = os.path.dirname(os.path.realpath(__file__))
		os.chdir(self.base_dir)

		self.config = self._load_config()

		self.root_path = self.config.get("root_path", "src")
		self.quest_file_extension = tuple(self.config.get("quest_file_extension", (".quest", ".q")))
		self.object_path = self.config.get("object_path", "object")
		self.quest_list_file = self.config.get("quest_list_file", "quest_list")
		self.pre_qc_path = self.config.get("pre_qc_path", "pre_qc")

		compiler = self._resolve_compiler()
		if self.is_windows:
			self.qc_command = "call {} {{}}".format(compiler)
		else:
			self.qc_command = "{} {{}}".format(compiler)

		self.update_quest_functions = self.config.get("update_quest_functions", False)

		self.log = { "OK" : 0, "ERROR" : 0 }
		self.log_file = open("qc.log", "w")

		self.total = 0
		self.failed = []

	def run(self):
		if not self.target:
			self._remove(self.quest_list_file)
			self._remove(self.object_path)

		if not os.path.exists(self.object_path):
			os.mkdir(self.object_path)

		if not os.path.exists(self.pre_qc_path):
			os.mkdir(self.pre_qc_path)

		if not self.is_windows:
			os.system("chmod -R 770 {}".format(self.object_path))

		if self.update_quest_functions:
			self._build_quest_functions()

		if self.target:
			self._compile_target(self.target)
		else:
			self._compile_all()

		self.log_file.close()

		self._report()

	def _load_config(self):
		try:
			return json.load(open("qc.json"))
		except Exception as e:
			print("FAILED TO LOAD qc.json", e)
			sys.exit(1)

	def _remove(self, path):
		if not os.path.exists(path):
			return

		if self.is_windows:
			os.system("del {}".format(path))
		else:
			os.system("rm -rf {}".format(path))

	def _build_quest_functions(self):
		config = self.config.get("quest_functions")
		if not config:
			return

		path = config.get("path", "functions")
		lua_files = config.get("lua_files", ["questlib.lua"])
		file = config.get("file", "quest_functions")

		if not path or not file:
			print("INVALID quest_functions CONFIG")
			return

		lines = []
		if os.path.isdir(path):
			for file_name in os.listdir(path):
				if file_name.endswith(".func"):
					with codecs.open(os.path.join(path, file_name), "r", encoding="euc_kr", errors="ignore") as f:
						for line in f:
							s = line.strip()
							if s and not s.startswith("//") and not s.startswith("#"):
								lines.append(line)

		for lua_file in lua_files:
			if not os.path.isfile(lua_file):
				continue

			with codecs.open(lua_file, "r", encoding="cp949", errors="ignore") as f:
				lua_code = f.read()

			for match in LUA_FUNCTION_PATTERN.finditer(lua_code):
				func = match.group(1) or match.group(2)
				lines.append(func + "\n")

		with codecs.open(file, "w", encoding="cp949", errors="ignore") as f:
			f.writelines(lines)

	def _compile_all(self):
		quest_list = open(self.quest_list_file, "w")

		for root, dirs, files in os.walk(self.root_path):
			for file_name in files:
				if file_name.endswith(self.quest_file_extension):
					file_path = "{}/{}".format(root, file_name)

					quest = self._run_pre_qc(file_path, file_name)
					self._compile(quest)
					quest_list.write(quest + "\n")

		quest_list.close()

	def _compile_target(self, path):
		path = self._normalize_path(path)
		file_name = os.path.basename(path)

		if not os.path.isfile(path):
			print("FILE NOT FOUND", path)
			return

		quest = self._run_pre_qc(path, file_name)
		self._compile(quest)

	def _run_pre_qc(self, file_path, file_name):
		if pre_qc.run(file_path, file_name):
			return self.pre_qc_path + "/" + file_name
		return file_path

	def _compile(self, quest):
		p = subprocess.Popen(
			self.qc_command.format(quest),
			shell=True,
			stdout=subprocess.PIPE,
			stderr=subprocess.STDOUT
		)

		output = []
		while True:
			line = p.stdout.readline()
			if not line:
				break

			decoded = line.decode("euc_kr", "ignore")
			sys.stdout.write(decoded)
			output.append(decoded)

			sys.stdout.flush()

		p.wait()
		has_compiled = (p.returncode == 0)

		self.total += 1
		self.log["OK" if has_compiled else "ERROR"] += 1

		if not has_compiled:
			self.failed.append(quest)
			print("Failed:", quest)

			with open("qc.log", "a") as f:
				f.write("FILE : {}\n".format(quest))
				f.write("".join(output))
				f.write("\n\n")

	def _normalize_path(self, path):
		if os.path.isabs(path):
			return path
		return os.path.abspath(path)

	def _resolve_compiler(self):
		if self.is_windows:
			compilers = self.config.get("windows_compilers", [])
		else:
			compilers = self.config.get("unix_compilers", [])

		for compiler in compilers:
			if os.path.isfile(compiler):
				return compiler

		print("QUEST COMPILER NOT FOUND!")
		for compiler in compilers:
			print("  ", compiler)
		sys.exit(1)

	def _report(self):
		print("")
		print("TOTAL : {}".format(self.total))
		print("COMPILED : {}".format(self.log["OK"]))
		print("FAILED : {}".format(self.log["ERROR"]))

		if self.failed:
			for quest in self.failed:
				print("  {}".format(quest))

if __name__ == "__main__":
	target = sys.argv[1] if len(sys.argv) > 1 else None

	qc = QuestCompiler(target)
	qc.run()
