# -*- coding: 949 -*-

# 말 그대로 pre qc.
# 우리 퀘스트 언어에는 지역 변수만이 있고,
# state나, 심지어 when, function을 아우르는 전역 변수를 사용할 수 없다.
# 전역 '변수'의 사용은 언어의 구조상 사용이 불가하고, 별 의미가 없다.
# 하지만 전역 '상수'의 사용은 퀘스트 view 상으로 꼭 필요하기 때문에,
# fuction setting () 과 같은 함수를 이용하여, 
# 매번 테이블을 생성하여 전역 상수를 흉내내어 사용하였다.
# 이는 매우 비효율적이므로,
# c의 preprocesser와 같이 pre qc를 만들어 전역 상수를 사용할 수 있도록 하였다.
# 퀘스트를 qc로 컴파일 하기 전에 pre_qc.py를 통과하면,
# pre_qc.py는 define 구문을 처리하고, 그 결과를
# pre_qc/filename에 저장한다.
# 20260504.Owsap

import sys

TOKEN_LIST = [
	"-", "+", "*", "/",
	"<", ">", "!", "=", "~",
	"[", "]",
	"{", "}",
	"(", ")",
	"\t", "\n", "\r",
	" ", ",", ".",
]

def split_by_quat(buf):
	p = False
	l = list(buf)
	l.reverse()
	s = ""
	res = []
	while l:
		c = l.pop()
		if c == '"':
			if p == True:
				s += c
				res += [s]
				s = ""
			else:
				if len(s) != 0:
					res += [s]
				s = '"'
			p = not p
		elif c == "\\" and l[0] == '"':
			s += c
			s += l.pop()
		else:
			s += c

	if len(s) != 0:
		res += [s]

	return res

def AddSepMiddleOfElement(l, sep):
	l.reverse()
	new_list = [l.pop()]
	while l:
		new_list.append(sep)
		new_list.append(l.pop())
	return new_list

def my_split_with_seps(s, seps):
	res = [s]
	for sep in seps:
		new_res = []
		for r in res:
			sp = r.split(sep)
			sp = AddSepMiddleOfElement(sp, sep)
			new_res += sp
		res = new_res
	new_res = []
	for r in res:
		if r != "":
			new_res.append(r)
	return new_res

def my_split(s, seps):
	res = []
	curr_token = ""
	is_quoted = False

	for c in s:
		if c == '"':
			if is_quoted:
				curr_token += c
				res.append(curr_token)
				curr_token = ""
			else:
				if curr_token != "":
					res.append(curr_token)
				curr_token = '"'
			is_quoted = not is_quoted
		elif c in seps and not is_quoted:
			if curr_token != "":
				res.append(curr_token)
			curr_token = ""
		else:
			curr_token += c

	if curr_token != "":
		res.append(curr_token)

	return res

def MultiIndex(list, key):
	l = []
	i = 0
	for s in list:
		if s == key:
			l.append(i)
		i = i + 1
	return l

def BracketBalance(s):
	balance = 0
	is_quoted = False

	for c in s:
		if c == '"':
			is_quoted = not is_quoted
		elif not is_quoted:
			if c in "[{":
				balance += 1
			elif c in "]}":
				balance -= 1

	return balance


def TokenizeValue(s):
	tokens = []
	token = ""
	is_quoted = False
	i = 0

	while i < len(s):
		c = s[i]

		if is_quoted:
			token += c
			if c == "\\" and i + 1 < len(s):
				i += 1
				token += s[i]
			elif c == '"':
				tokens.append(token)
				token = ""
				is_quoted = False
		else:
			if c == '"':
				if token:
					tokens.append(token)
					token = ""
				token = '"'
				is_quoted = True
			elif c in "[]{},":
				if token:
					tokens.append(token)
					token = ""
				tokens.append(c)
			elif c.isspace():
				if token:
					tokens.append(token)
					token = ""
			else:
				token += c

		i += 1

	if token:
		tokens.append(token)

	return tokens


def ParseValueTokens(tokens, parameter_table):
	def resolve_atom(atom):
		if atom in parameter_table:
			return parameter_table[atom]
		return atom

	def parse_at(pos):
		if tokens[pos] not in ("[", "{"):
			return resolve_atom(tokens[pos]), pos + 1

		close_token = "]" if tokens[pos] == "[" else "}"
		pos += 1
		result = []

		while pos < len(tokens):
			if tokens[pos] == close_token:
				return result, pos + 1

			if tokens[pos] == ",":
				pos += 1
				continue

			value, pos = parse_at(pos)
			result.append(value)

			if pos < len(tokens) and tokens[pos] == ",":
				pos += 1

		return result, pos

	value, pos = parse_at(0)
	return value


def ParseGroupValue(s, parameter_table):
	tokens = TokenizeValue(s)

	if not tokens:
		return []

	return ParseValueTokens(tokens, parameter_table)


def ToLuaValue(value):
	if isinstance(value, list):
		return "{ " + ", ".join(ToLuaValue(v) for v in value) + " }"

	return str(value)


def ResolveIndexedValue(value, indexes):
	for idx in indexes:
		if not isinstance(value, list):
			raise Exception("Invalid index")

		value = value[idx - 1]

	return value

def Replace(lines, parameter_table, keys):
	r = []
	for string in lines:
		l = split_by_quat(string)
		for s in l:
			if s[0] == '"':
				r += [s]
			else:
				tokens = my_split_with_seps(s, TOKEN_LIST)
				for key in keys:
					indices = MultiIndex(tokens, key)
					for i in indices:
						try:
							value = parameter_table[key]
							indexes = []
							end = i + 1

							while end + 2 < len(tokens) and tokens[end] == "[" and tokens[end + 2] == "]":
								indexes.append(int(tokens[end + 1]))
								end += 3

							if indexes:
								value = ResolveIndexedValue(value, indexes)

							tokens[i] = ToLuaValue(value)

							for j in range(i + 1, end):
								tokens[j] = ""
						except:
							pass

				r += tokens

	return r

def StripComment(line):
	is_quoted = False
	i = 0

	while i < len(line):
		if line[i] == '"':
			is_quoted = not is_quoted
		elif not is_quoted and line[i:i + 2] == "--":
			return line[:i]
		i += 1

	return line

def MakeParameterTable(lines, parameter_table, keys):
	start = 0
	idx = 0

	while idx < len(lines):
		line = StripComment(lines[idx].strip("\n"))
		tokens = my_split(line, TOKEN_LIST)

		if len(tokens) == 0:
			idx += 1
			continue

		if tokens[0] == "quest":
			start = idx + 1
			break

		if tokens[0] == "define":
			if tokens[1] == "group":
				name = tokens[2]

				group_text = line[line.find(name) + len(name):].strip()

				if group_text.startswith("="):
					group_text = group_text[1:].strip()

				while BracketBalance(group_text) > 0 and idx + 1 < len(lines):
					idx += 1
					group_text += "\n" + StripComment(lines[idx].strip("\n"))

				parameter_table[name] = ParseGroupValue(group_text, parameter_table)
				keys.append(name)
			else:
				if len(tokens) > 5:
					print("%d %s" % (idx + 1, "Invalid syntax"))
					print("define <name> <value>")
					print("define group <name> [<val1>, <val2>, ...]")
				else:
					value = tokens[2]

					if parameter_table.get(value, 0) != 0:
						value = parameter_table[value]

					parameter_table[tokens[1]] = value
					keys.append(tokens[1])

		idx += 1

	return start

def run(path, file_name):
	parameter_table = dict()
	keys = []

	path = path.strip("\n")
	if path == "":
		return

	if sys.version_info >= (3,):
		try:
			with open(path, "r", encoding="euc_kr") as f:
				lines = f.readlines()
		except UnicodeDecodeError:
			return False
		except Exception as e:
			print("Unexpected error in file %s : %s" % (file_name, e))
			return False
	else:
		lines = open(path).readlines()

	start = MakeParameterTable(lines, parameter_table, keys)
	if len(keys) == 0:
		return False

	lines = lines[start - 1:]
	r = Replace(lines, parameter_table, keys)
	if sys.version_info >= (3,):
		try:
			with open("pre_qc/" + file_name, "w", encoding="euc_kr") as f:
				for s in r:
					f.write(s)
		except UnicodeDecodeError:
			return False
		except Exception as e:
			print("Unexpected error in file %s : %s" % (file_name, e))
			return False
	else:
		f = open("pre_qc/" + file_name, "w")
		for s in r:
			f.write(s)

	return True

if __name__ == "__main__":
	if len(sys.argv) < 3:
		print("Usage: python pre_qc.py <input_file> <output_file>")
	else:
		run(sys.argv[1], sys.argv[2])
