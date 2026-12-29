
#!/usr/bin/env python3

import struct
import sys
import re
from pathlib import Path
from collections import Counter

def as_float(value):
	return struct.unpack(
		"<f", struct.pack("<I", value & 0xffffffff)
	)[0]

data = Path(sys.argv[1]).read_bytes()

print(f"File: {sys.argv[1]}")
print(f"Size: {len(data)} bytes")
print(f"32-bit alignment: {len(data) % 4}")
print(f"64-bit alignment: {len(data) % 8}")

print("\n=== INSTRUCTION CANDIDATES ===\n")

opcodes = Counter()

for offset in range(0, len(data) - 7, 8):
	opcode, operand = struct.unpack_from(
		"<Ii", data, offset
	)

	opcodes[opcode] += 1

	hint = ""

	if opcode == 37:
		hint = f"PUSH_FLOAT? {as_float(operand):.6g}"
	elif opcode == 30:
		hint = f"PUSH_INT? {operand}"
	elif opcode == 40:
		hint = f"CALL? -> {operand * 4:#x}"
	elif opcode == 41:
		hint = f"CALL_EXTERNAL? ID={operand}"
	elif opcode == 32:
		hint = f"FRAME? {operand}"
	elif opcode == 31:
		hint = repr(struct.pack(">I", operand & 0xffffffff))

	print(
		f"{offset:08X} "
		f"OP_{opcode:03d} "
		f"{operand:12d} "
		f"{hint}"
	)

print("\n=== OPCODE FREQUENCY ===\n")

for opcode, count in opcodes.most_common(100):
	print(f"OP_{opcode:03d}: {count}")

print("\n=== WORD-SWAPPED STRINGS ===\n")

swapped = b"".join(
	data[i:i+4][::-1]
	for i in range(0, len(data), 4)
)

for match in re.finditer(rb"[\x20-\x7e]{4,}", swapped):
	print(
		f"{match.start():08X}: "
		f"{match.group().decode('ascii')}"
	)

print("\n=== OPERAND STRING CANDIDATES ===\n")

for lane in (0, 4):
	stream = b"".join(
		data[i + lane:i + lane + 4]
		for i in range(0, len(data) - 7, 8)
	)

	for label, blob in (
		("raw", stream),
		("reversed", stream[::-1]),
		("word-swapped", b"".join(
			stream[i:i+4][::-1]
			for i in range(0, len(stream), 4)
		)),
	):
		print(f"\n--- Lane {lane}: {label} ---\n")

		for match in re.finditer(rb"[\x20-\x7e]{5,}", blob):
			print(match.group().decode("ascii"))
