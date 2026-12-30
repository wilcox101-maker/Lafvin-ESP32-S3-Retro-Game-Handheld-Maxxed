// The rules of Dragon's Keep, the castle table of Full Tilt! Pinball.
//
// How this was made: the table's own program was read (never run) to learn what each target, lane and hole does, and
// the rules were then written afresh here for this engine. The table's pictures, sounds and words are not in this
// file or anywhere in the repository: they come from the player's own DRAGON.DAT, SOUND folder and DRAGON.EXE.
// Point values and timings are the table's, as game facts.
//
// Words used below: a "quest" is one of the five timed modes (gems, wizard, prison, gargoyle, well). One of them is
// always waiting; the wizard's tower (every second visit), the well, the dungeon and the skill shot can start it.
// The "dragon" is the last mode, opened by the three sword targets or by finishing all five quests.
//
// Copyright (C) 2026 wilcox101-maker. Licence: MIT, as the engine (see LICENSE).
#include "pch.h"
#include "ft_dragon.h"
#include "saved_state.h"

#include "ft_text.h"
#include "pb.h"
#include "pinball.h"
#include "TFullTilt.h"
#include "TLight.h"
#include "TLightGroup.h"
#include "TPinballTable.h"
#include "TPlunger.h"
#include "TBumper.h"
#include "TFlagSpinner.h"
#include "TKickback.h"
#include "TKickout.h"
#include "TPopupTarget.h"
#include "TRamp.h"
#include "TRollover.h"
#include "TSink.h"
#include "TSoloTarget.h"
#include "TSound.h"
#include "TTextBox.h"

namespace
{
	// ---- what the engine's parts are told (the engine's own message numbers, named) ----
	enum : int
	{
		LiteSetOff = 0, LiteSetOn = 1, LiteFlash = 7, LiteOnFor = 9, LiteFlashThenOn = 15, LiteFlashThenOff = 16,
		LiteOn = 19, LiteOff = 20,
		GroupWalkBack = 26, GroupStepUp = 32, GroupStepDown = 33, GroupStop = 34, GroupCountOn = 37,
		GroupNextOn = 41, GroupNextOff = 42, GroupNotifyIn = 43,
		TargetOff = 49, TargetOn = 50,
		WallDown = 51, WallUp = 52,
		KickoutFire = 55, SinkFire = 56, TimerStart = 59,
		TiltLock = 1011, TiltUnlock = 1012, PlungerFeed = 1015, PlungerServe = 1016, PlungerAddBall = 1018,
		NextPlayer = 1021, GameOver = 1022, Reset = 1024,
	};

	// ---- what the parts report (control::handler codes) ----
	enum : int
	{
		FlipperPressed = 1, HoleCaught = 57, HoleLetGo = 58, TimeUp = 60, Notify = 61, Hit = 63,
		RampEntered = 84,
	};

	// ---- what a mode is told ----
	enum mode_event : int
	{
		Begin = 79, // the mode has just been chosen
		ShowText = 80, // put the mode's standing message back on the display
		Resume = 81, // the player earned the mode back during the last-chance countdown
		Expired = 82, // the last-chance countdown ran out
		BallLost = 83,
	};

	enum game_mode : int
	{
		ModeGameOver = 0, ModeIdle = 1, ModePlay = 2, ModeLastChance = 3, ModeGems = 4, ModeWizard = 5,
		ModePrison = 6, ModeGargoyle = 7, ModeWell = 8, ModeDragon = 9, ModeSkillShot = 10, ModeBonus = 11,
		ModeEggs = 12, ModeSiege = 13, ModeTwoBall = 14, ModeFourBall = 15,
	};

	typedef void (*part_rule)(int code, TPinballComponent* part);

	struct link
	{
		const char* Name;
		part_rule Rule;
		int Scores[5];
		TPinballComponent* Part;
	};

	TPinballTable* T;
	TTextBox* Box;
	TLight* Li[128]; // v_lite1 .. v_lite126
	TSound* Wave[100];
	TPinballComponent* LastScorer;

	// parts that the rules talk to by name
#define DRAGON_PARTS(X) \
	X(drain) X(s_plunger1) X(s_oneway2) X(s_oneway5) X(a_bump1) X(a_bump3) X(a_bump4) \
	X(a_spot1) X(a_spot2) X(a_spot3) X(a_spot4) X(a_spot5) X(a_spot6) X(a_spot7) X(a_spot8) X(a_spot10) \
	X(a_spot12) X(a_spot14) X(a_spot19) X(a_spot22) X(a_spot26) X(a_spot28) \
	X(a_center_post) X(a_bloce) X(a_blocf) X(a_sword) X(a_jaw) X(a_rocka) X(a_rockb) X(s_bwal170) \
	X(a_sink1) X(a_sink2) X(a_sink4) X(a_sink9) X(a_sink10) X(a_sink13) X(a_sink15) X(a_sink16) X(a_sink17) \
	X(a_sink18) X(a_sink19) X(a_kick1) X(a_kout1) X(a_kout2) X(a_kout3) X(s_hole118) \
	X(a_ramp6) X(a_ramp103) X(a_ramp107) X(a_accl1) X(a_flip1) X(a_flip2) X(a_flip3) \
	X(a_dvtraa) X(a_dvtrab) X(a_dvtrba) X(a_dvtrbb) X(a_dvtrca) X(a_dvtrcb) X(a_dvtrda) X(a_dvtrdb) \
	X(mode_timer) X(light_sweeps) \
	X(spell_spot_light_group) X(gargoyle_spot_light_group) X(dragon_fire_light_group) X(dragon_mouth_light_group) \
	X(dragon_egg_light_group) X(dragon_letter_light_group) X(outlane_kicker_light_group) X(well_light_group) \
	X(gem_light_group) X(prison_window_light_group) X(watch_window_light_group) X(gate_window_light_group)
#define X(name) TPinballComponent* name;
	DRAGON_PARTS(X)
#undef X

	// ---- the state the rules keep besides what the lights and parts remember per player ----
	int Mode; // game_mode
	int SavedMode; // the quest that the last-chance countdown can bring back
	int Multiplier; // every score is multiplied by this (1 to 5)
	int SaverState; // ball saver at the plunger: 3 = lit, 2 and 1 = just left the lane, 0 = off
	int DrainState; // what the drain's timer has to do
	int EndOfBall; // 1 or 2 while the last ball's bonus is counted (2: the table was tilted)
	int BallGone; // the single ball has reached the drain
	int HeldBall; // a mode is starting with the ball held in a hole or sink
	int JawOpen, FireDirection;
	int BumperHits, TreasuresFound; // counted for the bonus
	int PrisonLockWas; // how the prison lock stood when its quest began
	int DragonTime, DragonIntro, BallInJaw; // seconds allowed for the dragon, its opening show, ball on the jaw ramp
	int EggsToSpend, EggTreasure;
	int BonusFast, BonusStep, BonusTotal;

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

	TLightGroup* group(TPinballComponent* part)
	{
		return static_cast<TLightGroup*>(part);
	}

	bool lit(TLight* l)
	{
		return l && (l->BmpIndex1 || l->FlasherFlag2 || l->FlasherActive);
	}

	bool flashing(TLight* l)
	{
		return l && l->FlasherActive;
	}

	void flash(int n, float time = -1.0f) { tell(Li[n], LiteFlash, time); }
	void on(int n) { tell(Li[n], LiteOn); }
	void off(int n) { tell(Li[n], LiteOff); }
	void flash_then_on(int n, float time = 1.0f) { tell(Li[n], LiteFlashThenOn, time); }
	void flash_then_off(int n, float time = 1.0f) { tell(Li[n], LiteFlashThenOff, time); }
	int& note(int n) { return Li[n]->MessageField; } // a light's per-player memory

	// Dark the light (or every light of a group) for a show, light it for a show, or give it back
	void show(TPinballComponent* part, int code)
	{
		auto grp = dynamic_cast<TLightGroup*>(part);
		if (!grp)
		{
			tell(part, code);
			return;
		}
		for (auto light : grp->List)
			light->Message(code, 0.0f);
	}
	void show_dark(TPinballComponent* part) { show(part, FtLiteShowDark); }
	void show_lit(TPinballComponent* part) { show(part, FtLiteShowLit); }
	void show_end(TPinballComponent* part) { show(part, FtLiteShowEnd); }

	void group_all(TPinballComponent* part, int code, float value = 0.0f)
	{
		auto grp = dynamic_cast<TLightGroup*>(part);
		if (grp)
			for (auto light : grp->List)
				light->Message(code, value);
	}

	void enable(TPinballComponent* part, bool yes)
	{
		if (part)
			part->ActiveFlag = yes;
	}

	void diverter(TPinballComponent* part, bool yes)
	{
		tell(part, yes ? FtPartOn : FtPartOff);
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

	// The original shows small pictures in the message box (a sword, eggs, the letters of DRAGON): they are the
	// characters of a second font in the table file, so a picture is a character
	void picture(char which, float time)
	{
		char text[2] = {which, 0};
		if (Box)
			Box->Display(text, time, true);
	}

	void clear_text()
	{
		if (Box)
			Box->Clear();
	}

	// The original stops what is playing and starts the tune from its beginning, the same tune included
	void music(int track)
	{
		ft_dragon::music_wanted = track;
		midi::play_track(track, true);
	}

	int balls()
	{
		return T->MultiballCount;
	}

	// ---- scoring ----
	int& jackpot() { return T->ScoreSpecial2; }
	int& dragon_value() { return T->ScoreSpecial3; }

	void scorer(TPinballComponent* part);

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

	link* link_of(TPinballComponent* part);

	int award_step(TPinballComponent* part, int step)
	{
		auto l = link_of(part);
		return award(part, l && step >= 0 && step < 5 ? l->Scores[step] : 0);
	}

	void raise_jackpot(int points)
	{
		jackpot() = std::min(jackpot() + points, 10000000);
	}

	void raise_dragon_value(int points)
	{
		dragon_value() = std::min(dragon_value() + points, 20000000);
	}

	void award_jackpot(bool show_it)
	{
		sound(43);
		award(nullptr, jackpot());
		if (show_it)
			picture('"', 2.0f);
	}

	void extra_ball(float text_time)
	{
		T->ExtraBalls = 1;
		sound(21);
		if (text_time >= 0.0f)
			say(3011, text_time);
	}

	void mission(int code, TPinballComponent* part);
	void run_mode(int mode, int code, TPinballComponent* part);

	void start_mode(int mode)
	{
		Mode = mode;
		mission(Begin, nullptr);
	}

	// ---- the three ball savers: outlane kicker, centre post, left gate ----
	void timed_wall(int code, TPinballComponent* wall, int light);
	void center_post(int code, TPinballComponent* = nullptr) { timed_wall(code, a_center_post, 38); }
	void left_gate(int code, TPinballComponent* = nullptr) { timed_wall(code, a_bloce, 39); }

	void arm_kicker(bool announce)
	{
		enable(a_kick1, true);
		note(37) = 0;
		flash_then_on(37, 2.0f);
		group_all(outlane_kicker_light_group, LiteFlashThenOn, 1.0f);
		if (announce)
		{
			picture('+', 2.0f);
			sound(41);
		}
	}

	void timed_wall(int code, TPinballComponent* wall, int light)
	{
		auto blocker = static_cast<TStateBlocker*>(wall);
		switch (code)
		{
		case WallUp:
			wall->MessageField = 1;
			tell(wall, WallUp);
			tell(wall, FtBlockerReportIn, static_cast<float>(blocker->UpTime));
			flash_then_on(light, 2.0f);
			break;
		case WallDown:
			wall->MessageField = 0;
			tell(wall, WallDown);
			off(light);
			break;
		case TimeUp:
			if (wall->MessageField == 1)
			{
				// nearly over: the light flashes for the last few seconds
				wall->MessageField = 2;
				tell(wall, FtBlockerReportIn, static_cast<float>(blocker->WarnTime));
				flash_then_off(light, static_cast<float>(blocker->WarnTime));
			}
			else
			{
				wall->MessageField = 0;
				tell(wall, WallDown);
			}
			break;
		default:
			break;
		}
	}

	// One of the three savers that is not already lit, picked at random
	void random_saver()
	{
		int choice[3], count = 0;
		if (!lit(Li[37])) choice[count++] = 0;
		if (!lit(Li[38])) choice[count++] = 1;
		if (!lit(Li[39])) choice[count++] = 2;
		if (!count)
			return;
		switch (choice[dice(count)])
		{
		case 0:
			arm_kicker(true);
			break;
		case 1:
			sound(40);
			center_post(WallUp);
			picture('*', 2.0f);
			break;
		default:
			sound(42);
			left_gate(WallUp);
			picture(')', 2.0f);
			break;
		}
		award(nullptr, 100000);
	}

	// ---- dragon eggs ----
	void lay_eggs(int count)
	{
		for (; count > 0; count--)
			tell(dragon_egg_light_group, GroupNextOn, 1.0f);
		sound(27);
		int eggs = tell(dragon_egg_light_group, GroupCountOn);
		picture('#', 2.0f);
		award(nullptr, eggs * 100000);
	}

	// ---- bumpers raise the multiplier ----
	void raise_multiplier()
	{
		static const int bonus[4] = {25000, 35000, 45000, 55000};
		for (int i = 0; i < 4; i++)
		{
			if (lit(Li[33 + i]))
				continue;
			flash_then_on(33 + i);
			Multiplier = i + 2;
			award_plain(nullptr, bonus[i]);
			picture('(', 2.0f);
			break;
		}
		sound(39);
	}

	// ---- the four treasures: 30 seconds of dragon value, the upper kick-out, bonus held, the right gate ----
	void right_gate(int code, TPinballComponent* = nullptr);

	int pick_treasure()
	{
		static const int lights[4] = {28, 29, 31, 32};
		int choice[4], count = 0;
		for (int i = 0; i < 4; i++)
			if (!lit(Li[lights[i]]))
				choice[count++] = i;
		return count ? choice[dice(count)] : -1;
	}

	void give_treasure(int which)
	{
		TreasuresFound++;
		switch (which)
		{
		case 0:
			tell(Li[28], LiteOnFor, 30.0f);
			break;
		case 1:
			flash_then_on(29);
			flash_then_on(30);
			enable(a_kout3, true);
			break;
		case 2:
			flash_then_on(31);
			break;
		default:
			right_gate(WallDown);
			break;
		}
		award(nullptr, 120000);
		sound(35);
		picture('$', 2.0f);
	}

	void random_treasure()
	{
		int which = pick_treasure();
		if (which != -1)
			give_treasure(which);
	}

	void clear_treasures()
	{
		off(28);
		off(29);
		off(30);
		tell(a_kout3, Reset);
		off(31);
		right_gate(WallUp);
	}

	// The right gate is open while its treasure lasts: "WallDown" opens it for a while, "WallUp" shuts it
	void right_gate(int code, TPinballComponent*)
	{
		auto blocker = static_cast<TStateBlocker*>(a_blocf);
		switch (code)
		{
		case WallDown:
			a_blocf->MessageField = 1;
			tell(a_blocf, WallDown);
			tell(a_blocf, FtBlockerReportIn, static_cast<float>(blocker->UpTime));
			tell(Li[32], LiteOnFor, static_cast<float>(blocker->UpTime));
			break;
		case TimeUp:
			if (a_blocf->MessageField == 1)
			{
				a_blocf->MessageField = 2;
				tell(a_blocf, FtBlockerReportIn, static_cast<float>(blocker->WarnTime));
				flash(32, static_cast<float>(blocker->WarnTime));
				break;
			}
			a_blocf->MessageField = 0;
			tell(a_blocf, WallUp);
			break;
		case WallUp:
			tell(a_blocf, FtBlockerReportIn, -1.0f);
			off(32);
			a_blocf->MessageField = 0;
			tell(a_blocf, WallUp);
			break;
		default:
			break;
		}
	}

	// ---- the sword: three targets in turn, then the dragon ----
	void set_sword(int left)
	{
		if (left >= 0 && left < 3)
			sound(13);
		tell(a_sword, left == 3 ? WallUp : FtBlockerStepTo, left == 2 ? 1.0f : 0.0f);
		tell(a_spot19, left == 3 ? TargetOn : TargetOff);
		tell(a_spot26, left == 2 ? TargetOn : TargetOff);
		tell(a_spot28, left == 1 || left == 0 ? TargetOn : TargetOff);
		switch (left)
		{
		case 3:
			flash(16);
			off(17);
			off(18);
			break;
		case 2:
			on(16);
			flash(17);
			off(18);
			break;
		case 1:
			on(16);
			on(17);
			flash(18);
			break;
		case 0:
			flash(16);
			flash(17);
			flash(18);
			break;
		default:
			off(16);
			off(17);
			off(18);
			break;
		}
	}

	// ---- the three locks (prison, watch tower, gate house) ----
	void locks_dark()
	{
		for (int n = 48; n <= 50; n++)
		{
			show_dark(Li[n]);
			note(n) = 0;
		}
		enable(a_sink18, false);
		enable(a_sink17, false);
	}

	void siege_check()
	{
		if (lit(Li[48]) && lit(Li[49]) && lit(Li[50]))
			start_mode(ModeSiege);
	}

	// Gives the lock lights back after a show and works out which lock is open (the flashing one)
	void locks_back()
	{
		for (int n = 48; n <= 50; n++)
			show_end(Li[n]);
		int open = flashing(Li[48]) ? 48 : flashing(Li[49]) ? 49 : flashing(Li[50]) ? 50 : 0;
		enable(a_sink18, open == 48);
		enable(a_sink17, open == 49);
		for (int n = 48; n <= 50; n++)
			note(n) = open == n;
		if (!open)
			siege_check();
	}

	void set_way_to_locks(bool open)
	{
		if (open)
		{
			on(47);
			diverter(a_dvtraa, false);
			diverter(a_dvtrab, true);
		}
		else
		{
			off(47);
			diverter(a_dvtraa, true);
			diverter(a_dvtrab, false);
		}
	}

	void set_way_to_gate(bool open)
	{
		if (open)
		{
			flash_then_on(125);
			off(126);
			diverter(a_dvtrda, false);
			diverter(a_dvtrdb, true);
		}
		else
		{
			off(125);
			flash_then_on(126);
			diverter(a_dvtrda, true);
			diverter(a_dvtrdb, false);
		}
	}

	bool locks_stay_open()
	{
		return Mode == ModePrison || Mode == ModeSiege;
	}

	// The two side lanes each have a pair of diverters; "true" sends the ball the other way
	void set_side_lanes(bool left_turned, bool right_turned)
	{
		diverter(a_dvtrba, left_turned);
		diverter(a_dvtrbb, !left_turned);
		diverter(a_dvtrca, right_turned);
		diverter(a_dvtrcb, !right_turned);
	}

	// Opens the next lock that is not yet full
	void open_next_lock()
	{
		set_way_to_locks(true);
		set_way_to_gate(true);
		for (int n = 48; n <= 50; n++)
		{
			if (!lit(Li[n]))
			{
				flash(n);
				break;
			}
		}
		locks_back();
	}

	// ---- quests ----
	const int QuestLight[5] = {71, 72, 73, 74, 75};

	int& pending_quest() { return a_kout2->MessageField; } // 0, or the game_mode waiting at the right hole
	int& pending_quest_light() { return a_rockb->MessageField; }

	void forget_quest()
	{
		if (pending_quest())
		{
			off(QuestLight[pending_quest_light()]);
			pending_quest() = 0;
		}
	}

	// Picks the next quest among those not yet done; with all five done the dragon wakes
	int pick_quest()
	{
		if (BallGone)
			return -1;
		forget_quest();
		int choice[5], count = 0;
		for (int i = 0; i < 5; i++)
			if (!lit(Li[QuestLight[i]]))
				choice[count++] = i;
		if (!count)
		{
			set_sword(-1);
			flash(76);
			start_mode(ModeDragon);
			return ModeDragon;
		}
		int which = choice[dice(count)];
		pending_quest_light() = which;
		pending_quest() = ModeGems + which;
		flash(QuestLight[which]);
		return pending_quest();
	}

	void quest_done()
	{
		if (pending_quest())
		{
			raise_jackpot(500000);
			note(28)++;
			on(QuestLight[pending_quest_light()]);
			pending_quest() = 0;
		}
		pick_quest();
	}

	bool start_pending_quest()
	{
		if (!pending_quest())
			return false;
		Mode = pending_quest();
		off(46);
		tell(a_rockb, WallUp, 2.0f);
		mission(Begin, nullptr);
		return true;
	}

	// Lets go of the ball that was held while a quest was announced
	void release_held_ball(TPinballComponent* sink, float delay)
	{
		if (HeldBall)
		{
			s_hole118->MessageField = 2;
			tell(s_hole118, FtHoleRelease, 0.0f);
		}
		else
			tell(sink, SinkFire, delay);
	}

	// ---- the letters D-R-A-G-O-N (lights 22 to 27): all six start the four-ball mode ----
	bool letters_check()
	{
		for (int n = 22; n <= 27; n++)
			if (!lit(Li[n]))
				return false;
		start_mode(ModeFourBall);
		return true;
	}

	// ---- the dragon's mouth ----
	void close_jaw(bool lights_back)
	{
		JawOpen = 0;
		if (lights_back)
		{
			show_end(Li[119]);
			show_end(dragon_mouth_light_group);
		}
		else
		{
			show_dark(Li[119]);
			show_dark(dragon_mouth_light_group);
		}
		show_dark(dragon_fire_light_group);
		group_all(dragon_mouth_light_group, LiteOff);
		group_all(dragon_fire_light_group, LiteOff);
		tell(dragon_fire_light_group, GroupNotifyIn, -1.0f);
		enable(Li[113], false);
		enable(Li[114], false);
		enable(Li[115], false);
		enable(s_bwal170, false);
		enable(a_ramp107, false);
		tell(a_jaw, FtBlockerStepTo, 0.0f);
	}

	void open_jaw()
	{
		JawOpen = 1;
		enable(Li[113], true);
		enable(Li[114], true);
		enable(Li[115], true);
		show_lit(Li[119]);
		show_end(dragon_mouth_light_group);
		show_end(dragon_fire_light_group);
		FireDirection = 1;
		note(113) = -1;
		tell(a_jaw, FtBlockerStepTo, 7.0f);
	}

	// ================= what each part does =================

	void rock_a(int code, TPinballComponent* part)
	{
		if (code == Notify && static_cast<TStateBlocker*>(part)->State != -1)
			tell(a_spot10, TargetOn);
	}

	void rock_b(int code, TPinballComponent* part)
	{
		if (code == Notify && static_cast<TStateBlocker*>(part)->State != -1)
			tell(a_spot14, TargetOn);
	}

	void saver_light(int code, TPinballComponent*);

	void plunger_lane_exit(int code, TPinballComponent*)
	{
		if (code == Hit && SaverState == 3)
			saver_light(TimeUp, nullptr);
	}

	// The ball saver steps down each time the ball leaves the plunger lane
	void saver_light(int code, TPinballComponent*)
	{
		if (code != TimeUp)
			return;
		if (SaverState == 3)
			SaverState = 2;
		else if (SaverState == 2)
			SaverState = 1;
		else if (SaverState == 1)
			SaverState = 0;
		else
			return;
		off(40);
	}

	void plunger(int code, TPinballComponent*)
	{
		if (code == PlungerFeed)
		{
			mission(ShowText, nullptr);
			return;
		}
		if (code != PlungerServe)
			return;

		// a new ball
		BallGone = 0;
		clear_treasures();
		locks_back();
		close_jaw(true);
		center_post(WallDown);
		left_gate(WallDown);
		enable(a_kick1, true);
		note(37) = 0;
		off(37);
		group_all(outlane_kicker_light_group, LiteOff);
		tell(outlane_kicker_light_group, GroupStepUp);
		for (int n = 33; n <= 36; n++)
			off(n);
		Multiplier = 1;
		if (!locks_stay_open())
			set_way_to_locks(false);
		set_side_lanes(false, false);
		if (!locks_stay_open())
			set_way_to_gate(false);
		set_sword(3);
		off(46);
		tell(a_rockb, WallUp);
		off(45);
		tell(a_rocka, WallUp);
		group_all(gargoyle_spot_light_group, LiteOff);
		off(67);
		off(70);
		off(68);
		note(68) = 0;
		off(69);
		note(69) = 0;
		group_all(spell_spot_light_group, LiteOff);
		a_bump1->MessageField = 0;
		BumperHits = 0;
		TreasuresFound = 0;
		LastScorer = nullptr;
		if (pick_quest() != ModeDragon)
			start_mode(ModeSkillShot);
		on(40);
		SaverState = 3;
	}

	void drain_rule(int code, TPinballComponent* part)
	{
		if (code == TimeUp)
		{
			// 3: the ball saver gives the ball back, fired at once; 2: a new ball is served
			if (!EndOfBall && DrainState == 3)
				tell(s_plunger1, PlungerAddBall, 0.96f);
			else if (!EndOfBall && DrainState == 2)
				tell(s_plunger1, PlungerServe, 0.96f);
			DrainState = 0;
			return;
		}
		if (code != Hit)
			return;

		DrainState = 1;
		if (T->TiltLockFlag)
		{
			off(40);
			SaverState = 0;
		}
		if (lit(Li[40]))
		{
			// ball saver: the same ball comes back
			DrainState = 3;
			tell(drain, Reset);
			T->BallInSink = 1;
			drain_rule(TimeUp, part);
			return;
		}
		mission(BallLost, part);
		if (!balls() && !T->ExtraBalls && T->BallCount == 1 && T->CurrentPlayer + 1 == T->PlayerCount && !EndOfBall)
		{
			// the very last ball: the locks let their balls go, with the flippers dead
			EndOfBall = T->TiltLockFlag ? 2 : 1;
			T->TiltLockFlag = 1;
			tell(a_flip1, TiltLock);
			tell(a_flip3, TiltLock);
			tell(a_flip2, TiltLock);
			static const int lock_light[3] = {50, 49, 48};
			TPinballComponent* lock_sink[3] = {a_sink16, a_sink17, a_sink18};
			for (int i = 0; i < 3; i++)
			{
				if (Li[lock_light[i]]->BmpIndex1)
				{
					Mode = ModeIdle;
					T->MultiballCount++;
					tell(lock_sink[i], SinkFire, 0.0f);
					off(lock_light[i]);
				}
			}
		}
		if (balls() && !EndOfBall)
		{
			DrainState = 0;
			return;
		}
		if (Mode != ModeBonus && Mode != ModeGameOver)
			start_mode(ModeBonus);
	}

	void bumper(int code, TPinballComponent* part)
	{
		if (code != Hit)
			return;
		if (Mode != ModeGems)
			sound(3);
		if (part == a_bump3)
			flash(65, 0.5f);
		else if (part == a_bump4)
			flash(66, 0.5f);
		if (Mode != ModeGems)
			award_step(part, 0);
		if (++a_bump1->MessageField == 10)
		{
			a_bump1->MessageField = 0;
			raise_multiplier();
		}
	}

	void slingshot_left(int code, TPinballComponent* part)
	{
		if (code == Hit)
		{
			tell(Li[120], LiteOnFor, 0.1f);
			award_step(part, 0);
		}
	}

	void slingshot_right(int code, TPinballComponent* part)
	{
		if (code == Hit)
		{
			tell(Li[121], LiteOnFor, 0.1f);
			award_step(part, 0);
		}
	}

	// ---- the five spell targets (lights 3 to 7) ----
	void spell_targets_check(TPinballComponent* part)
	{
		bool all = true;
		for (int n = 3; n <= 7; n++)
			all = all && lit(Li[n]);
		if (!all)
		{
			if (Mode != ModeGems)
			{
				award_step(part, 0);
				sound(5);
			}
			return;
		}
		for (int n = 3; n <= 7; n++)
			flash_then_off(n);
		if (Mode == ModePlay)
		{
			flash_then_on(23);
			if (letters_check())
				return;
		}
		random_treasure();
	}

	// In the well quest each spell target chooses what the well will give
	void spell_target(int code, TPinballComponent* part, int index)
	{
		if (code != Hit)
			return;
		if (Mode == ModeWell)
		{
			a_sink4->MessageField = index;
			sound(5);
			say(3039 + index, 2.0f);
			return;
		}
		flash_then_on(3 + index);
		spell_targets_check(part);
	}
	void spell_target_1(int code, TPinballComponent* part) { spell_target(code, part, 0); }
	void spell_target_2(int code, TPinballComponent* part) { spell_target(code, part, 1); }
	void spell_target_3(int code, TPinballComponent* part) { spell_target(code, part, 2); }
	void spell_target_4(int code, TPinballComponent* part) { spell_target(code, part, 3); }
	void spell_target_5(int code, TPinballComponent* part) { spell_target(code, part, 4); }

	// ---- the three key targets (lights 8 to 10): all three open a lock ----
	void key_target(int code, TPinballComponent* part, int light)
	{
		if (code != Hit)
			return;
		flash_then_on(light);
		if (!(lit(Li[8]) && lit(Li[9]) && lit(Li[10])))
		{
			if (Mode != ModeGems)
			{
				award_step(part, 0);
				sound(6);
			}
			return;
		}
		for (int n = 8; n <= 10; n++)
			flash_then_off(n);
		award_step(part, 1);
		bool wizard = false;
		if (Mode == ModePlay)
		{
			flash_then_on(27);
			wizard = letters_check();
		}
		if (!wizard)
		{
			open_next_lock();
			sound(7);
			say(3003, 2.0f);
		}
		if (Mode != ModeGems)
			sound(6);
	}
	void key_target_1(int code, TPinballComponent* part) { key_target(code, part, 8); }
	void key_target_2(int code, TPinballComponent* part) { key_target(code, part, 9); }
	void key_target_3(int code, TPinballComponent* part) { key_target(code, part, 10); }

	// ---- the four gargoyle targets (lights 11 to 14) ----
	void gargoyle_targets_check(TPinballComponent* part)
	{
		bool all = lit(Li[11]) && lit(Li[12]) && lit(Li[13]) && lit(Li[14]);
		if (!all)
		{
			if (Mode != ModeGems)
			{
				sound(8);
				award_step(part, 0);
			}
			return;
		}
		for (int n = 11; n <= 14; n++)
			flash_then_off(n);
		set_side_lanes(false, false);
		flash_then_on(56);
		flash_then_on(55);
		off(46);
		tell(a_rockb, WallUp);
		off(45);
		tell(a_rocka, WallUp);
		bool wizard = false;
		if (Mode == ModePlay)
		{
			flash_then_on(25);
			wizard = letters_check();
		}
		if (!wizard)
			say(3004, 2.0f);
		if (Mode != ModeGems)
		{
			sound(8);
			award_step(part, 0);
		}
	}

	void gargoyle_left_rock(int code, TPinballComponent* part)
	{
		if (code != Hit)
			return;
		flash(45);
		tell(a_rocka, WallDown);
		tell(a_spot10, TargetOff);
		flash_then_on(14);
		gargoyle_targets_check(part);
	}

	void gargoyle_right_rock(int code, TPinballComponent* part)
	{
		if (code != Hit)
			return;
		if (Mode == ModePlay)
			flash(46);
		tell(a_rockb, WallDown);
		tell(a_spot14, TargetOff);
		flash_then_on(12);
		gargoyle_targets_check(part);
	}

	void gargoyle_plain(int code, TPinballComponent* part, int light)
	{
		if (code != Hit)
			return;
		if (Mode == ModeGargoyle)
		{
			flash(light, 0.5f);
			raise_jackpot(250000);
			award(part, 100000);
			return;
		}
		flash_then_on(light);
		gargoyle_targets_check(part);
	}
	void gargoyle_target_2(int code, TPinballComponent* part) { gargoyle_plain(code, part, 13); }
	void gargoyle_target_4(int code, TPinballComponent* part) { gargoyle_plain(code, part, 11); }

	// ---- single targets ----
	void quest_target(int code, TPinballComponent* part)
	{
		if (code != Hit)
			return;
		if (lit(Li[57]))
		{
			off(57);
			extra_ball(5.0f);
			return;
		}
		sound(96);
		flash(21, 1.0f);
		if (Mode == ModePlay)
		{
			int quest = pick_quest();
			if (quest >= ModeGems && quest <= ModeWell)
				say(3071 + quest - ModeGems, 2.0f);
		}
		award_step(part, 0);
	}

	void sword_target(int code, TPinballComponent* part, int light, int left)
	{
		if (code != Hit || Mode != ModePlay || !flashing(Li[light]))
			return;
		picture('!', 2.0f);
		set_sword(left);
		if (left == -1)
		{
			forget_quest();
			flash(76);
			start_mode(ModeDragon);
			return;
		}
		group_all(dragon_fire_light_group, LiteFlash, 2.0f);
		award_step(part, 0);
	}
	void sword_target_1(int code, TPinballComponent* part) { sword_target(code, part, 16, 2); }
	void sword_target_2(int code, TPinballComponent* part) { sword_target(code, part, 17, 1); }
	void sword_target_3(int code, TPinballComponent* part) { sword_target(code, part, 18, -1); }

	void lane_target_left(int code, TPinballComponent* part)
	{
		if (code == Hit)
		{
			flash(20, 2.0f);
			award_step(part, 0);
		}
	}

	void lane_target_right(int code, TPinballComponent* part)
	{
		if (code == Hit)
		{
			flash(19, 2.0f);
			award_step(part, 0);
		}
	}

	// ---- the wizard's tower: two holes that pass the ball to each other ----
	void tower_pass(TPinballComponent* from)
	{
		sound(16);
		if (from == a_sink1)
		{
			tell(a_sink2, SinkFire, -1.0f);
			flash(65, 1.0f);
		}
		else
		{
			tell(a_sink1, SinkFire, -1.0f);
			flash(66, 1.0f);
		}
	}

	void tower_visit(TPinballComponent* from)
	{
		if (Mode == ModePlay)
		{
			if (++note(63) >= 2)
			{
				// every second visit: a letter, and the waiting quest begins
				note(63) = 0;
				flash_then_on(22);
				HeldBall = 1;
				if (letters_check())
					return;
				HeldBall = 0;
				if (start_pending_quest())
					return;
			}
			tower_pass(from);
			return;
		}
		tower_pass(from);
		if (Mode != ModeWizard)
			return;

		// the wizard quest: each visit is worth more, the fourth pays the jackpot
		if (note(91) < 10)
			note(91)++;
		int step = a_sink2->MessageField;
		if (step > 2)
		{
			award_jackpot(true);
			flash_then_on(91);
			a_sink2->MessageField = 0;
			return;
		}
		if (step == 2)
			flash(91);
		say(3029, 2.0f, award(from, note(91) * 100000));
		a_sink2->MessageField = step + 1;
	}

	void tower_hole(int code, TPinballComponent* part, int light, int far_light)
	{
		if (code != Hit)
			return;
		if (Mode == ModeLastChance)
		{
			off(63);
			off(64);
			Mode = SavedMode;
			mission(Resume, nullptr);
			SavedMode = -1;
			tell(part, SinkFire, -1.0f);
			return;
		}
		auto wait = static_cast<float>(static_cast<int>(static_cast<TSink*>(part)->TimerTime));
		if (Mode != ModeWizard)
		{
			tell(Li[light], LiteSetOn);
			flash(light, wait);
		}
		flash(far_light, wait);
		award_step(part, 0);
		tower_visit(part);
	}
	void tower_hole_1(int code, TPinballComponent* part) { tower_hole(code, part, 63, 66); }
	void tower_hole_2(int code, TPinballComponent* part) { tower_hole(code, part, 64, 65); }

	// ---- the well ----
	void well(int code, TPinballComponent* part)
	{
		if (code != Hit)
			return;
		if (Mode == ModeWell)
		{
			// the wish chosen with the spell targets is granted, and another is picked
			int wish = a_sink4->MessageField;
			switch (wish)
			{
			case 0:
				extra_ball(2.0f);
				break;
			case 1:
				for (int n = 33; n <= 36; n++)
					flash_then_on(n);
				Multiplier = 5;
				say(3045, 2.0f);
				break;
			case 2:
				arm_kicker(false);
				sound(24);
				center_post(WallUp);
				left_gate(WallUp);
				say(3044, 2.0f);
				break;
			case 3:
				award_jackpot(true);
				break;
			default:
				wish = 4;
				award(part, 1000000);
				say(3046, 2.0f);
				break;
			}
			int next = dice(4);
			if (next >= wish)
				next++;
			a_sink4->MessageField = next;
			say(3039 + next, 4.0f);
			tell(a_sink4, SinkFire, -1.0f);
			group_all(spell_spot_light_group, LiteFlash, 1.0f);
			return;
		}
		bool quest = false;
		if (Mode == ModePlay && dice(4) == 1)
		{
			HeldBall = 1;
			quest = start_pending_quest();
			if (!quest)
				HeldBall = 0;
		}
		else
			random_treasure();
		tell(a_sink4, SinkFire, -1.0f);
		group_all(well_light_group, LiteFlash, 1.0f);
		group_all(spell_spot_light_group, LiteFlash, 1.0f);
	}

	// ---- ramps, lanes and loops ----
	void drawbridge_ramp(int code, TPinballComponent* part)
	{
		if (code != FtLevelUp)
			return;
		if (Mode != ModeGems)
			sound(18);
		// shots in a row within 20 seconds are worth more each time
		if (lit(Li[67]))
		{
			if (part->MessageField < 9)
				part->MessageField++;
		}
		else
			part->MessageField = 0;
		tell(Li[67], LiteSetOn);
		flash_then_off(67, 20.0f);
		if (!locks_stay_open())
			set_way_to_gate(false);
		flash(119, 2.0f);
		if (Mode != ModeGems)
		{
			int points = part->MessageField * 50000 + 50000;
			award(part, points);
			raise_jackpot(points);
		}
		if (Mode == ModePlay)
		{
			flash_then_on(24);
			if (!letters_check())
				say(3006, 2.0f);
		}
	}

	void tower_ramp(int code, TPinballComponent* part)
	{
		if (code != FtLevelUp)
			return;
		bool wizard = false;
		if (Mode == ModePlay)
		{
			flash_then_on(26);
			wizard = letters_check();
		}
		if (!wizard)
		{
			// a second shot within 10 seconds finds a treasure
			if (lit(Li[70]))
				random_treasure();
			else
				sound(9);
		}
		tell(Li[70], LiteSetOn);
		flash_then_off(70, 10.0f);
	}

	void orbit(int code, TPinballComponent* part)
	{
		if (code == TimeUp)
		{
			note(68) = 0;
			return;
		}
		if (code != Hit || Mode == ModeGems)
			return;
		if (Mode == ModePlay)
			set_way_to_gate(true);
		sound(20);
		award_step(part, note(68));
		if (note(68) < 4)
			note(68)++;
		raise_dragon_value(200000);
		say(3076, 2.0f, 200000);
		tell(Li[68], LiteSetOn);
		flash_then_off(68, 10.0f);
	}

	void accelerator(int code, TPinballComponent* part)
	{
		if (code == Hit && Mode != ModeGems)
		{
			sound(22);
			award_step(part, lit(Li[32]) ? 1 : 0);
		}
	}

	// The two inner loops share a light that keeps the count for 20 seconds
	void inner_loop(int code, TPinballComponent* part)
	{
		if (code == TimeUp)
		{
			note(69) = 0;
			return;
		}
		if (code != Hit)
			return;
		int points = award_step(part, note(69));
		if (note(69) < 3)
			note(69)++;
		tell(Li[69], LiteSetOn);
		flash_then_off(69, 20.0f);
		say(3007, 2.0f, points);
	}

	void relight_kicker()
	{
		sound(24);
		tell(outlane_kicker_light_group, GroupStepUp);
		enable(a_kick1, true);
	}

	void rollover_top(int code, TPinballComponent* part)
	{
		if (code != Hit)
			return;
		award_step(part, 0);
		relight_kicker();
		set_way_to_locks(true);
	}

	void rollover_plain(int code, TPinballComponent* part)
	{
		if (code == Hit)
			award_step(part, 0);
	}

	void rollover_lit(int code, TPinballComponent* part, int light)
	{
		if (code != Hit)
			return;
		if (lit(Li[light]))
		{
			relight_kicker();
			flash_then_off(light);
		}
		award_step(part, 0);
	}
	void rollover_left(int code, TPinballComponent* part) { rollover_lit(code, part, 56); }
	void rollover_right(int code, TPinballComponent* part) { rollover_lit(code, part, 55); }

	void egg_lane_right(int code, TPinballComponent*)
	{
		if (code != FtLevelDown)
			return;
		lay_eggs(2);
		if (Mode == ModePlay)
		{
			diverter(a_dvtrca, true);
			diverter(a_dvtrcb, false);
		}
	}

	void egg_lane_left(int code, TPinballComponent*)
	{
		if (code != FtLevelDown)
			return;
		lay_eggs(1);
		if (Mode == ModePlay)
		{
			diverter(a_dvtrba, true);
			diverter(a_dvtrbb, false);
		}
	}

	// ---- holes that hold the ball ----
	// The upper hole keeps the ball until the right flipper button is pressed
	void right_flipper(int code, TPinballComponent*)
	{
		if (code != FlipperPressed || a_kout3->MessageField != 1)
			return;
		a_kout3->MessageField = 0;
		if (Mode == ModeDragon)
		{
			flash(29, 1.0f);
			flash(30, 1.0f);
		}
		else
		{
			flash_then_off(29);
			flash_then_off(30);
		}
		tell(a_kout3, KickoutFire, 0.0f);
	}

	void upper_hole(int code, TPinballComponent*)
	{
		if (code == Hit)
			a_kout3->MessageField = 1;
	}

	void upper_hole_light(int code, TPinballComponent*)
	{
		if (code == TimeUp && lit(Li[29]))
			enable(a_kout3, true);
	}

	void outlane_kicker(int code, TPinballComponent* part)
	{
		if (code != TimeUp)
			return;
		if (!lit(Li[37]))
		{
			tell(outlane_kicker_light_group, GroupStepDown);
			if (!tell(outlane_kicker_light_group, GroupCountOn))
				enable(part, false);
		}
		say(3009, 2.0f);
	}

	// The kicker's own light: 2 seconds flashing, 53 lit, 5 flashing, then out
	void kicker_light(int code, TPinballComponent* part)
	{
		if (code != TimeUp)
			return;
		switch (part->MessageField++)
		{
		case 0:
			tell(part, LiteOnFor, 53.0f);
			break;
		case 1:
			tell(part, LiteFlashThenOff, 5.0f);
			break;
		default:
			part->MessageField = 0;
			break;
		}
	}

	void left_rock_hole(int code, TPinballComponent* part)
	{
		if (code != Hit)
			return;
		if (Mode == ModeGargoyle)
			award_jackpot(true);
		else
		{
			random_saver();
			for (int n = 11; n <= 14; n++)
				flash_then_off(n);
			off(45);
			tell(a_rocka, WallUp, 2.0f);
		}
		tell(part, KickoutFire, -1.0f);
	}

	void right_rock_hole(int code, TPinballComponent* part)
	{
		if (code != Hit)
			return;
		if (Mode == ModePlay)
		{
			start_mode(ModeTwoBall);
			return;
		}
		sound(32);
		if (Mode == ModeGargoyle)
			lay_eggs(1);
		else
		{
			if (part->MessageField < 3)
				part->MessageField++;
			award_step(part, part->MessageField);
		}
		tell(part, KickoutFire, -1.0f);
	}

	void dungeon_hole(int code, TPinballComponent* part)
	{
		if (code == HoleCaught)
		{
			if (Mode == ModeSkillShot)
			{
				part->MessageField = 2;
				return;
			}
			if (Mode == ModePlay && balls() == 1)
			{
				start_mode(ModeEggs);
				return;
			}
			sound(32);
			part->MessageField = 1;
			tell(part, FtHoleRelease, 1.0f);
		}
		else if (code == HoleLetGo && Mode == ModePlay && !part->MessageField)
			sound(34);
	}

	// ---- the three locks ----
	void tower_random()
	{
		sound(51);
		if (dice(2))
		{
			tell(a_sink1, SinkFire, -1.0f);
			flash(66, 1.0f);
		}
		else
		{
			tell(a_sink2, SinkFire, -1.0f);
			flash(65, 1.0f);
		}
	}

	void lock_ball(TPinballComponent* part, int light, bool new_ball)
	{
		sound(10);
		T->MultiballCount--;
		on(light);
		if (new_ball)
			tell(s_plunger1, PlungerAddBall, 0.96f);
		say(3010, 2.0f, award_step(part, 0));
	}

	void prison_entry(int code, TPinballComponent* part)
	{
		if (code != Hit)
			return;
		if (Mode == ModePrison)
			tower_random();
		else if (note(48))
		{
			lock_ball(part, 48, true);
			locks_back();
		}
		else
		{
			tell(a_sink18, SinkFire, -1.0f);
			sound(4);
		}
	}

	void prison_cell(int code, TPinballComponent* part)
	{
		if (code != Hit)
			return;
		if (Mode == ModePlay)
		{
			if (note(48))
				lock_ball(part, 48, true);
			else
				tell(a_sink18, SinkFire, 0.0f);
			locks_back();
		}
		else if (Mode == ModePrison)
			tower_random();
		else
		{
			tell(a_sink18, SinkFire, -1.0f);
			locks_dark();
		}
	}

	void watch_entry(int code, TPinballComponent* part)
	{
		if (code != Hit)
			return;
		if (Mode == ModePlay && note(49))
		{
			lock_ball(part, 49, true);
			locks_back();
			return;
		}
		if (Mode != ModePrison)
			sound(4);
		tell(a_sink17, SinkFire, -1.0f);
	}

	void watch_cell(int code, TPinballComponent* part)
	{
		if (code != Hit)
			return;
		if (Mode == ModePlay)
		{
			if (note(49))
				lock_ball(part, 49, true);
			else
				tell(a_sink17, SinkFire, 0.0f);
			locks_back();
			return;
		}
		tell(a_sink17, SinkFire, 0.0f);
		locks_dark();
	}

	void gate_entry(int code, TPinballComponent* part, bool by_locks)
	{
		if (code != Hit)
			return;
		if (Mode == ModePlay && note(50))
		{
			// the third ball: no new ball is served, the siege begins instead
			lock_ball(part, 50, false);
			locks_back();
			return;
		}
		if (Mode != ModePrison)
		{
			sound(4);
			if (!locks_stay_open())
			{
				if (by_locks)
					set_way_to_locks(false);
				else
					set_way_to_gate(false);
			}
		}
		tell(a_sink16, SinkFire, -1.0f);
	}
	void gate_entry_left(int code, TPinballComponent* part) { gate_entry(code, part, true); }
	void gate_entry_right(int code, TPinballComponent* part) { gate_entry(code, part, false); }

	void rollunder(int code, TPinballComponent* part)
	{
		if (code == Hit)
			award_step(part, 0);
	}

	// ---- the windows of the three lock houses ----
	void window_row(TPinballComponent* part, TPinballComponent* lights, int lock_light, int sound_when)
	{
		if (Mode == ModeSiege)
		{
			award(part, 100000);
			return;
		}
		if (Mode == ModePrison || (Mode == ModeLastChance && SavedMode == ModePrison))
		{
			if (Mode == ModePrison)
				sound(51);
			say(3008, 2.0f, award_step(part, 0));
			return;
		}
		if (Mode == ModePlay && note(lock_light))
			return;
		if (sound_when == 2 || (sound_when == 1 && Mode == ModePlay))
			sound(4);
		int count = tell(lights, GroupCountOn);
		say(3008, 2.0f, award_step(part, count));
		if (count == static_cast<int>(group(lights)->List.size()))
		{
			group_all(lights, LiteSetOff);
			group_all(lights, LiteFlashThenOff, 1.0f);
		}
		else
			tell(lights, GroupNextOn, 1.0f);
	}

	void prison_windows(int code, TPinballComponent* part)
	{
		if (code != Hit)
			return;
		if (Mode != ModePrison)
		{
			window_row(part, prison_window_light_group, 48, 1);
			return;
		}
		// the prison quest: each window pays more, the third the jackpot, the fourth lights the extra ball
		sound(51);
		switch (tell(prison_window_light_group, GroupCountOn))
		{
		case 0:
			say(3008, 2.0f, award(part, 250000));
			break;
		case 1:
			say(3008, 2.0f, award(part, 500000));
			break;
		case 2:
			award_jackpot(true);
			break;
		default:
			flash_then_on(57);
			say(3034, 2.0f);
			break;
		}
		tell(prison_window_light_group, GroupNextOn, 1.0f);
	}

	void watch_windows(int code, TPinballComponent* part)
	{
		if (code == Hit)
			window_row(part, watch_window_light_group, 49, 2);
	}

	void gate_windows(int code, TPinballComponent* part)
	{
		if (code == Hit)
			window_row(part, gate_window_light_group, 50, 0);
	}

	// ---- the dragon's mouth ----
	void dragon_mouth(int code, TPinballComponent* part)
	{
		if (code != Hit)
			return;
		if (Mode != ModeDragon)
		{
			tell(a_sink1, SinkFire, 0.0f);
			return;
		}
		if (--note(114) == 0)
		{
			sound(56);
			return;
		}
		// a hit, but the dragon lives: 15 more seconds, and the ball comes back from somewhere else
		float left = tell(mode_timer, FtTimerLeft) / 1000.0f;
		tell(mode_timer, TimerStart, left + 15.0f);
		TPinballComponent* exits[6] = {a_sink4, a_sink1, a_sink2, a_sink18, a_sink17, a_sink16};
		tell(exits[dice(6)], SinkFire, 3.0f);

		int fire = tell(dragon_fire_light_group, GroupCountOn);
		bool plain = true;
		if (fire == 3 && dice(5) == 0)
		{
			award_jackpot(true);
			plain = false;
		}
		else if (fire == 4 && dice(10) == 0)
		{
			sound(35);
			say(3002, 2.0f);
			flash_then_on(57);
			plain = false;
		}
		else if (fire > 4 && dice(10) == 0)
		{
			extra_ball(0.0f);
			plain = false;
		}
		if (plain)
		{
			sound(13);
			say(3008, 2.0f, award(part, 100000));
		}
		picture('!', 3.5f);
		say(3049, 5.0f, note(114));
	}

	// ================= the modes =================

	void all_locks_dark()
	{
		locks_dark();
		show_dark(dragon_letter_light_group);
	}

	// What every mode does when it hands the table back
	void back_to_play_lights()
	{
		clear_text();
		off(63);
		off(64);
		show_end(dragon_letter_light_group);
		locks_back();
	}

	void show_seconds_left(int text)
	{
		int ms = tell(mode_timer, FtTimerLeft);
		if (ms)
			say(text, 0.5f, ms / 1000);
	}

	void go_last_chance()
	{
		SavedMode = Mode;
		start_mode(ModeLastChance);
	}

	bool is_any(TPinballComponent* part, std::initializer_list<TPinballComponent*> list)
	{
		for (auto p : list)
			if (p == part)
				return true;
		return false;
	}

	void mode_game_over(int code, TPinballComponent*)
	{
		if (code != Begin)
			return;
		music(1);
		tell(T, GameOver);
		sound(56);
		group_all(T->LightGroup, LiteFlashThenOff, 3.0f);
		say(3065, -1.0f);
	}

	// The first thing the new ball touches decides the skill shot
	void mode_skill_shot(int code, TPinballComponent* part)
	{
		switch (code)
		{
		case Begin:
			HeldBall = 1;
			say(3066, -1.0f);
			break;
		case ShowText:
			say(3066, -1.0f);
			break;
		case HoleCaught:
			if (part == s_hole118)
				start_pending_quest();
			break;
		case Hit:
			{
				if (dynamic_cast<TSoloTarget*>(part) && is_any(part, {a_spot4, a_spot5, a_spot6, a_spot7, a_spot22}))
				{
					if (part == a_spot22)
					{
						start_mode(ModeTwoBall);
						return;
					}
					if (part == a_spot4)
					{
						int treasure = pick_treasure();
						if (treasure != -1)
							give_treasure(treasure);
					}
					else if (part == a_spot5)
						lay_eggs(1);
					else if (part == a_spot6)
						raise_multiplier();
					else
						random_saver();
					start_mode(ModePlay);
					return;
				}
				bool plain = dynamic_cast<TBumper*>(part) || dynamic_cast<TPopupTarget*>(part) ||
					dynamic_cast<TKickout*>(part) || dynamic_cast<TKickback*>(part) || dynamic_cast<TRollover*>(part) ||
					dynamic_cast<TSink*>(part) || dynamic_cast<TFlagSpinner*>(part) || dynamic_cast<TRamp*>(part) ||
					dynamic_cast<TSoloTarget*>(part);
				if (!plain && part != drain)
					return;
				if (plain && !T->TiltLockFlag)
					award(nullptr, 15000);
				Mode = ModePlay;
				mission(Begin, nullptr);
				mission(ShowText, nullptr);
				break;
			}
		default:
			break;
		}
	}

	void mode_play(int code, TPinballComponent*)
	{
		if (code == ShowText)
			say(3001, -1.0f);
		else if (code == Begin)
		{
			if (!HeldBall)
				clear_text();
			HeldBall = 0;
			music(7);
		}
	}

	// Ten seconds to shoot the wizard's tower and get the quest back
	void mode_last_chance(int code, TPinballComponent* part)
	{
		switch (code)
		{
		case Begin:
			flash(63);
			flash(64);
			tell(mode_timer, TimerStart, 10.0f);
			show_seconds_left(3067);
			break;
		case ShowText:
			show_seconds_left(3067);
			break;
		case BallLost:
			run_mode(SavedMode, Expired, nullptr);
			tell(mode_timer, TimerStart, -1.0f);
			SavedMode = -1;
			Mode = ModePlay;
			break;
		case TimeUp:
			if (part != mode_timer)
				break;
			off(63);
			off(64);
			run_mode(SavedMode, Expired, nullptr);
			SavedMode = -1;
			if (Mode == ModeLastChance)
				start_mode(ModePlay);
			break;
		default:
			break;
		}
	}

	// ---- quest 1: nine gems, one for each kind of shot ----
	void gem(int bit)
	{
		note(88) |= bit;
		if (note(88) == 511)
		{
			group_all(gem_light_group, LiteFlash, -1.0f);
			extra_ball(2.0f);
		}
		else
			sound(47);
	}

	void gem_found(TPinballComponent* part, int light, int points, int text, int bit)
	{
		flash_then_on(light);
		say(text, 2.0f, award(part, points));
		gem(bit);
	}

	void mode_gems(int code, TPinballComponent* part)
	{
		switch (code)
		{
		case Begin:
			tell(light_sweeps, FtSweepStart, 0.0f);
			group_all(gem_light_group, LiteFlash, -1.0f);
			set_side_lanes(true, true);
			award(nullptr, 100000);
			clear_text();
			say(3020, -1.0f);
			note(88) = 0;
			music(2);
			sound(46);
			break;
		case BallLost:
			Mode = ModePlay;
			tell(mode_timer, TimerStart, -1.0f);
			// fall through
		case Expired:
			back_to_play_lights();
			group_all(gem_light_group, LiteOff);
			show_end(gem_light_group);
			quest_done();
			break;
		case Resume:
			sound(46);
			show_end(gem_light_group);
			tell(mode_timer, TimerStart, 15.0f);
			show_seconds_left(3019);
			break;
		case ShowText:
			show_seconds_left(3019);
			break;
		case Hit:
			if (dynamic_cast<TBumper*>(part))
				gem_found(part, 88, 10000, 3021, 1);
			else if (part == s_oneway5)
			{
				flash_then_on(95);
				award_jackpot(true);
				gem(64);
			}
			else if (part == a_sink1 || part == a_sink2)
				gem_found(part, 91, 100000, 3024, 32);
			else if (is_any(part, {a_spot4, a_spot5, a_spot6, a_spot7, a_spot22}))
				gem_found(part, 89, 50000, 3022, 2);
			else if (is_any(part, {a_spot3, a_spot2, a_spot1}))
				gem_found(part, 90, 60000, 3023, 4);
			else if (is_any(part, {a_spot10, a_spot8, a_spot14, a_spot12}))
				gem_found(part, 93, 70000, 3026, 16);
			else if (part == a_accl1)
				gem_found(part, 117, 100000, 3028, 256);
			break;
		case FtLevelUp:
			if (part == a_ramp103)
				gem_found(part, 94, 250000, 3027, 128);
			else if (part == a_ramp6)
				gem_found(part, 92, 200000, 3025, 8);
			break;
		case TimeUp:
			if (part == light_sweeps)
			{
				all_locks_dark();
				release_held_ball(a_sink1, 0.0f);
				tell(mode_timer, TimerStart, 27.73f);
			}
			else if (part == mode_timer)
			{
				show_dark(gem_light_group);
				go_last_chance();
			}
			break;
		default:
			break;
		}
	}

	// ---- quest 2: the wizard's tower (scored by tower_visit) ----
	void mode_wizard(int code, TPinballComponent* part)
	{
		switch (code)
		{
		case Begin:
			tell(light_sweeps, FtSweepStart, 1.0f);
			note(91) = 0;
			a_sink2->MessageField = 0;
			award(nullptr, 100000);
			clear_text();
			say(3031, -1.0f);
			flash(63);
			flash(64);
			sound(48);
			music(1);
			break;
		case BallLost:
			Mode = ModePlay;
			tell(mode_timer, TimerStart, -1.0f);
			// fall through
		case Expired:
			back_to_play_lights();
			off(63);
			off(64);
			for (int n : {66, 65, 91})
			{
				off(n);
				show_end(Li[n]);
			}
			quest_done();
			break;
		case Resume:
			flash(63);
			flash(64);
			sound(48);
			for (int n : {66, 65, 91})
				show_end(Li[n]);
			tell(mode_timer, TimerStart, 15.0f);
			show_seconds_left(3030);
			break;
		case ShowText:
			show_seconds_left(3030);
			break;
		case TimeUp:
			if (part == light_sweeps)
			{
				all_locks_dark();
				release_held_ball(a_sink1, 0.0f);
				tell(mode_timer, TimerStart, 31.69f);
			}
			else if (part == mode_timer)
			{
				for (int n : {66, 65, 91})
					show_dark(Li[n]);
				go_last_chance();
			}
			break;
		default:
			break;
		}
	}

	// ---- quest 3: the prison (scored by prison_windows; the cell with all four windows lit ends it) ----
	void mode_prison(int code, TPinballComponent* part)
	{
		switch (code)
		{
		case Begin:
			PrisonLockWas = flashing(Li[48]) ? 2 : lit(Li[48]) ? 1 : 0;
			tell(light_sweeps, FtSweepStart, 2.0f);
			set_way_to_locks(true);
			set_side_lanes(true, false);
			set_way_to_gate(true);
			award(nullptr, 100000);
			clear_text();
			say(3033, -1.0f);
			sound(50);
			music(4);
			flash(48);
			break;
		case Hit:
			if (part != a_sink18 || tell(prison_window_light_group, GroupCountOn) != 4)
				break;
			tell(prison_window_light_group, GroupNotifyIn, -1.0f);
			tell(mode_timer, TimerStart, -1.0f);
			goto finish;
		case BallLost:
			Mode = ModePlay;
			tell(mode_timer, TimerStart, -1.0f);
			// fall through
		case Expired:
		finish:
			if (PrisonLockWas == 0)
				off(48);
			else if (PrisonLockWas == 1)
				on(48);
			else
			{
				tell(Li[48], LiteSetOn);
				flash(48);
			}
			back_to_play_lights();
			group_all(prison_window_light_group, LiteOff);
			show_end(prison_window_light_group);
			if (code == Hit)
				start_mode(ModePlay);
			quest_done();
			if (!locks_stay_open())
			{
				set_way_to_locks(false);
				set_way_to_gate(false);
			}
			break;
		case Resume:
			sound(50);
			show_end(prison_window_light_group);
			tell(mode_timer, TimerStart, 15.0f);
			tell(prison_window_light_group, GroupNotifyIn, 0.2f);
			show_seconds_left(3032);
			break;
		case ShowText:
			show_seconds_left(3032);
			break;
		case Notify:
			if (part == prison_window_light_group)
			{
				// a dark spot runs along the four windows
				auto& lights = group(part)->List;
				tell(part, GroupNotifyIn, 0.2f);
				int spot = part->MessageField;
				if (spot >= 0 && spot < static_cast<int>(lights.size()))
					show_end(lights[spot]);
				spot = spot < 3 ? spot + 1 : 0;
				part->MessageField = spot;
				if (spot < static_cast<int>(lights.size()))
				{
					if (lit(lights[spot]))
						show_dark(lights[spot]);
					else
						show_lit(lights[spot]);
				}
			}
			break;
		case TimeUp:
			if (part == light_sweeps)
			{
				all_locks_dark();
				flash(48);
				show_end(Li[48]);
				group_all(watch_window_light_group, LiteOff);
				group_all(gate_window_light_group, LiteOff);
				group_all(prison_window_light_group, LiteOff);
				tell(prison_window_light_group, GroupNotifyIn, 0.2f);
				release_held_ball(a_sink18, 0.0f);
				tell(mode_timer, TimerStart, 30.45f);
			}
			else if (part == mode_timer)
			{
				show_dark(prison_window_light_group);
				tell(prison_window_light_group, GroupNotifyIn, -1.0f);
				go_last_chance();
			}
			break;
		default:
			break;
		}
	}

	// ---- quest 4: the gargoyles (scored by the gargoyle targets and the left rock hole) ----
	void mode_gargoyle(int code, TPinballComponent* part)
	{
		switch (code)
		{
		case Begin:
			tell(light_sweeps, FtSweepStart, 3.0f);
			group_all(gargoyle_spot_light_group, LiteOff);
			tell(a_rockb, WallDown);
			tell(a_spot14, TargetOff);
			tell(a_rocka, WallDown);
			tell(a_spot10, TargetOff);
			award(nullptr, 100000);
			clear_text();
			say(3036, -1.0f);
			flash(46);
			flash(45);
			sound(53);
			music(5);
			break;
		case BallLost:
			Mode = ModePlay;
			tell(mode_timer, TimerStart, -1.0f);
			// fall through
		case Expired:
			back_to_play_lights();
			group_all(gargoyle_spot_light_group, LiteOff);
			tell(gargoyle_spot_light_group, GroupStop);
			show_end(gargoyle_spot_light_group);
			off(46);
			tell(a_rockb, WallUp);
			off(45);
			tell(a_rocka, WallUp);
			quest_done();
			break;
		case Resume:
			flash(46);
			flash(45);
			sound(53);
			show_end(gargoyle_spot_light_group);
			tell(mode_timer, TimerStart, 15.0f);
			show_seconds_left(3035);
			break;
		case ShowText:
			show_seconds_left(3035);
			break;
		case TimeUp:
			if (part == light_sweeps)
			{
				all_locks_dark();
				on(14);
				tell(gargoyle_spot_light_group, GroupWalkBack, 0.1f);
				release_held_ball(a_sink18, 0.0f);
				tell(mode_timer, TimerStart, 30.65f);
			}
			else if (part == mode_timer)
			{
				off(46);
				off(45);
				show_dark(gargoyle_spot_light_group);
				go_last_chance();
			}
			break;
		default:
			break;
		}
	}

	// ---- quest 5: the wishing well (scored by well and the spell targets) ----
	void mode_well(int code, TPinballComponent* part)
	{
		switch (code)
		{
		case Begin:
			tell(light_sweeps, FtSweepStart, 4.0f);
			award(nullptr, 100000);
			clear_text();
			say(3038, -1.0f);
			group_all(well_light_group, LiteFlash, -1.0f);
			group_all(spell_spot_light_group, LiteFlash, -1.0f);
			sound(55);
			music(6);
			break;
		case BallLost:
			Mode = ModePlay;
			tell(mode_timer, TimerStart, -1.0f);
			// fall through
		case Expired:
			back_to_play_lights();
			quest_done();
			break;
		case Resume:
			sound(55);
			group_all(well_light_group, LiteFlash, -1.0f);
			group_all(spell_spot_light_group, LiteFlash, -1.0f);
			tell(mode_timer, TimerStart, 15.0f);
			show_seconds_left(3037);
			break;
		case ShowText:
			show_seconds_left(3037);
			break;
		case TimeUp:
			if (part == light_sweeps)
			{
				all_locks_dark();
				release_held_ball(a_sink4, 0.0f);
				tell(mode_timer, TimerStart, 30.69f);
			}
			else if (part == mode_timer)
			{
				group_all(well_light_group, LiteOff);
				group_all(spell_spot_light_group, LiteOff);
				show_dark(well_light_group);
				go_last_chance();
			}
			break;
		default:
			break;
		}
	}

	// ---- the dragon: hit its mouth as many times as it has lives left before the time runs out ----
	const int FireLight[8] = {113, 114, 115, 58, 59, 60, 61, 62};

	void dragon_over()
	{
		set_sword(3);
		for (int light : QuestLight)
			off(light);
		back_to_play_lights();
		close_jaw(true);
		off(77);
		off(78);
		off(79);
		on(76);
		quest_done();
	}

	void dragon_slain(TPinballComponent* part)
	{
		show_end(T->LightGroup);
		say(3050, -1.0f, award_plain(part, dragon_value()));
		award(part, 1500000);
		award_jackpot(false);
		for (int n = 33; n <= 36; n++)
			flash_then_on(n);
		Multiplier = 5;
		arm_kicker(false);
		center_post(WallUp);
		left_gate(WallUp);
		tell(Li[28], LiteOnFor, 30.0f);
		flash_then_on(29);
		flash_then_on(30);
		enable(a_kout3, true);
		flash_then_on(31);
		right_gate(WallDown);
		dragon_over();
		tell(a_sink16, SinkFire, -1.0f);
		group_all(dragon_letter_light_group, LiteFlashThenOn, 1.0f);
		letters_check();
	}

	void mode_dragon(int code, TPinballComponent* part)
	{
		switch (code)
		{
		case Begin:
			DragonIntro = 1;
			tell(light_sweeps, FtSweepStart, 5.0f);
			enable(a_sink18, false);
			enable(a_sink17, false);
			BallInJaw = 0;
			// every saver and treasure already held buys five more seconds ...
			DragonTime = 30;
			if (lit(Li[37]))
			{
				DragonTime += 5;
				arm_kicker(false);
				sound(24);
			}
			if (lit(Li[38]))
			{
				DragonTime += 5;
				center_post(WallUp);
			}
			if (lit(Li[39]))
			{
				DragonTime += 5;
				left_gate(WallUp);
			}
			if (lit(Li[31]))
				DragonTime += 5;
			if (lit(Li[32]))
				DragonTime += 5;
			// ... and every multiplier step and treasure takes one of the dragon's eight lives
			note(114) = 8;
			for (int n : {33, 34, 35, 36, 28, 29})
				if (lit(Li[n]))
					note(114)--;
			if (!locks_stay_open())
				set_way_to_locks(false);
			set_side_lanes(false, false);
			if (!locks_stay_open())
				set_way_to_gate(false);
			award(nullptr, 500000);
			say(3048, -1.0f);
			flash_then_on(29);
			flash_then_on(30);
			enable(a_kout3, true);
			sound(57);
			break;
		case TiltLock:
			clear_treasures();
			// fall through
		case BallLost:
			Mode = ModePlay;
			tell(mode_timer, TimerStart, -1.0f);
			// fall through
		case Expired:
			dragon_over();
			break;
		case FtLevelDown:
			if (part == a_ramp107)
				BallInJaw = 0;
			break;
		case RampEntered:
			if (part == a_ramp107)
				BallInJaw = 1;
			break;
		case Resume:
			sound(57);
			tell(mode_timer, TimerStart, DragonTime / 2.0f);
			flash_then_on(29);
			flash_then_on(30);
			enable(a_kout3, true);
			open_jaw();
			show_seconds_left(3047);
			break;
		case ShowText:
			show_seconds_left(3047);
			break;
		case Hit:
			if (dynamic_cast<TBumper*>(part))
				raise_dragon_value(50000);
			else if (dynamic_cast<TSoloTarget*>(part))
				raise_dragon_value(100000);
			else if (dynamic_cast<TKickout*>(part))
				raise_dragon_value(750000);
			else if (part == a_sink1 || part == a_sink2)
				raise_dragon_value(500000);
			else if (part == a_sink19)
			{
				if (note(114) == 1)
				{
					// the last blow: every light comes on, then the letters spell the dragon's end
					show_lit(T->LightGroup);
					close_jaw(false);
					tell(mode_timer, TimerStart, -1.0f);
					dragon_mouth_light_group->MessageField = 0;
					tell(dragon_mouth_light_group, GroupNotifyIn, 0.0001f);
					clear_text();
					BallInJaw = 0;
				}
			}
			else if (part == s_oneway2 && !DragonIntro && SaverState == 3)
			{
				// the clock starts when the ball leaves the plunger lane
				tell(mode_timer, TimerStart, static_cast<float>(DragonTime));
				show_seconds_left(3047);
			}
			break;
		case FtBlockerReached:
			if (JawOpen && part == a_jaw)
			{
				enable(a_ramp107, true);
				enable(s_bwal170, true);
				tell(dragon_fire_light_group, GroupNotifyIn, 0.123f);
			}
			break;
		case Notify:
			if (part == dragon_fire_light_group)
			{
				// the fire runs out of the mouth and back
				if (FireDirection > 0)
				{
					int at = ++note(113);
					if (at == 0)
						sound(58);
					if (at >= 0 && at < 8)
						on(FireLight[at]);
					else
						FireDirection = -1;
				}
				else
				{
					int at = --note(113);
					if (at == -1)
						FireDirection = 1;
					else if (at >= 0 && at < 8)
						off(FireLight[at]);
				}
				int at = note(113);
				tell(part, GroupNotifyIn, at >= 6 && at <= 8 ? 0.012f : 0.123f);
			}
			else if (part == dragon_mouth_light_group)
			{
				int step = part->MessageField++;
				if (step < 9)
				{
					picture(static_cast<char>(',' + step), -1.0f);
					tell(part, GroupNotifyIn, 0.4f);
				}
				else if (step == 9)
					dragon_slain(part);
			}
			break;
		case TimeUp:
			if (part == light_sweeps)
			{
				DragonIntro = 0;
				all_locks_dark();
				open_jaw();
				if (SaverState != 3)
					tell(mode_timer, TimerStart, static_cast<float>(DragonTime));
			}
			else if (part == mode_timer)
			{
				if (BallInJaw)
				{
					// not while the ball is on its way into the mouth
					tell(mode_timer, TimerStart, 0.05f);
					break;
				}
				SavedMode = Mode;
				close_jaw(false);
				start_mode(ModeLastChance);
			}
			break;
		default:
			break;
		}
	}

	// ---- the dungeon: the eggs collected so far are offered for a prize ----
	void mode_eggs(int code, TPinballComponent* part)
	{
		switch (code)
		{
		case Begin:
			{
				s_hole118->MessageField = 0;
				clear_text();
				// the best prize the eggs can buy that the player does not have already
				int eggs = tell(dragon_egg_light_group, GroupCountOn);
				if (eggs > 8)
					eggs = 8;
				if (eggs == 8 && T->ExtraBalls)
					eggs = 7;
				if (eggs == 7 && lit(Li[57]))
					eggs = 6;
				if (eggs == 6 && lit(Li[37]) && lit(Li[38]) && lit(Li[39]))
					eggs = 5;
				if (eggs == 5 && lit(Li[33]) && lit(Li[34]) && lit(Li[35]) && lit(Li[36]))
					eggs = 4;
				if (eggs == 4)
				{
					EggTreasure = pick_treasure();
					if (EggTreasure == -1)
						eggs = 1;
				}
				if (eggs >= 1 && eggs <= 3)
					eggs = 1;
				EggsToSpend = eggs;
			}
			// fall through
		case ShowText:
			if (EggsToSpend == 0)
			{
				sound(32);
				award(nullptr, 25000);
				s_hole118->MessageField = 0;
				say(3068, 2.0f);
				tell(s_hole118, FtHoleRelease, 2.0f);
				HeldBall = 1;
				start_mode(ModePlay);
				break;
			}
			if (EggsToSpend == 1)
				say(3057 + std::max(0, std::min(4, pending_quest() - ModeGems)), -1.0f);
			else
				say(3060 - EggsToSpend, -1.0f); // 4 eggs: 3056 ... 8 eggs: 3052
			if (code == Begin)
				sound(33);
			break;
		case FlipperPressed:
			Mode = ModePlay;
			clear_text();
			if (part == a_flip1)
			{
				// left flipper: take the prize
				switch (EggsToSpend)
				{
				case 8:
					extra_ball(2.0f);
					break;
				case 7:
					sound(35);
					flash_then_on(57);
					break;
				case 6:
					random_saver();
					break;
				case 5:
					raise_multiplier();
					break;
				case 4:
					give_treasure(EggTreasure);
					break;
				default:
					HeldBall = 1;
					if (start_pending_quest())
					{
						tell(dragon_egg_light_group, GroupNextOff, 1.0f);
						return;
					}
					HeldBall = 0;
					break;
				}
				for (; EggsToSpend > 0; EggsToSpend--)
					tell(dragon_egg_light_group, GroupNextOff, 1.0f);
				s_hole118->MessageField = 1;
			}
			else
			{
				// any other flipper: keep the eggs
				award(nullptr, 25000);
				s_hole118->MessageField = 0;
				HeldBall = 1;
			}
			tell(s_hole118, FtHoleRelease, 0.0f);
			mission(Begin, nullptr);
			break;
		default:
			break;
		}
	}

	// ---- the three multiball modes ----
	void mode_siege(int code, TPinballComponent*)
	{
		switch (code)
		{
		case Begin:
			all_locks_dark();
			set_way_to_locks(true);
			set_side_lanes(true, true);
			set_way_to_gate(true);
			group_all(prison_window_light_group, LiteFlash, -1.0f);
			group_all(watch_window_light_group, LiteFlash, -1.0f);
			group_all(gate_window_light_group, LiteFlash, -1.0f);
			T->MultiballCount += 3;
			tell(a_sink18, SinkFire, 1.0f);
			flash_then_off(48, 1.0f);
			tell(a_sink17, SinkFire, 2.0f);
			flash_then_off(49, 2.0f);
			tell(a_sink16, SinkFire, 3.0f);
			flash_then_off(50, 3.0f);
			flash(78);
			clear_text();
			say(3051, -1.0f);
			break;
		case ShowText:
			say(3051, -1.0f);
			break;
		case BallLost:
			if (balls() != 1)
				break;
			back_to_play_lights();
			group_all(prison_window_light_group, LiteOff);
			group_all(watch_window_light_group, LiteOff);
			group_all(gate_window_light_group, LiteOff);
			on(78);
			start_mode(ModePlay);
			set_way_to_locks(false);
			set_way_to_gate(false);
			break;
		default:
			break;
		}
	}

	void mode_two_ball(int code, TPinballComponent*)
	{
		switch (code)
		{
		case Begin:
			all_locks_dark();
			T->MultiballCount++;
			tell(a_sink1, SinkFire, -1.0f);
			if (!HeldBall)
				tell(a_kout2, KickoutFire, -1.0f);
			flash(66, 1.0f);
			flash(65, 1.0f);
			award(nullptr, 100000);
			flash_then_on(77, -1.0f);
			clear_text();
			sound(48);
			music(1);
			say(3062, -1.0f);
			break;
		case ShowText:
			say(3062, -1.0f);
			break;
		case BallLost:
			if (balls() != 1)
				break;
			back_to_play_lights();
			on(77);
			start_mode(ModePlay);
			off(63);
			off(64);
			break;
		default:
			break;
		}
	}

	void mode_four_ball(int code, TPinballComponent*)
	{
		switch (code)
		{
		case Begin:
			all_locks_dark();
			T->MultiballCount += 4;
			if (HeldBall)
			{
				T->MultiballCount--;
				tell(s_plunger1, PlungerAddBall, 0.96f);
			}
			tell(a_sink1, SinkFire, -1.0f);
			flash(66, 1.0f);
			tell(a_sink2, SinkFire, -1.0f);
			flash(65, 1.0f);
			tell(a_sink4, SinkFire, 1.0f);
			group_all(well_light_group, LiteFlash, 1.0f);
			tell(a_sink18, SinkFire, 1.0f);
			flash_then_off(48, 1.0f);
			show_end(dragon_letter_light_group);
			for (int n = 22; n <= 27; n++)
			{
				tell(Li[n], LiteSetOn);
				flash(n);
			}
			flash_then_on(79, -1.0f);
			clear_text();
			sound(61);
			say(3063, -1.0f);
			break;
		case ShowText:
			say(3063, -1.0f);
			break;
		case BallLost:
			if (balls() != 1)
				break;
			back_to_play_lights();
			on(79);
			for (int n = 22; n <= 27; n++)
				off(n);
			start_mode(ModePlay);
			break;
		default:
			break;
		}
	}

	// ---- end of ball: the bonus is counted, one line at a time (a flipper button skips the show) ----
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
			if (BonusStep >= 8)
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
				BonusStep = 8; // a tilted ball earns no bonus
			show_dark(T->LightGroup);
			clear_text();
			sound(44);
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
				return; // the balls let out of the locks are still rolling
			EndOfBall = 0;
		}
		tell(mode_timer, TimerStart, -1.0f);
		if (T->ExtraBalls)
		{
			T->ExtraBalls--;
			say(2011 + std::min(T->CurrentPlayer, 3), -1.0f);
			tell(T, TiltUnlock);
			tell(s_plunger1, PlungerServe, 0.96f);
		}
		else
		{
			T->ChangeBallCount(T->BallCount - 1);
			if (T->CurrentPlayer + 1 == T->PlayerCount && !T->BallCount)
			{
				group_all(T->LightGroup, LiteOff);
				start_mode(ModeGameOver);
			}
			else
			{
				tell(T, TiltUnlock);
				tell(T, NextPlayer);
				tell(s_plunger1, PlungerServe, 0.96f);
			}
		}
		show_end(T->LightGroup);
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
				points = BumperHits * 2000;
				text = 3012;
				break;
			case 1:
				points = note(28) * 100000;
				forget_quest();
				text = 3013;
				break;
			case 2:
				points = (lit(Li[37]) + lit(Li[38]) + lit(Li[39])) * 50000;
				text = 3014;
				break;
			case 3:
				points = TreasuresFound * 75000;
				text = 3015;
				break;
			case 4:
				points = tell(dragon_egg_light_group, GroupCountOn) * 150000;
				text = 3069;
				break;
			case 5:
				points = Multiplier > 1 ? Multiplier * 75000 : 0;
				text = 3070;
				break;
			case 6:
				points = drain->MessageField; // the bonus held over from the last ball
				text = 3016;
				break;
			case 7:
				// the "bonus held" treasure carries the whole bonus to the next ball as well
				if (lit(Li[31]))
				{
					off(31);
					drain->MessageField = BonusTotal;
				}
				else
					drain->MessageField = 0;
				if (!BonusTotal)
					continue;
				award_plain(nullptr, BonusTotal);
				if (BonusFast)
					continue;
				say(3017, 2.0f, BonusTotal);
				sound(13);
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
			sound(13);
			return;
		}
	}

	// ---- every event goes through here before the part's own rule ----
	void run_mode(int mode, int code, TPinballComponent* part)
	{
		static const part_rule modes[16] = {
			mode_game_over, nullptr, mode_play, mode_last_chance, mode_gems, mode_wizard, mode_prison, mode_gargoyle,
			mode_well, mode_dragon, mode_skill_shot, mode_bonus, mode_eggs, mode_siege, mode_two_ball, mode_four_ball,
		};
		if (mode < 0 || mode > 15)
		{
			start_mode(ModePlay);
			return;
		}
		if (modes[mode])
			modes[mode](code, part);
	}

	void mission(int code, TPinballComponent* part)
	{
		if (!Box)
			return;
		if (part)
		{
			if (part == drain && code == Hit && !balls())
				BallGone = 1;
			bool target = dynamic_cast<TSoloTarget*>(part) || dynamic_cast<TPopupTarget*>(part);
			if (code == Hit)
			{
				// while the first treasure lasts, every target feeds the dragon's value
				if (lit(Li[28]) && dynamic_cast<TSoloTarget*>(part))
					raise_dragon_value(100000);
				if (target)
					BumperHits++;
				if (target || part == a_sink4 || part == a_sink1 || part == a_sink2)
					raise_jackpot(75000);
			}
		}
		// when a message has run its time, the mode's standing message comes back
		if (code == 1009 || (code == TimeUp && part == Box && Mode != ModeGameOver && !Box->Message1))
			code = ShowText;
		run_mode(Mode, code, part);
	}

	void scorer(TPinballComponent* part)
	{
		LastScorer = part;
	}

	// ================= the list of parts and their rules =================
	link Links[] = {
		{"drain", drain_rule, {}},
		{"s_plunger1", plunger, {}},
		{"s_oneway2", plunger_lane_exit, {}},
		{"v_lite40", saver_light, {}},
		{"a_bump1", bumper, {1500}},
		{"a_bump2", bumper, {1500}},
		{"a_bump3", bumper, {1500}},
		{"a_bump4", bumper, {1500}},
		{"a_rebo1", slingshot_left, {1000}},
		{"a_rebo2", slingshot_right, {1000}},
		{"a_spot4", spell_target_1, {2500}},
		{"a_spot5", spell_target_2, {2500}},
		{"a_spot6", spell_target_3, {2500}},
		{"a_spot7", spell_target_4, {2500}},
		{"a_spot22", spell_target_5, {2500}},
		{"a_spot3", key_target_1, {2000, 10000}},
		{"a_spot2", key_target_2, {2000, 10000}},
		{"a_spot1", key_target_3, {2000, 10000}},
		{"a_spot10", gargoyle_left_rock, {3000, 15000}},
		{"a_spot8", gargoyle_target_2, {3000, 15000}},
		{"a_spot14", gargoyle_right_rock, {3000, 15000}},
		{"a_spot12", gargoyle_target_4, {3000, 15000}},
		{"a_spot27", quest_target, {5000}},
		{"a_spot19", sword_target_1, {20000}},
		{"a_spot26", sword_target_2, {50000}},
		{"a_spot28", sword_target_3, {}},
		{"a_spot30", lane_target_left, {2500}},
		{"a_spot31", lane_target_right, {2500}},
		{"a_center_post", center_post, {}},
		{"a_sink1", tower_hole_1, {5000}},
		{"a_sink2", tower_hole_2, {5000}},
		{"a_sink4", well, {}},
		{"a_ramp103", drawbridge_ramp, {}},
		{"a_ramp6", tower_ramp, {}},
		{"s_oneway5", orbit, {25000, 75000, 100000, 125000, 150000}},
		{"a_accl1", accelerator, {75000, 500000}},
		{"s_trip1", inner_loop, {20000, 50000, 100000, 1000000}},
		{"s_trip2", inner_loop, {20000, 50000, 100000, 1000000}},
		{"v_lite69", inner_loop, {}},
		{"a_roll7", rollover_top, {15000}},
		{"a_roll5", rollover_plain, {30000}},
		{"a_roll2", rollover_plain, {30000}},
		{"a_roll6", rollover_left, {10000}},
		{"a_roll1", rollover_right, {10000}},
		{"s_rexit19", egg_lane_right, {}},
		{"s_rexit18", egg_lane_left, {}},
		{"a_flip2", right_flipper, {}},
		{"a_kick1", outlane_kicker, {}},
		{"a_kout1", left_rock_hole, {}},
		{"a_kout2", right_rock_hole, {}},
		{"s_hole118", dungeon_hole, {}},
		{"a_sink15", prison_entry, {100000}},
		{"a_sink18", prison_cell, {100000}},
		{"a_sink13", watch_entry, {200000}},
		{"a_sink17", watch_cell, {200000}},
		{"a_sink9", gate_entry_left, {300000}},
		{"a_sink10", gate_entry_right, {300000}},
		{"v_wlite96", rollunder, {1500}},
		{"v_wlite97", rollunder, {1500}},
		{"v_wlite98", rollunder, {1500}},
		{"v_wlite99", rollunder, {1500}},
		{"s_trip6", prison_windows, {25000, 50000, 75000, 100000}},
		{"s_trip5", prison_windows, {25000, 50000, 75000, 100000}},
		{"s_trip3", watch_windows, {40000, 80000, 120000}},
		{"s_trip4", watch_windows, {40000, 80000, 120000}},
		{"s_trip8", gate_windows, {50000, 100000}},
		{"s_trip9", gate_windows, {50000, 100000}},
		{"a_bloce", left_gate, {}},
		{"a_blocf", right_gate, {}},
		{"a_kout3", upper_hole, {}},
		{"a_sink19", dragon_mouth, {}},
		{"a_rocka", rock_a, {}},
		{"a_rockb", rock_b, {}},
		{"v_lite37", kicker_light, {}},
		{"v_lite29", upper_hole_light, {}},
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

int ft_dragon::music_wanted = 0;

void ft_dragon::make_links(TPinballTable* table)
{
	T = table;
	Box = pinball::InfoTextBox;
	char name[32];
	for (int n = 1; n <= 126; n++)
	{
		snprintf(name, sizeof name, "v_lite%d", n);
		Li[n] = dynamic_cast<TLight*>(find(name));
	}
	for (int n = 0; n < 100; n++)
	{
		snprintf(name, sizeof name, "tabc%02dwave", n);
		Wave[n] = nullptr;
		for (auto component : table->ComponentList)
			if (component->GroupName && !strcmp(component->GroupName, name))
				Wave[n] = dynamic_cast<TSound*>(component);
	}
#define X(name) name = find(#name);
	DRAGON_PARTS(X)
#undef X
	for (auto& l : Links)
		l.Part = find(l.Name);
	Mode = ModeIdle;
	SavedMode = -1;
	Multiplier = 1;
	LastScorer = nullptr;
	SaverState = DrainState = EndOfBall = BallGone = HeldBall = JawOpen = 0;
}

void ft_dragon::fields(saved_state& s)
{
	s(Mode, SavedMode, Multiplier, SaverState, DrainState, EndOfBall, BallGone, HeldBall, JawOpen, FireDirection);
	s(BumperHits, TreasuresFound, PrisonLockWas, DragonTime, DragonIntro, BallInJaw, EggsToSpend, EggTreasure);
	s(BonusFast, BonusStep, BonusTotal, music_wanted);
	s.part(LastScorer);
}

void ft_dragon::clear_links()
{
	T = nullptr;
	Box = nullptr;
}

void ft_dragon::handler(int code, TPinballComponent* part)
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
				ft_dragon::handler(Hit, find(name));
			busy = false;
		}
	}
	fprintf(stderr, "[%d] %s %d mode %d balls %d score %d\n", pb::time_ticks, part && part->GroupName ? part->GroupName : "-",
	        code, Mode, T->MultiballCount, T->CurScore);
#endif
	mission(code, part);
	auto l = link_of(part);
	if (l)
		l->Rule(code, part);
}

void ft_dragon::table_event(int code)
{
	if (!T)
		return;
	switch (code)
	{
	case TiltLock:
		clear_treasures();
		enable(a_kick1, false);
		break;
	case GameOver:
		SaverState = 0;
		off(40);
		for (int n = 113; n <= 115; n++)
			enable(Li[n], false);
		break;
	case 1014: // new game
		EndOfBall = 0;
		for (int n = 113; n <= 115; n++)
			enable(Li[n], false);
		set_sword(3);
		music(7);
		SaverState = 3;
		on(40);
		jackpot() = 1000000;
		dragon_value() = 2500000;
		Mode = ModeIdle;
		break;
	default:
		break;
	}
}
