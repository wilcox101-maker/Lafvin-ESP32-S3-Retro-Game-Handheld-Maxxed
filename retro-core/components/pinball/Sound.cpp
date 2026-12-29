// Sound effects: reads the game's WAV files and mixes the ones playing into one mono stream.
// Replaces the Nintendo DS port's Sound.cpp (which used the DS sound hardware and dr_wav).
// Copyright (C) 2026 wilcox101-maker. Licence: MIT, as the engine (see LICENSE).
#include "pch.h"
#include "Sound.h"
#include "spacecadet.h"

int Sound::num_channels;
bool Sound::enabled_flag = false;
int* Sound::TimeStamps = nullptr;

// Kept in front of each loaded sound's samples
struct wave_info
{
	uint32_t count; // Samples
	uint32_t rate;  // Samples a second
	uint32_t bits;  // 8 (unsigned) or 16 (signed)
	uint32_t magic;
};
static const uint32_t WAVE_MAGIC = 0x57415645;

struct voice
{
	const wave_info* wave;
	uint32_t pos;  // Sample position, 16.16 fixed point (the longest file is under 3 s at 22050 Hz)
	uint32_t step; // Added for each output sample
};
static const int MAX_VOICES = 16;
static voice voices[MAX_VOICES];
static int out_rate = 22050;
static int waves_loaded;

void pin_sound_rate(int rate)
{
	out_rate = rate;
}

bool pin_has_sound(void)
{
	return waves_loaded > 0;
}

bool Sound::Init(int channels, bool enableFlag)
{
	SetChannels(channels);
	Enable(enableFlag);
	return true;
}

void Sound::Enable(bool enableFlag)
{
	enabled_flag = enableFlag;
}

void Sound::Activate()
{
}

void Sound::Deactivate()
{
}

void Sound::Close()
{
	delete[] TimeStamps;
	TimeStamps = nullptr;
	memset(voices, 0, sizeof voices);
}

void Sound::PlaySound(s16* wavePtr, int time, int size, int samplerate)
{
	if (!wavePtr || !enabled_flag)
		return;
	auto wave = reinterpret_cast<const wave_info*>(wavePtr) - 1;
	if (wave->magic != WAVE_MAGIC || !wave->count)
		return;

	// A free voice, or else the one that started longest ago
	int pick = 0;
	for (int i = 0; i < num_channels; i++)
	{
		if (!voices[i].wave)
		{
			pick = i;
			break;
		}
		if (TimeStamps[i] < TimeStamps[pick])
			pick = i;
	}
	voices[pick].wave = wave;
	voices[pick].pos = 0;
	voices[pick].step = static_cast<uint32_t>((static_cast<uint64_t>(wave->rate) << 16) / out_rate);
	TimeStamps[pick] = time;
}

void pin_music_mix(int16_t* out, int count);

void pin_audio(int16_t* out, int count)
{
	// A voice at a time over a short stretch: most of the voices are silent most of the time
	const int CHUNK = 64;
	for (int done = 0; done < count; done += CHUNK)
	{
		const int part = std::min(count - done, CHUNK);
		int sum[CHUNK] = {};
		for (auto& v : voices)
		{
			if (!v.wave)
				continue;
			const uint32_t length = v.wave->count, step = v.step;
			const bool bytes = v.wave->bits == 8;
			auto small = reinterpret_cast<const uint8_t*>(v.wave + 1);
			auto large = reinterpret_cast<const int16_t*>(v.wave + 1);
			auto pos = v.pos;
			int n = 0;
			for (; n < part && (pos >> 16) < length; n++, pos += step)
				sum[n] += bytes ? (small[pos >> 16] - 128) * 256 : large[pos >> 16];
			v.pos = pos;
			if (n < part)
				v.wave = nullptr;
		}
		// Half level leaves room for two loud sounds at once
		for (int n = 0; n < part; n++)
		{
			int half = sum[n] / 2;
			out[done + n] = static_cast<int16_t>(half > 32767 ? 32767 : half < -32768 ? -32768 : half);
		}
	}
	pin_music_mix(out, count);
}

static uint32_t rd32(const uint8_t* p)
{
	return p[0] | p[1] << 8 | p[2] << 16 | static_cast<uint32_t>(p[3]) << 24;
}

// A RIFF WAVE file with plain PCM, 8 or 16 bit. Two channels are mixed to one.
s16* Sound::LoadWaveFile(const std::string& lpName)
{
	auto file = fopen(lpName.c_str(), "rb");
	if (!file)
		return nullptr;

	uint8_t head[12], chunk[8], fmt[16];
	wave_info info{};
	uint32_t channels = 0;
	uint8_t* block = nullptr;
	if (fread(head, 1, 12, file) == 12 && !memcmp(head, "RIFF", 4) && !memcmp(head + 8, "WAVE", 4))
	{
		while (fread(chunk, 1, 8, file) == 8)
		{
			uint32_t size = rd32(chunk + 4);
			if (!memcmp(chunk, "fmt ", 4) && size >= 16)
			{
				if (fread(fmt, 1, 16, file) != 16)
					break;
				bool pcm = (fmt[0] | fmt[1] << 8) == 1;
				channels = fmt[2] | fmt[3] << 8;
				info.rate = rd32(fmt + 4);
				info.bits = fmt[14] | fmt[15] << 8;
				if (!pcm || channels < 1 || channels > 2 || (info.bits != 8 && info.bits != 16) || !info.rate)
					break;
				fseek(file, static_cast<long>(size - 16 + (size & 1)), SEEK_CUR);
			}
			else if (!memcmp(chunk, "data", 4) && channels)
			{
				uint32_t bytesPerFrame = channels * info.bits / 8;
				uint32_t frames = size / bytesPerFrame;
				if (frames > 0xFFFF) // The 16.16 play position; the game's files are far shorter
					frames = 0xFFFF;
				block = new uint8_t[sizeof(wave_info) + frames * bytesPerFrame];
				auto data = block + sizeof(wave_info);
				frames = static_cast<uint32_t>(fread(data, bytesPerFrame, frames, file));
				if (channels == 2)
				{
					for (uint32_t i = 0; i < frames; i++)
					{
						if (info.bits == 8)
							data[i] = static_cast<uint8_t>((data[i * 2] + data[i * 2 + 1]) / 2);
						else
						{
							auto p = reinterpret_cast<int16_t*>(data);
							p[i] = static_cast<int16_t>((p[i * 2] + p[i * 2 + 1]) / 2);
						}
					}
				}
				info.count = frames;
				info.magic = WAVE_MAGIC;
				memcpy(block, &info, sizeof info);
				waves_loaded++;
				break;
			}
			else
				fseek(file, static_cast<long>(size + (size & 1)), SEEK_CUR);
		}
	}
	fclose(file);
	return block ? reinterpret_cast<s16*>(block + sizeof(wave_info)) : nullptr;
}

void Sound::FreeSound(s16* wave)
{
	if (!wave)
		return;
	for (auto& v : voices)
		if (v.wave && reinterpret_cast<const s16*>(v.wave + 1) == wave)
			v.wave = nullptr;
	delete[] (reinterpret_cast<uint8_t*>(wave) - sizeof(wave_info));
}

void Sound::SetChannels(int channels)
{
	if (channels <= 0)
		channels = 8;
	if (channels > MAX_VOICES)
		channels = MAX_VOICES;

	num_channels = channels;
	delete[] TimeStamps;
	TimeStamps = new int[num_channels]();
}
