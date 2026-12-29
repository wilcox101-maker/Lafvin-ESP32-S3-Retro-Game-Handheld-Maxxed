// String table reader for Full Tilt! table programs (see ft_text.h).
// File layout: the resource table of the "New Executable" format, as Microsoft documents it ("Executable-File
// Header Format", Windows 3.1 SDK): string blocks are resource type 0x8006, each block holds 16 strings, every
// string a length byte followed by its characters. Checked against the two table programs: 133 strings each way.
// Copyright (C) 2026 wilcox101-maker. Licence: MIT, as the engine (see LICENSE).
#include "pch.h"
#include "ft_text.h"

#include <map>

static std::map<int, std::string> strings;
static char buffer[2][256];
static int slot;

static unsigned rd16(FILE* f)
{
	unsigned char b[2] = {0, 0};
	fread(b, 1, 2, f);
	return b[0] | (b[1] << 8);
}

int ft_text::load(const std::string& exePath)
{
	strings.clear();
	FILE* f = fopen(exePath.c_str(), "rb");
	if (!f)
		return 0;

	fseek(f, 0x3c, SEEK_SET);
	long header = rd16(f);
	header |= static_cast<long>(rd16(f)) << 16;
	fseek(f, header, SEEK_SET);
	if (rd16(f) != 0x454e) // "NE"
	{
		fclose(f);
		return 0;
	}
	fseek(f, header + 0x24, SEEK_SET);
	long table = header + rd16(f);
	fseek(f, table, SEEK_SET);
	unsigned shift = rd16(f);
	long pos = table + 2;
	for (int guard = 0; guard < 64 && shift < 16; guard++)
	{
		fseek(f, pos, SEEK_SET);
		unsigned type = rd16(f), count = rd16(f);
		if (type == 0 || feof(f))
			break;
		pos += 8;
		for (unsigned i = 0; i < count; i++, pos += 12)
		{
			if (type != 0x8006)
				continue;
			fseek(f, pos, SEEK_SET);
			long offset = static_cast<long>(rd16(f)) << shift;
			rd16(f);
			rd16(f);
			int first = (static_cast<int>(rd16(f) & 0x7fff) - 1) * 16;
			fseek(f, offset, SEEK_SET);
			for (int k = 0; k < 16; k++)
			{
				int length = fgetc(f);
				if (length == EOF)
					break;
				std::string text(static_cast<size_t>(length), ' ');
				if (length && fread(&text[0], 1, length, f) != static_cast<size_t>(length))
					break;
				if (length)
					strings[first + k] = text;
			}
		}
	}
	fclose(f);
	return static_cast<int>(strings.size());
}

void ft_text::unload()
{
	strings.clear();
}

const char* ft_text::get(int id, long number)
{
	char* out = buffer[slot];
	slot ^= 1;
	out[0] = 0;
	auto it = strings.find(id);
	if (it == strings.end())
		return out;
	const std::string& text = it->second;
	// The file's text is never used as a printf format: the one "%ld" is filled in by hand
	auto mark = text.find("%ld");
	if (mark == std::string::npos)
		snprintf(out, sizeof buffer[0], "%s", text.c_str());
	else
		snprintf(out, sizeof buffer[0], "%s%ld%s", text.substr(0, mark).c_str(), number, text.substr(mark + 3).c_str());
	return out;
}
