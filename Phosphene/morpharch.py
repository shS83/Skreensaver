
#!/usr/bin/env python3

import argparse
import struct
import zlib
from pathlib import Path

def morph_decode(payload, name):
	key = 0

	for c in name:
		key = (
			(key << 1) ^ ord(c) ^ (key >> 7 & 1)
		) & 0xff

	result = bytearray()

	for b in payload:
		decoded = b ^ key
		result.append(decoded)

		key = (
			(key << 1) ^ decoded ^ (key >> 7 & 1)
		) & 0xff

	return bytes(result)


def morph_crc(payload):
	crc = 0

	for b in payload:
		signed = b if b < 128 else b - 256

		crc = (
			(crc << 1) ^ signed ^ (crc >> 31)
		) & 0xffffffff

	return crc

def unpack(archive, destination):
	data = archive.read_bytes()

	if data[:8] != b"PUR31.01":
		raise ValueError("Invalid archive signature")

	count = struct.unpack_from("<I", data, 8)[0]
	pos = 12
	entries = []

	for _ in range(count):
		flag, name_len = struct.unpack_from(
			"<II", data, pos
		)
		pos += 8

		name = data[pos:pos + name_len].decode("utf-8")
		pos += name_len

		offset, packed, original, checksum = (
			struct.unpack_from("<IIII", data, pos)
		)
		pos += 16

		entries.append((
			name, flag, offset,
			packed, original, checksum
		))

	print(f"\n{archive.name}: {count} files")
	print(f"Directory size: {pos} bytes\n")

	destination = destination.resolve()
	success = 0

	for name, flag, offset, packed, original, checksum in entries:

		try:
			target = (destination / name).resolve()

			if not target.is_relative_to(destination):
				raise ValueError("Unsafe path")

			if offset < pos or offset + packed > len(data):
				raise ValueError("Invalid data offset")

			payload = data[offset:offset + packed]
			payload = morph_decode(payload, name)

			if flag == 1:
				try:
					payload = zlib.decompress(payload)
				except zlib.error:
					payload = zlib.decompress(payload, -15)

			elif flag != 0:
				raise ValueError(f"Unknown flag: {flag}")

			if len(payload) != original:
				raise ValueError("Size mismatch")

			crc = morph_crc(payload)

			if crc != checksum:
				print(f"CRC warning: {name}")

			target.parent.mkdir(
				parents=True, exist_ok=True
			)
			target.write_bytes(payload)

			success += 1
			print(f"OK  {name} ({original} bytes)")

		except Exception as error:
			print(f"ERR {name}: {error}")

	print(f"\nExtracted: {success}/{count}")


def main():
	parser = argparse.ArgumentParser(
		description="OpenMorphyre PUR3 archive extractor"
	)
	parser.add_argument("archive", type=Path)
	parser.add_argument("-o", "--output", type=Path,
						default=Path("extracted"))

	args = parser.parse_args()
	unpack(args.archive, args.output)


if __name__ == "__main__":
	main()

