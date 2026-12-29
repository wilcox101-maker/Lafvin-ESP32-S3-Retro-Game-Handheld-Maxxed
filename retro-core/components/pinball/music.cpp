// Music: plays the game's own PINBALL.MID through a small synthesizer written for the kit.
// The file is a standard MIDI file with four parts: synth bass, muted guitar, vibraphone and drums. Each gets a
// simple two-oscillator FM sound (the drums: tuned thumps and noise), so it is the game's tune with a home-made
// band, not the sound of a Windows sound card. Nothing here comes from the file itself; it is read from the card.
// MIDI file layout: "Standard MIDI Files 1.0" (MIDI Manufacturers Association, RP-001).
// Copyright (C) 2026 wilcox101-maker. Licence: MIT, as the engine (see LICENSE).
#include "pch.h"
#include "pinball.h"
#include "pb.h"
#include "spacecadet.h"

namespace
{
	const int MAX_TRACKS = 16;
	const int MAX_VOICES = 14;
	const float PI2 = 6.2831853f;
	const int SINE_BITS = 10;

	struct track
	{
		uint32_t pos, end;  // Where in the file this track is read next, and where it stops
		uint32_t wait;      // Ticks until its next event
		uint8_t status;     // Running status
		bool done;
	};

	const float ATTACK = 0.006f; // Seconds
	const int CHUNK = 16;        // Samples worked out in one go (0.7 ms); notes start and stop between chunks

	enum kind : uint8_t { K_OFF, K_BASS, K_GUITAR, K_VIBES, K_PAD, K_KICK, K_TOM, K_SNARE, K_STICK, K_HAT, K_CRASH };

	struct voice
	{
		kind what;
		uint8_t channel, note;
		bool held;
		uint32_t phase, mod_phase; // The whole range is one cycle
		float freq;             // Hz, before the channel's pitch bend
		float level;            // From velocity and channel volume
		float amp, index;       // Loudness and FM depth now
		float age;              // Seconds since the note began
	};

	struct channel
	{
		uint8_t program = 0, volume = 100;
		float bend = 1.f; // Frequency factor
	};

	std::vector<uint8_t> file;
	std::vector<uint8_t> shelf[7];
	int active;
	track tracks[MAX_TRACKS];
	int track_count;
	uint32_t division = 480, tempo = 500000;
	float tick_debt;
	voice voices[MAX_VOICES];
	channel channels[16];
	float sine[1 << SINE_BITS];
	uint32_t noise_state = 0x1234567;
	float last_noise, last_snare;
	int rate = 22050;
	bool playing, enabled = true;

	uint32_t be(uint32_t pos, int bytes)
	{
		uint32_t v = 0;
		for (int i = 0; i < bytes; i++)
			v = v << 8 | file[pos + i];
		return v;
	}

	uint32_t varlen(track& t)
	{
		uint32_t v = 0;
		while (t.pos < t.end)
		{
			uint8_t b = file[t.pos++];
			v = v << 7 | (b & 0x7F);
			if (!(b & 0x80))
				break;
		}
		return v;
	}

	void rewind()
	{
		track_count = 0;
		uint32_t pos = 14;
		while (pos + 8 <= file.size() && track_count < MAX_TRACKS)
		{
			uint32_t length = be(pos + 4, 4);
			if (memcmp(&file[pos], "MTrk", 4) != 0 || pos + 8 + length > file.size())
				break;
			track& t = tracks[track_count++];
			t.pos = pos + 8;
			t.end = pos + 8 + length;
			t.status = 0;
			t.done = false;
			t.wait = varlen(t);
			pos = t.end;
		}
		tempo = 500000;
		tick_debt = 0;
		for (auto& c : channels)
			c = channel();
		for (auto& v : voices)
			v.what = K_OFF;
	}

	float noise()
	{
		noise_state ^= noise_state << 13;
		noise_state ^= noise_state >> 17;
		noise_state ^= noise_state << 5;
		return static_cast<int32_t>(noise_state) * (1.f / 2147483648.f);
	}

	float wave(float phase)
	{
		return sine[static_cast<uint32_t>(phase * (1 << SINE_BITS)) & ((1 << SINE_BITS) - 1)];
	}

	void note_off(int ch, int note)
	{
		for (auto& v : voices)
			if (v.what != K_OFF && v.channel == ch && v.note == note)
				v.held = false;
	}

	void note_on(int ch, int note, int velocity)
	{
		// A free voice, or else the quietest one
		voice* pick = &voices[0];
		for (auto& v : voices)
		{
			if (v.what == K_OFF)
			{
				pick = &v;
				break;
			}
			if (v.amp * v.level < pick->amp * pick->level)
				pick = &v;
		}
		voice& v = *pick;
		v = voice();
		v.channel = static_cast<uint8_t>(ch);
		v.note = static_cast<uint8_t>(note);
		v.held = true;
		v.level = (velocity / 127.f) * (channels[ch].volume / 127.f);
		v.freq = 440.f * powf(2.f, (note - 69) / 12.f);
		v.amp = 1.f;

		if (ch == 9)
		{
			// General MIDI drum notes
			switch (note)
			{
			case 35: case 36: v.what = K_KICK; v.index = 110.f; break; // The pitch drops from 160 Hz to 50
			case 37: v.what = K_STICK; break;
			case 38: case 40: case 39: v.what = K_SNARE; break;
			case 42: case 44: case 46: v.what = K_HAT; v.level *= 0.5f; break;
			case 49: case 55: case 57: case 51: case 52: v.what = K_CRASH; v.level *= 0.5f; break;
			case 41: case 43: case 45: case 47: case 48: case 50:
				v.what = K_TOM;
				v.freq = 80.f + (note - 41) * 12.f;
				v.index = 0.6f;
				break;
			default: v.what = K_STICK; break;
			}
			return;
		}
		// General MIDI programs by family: 8-15 chromatic percussion, 24-31 guitar, 32-39 bass
		int family = channels[ch].program / 8;
		v.what = family == 4 ? K_BASS : family == 3 ? K_GUITAR : family == 1 ? K_VIBES : K_PAD;
		v.index = v.what == K_BASS ? 3.5f : v.what == K_GUITAR ? 2.5f : v.what == K_VIBES ? 0.6f : 1.f;
	}

	void event(track& t)
	{
		uint8_t b = file[t.pos];
		if (b & 0x80)
		{
			t.status = b;
			t.pos++;
		}
		uint8_t status = t.status;
		if (status == 0xFF)
		{
			uint8_t type = file[t.pos++];
			uint32_t length = varlen(t);
			if (type == 0x51 && length == 3)
				tempo = be(t.pos, 3);
			if (type == 0x2F)
				t.done = true;
			t.pos += length;
		}
		else if (status == 0xF0 || status == 0xF7)
		{
			uint32_t length = varlen(t);
			t.pos += length;
		}
		else
		{
			int ch = status & 0x0F;
			uint8_t d1 = file[t.pos++];
			uint8_t d2 = 0;
			if ((status & 0xE0) != 0xC0)
				d2 = file[t.pos++];
			switch (status & 0xF0)
			{
			case 0x80: note_off(ch, d1); break;
			case 0x90: d2 ? note_on(ch, d1, d2) : note_off(ch, d1); break;
			case 0xB0:
				if (d1 == 7)
					channels[ch].volume = d2;
				if (d1 == 123 || d1 == 120)
					for (auto& v : voices)
						if (v.channel == ch)
							v.held = false;
				break;
			case 0xC0: channels[ch].program = d1; break;
			case 0xE0:
				// The usual bend range of two semitones each way
				channels[ch].bend = powf(2.f, ((d1 | d2 << 7) - 8192) / 8192.f * 2.f / 12.f);
				break;
			}
		}
		if (t.pos >= t.end)
			t.done = true;
		if (!t.done)
			t.wait = varlen(t);
	}

	// Moves the tune on by one tick
	void tick()
	{
		bool any = false;
		for (int i = 0; i < track_count; i++)
		{
			track& t = tracks[i];
			while (!t.done && t.wait == 0)
				event(t);
			if (!t.done)
			{
				t.wait--;
				any = true;
			}
		}
		if (!any)
			rewind(); // The tune goes round
	}

	// What is left after "x" of a decay that runs at 1 a unit: exp(-x) for the small steps used here
	float left(float x)
	{
		return 1.f - x + x * x * 0.5f;
	}

	uint32_t step_of(float cycles)
	{
		return static_cast<uint32_t>(cycles * 4294967296.f);
	}

	// Adds "count" samples (CHUNK at most) of one voice to "out". Loudness, FM depth and pitch are worked out once a
	// call; the first two are drawn as straight lines across it, so the loops only look up and add. Working all of
	// it out for every sample took most of the time this engine used (Skulduggery: 86% busy on the kit)
	void render(voice& v, float* out, int count, float dt)
	{
		const float span = count * dt;
		const float amp0 = v.amp, index0 = v.index, age0 = v.age;
		float f = v.freq * channels[v.channel].bend;
		float gain0 = v.level, gain1 = v.level;
		float mod = 0; // The modulator's pitch, as a multiple of the note's; 0 for the drums
		v.age += span;
		switch (v.what)
		{
		case K_BASS:
			// A growl that mellows: modulator at the note's own pitch, depth falling away. The note dies down
			// while held and lets go over a tenth of a second, as a General MIDI synth bass does
			v.index = 0.8f + (v.index - 0.8f) * left(span * 12.f);
			v.amp *= left(span * (v.held ? 3.5f : 22.f));
			mod = 1.f;
			gain0 *= 0.9f;
			gain1 *= 0.9f;
			break;
		case K_GUITAR:
			// Plucked and damped. It keeps some of its overtones to the end: left to fade to a pure tone,
			// the high notes of the tune came out as plinks
			v.index = 0.9f + (v.index - 0.9f) * left(span * 25.f);
			v.amp *= left(span * (v.held ? 14.f : 30.f));
			mod = 1.f;
			gain0 *= 1.1f;
			gain1 *= 1.1f;
			break;
		case K_VIBES:
			// A bar struck: modulator four times up for the ring, which is gone in a tenth of a second and
			// leaves a nearly pure note, a slow wobble, a long fade
			v.index *= left(span * 14.f);
			v.amp *= left(span * (v.held ? 2.5f : 8.f));
			mod = 4.f;
			gain0 *= 0.8f + 0.2f * wave(age0 * 5.f);
			gain1 *= 0.8f + 0.2f * wave(v.age * 5.f);
			break;
		case K_PAD:
			v.amp = v.held ? v.amp : std::max(v.amp - span * 8.f, 0.f);
			mod = 1.f;
			gain0 *= 0.6f;
			gain1 *= 0.6f;
			break;
		case K_KICK:
			f = 50.f + v.index;
			v.index *= left(span * 35.f);
			v.amp *= left(span * 14.f);
			gain0 *= 1.3f;
			gain1 *= 1.3f;
			break;
		case K_TOM:
			f = v.freq * (1.f + v.index);
			v.index *= left(span * 25.f);
			v.amp *= left(span * 10.f);
			break;
		case K_SNARE:
			f = 185.f;
			v.amp *= left(span * 18.f);
			break;
		case K_STICK:
			f = 1700.f;
			v.amp *= left(span * 70.f);
			break;
		case K_HAT:
			v.amp *= left(span * 55.f);
			break;
		case K_CRASH:
			v.amp *= left(span * 4.f);
			break;
		default:
			return;
		}
		// The pitched parts come in over a few thousandths of a second instead of with a click
		if (v.what <= K_PAD)
		{
			gain0 *= std::min(age0 * (1.f / ATTACK), 1.f);
			gain1 *= std::min(v.age * (1.f / ATTACK), 1.f);
		}
		float gain = gain0 * amp0;
		const float gain_step = (gain1 * v.amp - gain) / count;
		const uint32_t step = step_of(f * dt);
		uint32_t phase = v.phase;

		if (mod > 0)
		{
			// Places in the sine table with 8 bits of fraction
			const float scale = (256 << SINE_BITS) / PI2;
			float depth = index0 * scale;
			const float depth_step = (v.index * scale - depth) / count;
			const uint32_t mod_step = step * static_cast<uint32_t>(mod);
			uint32_t mod_phase = v.mod_phase;
			for (int n = 0; n < count; n++)
			{
				mod_phase += mod_step;
				int push = static_cast<int>(depth * sine[mod_phase >> (32 - SINE_BITS)]);
				int place = (static_cast<int>(phase >> (24 - SINE_BITS)) + push) >> 8;
				out[n] += gain * sine[place & ((1 << SINE_BITS) - 1)];
				phase += step;
				gain += gain_step;
				depth += depth_step;
			}
			v.mod_phase = mod_phase;
		}
		else if (v.what == K_KICK || v.what == K_TOM)
		{
			for (int n = 0; n < count; n++)
			{
				out[n] += gain * sine[phase >> (32 - SINE_BITS)];
				phase += step;
				gain += gain_step;
			}
		}
		else if (v.what == K_SNARE)
		{
			// Noise with the top taken off, over the drum's own note
			for (int n = 0; n < count; n++)
			{
				float hiss = noise();
				out[n] += gain * ((hiss + last_snare) * 0.3f + sine[phase >> (32 - SINE_BITS)] * 0.5f);
				last_snare = hiss;
				phase += step;
				gain += gain_step;
			}
		}
		else if (v.what == K_STICK)
		{
			for (int n = 0; n < count; n++)
			{
				out[n] += gain * (sine[phase >> (32 - SINE_BITS)] * 0.6f + noise() * 0.2f);
				phase += step;
				gain += gain_step;
			}
		}
		else
		{
			// Hat and crash: noise with the low part taken out
			for (int n = 0; n < count; n++)
			{
				float hiss = noise();
				out[n] += gain * (hiss - last_noise) * 0.6f;
				last_noise = hiss;
				gain += gain_step;
			}
		}
		v.phase = phase;
		if (v.amp < 0.002f)
			v.what = K_OFF;
	}
}

void pin_music_rate(int sample_rate)
{
	rate = sample_rate;
}

bool pin_has_music(void)
{
	return !file.empty();
}

void pin_music_enable(bool on)
{
	enabled = on;
	if (!on)
		for (auto& v : voices)
			v.what = K_OFF;
}

// Adds the music to samples that already hold the sound effects
void pin_music_mix(int16_t* out, int count)
{
	if (!playing || !enabled || file.empty())
		return;
	const float dt = 1.f / rate;
	for (int done = 0; done < count;)
	{
		const int part = std::min(count - done, CHUNK);
		tick_debt += part * (division * 1e6f / (static_cast<float>(tempo) * rate));
		while (tick_debt >= 1.f)
		{
			tick_debt -= 1.f;
			tick();
		}
		float sum[CHUNK] = {};
		for (auto& v : voices)
			if (v.what != K_OFF)
				render(v, sum, part, dt);
		// Under the sound effects
		for (int n = 0; n < part; n++)
		{
			int sample = out[done + n] + static_cast<int>(sum[n] * 5000.f);
			out[done + n] = static_cast<int16_t>(sample > 32767 ? 32767 : sample < -32768 ? -32768 : sample);
		}
		done += part;
	}
}

// Reads one MIDI file into "into"; leaves it empty if the file is missing or is not one this player can use
static void load_tune(const char* name, std::vector<uint8_t>& into)
{
	into.clear();
	auto path = pinball::make_path_name(name);
	auto handle = fopen(path.c_str(), "rb");
	if (!handle)
		return;
	fseek(handle, 0, SEEK_END);
	long size = ftell(handle);
	fseek(handle, 0, SEEK_SET);
	if (size > 14 && size < 1024 * 1024)
	{
		into.resize(size);
		if (fread(into.data(), 1, size, handle) != static_cast<size_t>(size) || memcmp(into.data(), "MThd", 4) != 0
			|| (into[12] & 0x80) || (into[12] == 0 && into[13] == 0))
			into.clear();
	}
	fclose(handle);
}

int midi::music_init()
{
	for (int i = 0; i < 1 << SINE_BITS; i++)
		sine[i] = sinf(i * PI2 / (1 << SINE_BITS));

	// Full Tilt! keeps a table's tunes in its SOUND folder: TABA1-3 for Space Cadet (the table's own, one for a
	// mission, one for multiball), TABC1-7 for Dragon's Keep and TABB1-6 for Skulduggery (one a mode).
	// "file" is the tune being played; the others wait in "shelf", whose slot for the playing tune is empty.
	active = 0;
	for (auto& tune : shelf)
		tune.clear();
	if (pb::FullTiltMode || pb::FullTiltTable)
	{
		char name[] = "SOUND/TABA1.MID";
		name[9] = pb::FullTiltTable == 1 ? 'C' : pb::FullTiltTable == 2 ? 'B' : 'A';
		int tunes = pb::FullTiltTable ? 7 : 3;
		for (int n = 0; n < tunes; n++)
		{
			name[10] = static_cast<char>('1' + n);
			load_tune(name, n == 0 ? file : shelf[n]);
		}
	}
	else
		load_tune("PINBALL.MID", file);
	if (file.empty())
		return 0;
	division = be(12, 2);
	rewind();
	return 1;
}

// Changes to a tune by its number, from 1 (SpaceCadetPinball's midi::play_track). Nothing happens if the game has
// no tunes beyond its one, as with the Windows table, or if the tune is already playing and "replay" is false.
// A tune the SOUND folder lacks is replaced by tune 1, as Full Tilt!'s own tables do when they load their music.
int midi::play_track(int number, bool replay)
{
	int wanted = number - 1;
	if (wanted < 0 || wanted >= static_cast<int>(sizeof shelf / sizeof shelf[0]) || file.empty())
		return 0;
	if (wanted != active && shelf[wanted].empty())
	{
		if (!pb::FullTiltTable)
			return 0;
		wanted = 0;
		if (active != 0 && shelf[0].empty())
			return 0;
	}
	if (wanted == active && !replay)
		return 0;
	if (wanted != active)
	{
		file.swap(shelf[active]);
		file.swap(shelf[wanted]);
		active = wanted;
		division = be(12, 2);
	}
	rewind();
	return 1;
}

int midi::play_pb_theme()
{
	if (file.empty())
		return 0;
	rewind();
	playing = true;
	return 1;
}

int midi::music_stop()
{
	playing = false;
	for (auto& v : voices)
		v.what = K_OFF;
	return 1;
}

void midi::music_shutdown()
{
	music_stop();
	file.clear();
}
