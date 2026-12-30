// The rules of Skulduggery, the pirate table of Full Tilt! Pinball.
//
// How this was made: the table's own program was read (never run) to learn what each target, lane and hole does, and
// the rules were then written afresh here for this engine. The table's pictures, sounds and words are not in this
// file or anywhere in the repository: they come from the player's own PIRATES.DAT, SOUND folder and PIRATES.EXE.
// Point values and timings are the table's, as game facts.
//
// Words used below: the eleven drop targets spell the table's name, one "letter" each; spelling it starts the
// waiting "quest", one of eight timed modes. The quest target picks another one. Two holes and a lock lane start
// the two multiball modes.
//
// Copyright (C) 2026 wilcox101-maker. Licence: MIT, as the engine (see LICENSE).
#include "pch.h"
#include "ft_pirates.h"
#include "saved_state.h"

#include "ft_text.h"
#include "pb.h"
#include "score.h"
#include "pinball.h"
#include "TBall.h"
#include "TFullTilt.h"
#include "TLight.h"
#include "TLightGroup.h"
#include "TLightRollover.h"
#include "TPinballTable.h"
#include "TPlunger.h"
#include "TPopupTarget.h"
#include "TSink.h"
#include "TSoloTarget.h"
#include "TSound.h"
#include "TTextBox.h"
#include "TTimer.h"

namespace
{
	// ---- what the engine's parts are told (the engine's own message numbers, named) ----
	enum : int
	{
		LiteSetOff = 0, LiteSetOn = 1, LiteFlash = 7, LiteOnFor = 9, LiteResetFlasher = 14, LiteFlashThenOn = 15,
		LiteFlashThenOff = 16, LiteOn = 19, LiteOff = 20,
		GroupRotate = 24, GroupLightOn = 35, GroupLightOff = 36, GroupCountOn = 37,
		GroupNextOn = 41, GroupNotifyIn = 43, GroupLightFirst = 45,
		TargetDown = 49, TargetUp = 50,
		KickoutFire = 55, SinkFire = 56, TimerStart = 59,
		TiltLock = 1011, TiltUnlock = 1012, PlungerFeed = 1015, PlungerServe = 1016, PlungerAddBall = 1018,
		NextPlayer = 1021, GameOver = 1022, Reset = 1024,
	};

	// ---- what the parts report (control::handler codes) ----
	enum : int
	{
		FlipperPressed = 1, HoleCaught = 57, TimeUp = 60, Notify = 61, Hit = 63,
		RampEntered = 84, PlungerFired = 1005,
		LeadLost = 77, // sent by the rules themselves: another part has scored since this one
	};

	// ---- what a mode is told ----
	enum mode_event : int
	{
		Begin = 79, // the mode has just been chosen
		ShowText = 80, // put the mode's standing message back on the display
		Expired = 82, // the mode is over
		BallLost = 83,
	};

	enum game_mode : int
	{
		ModeNone = 0, ModeGameOver = 1, ModePlay = 2, ModeSkillShot = 3,
		// the eight quests
		ModeAttack = 4, ModeBermuda = 5, ModeStorm = 6, ModeTavern = 7, ModeTreasureHunt = 8, ModeMutiny = 9,
		ModeSwordFight = 10, ModeLoot = 11,
		ModeLavaBall = 12, ModeJailBreak = 13, ModeBonus = 16, ModeTilt = 17,
	};

	typedef void (*part_rule)(int code, TPinballComponent* part);

	struct link
	{
		const char* Name;
		part_rule Rule;
		int Scores[12];
		TPinballComponent* Part;
	};

	TPinballTable* T;
	TTextBox* Box;
	TLight* Li[800]; // v_lite1 .. v_lite779
	TLight* Ml[128]; // v_mlite44 .. v_mlite110: lights under the map
	TSound* Wave[100];
	TPinballComponent* LastScorer;

	// parts that the rules talk to by name
#define PIRATE_PARTS(X) \
	X(drain) X(s_launcher1) X(s_oneway3) X(s_oneway12) X(a_bump1) X(a_bump2) \
	X(a_drop5) X(a_drop6) X(a_drop7) X(a_drop8) X(a_drop9) X(a_drop10) X(a_drop11) X(a_drop12) \
	X(a_drop13) X(a_drop14) X(a_drop15) \
	X(a_spot4) X(a_spot5) X(a_spot6) X(a_spot8) X(a_spot9) X(a_spot10) X(a_spot11) \
	X(a_sink4) X(a_sink5) X(a_sink6) X(a_sink7) X(a_sink8) X(a_sink9) X(a_sink12) X(a_sink14) X(a_sink15) \
	X(a_sink17) X(a_kick1) X(a_kick2) X(s_bwal610) X(a_kout1) X(a_kout2) \
	X(s_magnet1) X(s_magnet2) X(s_magnet3) X(s_magnet4) X(s_magnet5) X(s_magnet6) \
	X(a_blocc) X(a_bloce) X(a_blocf) X(a_blocg) X(a_cannon) X(s_trip3) X(s_trip8) X(a_roll6) \
	X(a_flip1) X(a_flip2) X(a_flip3) X(a_flip4) X(mode_timer) X(light_sweeps) \
	X(coin_light_group) X(special_treasure_light_group) X(map_piece_light_group) X(fathom_light_group) \
	X(lane_winds_light_group) X(island_lane_top_light_group) X(island_lane_bottom_light_group) \
	X(left_island_light_group) X(right_wind_light_group) X(left_orbit_light_group) X(right_orbit_light_group) \
	X(south_wind_light_group) X(east_wind_1_light_group) X(east_wind_2_light_group) X(west_wind_light_group) \
	X(left_island_combo_light_group) X(right_island_combo_light_group) X(left_orbit_combo_light_group) \
	X(right_orbit_combo_light_group) X(bermuda_light_group)
#define X(name) TPinballComponent* name;
	PIRATE_PARTS(X)
#undef X

	// ---- the state the rules keep besides what the lights and parts remember per player ----
	int Mode; // game_mode
	int Multiplier; // every score is multiplied by this
	int SaverState; // ball saver at the launcher: 3 = lit, 2 and 1 = just left the lane, 0 = off
	int DrainState; // what the drain's timer has to do
	int EndOfBall; // 1 or 2 while the last ball's bonus is counted (2: the table was tilted)
	int Step, Step2; // two counters that every quest uses in its own way
	int NoHeldBall; // the quest began without a ball waiting in the upper hole
	int LettersHit; // drop targets hit this ball, for the bonus
	int LockedBalls;
	int ChestStep, CoinsBuried, BuriedTreasure[2], BuriedBonus, BuriedJackpot, BuriedExtraBall;
	int TreasureSpent; // the loot quest has paid out the coins and treasures
	int BermudaPattern;
	int StormNeeds, StormPays;
	int BonusFast, BonusStep, BonusTotal;

	// The eight quests in the order of their lights (v_lite552 to v_lite559)
	const int QuestMode[8] = {
		ModeAttack, ModeTreasureHunt, ModeTavern, ModeBermuda, ModeStorm, ModeMutiny, ModeSwordFight, ModeLoot,
	};

	// ---- small helpers ----
	// A part by its name in the table file; quiet when the table has none (the light numbers have gaps)
	TPinballComponent* find(const char* name)
	{
		for (auto component : T->ComponentList)
			if (component->GroupName && !strcmp(component->GroupName, name))
				return component;
		return nullptr;
	}

	int tell(TPinballComponent* part, int code, float value = 0.0f)
	{
		return part ? part->Message(code, value) : 0;
	}

	bool lit(TLight* l)
	{
		return l && (l->BmpIndex1 || l->FlasherFlag2 || l->FlasherActive);
	}
	bool lit(int n) { return lit(Li[n]); }

	bool steady(int n) { return Li[n] && Li[n]->BmpIndex1; }

	bool flashing(TLight* l)
	{
		return l && l->FlasherActive;
	}
	bool flashing(int n) { return flashing(Li[n]); }

	void flash(int n, float time = -1.0f) { tell(Li[n], LiteFlash, time); }
	void on(int n) { tell(Li[n], LiteOn); }
	void off(int n) { tell(Li[n], LiteOff); }
	void flash_then_on(int n, float time = 1.0f) { tell(Li[n], LiteFlashThenOn, time); }
	void flash_then_off(int n, float time = 1.0f) { tell(Li[n], LiteFlashThenOff, time); }
	int dummy_note;
	int& note(int n) { return Li[n] ? Li[n]->MessageField : dummy_note; } // a light's per-player memory
	int& note(TPinballComponent* part) { return part ? part->MessageField : dummy_note; }

	void group_all(TPinballComponent* part, int code, float value = 0.0f)
	{
		auto grp = dynamic_cast<TLightGroup*>(part);
		if (grp)
			for (auto light : grp->List)
				light->Message(code, value);
	}

	int count_on(TPinballComponent* grp)
	{
		return tell(grp, GroupCountOn);
	}

	int size_of(TPinballComponent* part)
	{
		auto grp = dynamic_cast<TLightGroup*>(part);
		return grp ? static_cast<int>(grp->List.size()) : 0;
	}

	void enable(TPinballComponent* part, bool yes)
	{
		if (part)
			part->ActiveFlag = yes;
	}

	void switch_on(TPinballComponent* part, bool yes)
	{
		tell(part, yes ? FtPartOn : FtPartOff);
	}

	// A wall with several shapes: put shape "state" in place (-1: no wall)
	void wall(TPinballComponent* part, int state)
	{
		tell(part, FtBlockerSetState, static_cast<float>(state));
	}

	void sound(int n)
	{
		if (n >= 0 && n < 100 && Wave[n] && !T->TiltLockFlag)
			Wave[n]->Play();
	}

	int dice(int sides)
	{
		return static_cast<int>(RandFloat() * sides) % sides;
	}

	void say(int id, float time = 2.0f, long number = 0)
	{
		const char* text = ft_text::get(id, number);
#ifdef FT_TRACE
		fprintf(stderr, "    say %d \"%s\"\n", id, text);
#endif
		if (Box && text[0])
			Box->Display(text, time);
	}

	// The original shows small pictures in the message box (coins, map pieces, the ship): they are the characters
	// of a second font in the table file, so a picture is a short text. False if the table file has no such font.
	bool picture(const char* which, float time)
	{
		if (!Box || !score::pic_fontp || !which[0])
			return false;
		Box->Display(which, time, true);
		return true;
	}

	// The multiplier's picture: the anchor alone, or with the depth reached
	const char* fathoms(int count)
	{
		static const char* const shown[7] = {":", ":=<", ":><", ":?<", ":@<", ":A<", ":B<"};
		return shown[std::max(0, std::min(count, 6))];
	}

	void clear_text()
	{
		if (Box)
			Box->Clear();
	}

	// The original stops what is playing and starts the tune from its beginning, the same tune included
	void music(int track)
	{
		ft_pirates::music_wanted = track;
		midi::play_track(track, true);
	}

	int& balls() { return T->MultiballCount; }

	// ---- scoring ----
	int& jackpot() { return T->ScoreSpecial2; }

	link* link_of(TPinballComponent* part);

	// The part that scored last keeps its "combo" lights until another part scores
	void scorer(TPinballComponent* part)
	{
		if (LastScorer == part)
			return;
		auto old = LastScorer;
		LastScorer = part;
		auto l = link_of(old);
		if (l)
			l->Rule(LeadLost, old);
	}

	int award(TPinballComponent* part, int points)
	{
		scorer(part);
		int total = points * Multiplier;
		T->ScoreMultiplier = 0;
		T->AddScore(total);
		return total;
	}

	int award_plain(TPinballComponent* part, int points)
	{
		scorer(part);
		T->ScoreMultiplier = 0;
		T->AddScore(points);
		return points;
	}

	int step_score(TPinballComponent* part, int step)
	{
		auto l = link_of(part);
		return l && step >= 0 && step < 12 ? l->Scores[step] : 0;
	}

	int award_step(TPinballComponent* part, int step)
	{
		return award(part, step_score(part, step));
	}

	void raise_jackpot(int points)
	{
		jackpot() = std::min(jackpot() + points, 10000000);
	}

	void award_jackpot(bool loud = true)
	{
		if (loud)
			sound(85);
		picture("G", 2.0f);
		award_plain(nullptr, jackpot());
	}

	void extra_ball(bool announce = true)
	{
		sound(0);
		T->ExtraBalls = 1;
		if (announce)
			say(3014);
	}

	void mission(int code, TPinballComponent* part);

	void start_mode(int mode)
	{
		Mode = mode;
		mission(Begin, nullptr);
	}

	void start_quest(int mode)
	{
		flash(606); // "a quest is running"
		if (mode == ModeSwordFight)
			note(a_spot8) = 0;
		{
			// only these four show a picture as they start
			const char* shown = mode == ModeAttack ? "H" : mode == ModeBermuda ? "J" : mode == ModeTavern ? "333" : mode == ModeTreasureHunt ? "I" : nullptr;
			if (shown)
				picture(shown, mode == ModeAttack ? 1.0f : 2.0f);
		}
		start_mode(mode);
	}

	void start_plain(int mode) // play or skill shot
	{
		off(606);
		start_mode(mode);
	}

	// ---- the upper hole gives the ball back ----
	void upper_hole_fire(float delay = -1.0f)
	{
		tell(a_sink8, SinkFire, delay);
	}

	// A ball that fell into a hideaway comes back from the upper hole, or during a quest from any hideaway
	void return_ball()
	{
		if (Mode == ModePlay)
		{
			upper_hole_fire();
			return;
		}
		TPinballComponent* from[3] = {a_sink17, a_sink15, a_sink14};
		tell(from[dice(3)], SinkFire, -1.0f);
	}

	// ---- coins, crew lights, treasures, map pieces ----
	void coin()
	{
		static const int worth[8] = {0, 50000, 100000, 200000, 400000, 800000, 1600000, 1600000};
		tell(coin_light_group, GroupNextOn);
		int coins = std::min(count_on(coin_light_group), 7);
		say(3003, 2.0f, award(nullptr, worth[coins]));
		picture("D", 2.0f);
		sound(84);
	}

	// Four lights in a row that either show a set of bits or go out together
	void row_out(int first, int step, bool with_flash, TPinballComponent* memory)
	{
		if (with_flash)
			note(memory) = 0;
		for (int i = 0; i < 4; i++)
			tell(Li[first + i * step], with_flash ? LiteFlashThenOff : LiteOff, 1.0f);
	}

	void row_show(int first, int step, int bits)
	{
		for (int i = 0; i < 4; i++)
			tell(Li[first + i * step], bits & (1 << i) ? LiteOn : LiteOff);
	}

	// the hideaway lights 524 to 527 (their bits live in light 524)
	void hideaways_out(bool with_flash) { row_out(524, 1, with_flash, Li[524]); }
	void hideaways_show() { row_show(524, 1, note(524)); }
	// the parrot and volcano targets, lights 551 down to 548 (their bits live in the first target)
	void swords_out(bool with_flash) { row_out(551, -1, with_flash, a_spot11); }
	void swords_show() { row_show(551, -1, note(a_spot11)); }

	void hideaway_check()
	{
		if ((note(524) & 15) != 15)
			return;
		hideaways_out(true);
		coin();
	}

	void mystery_ready()
	{
		say(3059);
		flash_then_on(529);
	}

	int pick_quest();

	bool map_piece()
	{
		tell(map_piece_light_group, GroupNextOn);
		note(607)++;
		picture("C", 2.0f);
		say(3015);
		award(nullptr, 1000000);
		sound(83);
		if (count_on(map_piece_light_group) == size_of(map_piece_light_group) && Mode == ModePlay)
			pick_quest();
		return true;
	}

	// The six special treasures, in the order of lights 571 to 576
	void special_treasure(int which)
	{
		note(special_treasure_light_group)++;
		which = std::max(0, std::min(which, 5));
		say(3019 + which);
		flash_then_on(571 + which);
		award(nullptr, 1500000);
		sound(84);
	}

	void next_special_treasure()
	{
		special_treasure(note(special_treasure_light_group));
	}

	// ---- the letters: lights 1 to 11, drop targets in three banks ----
	TPinballComponent* drop_of_letter(int letter) // letter 0..10
	{
		TPinballComponent* drops[11] = {
			a_drop13, a_drop14, a_drop15, a_drop5, a_drop6, a_drop7, a_drop8, a_drop9, a_drop10, a_drop11, a_drop12,
		};
		return drops[letter];
	}

	void bank_up(int first, int last, TPinballComponent* memory)
	{
		for (int letter = first; letter <= last; letter++)
			tell(drop_of_letter(letter), TargetUp);
		note(memory) = 0;
	}

	void left_bank_up() { bank_up(0, 2, a_drop13); } // letters 1-3
	void ship_bank_up() { bank_up(3, 7, a_drop5); } // letters 4-8, the ship
	void right_bank_up() { bank_up(8, 10, a_drop10); } // letters 9-11

	void ship_bank_down()
	{
		for (int letter = 3; letter <= 7; letter++)
			tell(drop_of_letter(letter), TargetDown);
		note(a_drop5) = 31;
	}

	void letters_out(bool with_flash)
	{
		if (with_flash)
			note(1) = 0;
		for (int n = 1; n <= 11; n++)
			tell(Li[n], with_flash ? LiteFlashThenOff : LiteOff, 1.0f);
	}

	// The letters found so far light up again (their bits live in light 1)
	void letters_show()
	{
		for (int letter = 0; letter < 11; letter++)
			tell(Li[1 + letter], note(1) & (1 << letter) ? LiteOn : LiteOff);
	}

	// ---- multiplier ("fathoms") ----
	void multiplier_max()
	{
		group_all(fathom_light_group, LiteFlashThenOn, 1.0f);
		picture(fathoms(size_of(fathom_light_group)), 2.0f);
		Multiplier = size_of(fathom_light_group) + 1;
	}

	void multiplier_up()
	{
		tell(fathom_light_group, GroupNextOn);
		picture(fathoms(count_on(fathom_light_group)), 2.0f);
		Multiplier = count_on(fathom_light_group) + 1;
	}

	void max_crew()
	{
		note(a_bump2) = 6;
		say(3044, 2.0f, step_score(a_bump1, 6));
	}

	// ---- the lock lane ----
	void lock_ball()
	{
		balls()--;
		LockedBalls++;
		if (LockedBalls == 2)
			enable(s_oneway12, true);
		if (LockedBalls == 3)
		{
			start_quest(ModeJailBreak);
			return;
		}
		sound(39);
		tell(s_launcher1, PlungerAddBall, 0.96f);
	}

	// ---- the top lanes ----
	bool lane_winds_check()
	{
		for (int n = 533; n <= 537; n++)
			if (!lit(n))
				return false;
		group_all(lane_winds_light_group, LiteOff);
		group_all(lane_winds_light_group, LiteFlashThenOff, 1.0f);
		return map_piece();
	}

	// ---- the treasure chest of the treasure hunt: each find buries something, the chest pays it all out ----
	void bury_next()
	{
		int step = ChestStep++;
		switch (step)
		{
		case 3:
		case 4:
			{
				int which = std::min(count_on(special_treasure_light_group), 5);
				BuriedTreasure[step - 3] = which;
				say(3034 + which);
				flash(571 + which, 1.0f);
				sound(84);
				break;
			}
		case 5:
			say(3041);
			BuriedBonus = (LettersHit * 10000 + note(606) * 200000 + note(607) * 250000 +
				note(special_treasure_light_group) * 500000) * count_on(fathom_light_group);
			break;
		case 6:
			say(3042);
			BuriedJackpot = jackpot();
			break;
		case 7:
			say(3043);
			BuriedExtraBall = 1;
			break;
		default:
			say(3040);
			CoinsBuried++;
			break;
		}
	}

	void chest_payout()
	{
		ChestStep = 0;
		for (; CoinsBuried > 0; CoinsBuried--)
			coin();
		CoinsBuried = 1;
		for (int i = 0; i < 2; i++)
		{
			if (BuriedTreasure[i] != -1)
				special_treasure(BuriedTreasure[i]);
			BuriedTreasure[i] = -1;
		}
		if (BuriedBonus)
			say(3057, 2.0f, award_plain(nullptr, BuriedBonus));
		BuriedBonus = 0;
		if (BuriedJackpot)
		{
			say(3058, 2.0f, award_plain(nullptr, BuriedJackpot));
			sound(85);
		}
		BuriedJackpot = 0;
		if (BuriedExtraBall)
			extra_ball();
		BuriedExtraBall = 0;
	}

	// ---- the tavern's magnets ----
	TPinballComponent* magnet(int i)
	{
		TPinballComponent* magnets[6] = {s_magnet1, s_magnet2, s_magnet3, s_magnet4, s_magnet5, s_magnet6};
		return magnets[i];
	}

	void magnets_off()
	{
		for (int i = 0; i < 6; i++)
		{
			switch_on(magnet(i), false);
			off(560 + i);
		}
	}

	// One more magnet, picked among those not yet pulling
	void magnet_on()
	{
		int choice[6], count = 0;
		for (int i = 0; i < 6; i++)
			if (!lit(560 + i))
				choice[count++] = i;
		if (!count)
			for (int i = 0; i < 6; i++)
				choice[count++] = i;
		int i = choice[dice(count)];
		switch_on(magnet(i), true);
		flash_then_on(560 + i);
		picture("E", 2.0f);
	}

	// ---- the mystery awards ----
	void random_award()
	{
		switch (dice(4))
		{
		case 0:
			map_piece();
			break;
		case 1:
			next_special_treasure();
			break;
		case 2:
			coin();
			break;
		default:
			extra_ball();
			break;
		}
	}

	void mystery_award()
	{
		switch (dice(6))
		{
		case 0:
			next_special_treasure();
			break;
		case 1:
			extra_ball();
			break;
		case 2:
			max_crew();
			break;
		case 3:
			multiplier_max();
			break;
		case 4:
			map_piece();
			break;
		default:
			chest_payout();
			break;
		}
	}

	bool mystery_if_ready()
	{
		if (!lit(529))
			return false;
		flash_then_off(529);
		mystery_award();
		return true;
	}

	// the three tavern lights by the lock (their step lives in the tavern target)
	void tavern_lights_out(bool with_flash)
	{
		if (with_flash)
			note(a_spot6) = 0;
		for (int n = 530; n <= 532; n++)
			tell(Li[n], with_flash ? LiteFlashThenOff : LiteOff, 1.0f);
	}

	// ---- the winds: eight lanes and loops, each with its own row of lights ----
	TPinballComponent* wind(int i)
	{
		TPinballComponent* winds[8] = {
			left_orbit_light_group, right_orbit_light_group, left_island_light_group, right_wind_light_group,
			south_wind_light_group, west_wind_light_group, east_wind_2_light_group, east_wind_1_light_group,
		};
		return i >= 0 && i < 8 ? winds[i] : nullptr;
	}

	void winds_out()
	{
		scorer(nullptr);
		for (int i = 0; i < 8; i++)
			group_all(wind(i), LiteOff);
	}

	void wind_mark(int i, bool flashes)
	{
		group_all(wind(i), flashes ? LiteFlash : LiteOn, -1.0f);
	}

	// Bermuda Triangle: the flashing wind was followed, the next one flashes
	void wind_followed()
	{
		static const int worth[4] = {125000, 250000, 500000, 1000000};
		wind_mark(Step2, false);
		Step2++;
		wind_mark(Step2, true);
		if (Step < 4)
		{
			say(3003, 2.0f, award_plain(nullptr, worth[Step]));
			sound(12);
			Step++;
		}
		else
		{
			award_jackpot();
			Step = 0;
		}
	}

	// ---- quests: their lights and the choice of the next one ----
	void quest_light_off()
	{
		int waiting = note(mode_timer);
		if (waiting >= 1 && waiting <= 8)
			off(551 + waiting);
		note(mode_timer) = 0;
	}

	int pick_quest()
	{
		int quest;
		if (count_on(map_piece_light_group) == size_of(map_piece_light_group) && size_of(map_piece_light_group))
			quest = 7;
		else
		{
			int choice[7], count = 0;
			for (int i = 0; i < 7; i++)
				if (!lit(552 + i))
					choice[count++] = i;
			if (count)
				quest = choice[dice(count)];
			else
			{
				for (int i = 0; i < 8; i++)
					if (flashing(552 + i))
						return i;
				quest = 7;
			}
		}
		quest_light_off();
		flash(552 + quest);
		note(mode_timer) = quest + 1;
		return quest;
	}

	// The light of a quest flashes while it runs and stays lit once it has been played
	void quest_light(int mode, bool flashes)
	{
		quest_light_off();
		if (mode == ModePlay)
		{
			pick_quest();
			return;
		}
		for (int i = 0; i < 8; i++)
			if (QuestMode[i] == mode)
				tell(Li[552 + i], flashes ? LiteFlash : LiteOn, -1.0f);
	}

	void start_waiting_quest()
	{
		int waiting = note(mode_timer);
		if (waiting >= 1 && waiting <= 8)
			start_quest(QuestMode[waiting - 1]);
	}

	// All eleven letters: the waiting quest starts
	bool name_spelled()
	{
		if ((note(1) & 2047) != 2047)
			return false;
		NoHeldBall = 1;
		letters_out(true);
		left_bank_up();
		ship_bank_up();
		right_bank_up();
		return true;
	}

	bool spelled_for_quest()
	{
		if (!name_spelled())
			return false;
		start_waiting_quest();
		return true;
	}

	bool spelled_for_map()
	{
		if (!name_spelled())
			return false;
		map_piece();
		return true;
	}

	// The gate at the left flipper lane: open (to the lock) or shut, with its two lights
	void lock_gate(bool open)
	{
		wall(a_bloce, open ? 1 : 0);
		tell(Li[504], open ? LiteOn : LiteOff);
		tell(Li[505], open ? LiteOff : LiteOn);
	}

	// What every quest does first
	void quest_begins()
	{
		Step = Step2 = 0;
		hideaways_out(false);
		letters_out(false);
		lock_gate(true);
		if (Mode != ModeLavaBall)
			swords_out(false);
	}

	// ... and what gives the table back to ordinary play
	void quest_ends()
	{
		hideaways_show();
		letters_show();
		swords_show();
		ship_bank_up();
		left_bank_up();
		right_bank_up();
		off(520);
		off(521);
	}

	void quest_played()
	{
		quest_ends();
		note(606)++;
		lock_gate(false);
	}

	void map_lights_out()
	{
		static const int lights[6] = {44, 107, 106, 51, 110, 104};
		for (int n : lights)
			tell(Ml[n], LiteOff);
	}

	void orbit_holes(bool open)
	{
		enable(a_sink9, open);
		enable(a_sink12, open);
	}

	// Treasure hunt: the next spot on the map flashes. Returns the number of its light sweep
	int next_spot()
	{
		orbit_holes(true);
		int sweep;
		switch (Step2++)
		{
		case 0:
			sweep = 5;
			tell(Ml[110], LiteFlash, -1.0f);
			group_all(left_orbit_light_group, LiteFlash, -1.0f);
			break;
		case 1:
			sweep = 2;
			tell(Ml[107], LiteFlash, -1.0f);
			flash(525);
			flash(520);
			break;
		case 2:
			sweep = 6;
			tell(Ml[104], LiteFlash, -1.0f);
			group_all(right_orbit_light_group, LiteFlash, -1.0f);
			break;
		case 3:
			sweep = 3;
			tell(Ml[106], LiteFlash, -1.0f);
			flash(526);
			flash(521);
			break;
		default:
			Step2 = 0;
			sweep = 1;
			tell(Ml[44], LiteFlash, -1.0f);
			flash(524);
			break;
		}
		flash(519);
		return sweep;
	}

	// ================= the parts' own rules =================

	void saver_light(int code, TPinballComponent* = nullptr);

	void launcher(int code, TPinballComponent*)
	{
		switch (code)
		{
		case PlungerServe: // a new ball
			EndOfBall = 0;
			if (!SaverState)
			{
				scorer(nullptr);
				start_mode(ModeSkillShot);
				magnets_off();
				lock_gate(false);
			}
			on(569);
			SaverState = 3;
			flash_then_on(544);
			enable(a_kick2, true);
			enable(s_bwal610, true);
			group_all(fathom_light_group, LiteOff);
			Multiplier = 1;
			switch_on(a_kick1, false);
			lock_gate(false);
			break;
		case PlungerFeed:
			mission(ShowText, nullptr);
			if (SaverState == 3 && !steady(569))
				on(569);
			else if (!SaverState)
				off(569);
			break;
		case PlungerFired:
			// the cannon recoils
			if (!T->TiltLockFlag)
			{
				wall(a_cannon, 3);
				tell(a_cannon, FtBlockerStepTo, 0.0f);
			}
			break;
		default:
			break;
		}
	}

	// The ball saver: lit while the ball waits, ten more seconds once it has left the lane, then five of flashing
	void saver_light(int code, TPinballComponent*)
	{
		if (code != TimeUp)
			return;
		switch (SaverState)
		{
		case 3:
			SaverState = 2;
			tell(Li[569], LiteOnFor, 10.0f);
			break;
		case 2:
			SaverState = 1;
			flash(569, 5.0f);
			break;
		case 1:
			SaverState = 0;
			off(569);
			break;
		default:
			break;
		}
	}

	void launch_lane_exit(int code, TPinballComponent*)
	{
		if (code == Hit && SaverState == 3)
			saver_light(TimeUp);
	}

	void drain_rule(int code, TPinballComponent* part)
	{
		if (code == TimeUp)
		{
			// 3: the ball saver gives the ball back, fired at once; 2: a new ball is served
			if (!EndOfBall && DrainState == 3)
				tell(s_launcher1, PlungerAddBall, 0.96f);
			else if (!EndOfBall && DrainState == 2)
				tell(s_launcher1, PlungerServe, 0.96f);
			DrainState = 0;
			return;
		}
		if (code != Hit)
			return;

		DrainState = 1;
		if (T->TiltLockFlag)
		{
			off(569);
			SaverState = 0;
		}
		if (lit(569))
		{
			// ball saver: the same ball comes back
			say(3026);
			DrainState = 3;
			tell(drain, Reset);
			T->BallInSink = 1;
			drain_rule(TimeUp, part);
			return;
		}
		mission(BallLost, part);
		if (!balls() && !T->ExtraBalls && T->BallCount == 1 && T->CurrentPlayer + 1 == T->PlayerCount && !EndOfBall)
		{
			// the very last ball: the lock lets its balls go, with the flippers dead
			EndOfBall = T->TiltLockFlag ? 2 : 1;
			T->TiltLockFlag = 1;
			tell(a_flip1, TiltLock);
			tell(a_flip3, TiltLock);
			tell(a_flip2, TiltLock);
			tell(a_flip4, TiltLock);
			start_mode(ModeTilt);
		}
		if (balls() && !EndOfBall)
		{
			DrainState = 0;
			return;
		}
		if (TreasureSpent)
		{
			TreasureSpent = 0;
			group_all(coin_light_group, LiteOff);
			group_all(special_treasure_light_group, LiteOff);
		}
		if (Mode != ModeBonus && Mode != ModeGameOver)
			start_mode(ModeBonus);
	}

	// Bumpers: every twelfth hit adds a crew member, which makes each hit worth more
	void bumper(int code, TPinballComponent* part)
	{
		if (code != Hit)
			return;
		if (Mode == ModeMutiny)
		{
			if (++Step == 10)
			{
				Step = 0;
				award_jackpot();
				return;
			}
			award(part, 25000);
			sound(74);
			return;
		}
		if (Mode == ModePlay)
		{
			int hits = note(a_bump1) + 1;
			if (hits == 12)
			{
				note(a_bump1) = 0;
				if (note(a_bump2) < 6)
				{
					note(a_bump2)++;
					say(3001, 2.0f, step_score(part, note(a_bump2)));
				}
				sound(17);
			}
			else
			{
				sound(16);
				note(a_bump1) = hits;
			}
		}
		else
			sound(16);
		award_step(part, note(a_bump2));
	}

	void walls_after_bank(int back_left, int back_middle)
	{
		wall(a_blocc, back_left);
		lock_gate(true);
		wall(a_blocf, back_middle);
		wall(a_blocg, 0);
	}

	// ---- the ship: drop targets 5 to 9, letters 4 to 8 ----
	void ship_bank(TPinballComponent* part)
	{
		bool done = (note(a_drop5) & 31) == 31;
		switch (Mode)
		{
		case ModeStorm:
			if (done)
				ship_bank_up();
			return;
		case ModeAttack:
			if (done)
			{
				// sunk
				ship_bank_up();
				award_jackpot();
				tell(fathom_light_group, GroupNotifyIn, 2.0f);
			}
			else
				sound(22);
			award(part, 25000);
			return;
		case ModeLavaBall:
			if (spelled_for_map())
				return;
			break;
		case ModePlay:
			if (spelled_for_quest())
				return;
			break;
		default:
			break;
		}
		if (done)
		{
			walls_after_bank(0, -1);
			ship_bank_up();
			award_step(part, 1);
			sound(24);
		}
		else
		{
			award_step(part, 0);
			sound(22);
		}
	}

	void left_bank(TPinballComponent* part)
	{
		bool done = (note(a_drop13) & 7) == 7;
		switch (Mode)
		{
		case ModeStorm:
			if (done)
				left_bank_up();
			return;
		case ModeTavern:
			if (done)
			{
				walls_after_bank(0, 0);
				left_bank_up();
				magnet_on();
				award_jackpot();
			}
			else
			{
				magnet_on();
				sound(87);
			}
			award(part, 50000);
			return;
		case ModeLavaBall:
			if (spelled_for_map())
				return;
			break;
		case ModePlay:
			if (spelled_for_quest())
				return;
			break;
		default:
			break;
		}
		if (done)
		{
			walls_after_bank(0, 0);
			left_bank_up();
			award_step(part, 1);
			sound(29);
		}
		else
		{
			award_step(part, 0);
			sound(2);
		}
	}

	void sword_prize();

	void right_bank(TPinballComponent* part)
	{
		bool done = (note(a_drop10) & 7) == 7;
		switch (Mode)
		{
		case ModeStorm:
			if (done)
				right_bank_up();
			return;
		case ModeSwordFight:
			if (done)
			{
				bool first = !(Step & 112);
				if (first)
					Step |= 112;
				for (int n = 9; n <= 11; n++)
					tell(Li[n], first ? LiteOn : LiteFlashThenOn, 1.0f);
				right_bank_up();
				sword_prize();
			}
			else
				award(nullptr, 30000);
			sound(94);
			return;
		case ModeTavern:
			if (done)
			{
				right_bank_up();
				award_step(part, 1);
				sound(19);
			}
			else
			{
				sound(7);
				award_step(part, 0);
			}
			return;
		case ModeLavaBall:
			if (spelled_for_map())
				return;
			break;
		case ModePlay:
			if (spelled_for_quest())
				return;
			break;
		default:
			break;
		}
		if (done)
		{
			walls_after_bank(-1, 0);
			right_bank_up();
			award_step(part, 1);
			sound(19);
		}
		else
		{
			sound(7);
			award_step(part, 0);
		}
	}

	void drop_target(int code, TPinballComponent* part)
	{
		if (code != Hit)
			return;
		for (int letter = 0; letter < 11; letter++)
		{
			if (drop_of_letter(letter) != part)
				continue;
			TPinballComponent* memory = letter < 3 ? a_drop13 : letter < 8 ? a_drop5 : a_drop10;
			int first = letter < 3 ? 0 : letter < 8 ? 3 : 8;
			note(memory) |= 1 << (letter - first);
			if (Mode == ModePlay || Mode == ModeLavaBall)
			{
				note(1) |= 1 << letter;
				flash_then_on(1 + letter);
			}
			if (letter < 3)
				left_bank(part);
			else if (letter < 8)
				ship_bank(part);
			else
				right_bank(part);
			return;
		}
	}

	void slingshot_left(int code, TPinballComponent* part)
	{
		if (code != Hit)
			return;
		tell(Li[84], LiteOnFor, 0.1f);
		award_step(part, 0);
	}

	void slingshot_right(int code, TPinballComponent* part)
	{
		if (code != Hit)
			return;
		tell(Li[85], LiteOnFor, 0.1f);
		award_step(part, 0);
	}

	// The quest target: picks another quest, or adds ten seconds to the one that runs
	void quest_target(int code, TPinballComponent* part)
	{
		if (code != Hit)
			return;
		if (Mode == ModePlay)
		{
			int quest = pick_quest();
			say(3068 + std::min(quest, 7));
			award_step(part, 0);
			flash(607, 1.0f);
			return;
		}
		if (Mode >= ModeAttack && Mode <= ModeLoot)
		{
			int left = tell(mode_timer, FtTimerLeft);
			if (left > 0)
				tell(mode_timer, TimerStart, left / 1000.0f + 10.0f);
		}
		flash(607, 1.0f);
		award_step(part, 0);
	}

	// ---- parrot and volcano targets: four lights; all four start the lava multiball ----
	// Sword fight: a full row of targets or a full right bank, in turn, wins the next prize
	void sword_prize()
	{
		if ((Step & 112) == 112)
			Step &= 15;
		else if ((Step & 15) == 15)
			Step &= 112;
		else
			return;
		switch (Step2++)
		{
		case 0:
			next_special_treasure();
			break;
		case 1:
			coin();
			break;
		case 2:
			map_piece();
			break;
		default:
			extra_ball();
			break;
		}
	}

	void sword_target(int code, TPinballComponent* part)
	{
		if (code != Hit)
			return;
		TPinballComponent* targets[4] = {a_spot11, a_spot8, a_spot9, a_spot10};
		int i = 0;
		while (i < 3 && targets[i] != part)
			i++;
		int light = 551 - i;
		switch (Mode)
		{
		case ModePlay:
			note(a_spot11) |= 1 << i;
			flash_then_on(light);
			if ((note(a_spot11) & 15) == 15)
			{
				note(a_spot11) = 0;
				award_step(part, 1);
				start_quest(ModeLavaBall);
			}
			else
				award_step(part, 0);
			sound(23);
			break;
		case ModeSwordFight:
			Step |= 1 << i;
			flash_then_on(light);
			if ((Step & 15) == 15)
			{
				for (int n = 548; n <= 551; n++)
				{
					tell(Li[n], LiteResetFlasher);
					flash(n, 1.0f);
				}
			}
			else
				award(nullptr, 30000);
			sword_prize();
			sound(94);
			break;
		default:
			sound(23);
			award_step(part, 0);
			break;
		}
	}

	// ---- two targets that open the middle gate at the back ----
	void gate_target(int code, TPinballComponent* part)
	{
		if (code != Hit)
			return;
		if (part == a_spot4)
		{
			note(522) |= 1;
			flash_then_on(522);
		}
		else
		{
			note(522) |= 2;
			flash_then_on(779);
		}
		if ((note(522) & 3) == 3)
		{
			wall(a_blocf, -1);
			note(522) = 0;
			flash_then_off(522);
			flash_then_off(779);
			award_step(part, 1);
		}
		else
			award_step(part, 0);
		sound(2);
	}

	// ---- the tavern target: third hit starts the jail break (or, in the tavern quest, brings the full crew) ----
	void tavern_target(int code, TPinballComponent* part)
	{
		if (code != Hit)
			return;
		if (Mode != ModeTavern && Mode != ModePlay)
			return;
		int step = note(a_spot6);
		if (step == 0 || step == 1)
		{
			sound(2);
			note(a_spot6) = step + 1;
			award_step(part, 0);
			if (Mode == ModeTavern)
			{
				tell(Li[530], step ? LiteOn : LiteFlashThenOn, 1.0f);
				tell(Li[531], step ? LiteFlashThenOn : LiteOff, 1.0f);
				off(532);
			}
			else
				flash_then_on(530 + step);
			return;
		}
		if (Mode == ModeTavern)
		{
			sound(61);
			tavern_lights_out(true);
			max_crew();
			award_step(part, 0);
		}
		else
		{
			note(a_spot6) = 0;
			award_step(part, 0);
			start_quest(ModeJailBreak);
		}
	}

	// ---- the three hideaways (holes on the map): together they give a coin ----
	void hideaway(int code, TPinballComponent* part)
	{
		if (code != Hit)
			return;
		int i = part == a_sink17 ? 0 : part == a_sink15 ? 1 : 2;
		static const int map_light[3] = {44, 107, 106};
		static const int row_light[3] = {524, 525, 526};
		static const int lane_light[3] = {519, 520, 521};
		switch (Mode)
		{
		case ModeLoot:
			next_special_treasure();
			return_ball();
			break;
		case ModeTreasureHunt:
			if (!flashing(Ml[map_light[i]]))
			{
				say(3002, 2.0f, award_step(part, 0));
				sound(11);
				return_ball();
				break;
			}
			// X marks the spot
			tell(Ml[map_light[i]], LiteOn);
			off(row_light[i]);
			off(lane_light[i]);
			award_jackpot();
			next_spot();
			upper_hole_fire();
			break;
		case ModeStorm:
			return_ball();
			sound(11);
			break;
		case ModeBermuda:
			award_step(part, 0);
			sound(70);
			mystery_ready();
			return_ball();
			break;
		case ModePlay:
			say(3002, 2.0f, award_step(part, 0));
			flash_then_on(row_light[i]);
			note(524) |= 1 << i;
			hideaway_check();
			sound(11);
			return_ball();
			break;
		default:
			say(3002, 2.0f, award_step(part, 0));
			sound(11);
			return_ball();
			break;
		}
		flash(lane_light[i], 2.0f);
	}

	void back_walls_open()
	{
		wall(a_blocc, -1);
		wall(a_blocf, -1);
		wall(a_blocg, -1);
	}

	// ---- the ship's hold, behind the ship's targets ----
	void ship_hold(int code, TPinballComponent* part)
	{
		if (code != Hit)
			return;
		switch (Mode)
		{
		case ModeLoot:
			// Pegleg's loot is found: the mode counts it out while the ball waits here
			tell(Ml[51], LiteOn);
			for (int n = 4; n <= 8; n++)
				off(n);
			off(568);
			off(567);
			Step = 1;
			return;
		case ModeMutiny:
			sound(27);
			on(570); // the bonus will be held over
			flash(567, 1.0f);
			upper_hole_fire();
			return;
		case ModeAttack:
			// boarded: one more ship
			ship_bank_down();
			Step++;
			award_jackpot();
			tell(fathom_light_group, GroupNotifyIn, 2.0f);
			upper_hole_fire();
			return;
		default:
			break;
		}
		flash_then_on(567);
		back_walls_open();
		upper_hole_fire();
		if (Mode == ModePlay && lit(568))
		{
			off(568);
			extra_ball(false);
		}
		else
			say(3003, 2.0f, award_step(part, 0));
		sound(27);
	}

	// ---- the two holes of the orbits: only open during the treasure hunt and the loot quest ----
	void orbit_hole(int code, TPinballComponent* part)
	{
		if (code != Hit)
			return;
		bool left = part == a_sink9;
		TLight* spot = Ml[left ? 110 : 104];
		if (Mode == ModeLoot)
		{
			next_special_treasure();
			return_ball();
		}
		else if (Mode == ModeTreasureHunt)
		{
			if (!flashing(spot))
			{
				say(3002, 2.0f, award_step(part, 0));
				sound(11);
				return_ball();
				return;
			}
			tell(spot, LiteOn);
			group_all(left ? left_orbit_light_group : right_orbit_light_group, LiteOff);
			next_special_treasure();
			next_spot();
			upper_hole_fire();
		}
		else
		{
			// not its time: the ball goes on round the orbit
			enable(part, false);
			tell(left ? a_sink12 : a_sink9, SinkFire, 0.0f);
		}
	}

	// ---- the tavern's three doors ----
	void tavern_door(int code, TPinballComponent* part)
	{
		if (code != Hit)
			return;
		int i = part == a_sink5 ? 0 : part == a_sink6 ? 1 : 2;
		int light = 547 - i;
		if (Mode == ModeTavern)
		{
			if (flashing(light))
				random_award();
			else
				sound(8);
			upper_hole_fire();
			return;
		}
		note(547) |= 1 << i;
		flash_then_on(light);
		{
			static const char* const kegs[8] = {"333", "334", "343", "344", "433", "434", "443", "444"};
			picture(kegs[note(547) & 7], 2.0f);
		};
		bool all = (note(547) & 7) == 7;
		if (all)
		{
			for (int n = 545; n <= 547; n++)
				flash_then_off(n);
			note(547) = 0;
		}
		int points = award_step(part, all ? 1 : 0);
		sound(8);
		say(3003, 4.0f, points);
		back_walls_open();
		upper_hole_fire();
	}

	// ---- ramps and loops with a row of lights ("wind") and a row of combo lights ----
	struct shot
	{
		TPinballComponent** Wind;
		int WindLight[2];
		TPinballComponent** Combo;
		int ComboLight[2];
		int Text;
	};

	void shot_scored(TPinballComponent* part, const shot& s)
	{
		if (Mode == ModeBermuda)
		{
			if (flashing(s.WindLight[0]))
				wind_followed();
			else
			{
				award_plain(part, 50000);
				sound(12);
			}
			return;
		}
		sound(12);
		int step = 0;
		if (s.Combo)
		{
			// the same shot again and again, with nothing else scoring in between
			int combo = count_on(*s.Combo);
			if (combo == 0)
				flash_then_on(s.ComboLight[0], 2.0f);
			else if (combo == 1)
			{
				flash_then_on(s.ComboLight[0], 2.0f);
				flash_then_on(s.ComboLight[1], 2.0f);
			}
			else
				group_all(*s.Combo, LiteFlashThenOn, 2.0f);
			step = std::min(combo, 3) * 3;
		}
		int winds = count_on(*s.Wind);
		if (Mode == ModePlay)
		{
			if (winds == 0)
				flash_then_on(s.WindLight[0], 2.0f);
			else if (winds == 1)
			{
				flash_then_on(s.WindLight[0], 2.0f);
				flash_then_on(s.WindLight[1], 2.0f);
			}
			else
				group_all(*s.Wind, LiteFlashThenOn, 2.0f);
		}
		step += std::min(winds, 2);
		say(s.Text, 2.0f, award_step(part, step));
	}

	const shot LeftIsland = {&left_island_light_group, {603, 604}, &left_island_combo_light_group, {629, 630}, 3004};
	const shot RightWind = {&right_wind_light_group, {611, 612}, &right_island_combo_light_group, {626, 627}, 3005};
	const shot LeftOrbit = {&left_orbit_light_group, {600, 601}, &left_orbit_combo_light_group, {631, 632}, 3008};
	const shot RightOrbit = {&right_orbit_light_group, {608, 609}, &right_orbit_combo_light_group, {634, 635}, 3008};
	const shot SouthWind = {&south_wind_light_group, {622, 621}, nullptr, {}, 3010};
	const shot EastWind1 = {&east_wind_1_light_group, {616, 615}, nullptr, {}, 3011};
	const shot EastWind2 = {&east_wind_2_light_group, {619, 618}, nullptr, {}, 3011};
	const shot WestWind = {&west_wind_light_group, {623, 624}, nullptr, {}, 3012};

	void island_ramp(int code, TPinballComponent* part, const shot& s, bool opens_gate)
	{
		switch (code)
		{
		case RampEntered:
			if (opens_gate)
				wall(a_blocg, -1);
			break;
		case LeadLost:
			group_all(*s.Combo, LiteOff);
			break;
		case FtLevelUp:
			shot_scored(part, s);
			break;
		default:
			break;
		}
	}

	void left_island_ramp(int code, TPinballComponent* part) { island_ramp(code, part, LeftIsland, true); }
	void right_island_ramp(int code, TPinballComponent* part) { island_ramp(code, part, RightWind, false); }

	void port_ramp(int code, TPinballComponent* part)
	{
		if (code == FtLevelDown)
		{
			say(3006, 2.0f, award_step(part, 0));
			sound(41);
		}
		else if (code == FtLevelUp)
			wall(a_blocc, -1);
	}

	void orbit(int code, TPinballComponent* part)
	{
		bool left = part == s_trip3;
		const shot& s = left ? LeftOrbit : RightOrbit;
		if (code == LeadLost)
			group_all(*s.Combo, LiteOff);
		if (code != Hit)
			return;
		if (!left && Mode == ModePlay)
		{
			flash_then_on(527);
			note(524) |= 8;
			hideaway_check();
		}
		shot_scored(part, s);
	}

	void lock_gate_opener(int code, TPinballComponent*)
	{
		if (code == Hit)
			lock_gate(true);
	}

	void lock_hole(int code, TPinballComponent* part)
	{
		if (code != HoleCaught || Mode == ModeLavaBall || Mode == ModeJailBreak || Mode == ModeTilt)
			return;
		award_step(part, 0);
		say(3007);
		lock_ball();
	}

	void lock_gate_closer(int code, TPinballComponent*)
	{
		if (code != Hit)
			return;
		if (Mode == ModeAttack)
			ship_bank_up();
		else if (Mode == ModePlay || Mode == ModeLavaBall || Mode == ModeJailBreak)
			lock_gate(false);
	}

	// The wire ramp behind the ship
	void wire_ramp(int code, TPinballComponent* part)
	{
		if (code != FtLevelUp)
			return;
		if (Mode == ModeAttack)
		{
			// captured
			ship_bank_up();
			Step++;
			say(3018);
			multiplier_max();
			sound(57);
			return;
		}
		say(3003, 2.0f, award_step(part, 0));
		sound(40);
	}

	// ---- the five lanes at the top: all five give a map piece ----
	void kickback_ready()
	{
		flash_then_on(544);
		enable(a_kick2, true);
		enable(s_bwal610, true);
	}

	void top_lane(int code, TPinballComponent* part, int light, int wave, bool relights_kickback, bool mystery)
	{
		if (code != Hit)
			return;
		bool quiet = false;
		if (Mode == ModePlay)
		{
			flash_then_on(light);
			quiet = lane_winds_check();
		}
		if (mystery && !quiet)
			quiet = mystery_if_ready();
		if (!quiet)
		{
			if (Mode == ModePlay)
				{
					char shown[2] = {static_cast<char>('5' + (light - 533)), 0};
					picture(shown, 2.0f);
				};
			sound(wave);
		}
		if (relights_kickback)
			kickback_ready();
		if (!quiet || relights_kickback)
			award_step(part, 0);
	}

	void top_lane_1(int code, TPinballComponent* part) { top_lane(code, part, 533, 43, false, false); }
	void top_lane_5(int code, TPinballComponent* part) { top_lane(code, part, 537, 43, false, true); }
	void inlane_left(int code, TPinballComponent* part) { top_lane(code, part, 534, 44, true, false); }
	void inlane_right(int code, TPinballComponent* part) { top_lane(code, part, 535, 44, true, false); }

	void south_lane(int code, TPinballComponent* part)
	{
		if (code != Hit)
			return;
		if (Mode == ModePlay)
		{
			flash_then_on(536);
			if (!lane_winds_check())
				picture("8", 2.0f);
		}
		shot_scored(part, SouthWind);
	}

	void east_lane_1(int code, TPinballComponent* part)
	{
		if (code != Hit)
			return;
		if (Mode == ModeTreasureHunt)
			bury_next();
		else
			shot_scored(part, EastWind1);
	}

	void east_lane_2(int code, TPinballComponent* part)
	{
		if (code != Hit)
			return;
		if (Mode == ModeTreasureHunt)
			bury_next();
		else
			shot_scored(part, EastWind2);
	}

	void west_lane(int code, TPinballComponent* part)
	{
		if (code == Hit)
			shot_scored(part, WestWind);
	}

	// ---- the island's three lanes: two rows of lights; both rows full raise the multiplier ----
	void island_lane(int code, TPinballComponent* part, int top, int bottom)
	{
		if (code != Hit)
			return;
		if (!steady(top))
		{
			sound(44);
			award_step(part, 0);
			flash_then_on(top);
			return;
		}
		if (!steady(bottom))
		{
			flash_then_on(bottom);
			if (count_on(island_lane_top_light_group) == 3 && count_on(island_lane_bottom_light_group) == 3)
			{
				group_all(island_lane_top_light_group, LiteFlashThenOff, 1.0f);
				group_all(island_lane_bottom_light_group, LiteFlashThenOff, 1.0f);
				multiplier_up();
				sound(88);
			}
			else
				sound(44);
			award_step(part, 0);
			return;
		}
		flash(top, 2.0f);
		flash(bottom, 2.0f);
		sound(44);
		award_step(part, 0);
	}

	void island_lane_1(int code, TPinballComponent* part) { island_lane(code, part, 538, 541); }
	void island_lane_2(int code, TPinballComponent* part) { island_lane(code, part, 539, 542); }
	void island_lane_3(int code, TPinballComponent* part) { island_lane(code, part, 540, 543); }

	// The flippers move the lane lights along
	void flipper(int code, TPinballComponent*)
	{
		if (code != FlipperPressed)
			return;
		tell(lane_winds_light_group, GroupRotate);
		tell(island_lane_top_light_group, GroupRotate);
		tell(island_lane_bottom_light_group, GroupRotate);
	}

	// ---- the kickback in the left outlane ----
	void kickback_light(int code, TPinballComponent*)
	{
		if (code == TimeUp && !lit(544))
		{
			enable(a_kick2, false);
			enable(s_bwal610, false);
		}
	}

	void kickback(int code, TPinballComponent* part)
	{
		if (code != TimeUp)
			return;
		wall(a_blocc, 0);
		lock_gate(true);
		wall(a_blocf, 0);
		wall(a_blocg, -1);
		flash_then_off(544);
		award_step(part, 0);
	}

	// A ball leaves the lock
	void lock_exit(int code, TPinballComponent*)
	{
		if (code != Hit || Mode == ModeLavaBall || Mode == ModeJailBreak || Mode == ModeTilt)
			return;
		if (LockedBalls > 0)
		{
			LockedBalls--;
			balls()++;
		}
		if (!LockedBalls)
			switch_on(a_kick1, false);
	}

	void upper_hole(int code, TPinballComponent* part)
	{
		if (code == Hit)
			tell(part, SinkFire, 0.0f);
		else if (code == TimeUp && Mode != ModeLavaBall)
			sound(55);
	}

	// The whirlpools of the Bermuda Triangle and the storm
	void whirlpool(int code, TPinballComponent* part)
	{
		if (code != Hit)
			return;
		award(part, 1000000);
		say(3015);
		tell(part, KickoutFire, 1.0f);
	}

	void magnet_rule(int code, TPinballComponent* part)
	{
		if (code != Hit)
			return;
		for (int i = 0; i < 6; i++)
		{
			if (magnet(i) != part)
				continue;
			sound(87);
			off(560 + i);
			switch_on(part, false);
			say(3003, 2.0f, award(part, 100000));
		}
	}

	// ================= the modes =================

	void show_seconds_left(int text, float time = 0.5f)
	{
		int ms = tell(mode_timer, FtTimerLeft);
		if (ms)
			say(text, time, ms / 1000);
	}

	// What all eight quests share. Returns true when the event has been dealt with.
	// A quest opens with a light show; when that is over its clock starts and a ball held in the upper hole is let go.
	bool quest_common(int code, TPinballComponent* part, float seconds)
	{
		switch (code)
		{
		case BallLost:
			tell(mode_timer, TimerStart, -1.0f);
			mission(Expired, nullptr);
			return true;
		case TimeUp:
			if (part == light_sweeps)
			{
				if (!NoHeldBall)
					upper_hole_fire(0.0f);
				tell(mode_timer, TimerStart, seconds);
				return false; // the quest may have more to do here
			}
			if (part == mode_timer)
			{
				mission(Expired, nullptr);
				return true;
			}
			return false;
		default:
			return false;
		}
	}

	void mode_game_over(int code, TPinballComponent*)
	{
		if (code != Begin)
			return;
		tell(T, GameOver);
		music(5);
		sound(73);
		group_all(T->LightGroup, LiteFlashThenOff, 3.0f);
	}

	void mode_play(int code, TPinballComponent*)
	{
		if (code == Begin)
		{
			NoHeldBall = 0;
			music(1);
		}
		else if (code == ShowText)
			say(3076, -1.0f);
	}

	// The cannon's ball first meets the gate at the top of the launch lane; the award that is showing there then is won
	void mode_skill_shot(int code, TPinballComponent* part)
	{
		switch (code)
		{
		case Begin:
			NoHeldBall = 1;
			LettersHit = 0;
			wall(a_blocc, -1);
			lock_gate(false);
			wall(a_blocf, 0);
			wall(a_blocg, -1);
			break;
		case ShowText:
			// the awards go by, nine of them
			note(s_launcher1) = (note(s_launcher1) + 1) % 9;
			{
				// seven of the nine award pictures in a row, moving along by one each time
				static const char* const row[9] = {"$&(),.2", "\"$&'*,.", "0\"$%(*,", "20\"#&(*", ".20!$&(", ",.2/\"$&", "*,.10\"$", "(*,-20\"", "&(*+.20"};
				if (!picture(row[note(s_launcher1)], 0.2f) && Box)
					Box->Display(" ", 0.2f);
			}
			break;
		case Hit:
			if (part != s_oneway3)
				break;
			clear_text();
			switch (note(s_launcher1))
			{
			case 0:
				mystery_award();
				start_plain(ModePlay);
				break;
			case 3:
				start_quest(ModeBermuda);
				break;
			case 4:
				start_quest(ModeAttack);
				break;
			case 5:
				start_quest(ModeTreasureHunt);
				break;
			case 6:
				start_quest(ModeTavern);
				break;
			case 7:
				start_quest(ModeStorm);
				break;
			default:
				coin();
				start_plain(ModePlay);
				break;
			}
			break;
		default:
			break;
		}
	}

	// Attack: knock down the ship's five targets to sink it, or shoot the wire ramp to capture it
	void mode_attack(int code, TPinballComponent* part)
	{
		if (quest_common(code, part, 29.38f))
			return;
		switch (code)
		{
		case Begin:
			quest_begins();
			Step = 1;
			tell(light_sweeps, FtSweepStart, 0.0f);
			ship_bank_up();
			wall(a_blocc, -1);
			lock_gate(true);
			wall(a_blocf, 0);
			wall(a_blocg, 0);
			award(nullptr, 200000);
			say(3060, -1.0f);
			for (int n = 4; n <= 8; n++)
				flash(n);
			flash(567);
			music(2);
			sound(58);
			break;
		case Notify:
			if (part == fathom_light_group)
			{
				say(3017);
				sound(26);
			}
			break;
		case ShowText:
			show_seconds_left(3016);
			break;
		case Expired:
			off(567);
			ship_bank_up();
			quest_played();
			break;
		default:
			break;
		}
	}

	// Bermuda Triangle: follow the flashing winds from lane to lane
	void mode_bermuda(int code, TPinballComponent* part)
	{
		static const int pattern[4][4] = {{0, 4, 8, 12}, {1, 5, 9, -1}, {2, 6, 10, -1}, {3, 7, 11, -1}};
		if (quest_common(code, part, 31.14f))
			return;
		switch (code)
		{
		case Begin:
			quest_begins();
			award(nullptr, 200000);
			tell(light_sweeps, FtSweepStart, 8.0f);
			winds_out();
			music(5);
			sound(66);
			say(3063, -1.0f);
			break;
		case TimeUp:
			if (part == light_sweeps)
			{
				tell(bermuda_light_group, GroupNotifyIn, 0.1f);
				switch_on(a_kout1, true);
				wind_mark(Step2, true);
			}
			break;
		case Notify:
			if (part != bermuda_light_group)
				break;
			// the triangle's lights turn
			tell(bermuda_light_group, GroupNotifyIn, 0.1f);
			for (int light : pattern[BermudaPattern])
				if (light >= 0)
					tell(bermuda_light_group, GroupLightOff, static_cast<float>(light));
			BermudaPattern = (BermudaPattern + 1) % 4;
			for (int light : pattern[BermudaPattern])
				if (light >= 0)
					tell(bermuda_light_group, GroupLightOn, static_cast<float>(light));
			break;
		case ShowText:
			show_seconds_left(3045, -1.0f);
			break;
		case Expired:
			winds_out();
			tell(bermuda_light_group, GroupNotifyIn, -1.0f);
			group_all(bermuda_light_group, LiteOff);
			switch_on(a_kout1, false);
			quest_played();
			break;
		default:
			break;
		}
	}

	// Storm: knock down letters to bail water; the more winds were lit, the fewer are needed and the more each pays
	void mode_storm(int code, TPinballComponent* part)
	{
		if (quest_common(code, part, 24.14f))
		{
			if (code == BallLost)
				off(778);
			return;
		}
		switch (code)
		{
		case Begin:
			{
				quest_begins();
				award(nullptr, 300000);
				tell(light_sweeps, FtSweepStart, 9.0f);
				music(6);
				sound(67);
				wall(a_blocc, 0);
				wall(a_blocf, -1);
				wall(a_blocg, 0);
				left_bank_up();
				ship_bank_up();
				right_bank_up();
				flash(778);
				switch_on(a_kout2, true);
				for (int n = 1; n <= 11; n++)
					flash(n);
				int winds = 0;
				for (int i = 0; i < 8; i++)
					winds += count_on(wind(i));
				StormNeeds = winds <= 5 ? 8 : winds <= 10 ? 7 : winds <= 15 ? 6 : 5;
				StormPays = winds <= 5 ? 10000 : winds <= 10 ? 25000 : winds <= 15 ? 50000 : 100000;
				say(3067, -1.0f);
				break;
			}
		case Hit:
			if (dynamic_cast<TPopupTarget*>(part))
			{
				if (++Step == StormNeeds)
				{
					award_jackpot();
					Step = 0;
					break;
				}
				sound(68);
				award(part, StormPays);
				{
					char shown[9] = "KKKKKKKK";
					shown[std::min(Step, 8)] = 0;
					picture(shown, 2.0f);
				};
			}
			else if (part == a_roll6)
			{
				// the west lane buys ten seconds of ball saver
				SaverState = 2;
				tell(Li[569], LiteOnFor, 10.0f);
			}
			else if (part == a_sink17 || part == a_sink15 || part == a_sink14)
			{
				// shipwrecked: the storm is over, with the mystery as consolation
				say(3050);
				mode_storm(BallLost, part);
				mystery_ready();
			}
			break;
		case ShowText:
			show_seconds_left(3046 + (StormNeeds == 8 ? 0 : StormNeeds == 7 ? 1 : StormNeeds == 6 ? 2 : 3), -1.0f);
			break;
		case Expired:
			off(778);
			switch_on(a_kout2, false);
			quest_played();
			break;
		default:
			break;
		}
	}

	// Tavern: the left bank's letters switch magnets on; the door with the flashing light gives an award
	void mode_tavern(int code, TPinballComponent* part)
	{
		if (quest_common(code, part, 27.4f))
			return;
		switch (code)
		{
		case Begin:
			quest_begins();
			tavern_lights_out(false);
			award(nullptr, 200000);
			tell(light_sweeps, FtSweepStart, 7.0f);
			music(4);
			sound(65);
			left_bank_up();
			for (int n = 545; n <= 547; n++)
				off(n);
			note(a_spot6) = 0;
			say(3062, -1.0f);
			for (int n = 1; n <= 3; n++)
				flash(n);
			break;
		case TimeUp:
			if (part == light_sweeps)
			{
				mission(ShowText, nullptr);
				flash(545 + dice(3), (100 + dice(150)) / 1000.0f);
			}
			else if (part == Li[545] || part == Li[546] || part == Li[547])
				flash(545 + dice(3), (100 + dice(150)) / 1000.0f); // the light jumps from door to door
			break;
		case ShowText:
			show_seconds_left(3025);
			break;
		case Expired:
			for (int n = 545; n <= 547; n++)
				off(n);
			tavern_lights_out(false);
			left_bank_up();
			magnets_off();
			quest_played();
			break;
		default:
			break;
		}
	}

	// Treasure hunt: X marks the spot, one hole after the other; the east lanes bury more in the chest
	void mode_treasure_hunt(int code, TPinballComponent* part)
	{
		if (quest_common(code, part, 30.68f))
			return;
		switch (code)
		{
		case Begin:
			quest_begins();
			back_walls_open();
			award(nullptr, 300000);
			map_lights_out();
			enable(s_trip3, false);
			enable(s_trip8, false);
			note(s_trip3) = count_on(left_orbit_light_group);
			note(s_trip8) = count_on(right_orbit_light_group);
			group_all(left_orbit_light_group, LiteOff);
			group_all(right_orbit_light_group, LiteOff);
			group_all(left_orbit_combo_light_group, LiteOff);
			group_all(right_orbit_combo_light_group, LiteOff);
			off(520);
			off(521);
			tell(light_sweeps, FtSweepStart, static_cast<float>(next_spot()));
			music(3);
			sound(59);
			say(3061, -1.0f);
			break;
		case Hit:
			if (dynamic_cast<TLightRollover*>(part))
				raise_jackpot(20000);
			break;
		case ShowText:
			show_seconds_left(3053, -1.0f);
			break;
		case Expired:
			map_lights_out();
			orbit_holes(false);
			quest_played();
			off(519);
			enable(s_trip3, true);
			enable(s_trip8, true);
			group_all(left_orbit_light_group, LiteOff);
			group_all(right_orbit_light_group, LiteOff);
			if (note(s_trip3) > 0)
				tell(left_orbit_light_group, GroupLightFirst, static_cast<float>(note(s_trip3) - 1));
			if (note(s_trip8) > 0)
				tell(right_orbit_light_group, GroupLightFirst, static_cast<float>(note(s_trip8) - 1));
			break;
		default:
			break;
		}
	}

	// Mutiny: ten bumper hits put the rebellion down; the ship's hold keeps the bonus for the next ball
	void mode_mutiny(int code, TPinballComponent* part)
	{
		if (quest_common(code, part, 48.28f))
			return;
		switch (code)
		{
		case Begin:
			quest_begins();
			award(nullptr, 100000);
			tell(light_sweeps, FtSweepStart, 10.0f);
			music(6);
			sound(73);
			wall(a_blocc, 0);
			wall(a_blocf, 0);
			wall(a_blocg, 0);
			say(3064, -1.0f);
			break;
		case ShowText:
			show_seconds_left(3051, -1.0f);
			break;
		case Expired:
			quest_played();
			break;
		default:
			break;
		}
	}

	// Sword fight: the right bank and the four parrot and volcano targets
	void mode_sword_fight(int code, TPinballComponent* part)
	{
		if (quest_common(code, part, 29.38f))
			return;
		switch (code)
		{
		case Begin:
			quest_begins();
			award(nullptr, 250000);
			tell(light_sweeps, FtSweepStart, 11.0f);
			for (int n = 9; n <= 11; n++)
				flash(n);
			for (int n = 548; n <= 551; n++)
				flash(n);
			right_bank_up();
			music(2);
			sound(75);
			say(3065, -1.0f);
			break;
		case ShowText:
			show_seconds_left(3052, -1.0f);
			break;
		case Expired:
			quest_played();
			break;
		default:
			break;
		}
	}

	// Pegleg's loot: the last quest, open once the map is whole. The ship's hold has the loot.
	void mode_loot(int code, TPinballComponent* part)
	{
		if (quest_common(code, part, 30.68f))
			return;
		switch (code)
		{
		case Begin:
			quest_begins();
			award(nullptr, 1000000);
			map_lights_out();
			orbit_holes(true);
			enable(s_trip3, false);
			enable(s_trip8, false);
			note(568) = lit(568);
			group_all(left_orbit_light_group, FtLiteShowDark);
			group_all(right_orbit_light_group, FtLiteShowDark);
			tell(Ml[51], LiteFlash, -1.0f);
			for (int n = 4; n <= 8; n++)
				flash(n);
			flash(568);
			flash(567);
			tell(light_sweeps, FtSweepStart, 4.0f);
			off(520);
			off(521);
			music(3);
			sound(99);
			say(3066, -1.0f);
			break;
		case Hit:
			if (dynamic_cast<TLightRollover*>(part))
				raise_jackpot(50000);
			break;
		case ShowText:
			// with the ball in the hold, the loot is counted out
			if (Step == 0)
				break;
			if (Step == 1)
			{
				tell(mode_timer, TimerStart, -1.0f);
				sound(28);
			}
			if (Step <= 8)
			{
				char one[2] = {"LMNOPQRS"[std::max(Step, 1) - 1], 0};
				if (!picture(one, 0.25f) && Box)
					Box->Display(" ", 0.25f);
				Step++;
			}
			else if (Step == 9)
			{
				int total = count_on(coin_light_group) * 500000 + count_on(special_treasure_light_group) * 500000 +
					count_on(map_piece_light_group) * 1000000 + note(606) * 1000000;
				multiplier_max();
				max_crew();
				award_jackpot();
				say(3003, 4.0f, award(nullptr, total));
				Step++;
			}
			else
			{
				mission(Expired, nullptr);
				upper_hole_fire(0.0f);
				start_quest(ModeLavaBall);
			}
			break;
		case Expired:
			map_lights_out();
			orbit_holes(false);
			quest_played();
			enable(s_trip3, true);
			enable(s_trip8, true);
			group_all(left_orbit_light_group, FtLiteShowEnd);
			group_all(right_orbit_light_group, FtLiteShowEnd);
			group_all(left_orbit_combo_light_group, LiteOff);
			group_all(right_orbit_combo_light_group, LiteOff);
			tell(Li[568], note(568) ? LiteOn : LiteOff);
			off(567);
			// the map starts again
			group_all(map_piece_light_group, LiteSetOff);
			group_all(map_piece_light_group, LiteFlashThenOff, 1.0f);
			for (int n = 552; n <= 557; n++)
				off(n);
			TreasureSpent = 1;
			break;
		default:
			break;
		}
	}

	void multiball_over()
	{
		quest_ends();
		clear_text();
		switch_on(a_kick1, false);
	}

	// Lava-Ball: three balls, from the lock and the upper hole
	void mode_lava_ball(int code, TPinballComponent*)
	{
		switch (code)
		{
		case Begin:
			quest_begins();
			switch_on(a_kick1, true);
			enable(s_oneway12, false);
			if (LockedBalls == 0)
				upper_hole_fire(2.0f);
			if (LockedBalls <= 1)
				upper_hole_fire(1.0f);
			balls() += 2;
			LockedBalls = 0;
			clear_text();
			sound(32);
			say(3055, -1.0f);
			break;
		case ShowText:
			say(3055, -1.0f);
			break;
		case BallLost:
			if (balls() != 1)
				break;
			multiball_over();
			Mode = ModePlay;
			swords_out(true);
			mission(Begin, nullptr);
			break;
		default:
			break;
		}
	}

	// Jail break: every ball in the lock comes out
	void mode_jail_break(int code, TPinballComponent*)
	{
		switch (code)
		{
		case Begin:
			if (!LockedBalls)
			{
				tavern_lights_out(true);
				start_mode(ModePlay);
				break;
			}
			quest_begins();
			note(a_spot11) = 15;
			swords_show();
			balls() += LockedBalls;
			LockedBalls = 0;
			for (int n = 530; n <= 532; n++)
			{
				tell(Li[n], LiteSetOn);
				flash_then_off(n);
			}
			switch_on(a_kick1, true);
			enable(s_oneway12, false);
			award(nullptr, 100000);
			clear_text();
			sound(95);
			say(3056, -1.0f);
			break;
		case ShowText:
			say(3056, -1.0f);
			break;
		case BallLost:
			if (balls() != 1)
				break;
			multiball_over();
			Mode = ModePlay;
			mission(Begin, nullptr);
			tavern_lights_out(false);
			swords_out(true);
			break;
		default:
			break;
		}
	}

	// A tilt, or the last ball of the game: everything is switched off and the lock lets its balls go
	void mode_tilt(int code, TPinballComponent*)
	{
		if (code == Begin)
		{
			enable(a_kick2, false);
			enable(s_bwal610, false);
			switch_on(a_kick1, true);
			enable(s_oneway12, false);
			for (int i = 0; i < 6; i++)
				switch_on(magnet(i), false);
			switch_on(a_kout1, false);
			switch_on(a_kout2, false);
			if (LockedBalls > 0)
			{
				balls() += LockedBalls;
				LockedBalls = 0;
			}
		}
		else if (code == BallLost && balls() == 1)
			switch_on(a_kick1, false);
	}

	// ---- the bonus count at the end of a ball ----
	void bonus_next();

	void mode_bonus(int code, TPinballComponent* part)
	{
		switch (code)
		{
		case FlipperPressed:
			BonusFast = 1;
			clear_text();
			bonus_next();
			break;
		case BallLost:
			if (BonusStep >= 6)
				bonus_next();
			break;
		case TimeUp:
			if (part == mode_timer)
			{
				EndOfBall = 0;
				BonusStep = 8;
				bonus_next();
			}
			break;
		case Begin:
			BonusFast = 0;
			BonusStep = 0;
			BonusTotal = 0;
			tell(mode_timer, TimerStart, 30.0f);
			if (T->TiltLockFlag && EndOfBall != 1)
				BonusStep = 6; // a tilted ball earns no bonus
			clear_text();
			sound(42);
			bonus_next();
			break;
		case ShowText:
			bonus_next();
			break;
		default:
			break;
		}
	}

	void bonus_end()
	{
		if (EndOfBall)
		{
			if (balls())
				return; // the balls let out of the lock are still rolling
			EndOfBall = 0;
		}
		tell(mode_timer, TimerStart, -1.0f);
		if (T->ExtraBalls)
		{
			T->ExtraBalls--;
			say(2011 + std::min(T->CurrentPlayer, 3), -1.0f);
			tell(T, TiltUnlock);
		}
		else
		{
			T->ChangeBallCount(T->BallCount - 1);
			if (T->CurrentPlayer + 1 == T->PlayerCount && !T->BallCount)
			{
				group_all(T->LightGroup, LiteOff);
				start_mode(ModeGameOver);
				return;
			}
			tell(T, TiltUnlock);
			tell(T, NextPlayer);
		}
		tell(s_launcher1, PlungerServe, 0.96f);
		start_mode(ModeSkillShot);
	}

	void bonus_next()
	{
		for (;;)
		{
			int step = BonusStep++;
			int points = 0, text = 0;
			switch (step)
			{
			case 0:
				points = note(606) * 200000; // quests played
				text = 3029;
				break;
			case 1:
				points = note(607) * 250000; // map pieces
				text = 3030;
				break;
			case 2:
				points = note(special_treasure_light_group) * 100000;
				text = 3031;
				break;
			case 3:
				points = note(drain); // the bonus held over from the last ball
				text = 3032;
				break;
			case 4:
				// the ship's hold (during a mutiny) carries the whole bonus to the next ball as well
				if (lit(570))
				{
					off(570);
					note(drain) = BonusTotal;
				}
				else
					note(drain) = 0;
				if (!BonusTotal)
					continue;
				award_plain(nullptr, BonusTotal);
				if (BonusFast)
					continue;
				say(3033, 2.0f, BonusTotal);
				sound(74);
				return;
			default:
				bonus_end();
				return;
			}
			if (!points)
				continue;
			BonusTotal += points;
			if (BonusFast)
				continue;
			say(text, 2.0f, points);
			sound(84);
			return;
		}
	}

	// ---- every event goes through here before the part's own rule ----
	void run_mode(int mode, int code, TPinballComponent* part)
	{
		if (code == Begin)
			quest_light(mode, true);
		else if (code == Expired)
		{
			if (mode >= ModeAttack && mode <= ModeLoot)
				raise_jackpot(750000);
			quest_light(mode, false);
		}
		switch (mode)
		{
		case ModeNone: break;
		case ModeGameOver: mode_game_over(code, part); break;
		case ModePlay: mode_play(code, part); break;
		case ModeSkillShot: mode_skill_shot(code, part); break;
		case ModeAttack: mode_attack(code, part); break;
		case ModeBermuda: mode_bermuda(code, part); break;
		case ModeStorm: mode_storm(code, part); break;
		case ModeTavern: mode_tavern(code, part); break;
		case ModeTreasureHunt: mode_treasure_hunt(code, part); break;
		case ModeMutiny: mode_mutiny(code, part); break;
		case ModeSwordFight: mode_sword_fight(code, part); break;
		case ModeLoot: mode_loot(code, part); break;
		case ModeLavaBall: mode_lava_ball(code, part); break;
		case ModeJailBreak: mode_jail_break(code, part); break;
		case ModeBonus: mode_bonus(code, part); break;
		case ModeTilt: mode_tilt(code, part); break;
		default: start_mode(ModePlay); break;
		}
	}

	void mission(int code, TPinballComponent* part)
	{
		if (!Box)
			return;
		if (part && code == Hit)
		{
			// letters count for the bonus; targets and holes feed the jackpot
			if (dynamic_cast<TPopupTarget*>(part))
			{
				LettersHit++;
				raise_jackpot(20000);
			}
			else if (dynamic_cast<TSoloTarget*>(part))
				raise_jackpot(20000);
			else if (dynamic_cast<TSink*>(part))
				raise_jackpot(40000);
		}
		// when a message has run its time, the mode's standing message comes back
		if (code == 1009 || (code == TimeUp && part == Box && !Box->Message1))
			code = ShowText;
		int mode = Mode;
		run_mode(mode, code, part);
		if (code == Expired)
			start_plain(ModePlay);
	}

	// ================= the list of parts and their rules =================
	link Links[] = {
		{"s_launcher1", launcher, {}},
		{"v_lite569", saver_light, {}},
		{"drain", drain_rule, {}},
		{"a_bump1", bumper, {1500, 3000, 4500, 6000, 7500, 9000, 10500}},
		{"a_bump2", bumper, {1500, 3000, 4500, 6000, 7500, 9000, 10500}},
		{"a_bump3", bumper, {1500, 3000, 4500, 6000, 7500, 9000, 10500}},
		{"a_drop5", drop_target, {3000, 25000}},
		{"a_drop6", drop_target, {3000, 25000}},
		{"a_drop7", drop_target, {3000, 25000}},
		{"a_drop8", drop_target, {3000, 25000}},
		{"a_drop9", drop_target, {3000, 25000}},
		{"a_drop13", drop_target, {4000, 30000}},
		{"a_drop14", drop_target, {4000, 30000}},
		{"a_drop15", drop_target, {4000, 30000}},
		{"a_drop10", drop_target, {5000, 35000}},
		{"a_drop11", drop_target, {5000, 35000}},
		{"a_drop12", drop_target, {5000, 35000}},
		{"a_rebo1", slingshot_left, {350}},
		{"a_rebo2", slingshot_right, {350}},
		{"a_spot102", quest_target, {50000}},
		{"a_spot11", sword_target, {1000, 15000}},
		{"a_spot8", sword_target, {1000, 15000}},
		{"a_spot9", sword_target, {1000, 15000}},
		{"a_spot10", sword_target, {1000, 15000}},
		{"a_spot4", gate_target, {5000, 20000}},
		{"a_spot5", gate_target, {5000, 20000}},
		{"a_spot6", tavern_target, {5000}},
		{"a_sink17", hideaway, {40000}},
		{"a_sink15", hideaway, {40000}},
		{"a_sink14", hideaway, {40000}},
		{"a_sink4", ship_hold, {100000}},
		{"a_sink9", orbit_hole, {40000}},
		{"a_sink12", orbit_hole, {40000}},
		{"a_sink5", tavern_door, {75000, 200000}},
		{"a_sink6", tavern_door, {75000, 200000}},
		{"a_sink7", tavern_door, {75000, 200000}},
		{"a_ramp8", left_island_ramp,
			{25000, 50000, 75000, 150000, 175000, 200000, 275000, 300000, 325000, 425000, 450000, 475000}},
		{"a_ramp5", right_island_ramp,
			{25000, 50000, 75000, 150000, 175000, 200000, 275000, 300000, 325000, 425000, 450000, 475000}},
		{"a_ramp13", port_ramp, {50000}},
		{"s_trip1", lock_gate_opener, {}},
		{"s_hole19", lock_hole, {}},
		{"s_trip2", lock_gate_closer, {}},
		{"s_rexit8", wire_ramp, {100000}},
		{"s_trip3", orbit,
			{25000, 50000, 75000, 150000, 175000, 200000, 275000, 300000, 325000, 425000, 450000, 475000}},
		{"s_trip8", orbit,
			{25000, 50000, 75000, 150000, 175000, 200000, 275000, 300000, 325000, 425000, 450000, 475000}},
		{"s_trip11", top_lane_1, {25000}},
		{"a_roll3", top_lane_5, {25000}},
		{"a_roll5", inlane_left, {10000}},
		{"a_roll1", inlane_right, {10000}},
		{"a_roll2", south_lane, {25000, 50000, 75000}},
		{"a_roll9", east_lane_1, {25000, 50000, 75000}},
		{"a_roll8", east_lane_2, {25000, 50000, 75000}},
		{"a_roll6", west_lane, {25000, 50000, 75000}},
		{"a_roll12", island_lane_1, {1200, 20000}},
		{"a_roll11", island_lane_2, {1200, 20000}},
		{"a_roll10", island_lane_3, {1200, 20000}},
		{"a_flip1", flipper, {}},
		{"a_flip2", flipper, {}},
		{"v_lite544", kickback_light, {}},
		{"a_kick2", kickback, {5000}},
		{"s_oneway7", lock_exit, {}},
		{"s_oneway3", launch_lane_exit, {}},
		{"a_sink8", upper_hole, {}},
		{"a_kout2", whirlpool, {}},
		{"a_kout1", whirlpool, {}},
		{"s_magnet1", magnet_rule, {}},
		{"s_magnet2", magnet_rule, {}},
		{"s_magnet3", magnet_rule, {}},
		{"s_magnet4", magnet_rule, {}},
		{"s_magnet5", magnet_rule, {}},
		{"s_magnet6", magnet_rule, {}},
	};

	link* link_of(TPinballComponent* part)
	{
		if (part)
			for (auto& l : Links)
				if (l.Part == part)
					return &l;
		return nullptr;
	}
}

// ================= what the engine calls =================

int ft_pirates::music_wanted = 0;

void ft_pirates::make_links(TPinballTable* table)
{
	T = table;
	Box = pinball::InfoTextBox;
	for (auto& l : Li)
		l = nullptr;
	for (auto& l : Ml)
		l = nullptr;
	for (auto& w : Wave)
		w = nullptr;
	for (auto component : table->ComponentList)
	{
		const char* name = component->GroupName;
		if (!name)
			continue;
		int n = 0;
		char tail = 0;
		if (sscanf(name, "v_lite%d%c", &n, &tail) == 1 && n > 0 && n < 800)
			Li[n] = dynamic_cast<TLight*>(component);
		else if (sscanf(name, "v_mlite%d%c", &n, &tail) == 1 && n > 0 && n < 128)
			Ml[n] = dynamic_cast<TLight*>(component);
		else if (sscanf(name, "tabb%2dwav%c", &n, &tail) == 2 && tail == 'e' && n >= 0 && n < 100)
			Wave[n] = dynamic_cast<TSound*>(component);
	}
#define X(name) name = find(#name);
	PIRATE_PARTS(X)
#undef X
	for (auto& l : Links)
		l.Part = find(l.Name);
	Mode = ModeNone;
	Multiplier = 1;
	LastScorer = nullptr;
	SaverState = DrainState = EndOfBall = 0;
}

void ft_pirates::fields(saved_state& s)
{
	s(Mode, Multiplier, SaverState, DrainState, EndOfBall, Step, Step2, NoHeldBall, LettersHit, LockedBalls);
	s(ChestStep, CoinsBuried, BuriedTreasure, BuriedBonus, BuriedJackpot, BuriedExtraBall, TreasureSpent);
	s(BermudaPattern, StormNeeds, StormPays, BonusFast, BonusStep, BonusTotal, music_wanted);
	s.part(LastScorer);
}

void ft_pirates::clear_links()
{
	T = nullptr;
	Box = nullptr;
}

void ft_pirates::handler(int code, TPinballComponent* part)
{
	if (!T)
		return;
#ifdef FT_TRACE
	// Test aid: a file named by FT_SCRIPT holds lines "milliseconds mode N" (start mode N) and
	// "milliseconds hit NAME" (a ball hit on that part), played in order as the game's clock passes them
	{
		static FILE* script = getenv("FT_SCRIPT") ? fopen(getenv("FT_SCRIPT"), "r") : nullptr;
		static int at = -1;
		static char what[16], name[32];
		static bool busy = false;
		while (script && !busy)
		{
			if (at < 0 && fscanf(script, "%d %15s %31s", &at, what, name) != 3)
			{
				fclose(script);
				script = nullptr;
				break;
			}
			if (at > pb::time_ticks)
				break;
			at = -1;
			busy = true;
			fprintf(stderr, "  script: %s %s\n", what, name);
			if (!strcmp(what, "mode"))
				start_mode(atoi(name));
			else if (find(name))
				ft_pirates::handler(atoi(what) ? atoi(what) : Hit, find(name));
			busy = false;
		}
	}
	fprintf(stderr, "[%d] %s %d mode %d balls %d score %d\n", pb::time_ticks, part && part->GroupName ? part->GroupName : "-",
	        code, Mode, T->MultiballCount, T->CurScore);
#endif
#ifdef FT_TRACE
	if (code == TimeUp && (part == mode_timer || part == light_sweeps))
		for (auto ball : T->BallList)
			fprintf(stderr, "    ball at %.2f %.2f z %.2f active %d speed %.2f level %d\n", ball->Position.X, ball->Position.Y,
			        ball->Position.Z, ball->ActiveFlag, ball->Speed, ball->FieldFlag);
#endif
	mission(code, part);
	auto l = link_of(part);
	if (l)
		l->Rule(code, part);
}

void ft_pirates::table_event(int code)
{
	if (!T)
		return;
	switch (code)
	{
	case TiltLock:
		start_mode(ModeTilt);
		break;
	case 1014: // new game
		jackpot() = 1000000;
		SaverState = 0;
		enable(s_oneway12, false);
		EndOfBall = 0;
		TreasureSpent = 0;
		ChestStep = 0;
		CoinsBuried = 1;
		BuriedTreasure[0] = BuriedTreasure[1] = -1;
		BuriedBonus = BuriedJackpot = BuriedExtraBall = 0;
		map_lights_out();
		orbit_holes(false);
		music(1);
		LockedBalls = 0;
		LastScorer = nullptr;
		enable(a_kick2, false);
		enable(s_bwal610, false);
		switch_on(a_kick1, false);
		switch_on(a_kout1, false);
		switch_on(a_kout2, false);
		off(606);
		Mode = ModeNone;
		break;
	default:
		break;
	}
}
