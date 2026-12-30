// Save and load of a pinball game in progress, exact to the frame: every part, ball, light, timer, message and the
// rules' own notes. pin_save_state() and pin_load_state() are what the firmware calls.
//
// The file: a head (below), then the fields of everything in a fixed order. Parts and pictures are numbered by their
// place in the table file, timers' functions by their place in "callbacks". The game's picture is not in it: it is
// drawn again from the parts.
//
// A file is only read if it fits: same table, same parts, and the same number of bytes for each part. So a file from
// another table, or from a firmware in which a part has gained or lost a field, is refused before anything is touched.
// Raise SAVE_VERSION when a field keeps its size but changes its meaning, or when "callbacks" changes order.
// Copyright (C) 2026 wilcox101-maker. Licence: MIT, as the engine (see LICENSE).
#include "pch.h"
#include "saved_state.h"

#include "control.h"
#include "ft_dragon.h"
#include "ft_pirates.h"
#include "GroupData.h"
#include "nudge.h"
#include "options.h"
#include "pb.h"
#include "pinball.h"
#include "render.h"
#include "score.h"
#include "spacecadet.h"
#include "timer.h"
#include "winmain.h"

#include "TBall.h"
#include "TBlocker.h"
#include "TBumper.h"
#include "TComponentGroup.h"
#include "TDemo.h"
#include "TDrain.h"
#include "TEdgeBox.h"
#include "TEdgeManager.h"
#include "TEdgeSegment.h"
#include "TFlagSpinner.h"
#include "TFlipper.h"
#include "TFlipperEdge.h"
#include "TFullTilt.h"
#include "TGate.h"
#include "THole.h"
#include "TKickback.h"
#include "TKickout.h"
#include "TLight.h"
#include "TLightBargraph.h"
#include "TLightGroup.h"
#include "TLightRollover.h"
#include "TOneway.h"
#include "TPinballTable.h"
#include "TPlunger.h"
#include "TPopupTarget.h"
#include "TRamp.h"
#include "TRollover.h"
#include "TSink.h"
#include "TSoloTarget.h"
#include "TTableLayer.h"
#include "TTextBox.h"
#include "TTextBoxMessage.h"
#include "TTimer.h"
#include "TWall.h"

static const uint32_t SAVE_VERSION = 1;

struct save_head
{
	char Magic[4]; // "PINS"
	uint32_t Version;
	uint32_t Table; // which table and how its parts are laid out
	uint32_t Parts, Balls;
	uint32_t Size, Check; // of what follows
};

static uint32_t checksum(const void* bytes, size_t count, uint32_t sum = 2166136261u)
{
	auto at = static_cast<const uint8_t*>(bytes);
	while (count--)
		sum = (sum ^ *at++) * 16777619u;
	return sum;
}

// ---- numbers for pointers ----

// Sorted lists rather than maps: a map's thousands of small blocks would go to the chip's own small memory
struct numbers
{
	std::vector<std::pair<const void*, int32_t>> List;

	void add(const void* pointer, size_t number)
	{
		if (pointer)
			List.push_back({pointer, static_cast<int32_t>(number)});
	}
	void sort() { std::sort(List.begin(), List.end()); }
	// The lowest number the pointer was given, or -1
	int32_t find(const void* pointer) const
	{
		auto at = std::lower_bound(List.begin(), List.end(), std::make_pair(pointer, static_cast<int32_t>(0)));
		return at != List.end() && at->first == pointer ? at->second : -1;
	}
};
static numbers part_numbers, edge_numbers, picture_numbers, depth_numbers;
static std::vector<TEdgeSegment*> edges; // box by box, so some are in it more than once

static void forget_numbers()
{
	part_numbers = {}, edge_numbers = {}, picture_numbers = {}, depth_numbers = {};
	std::vector<TEdgeSegment*>().swap(edges);
}

static void number_everything()
{
	forget_numbers();
	auto& parts = pb::MainTable->ComponentList;
	for (size_t i = 0; i < parts.size(); i++)
		part_numbers.add(parts[i], i);
	auto grid = TTableLayer::edge_manager;
	for (int box = 0; box < grid->MaxBoxX * grid->MaxBoxY; box++)
		for (auto edge : grid->BoxArray[box].EdgeList)
		{
			edge_numbers.add(edge, edges.size());
			edges.push_back(edge);
		}
	auto& groups = pb::record_table->Groups;
	for (size_t i = 0; i < groups.size(); i++)
	{
		picture_numbers.add(groups[i]->GetBitmap(0), i);
		depth_numbers.add(groups[i]->GetZMap(0), i);
	}
	for (auto list : {&part_numbers, &edge_numbers, &picture_numbers, &depth_numbers})
		list->sort();
}

void saved_state::raw(void* bytes, size_t count)
{
	if (What == Write)
	{
		auto from = static_cast<uint8_t*>(bytes);
		Data.insert(Data.end(), from, from + count);
	}
	else if (What == Read)
	{
		if (At + count > Data.size())
		{
			Good = false;
			return;
		}
		memcpy(bytes, Data.data() + At, count);
	}
	At += count;
}

// The number of a pointer: -1 for none. A pointer that is not in the list cannot be saved
static int32_t number_of(saved_state& s, const numbers& list, const void* pointer)
{
	if (!pointer || s.measuring())
		return -1;
	auto number = list.find(pointer);
	if (number < 0)
		s.fail();
	return number;
}

void saved_state::part(TPinballComponent*& component)
{
	int32_t number = reading() ? -1 : number_of(*this, part_numbers, component);
	(*this)(number);
	auto& parts = pb::MainTable->ComponentList;
	if (reading())
		component = number >= 0 && number < static_cast<int32_t>(parts.size()) ? parts[number] : nullptr;
}

void saved_state::edge(TEdgeSegment*& segment)
{
	int32_t number = reading() ? -1 : number_of(*this, edge_numbers, segment);
	(*this)(number);
	if (reading())
		segment = number >= 0 && number < static_cast<int32_t>(edges.size()) ? edges[number] : nullptr;
}

// ---- the parts of the table ----
// Settings that never change after loading are in here too where they sit among the rest: they cost a few bytes, and
// a field too many does no harm, while a field too few would

void TPinballComponent::Fields(saved_state& s) { s(UnusedBaseFlag, ActiveFlag, MessageField); }

void TCollisionComponent::Fields(saved_state& s)
{
	TPinballComponent::Fields(s);
	s(Elasticity, Smoothness, Boost, Threshold);
}

void TBall::Fields(saved_state& s)
{
	TPinballComponent::Fields(s);
	s(Position, Acceleration, Speed, RayMaxDistance, TimeDelta, TimeNow, InvAcceleration, RampFieldForce, FieldFlag);
	s.part_as(CollisionComp);
	for (auto& edge : Collisions)
		s.edge(edge);
	s(EdgeCollisionCount, StuckCounter, LastActiveTime, PrevX, PrevY, CollisionOffset, CollisionFlag, Offset);
}

void TBlocker::Fields(saved_state& s)
{
	TCollisionComponent::Fields(s);
	s(TurnOnMsgValue, TurnOffMsgValue, Timer);
}

void TBumper::Fields(saved_state& s)
{
	TCollisionComponent::Fields(s);
	s(BmpIndex, Timer, TimerTime, OriginalThreshold, PlayerData);
}

void TComponentGroup::Fields(saved_state& s)
{
	TPinballComponent::Fields(s);
	s(Timer);
}

void TDemo::Fields(saved_state& s)
{
	TCollisionComponent::Fields(s);
	s(FlipLeftFlag, FlipRightFlag, FlipLeftTimer, FlipRightTimer, PlungerFlag, RestartGameTimer);
}

void TDrain::Fields(saved_state& s)
{
	TCollisionComponent::Fields(s);
	s(Timer, TimerTime);
}

void TFlagSpinner::Fields(saved_state& s)
{
	TCollisionComponent::Fields(s);
	s(Speed, MaxSpeed, MinSpeed, SpeedDecrement, SpinDirection, BmpIndex, Timer);
	s.edge(PrevCollider);
}

void TFlipper::Fields(saved_state& s)
{
	TCollisionComponent::Fields(s);
	// How fast a flipper is belongs to the table, not to the game saved on it: saves made while Full Tilt!'s flippers
	// were too slow keep loading, and get today's flippers
	float extend = ExtendAnimationFrameTime, retract = RetractAnimationFrameTime;
	s(BmpIndex, Timer, ExtendAnimationFrameTime, RetractAnimationFrameTime, TimerTime, InputTime);
	if (s.reading())
		ExtendAnimationFrameTime = extend, RetractAnimationFrameTime = retract;
	FlipperEdge->Fields(s);
}

void TFlipperEdge::Fields(saved_state& s)
{
	float extend = ExtendTime, retract = RetractTime, advance = CollisionTimeAdvance;
	s(FlipperFlag, Elasticity, Smoothness, Angle1, Angle2, AngleMax, CollisionFlag1, CollisionFlag2, CollisionLinePerp);
	s(CollisionMult, CollisionTimeAdvance, CollisionDirection, EdgeCollisionFlag, InputTime, AngleStopTime, AngleMult);
	s(ExtendTime, RetractTime, NextBallPosition);
	if (s.reading())
		ExtendTime = extend, RetractTime = retract, CollisionTimeAdvance = advance;
	s(flipper_sin_angle, flipper_cos_angle, A1, A2, B1, B2, T1, lineA, lineB, circlebase, circleT1);
}

void TAccelerator::Fields(saved_state& s)
{
	TCollisionComponent::Fields(s);
	s.part_as(Caught);
	s(ThrowDirection, ThrowAngle, ThrowSpeed, ThrowSpread);
}

void TDiverter::Fields(saved_state& s)
{
	TCollisionComponent::Fields(s);
	s(FlashTime, Timer, PlayerActive);
}

void TStateBlocker::Fields(saved_state& s)
{
	TCollisionComponent::Fields(s);
	s(StateActive, State, StartState, Target, Timer, MoveTimer, StepTime, UpTime, WarnTime, PlayerState);
}

void TMagnet::Fields(saved_state& s)
{
	TCollisionComponent::Fields(s);
	s(Pull, Resting, Timer);
}

void TLightSweep::Fields(saved_state& s)
{
	TPinballComponent::Fields(s);
	// The lights are filed at the first sweep; a sweep under way needs them at once
	if (s.reading() && !Filed)
		FileLights();
	s(Timer, StepTime, LitTime, CenterColumn, CenterRow, Outwards, PassesLeft, Radius, MaxRadius);
}

void THole::Fields(saved_state& s)
{
	TCollisionComponent::Fields(s);
	s(BallCapturedFlag, BallCapturedSecondStage, Timer, Unknown3, Unknown4, GravityMult, ZSetValue, FieldFlag, GravityPull);
}

void TKickback::Fields(saved_state& s)
{
	TCollisionComponent::Fields(s);
	s(TimerTime, TimerTime2, Timer, KickActiveFlag, Asleep);
}

void TKickout::Fields(saved_state& s)
{
	TCollisionComponent::Fields(s);
	s(KickFlag1, NotSomeFlag, Timer, TimerTime1, TimerTime2, CollisionBallSetZ);
	s.part_as(Ball);
	s(FieldMult, OriginalBallZ, BallAcceleration, ThrowAngleMult, ThrowSpeedMult1, ThrowSpeedMult2);
}

void TLight::Fields(saved_state& s)
{
	TPinballComponent::Fields(s);
	s(Flasher.Unknown3, Flasher.Unknown4, Flasher.TimerDelay, Flasher.Timer, Flasher.BmpIndex);
	s(ShowTimer, BmpIndex1, FlasherActive, FlasherFlag1, FlasherFlag2, TurnOffAfterFlashingFg, BmpIndex2, FlasherDelay);
	s(Timer1, Timer2, Unknown20F, PlayerData);
	// Which of its pictures the light shows when lit; the rules change it
	int32_t lit = -1, pictures = ListBitmap ? static_cast<int32_t>(ListBitmap->size()) : 0;
	for (int32_t i = 0; i < pictures; i++)
		if (ListBitmap->at(i) == Flasher.BmpArr[1])
			lit = i;
	// During a light show its own drawing goes nowhere
	bool drawing = Flasher.Sprite != nullptr;
	s(lit, drawing);
	if (s.reading())
	{
		Flasher.Sprite = drawing ? RenderSprite : nullptr;
		Flasher.BmpArr[1] = lit >= 0 && lit < pictures ? ListBitmap->at(lit) : nullptr;
	}
}

void TLightGroup::Fields(saved_state& s)
{
	TPinballComponent::Fields(s);
	s(Timer1Time, Timer1TimeDefault, MessageField2, AnimationFlag, NotifyTimer, Timer, PlayerData);
}

void TLightBargraph::Fields(saved_state& s)
{
	TLightGroup::Fields(s);
	s(TimerBargraph, TimeIndex, PlayerTimerIndexBackup);
}

void TRollover::Fields(saved_state& s)
{
	TCollisionComponent::Fields(s);
	s(RolloverFlag);
}

void TLightRollover::Fields(saved_state& s)
{
	TRollover::Fields(s);
	s(FloatArr, Timer);
}

void TPlunger::Fields(saved_state& s)
{
	TCollisionComponent::Fields(s);
	s(PullbackTimer_, BallFeedTimer_, Relaunch, Launcher, MaxPullback, PullbackIncrement, Unknown4F);
}

void TPopupTarget::Fields(saved_state& s)
{
	TCollisionComponent::Fields(s);
	s(Timer, TimerTime, PlayerMessagefieldBackup);
}

void TSink::Fields(saved_state& s)
{
	TCollisionComponent::Fields(s);
	s(Timer, TimerTime, BallPosition, BallAcceleration, ThrowAngleMult, ThrowSpeedMult1, ThrowSpeedMult2,
	  PlayerMessagefieldBackup);
}

void TSoloTarget::Fields(saved_state& s)
{
	TCollisionComponent::Fields(s);
	s(Timer, TimerTime);
}

void TTextBox::Fields(saved_state& s)
{
	TPinballComponent::Fields(s);
	s(Timer); // the messages, which vary in length, are written by themselves
}

void TTimer::Fields(saved_state& s)
{
	TPinballComponent::Fields(s);
	s(Timer);
}

void TWall::Fields(saved_state& s)
{
	TCollisionComponent::Fields(s);
	s(Timer);
}

void TPinballTable::Fields(saved_state& s)
{
	TPinballComponent::Fields(s);
	s(CheatsUsed, BallInSink, CurScore, CurScoreE9, LightShowTimer, EndGameTimeoutTimer, TiltTimeoutTimer);
	for (auto& player : PlayerScores)
	{
		int shown = player.ScoreStruct ? player.ScoreStruct->Score : 0;
		s(player.Score, player.ScoreE9Part, player.Unknown2, player.BallCount, player.ExtraBalls,
		  player.BallLockedCounter, shown);
		if (s.reading())
			score::set(player.ScoreStruct, shown);
	}
	s(PlayerCount, CurrentPlayer);
	int shown[2] = {ScoreBallcount ? ScoreBallcount->Score : 0, ScorePlayerNumber1 ? ScorePlayerNumber1->Score : 0};
	s(shown);
	if (s.reading())
	{
		CurScoreStruct = PlayerScores[std::max(0, std::min(CurrentPlayer, 3))].ScoreStruct;
		score::set(ScoreBallcount, shown[0]);
		score::set(ScorePlayerNumber1, shown[1]);
	}
	s(ScoreMultiplier, ScoreAdded, ScoreSpecial1, ScoreSpecial2, ScoreSpecial2Flag, ScoreSpecial3, ScoreSpecial3Flag);
	s(UnknownP71, BallCount, MaxBallCount, ExtraBalls, UnknownP75, BallLockedCounter, MultiballFlag, MultiballCount);
	s(UnknownP78, ReplayActiveFlag, ReplayTimer, UnknownP81, UnknownP82, TiltLockFlag);
	s(PlungerPositionX, PlungerPositionY, CollisionCompOffset);
}

// ---- what belongs to no part ----

void pb::Fields(saved_state& s)
{
	s(time_ticks, time_now, time_next, time_ticks_remainder, ball_speed_limit, game_mode, demo_mode, mode_countdown_);
}

void nudge::Fields(saved_state& s) { s(nudged_left, nudged_right, nudged_up, nudge_count, timer); }

void control::Fields(saved_state& s) { s(waiting_deployment_flag, extraball_light_flag, table_unlimited_balls); }

static void state_of_the_rest(saved_state& s)
{
	pb::Fields(s);
	nudge::Fields(s);
	control::Fields(s);
	s(winmain::LaunchBallEnabled, winmain::HighScoresEnabled, winmain::DemoActive, winmain::single_step);
	s(nds_input::Held, pin_random_seed);
	if (pb::FullTiltTable == 1)
		ft_dragon::fields(s);
	if (pb::FullTiltTable == 2)
		ft_pirates::fields(s);
}

// Every function that a timer can call
typedef void (*timer_function)(int, void*);
static const timer_function callbacks[] = {
	TLight::flasher_callback, // the first one: its caller is a light's flasher, not a part
	TLight::TimerExpired, TLight::ShowExpired, TBlocker::TimerExpired, TBumper::TimerExpired,
	TComponentGroup::NotifyTimerExpired, TDemo::NewGameRestartTimer, TDemo::FlipLeft, TDemo::FlipRight,
	TDemo::UnFlipLeft, TDemo::UnFlipRight, TDemo::PlungerRelease, TDrain::TimerCallback, TFlagSpinner::SpinTimer,
	TFlipper::TimerExpired, TMagnet::RestOver, TDiverter::TimerExpired, TStateBlocker::StepTimer,
	TStateBlocker::ReportTimer, TLightSweep::StepTimer, THole::TimerExpired, TKickback::TimerExpired,
	TKickout::TimerExpired, TKickout::ResetTimerExpired, TLightBargraph::BargraphTimerExpired,
	TLightGroup::NotifyTimerExpired, TLightGroup::TimerExpired, TLightRollover::delay_expired, TRollover::TimerExpired,
	TPinballTable::tilt_timeout, TPinballTable::LightShow_timeout, TPinballTable::replay_timer_callback,
	TPinballTable::EndGame_timeout, TPlunger::PlungerReleasedTimer, TPlunger::BallFeedTimer, TPlunger::PullbackTimer,
	TPopupTarget::TimerExpired, TSink::TimerExpired, TSoloTarget::TimerExpired, TTextBox::TimerExpired,
	TTimer::TimerExpired, TWall::TimerExpired, nudge::un_nudge_left, nudge::un_nudge_right, nudge::un_nudge_up,
};
static const int32_t CALLER_NONE = -1, CALLER_TABLE = -2;

static int32_t caller_number(saved_state& s, int32_t function, void* caller)
{
	if (!caller)
		return CALLER_NONE;
	if (caller == pb::MainTable)
		return CALLER_TABLE;
	if (function != 0)
		return number_of(s, part_numbers, caller);
	auto& parts = pb::MainTable->ComponentList;
	for (size_t i = 0; i < parts.size(); i++)
	{
		auto light = dynamic_cast<TLight*>(parts[i]);
		if (light && &light->Flasher == caller)
			return static_cast<int32_t>(i);
	}
	s.fail();
	return CALLER_NONE;
}

static void* caller_from(saved_state& s, int32_t function, int32_t number)
{
	if (number == CALLER_NONE)
		return nullptr;
	if (number == CALLER_TABLE)
		return pb::MainTable;
	auto& parts = pb::MainTable->ComponentList;
	if (number >= 0 && number < static_cast<int32_t>(parts.size()))
	{
		if (function != 0)
			return parts[number];
		if (auto light = dynamic_cast<TLight*>(parts[number]))
			return &light->Flasher;
	}
	s.fail();
	return nullptr;
}

// Timers keep their numbers, which the parts hold on to, and their order
void timer::Fields(saved_state& s)
{
	const int32_t known = sizeof callbacks / sizeof callbacks[0];
	int32_t count = Count;
	s(count, SetCount);
	if (s.reading())
	{
		if (count < 0 || count > MaxCount)
		{
			s.fail();
			count = 0;
		}
		for (int i = 0; i < MaxCount - 1; i++)
			TimerBuffer[i].NextTimer = &TimerBuffer[i + 1];
		TimerBuffer[MaxCount - 1].NextTimer = nullptr;
		FreeList = count < MaxCount ? &TimerBuffer[count] : nullptr;
		ActiveList = count ? TimerBuffer : nullptr;
		if (count)
			TimerBuffer[count - 1].NextTimer = nullptr;
		Count = count;
	}
	auto current = ActiveList;
	for (int32_t i = 0; i < count; i++, current = current->NextTimer)
	{
		int32_t function = 0, caller = 0;
		if (!s.reading())
		{
			while (function < known && callbacks[function] != current->Callback)
				function++;
			if (function == known)
				s.fail();
			else
				caller = caller_number(s, function, current->Caller);
		}
		s(current->TargetTime, current->TimerId, function, caller);
		if (s.reading())
		{
			bool fits = function >= 0 && function < known;
			current->Callback = fits ? callbacks[function] : nullptr;
			current->Caller = fits ? caller_from(s, function, caller) : nullptr;
			if (!fits)
				s.fail();
		}
	}
}

static void state_of_messages(saved_state& s, TTextBox* box)
{
	int32_t count = 0;
	if (s.reading())
	{
		while (box->Message1)
		{
			auto next = box->Message1->NextMessage;
			delete box->Message1;
			box->Message1 = next;
		}
		box->Message2 = nullptr;
	}
	else
		for (auto message = box->Message1; message; message = message->NextMessage)
			count++;
	s(count);
	auto message = box->Message1;
	for (int32_t i = 0; i < count && s.good(); i++)
	{
		int32_t length = s.reading() ? 0 : static_cast<int32_t>(strlen(message->Text));
		s(length);
		if (length < 0 || length > 1000)
		{
			s.fail();
			return;
		}
		std::vector<char> text(length + 1);
		if (!s.reading())
			memcpy(text.data(), message->Text, length);
		s.raw(text.data(), length);
		if (s.reading())
		{
			message = new TTextBoxMessage(text.data(), 0.0f);
			if (box->Message2)
				box->Message2->NextMessage = message;
			else
				box->Message1 = message;
			box->Message2 = message;
		}
		s(message->Time, message->EndTicks, message->Picture);
		message = message->NextMessage;
	}
}

void render::Fields(saved_state& s)
{
	auto picture = [&](render_sprite_type_struct* sprite)
	{
		int32_t bmp = -1, depth = -1;
		if (!s.reading())
		{
			bmp = number_of(s, picture_numbers, sprite->Bmp);
			depth = number_of(s, depth_numbers, sprite->ZMap);
		}
		s(bmp, depth, sprite->BmpRect, sprite->Depth, sprite->ZMapOffestX, sprite->ZMapOffestY, sprite->DirtyRect,
		  sprite->DirtyRectPrev);
		if (s.reading())
		{
			int32_t groups = static_cast<int32_t>(pb::record_table->Groups.size());
			sprite->Bmp = bmp >= 0 && bmp < groups ? pb::record_table->GetBitmap(bmp) : nullptr;
			sprite->ZMap = depth >= 0 && depth < groups ? pb::record_table->GetZMap(depth) : nullptr;
		}
	};
	s(offset_x, offset_y);
	for (auto sprite : sprite_list)
		picture(sprite);
	// Balls are painted in this order, which changes with their depth; it is kept as places in the table's own list
	for (auto& sprite : ball_list)
	{
		auto& balls = pb::MainTable->BallList;
		int32_t place = 0;
		if (!s.reading())
			while (place < static_cast<int32_t>(balls.size()) && balls[place]->RenderSprite != sprite)
				place++;
		s(place);
		if (place >= 0 && place < static_cast<int32_t>(balls.size()))
			sprite = balls[place]->RenderSprite;
		else
			s.fail();
	}
	for (auto ball : pb::MainTable->BallList)
		picture(ball->RenderSprite);
}

// ---- the whole ----

static void everything(saved_state& s, size_t parts)
{
	state_of_the_rest(s);
	pb::MainTable->Fields(s);
	for (size_t i = 0; i < parts; i++)
		pb::MainTable->ComponentList[i]->Fields(s);
	timer::Fields(s);
	for (size_t i = 0; i < parts; i++)
		if (auto box = dynamic_cast<TTextBox*>(pb::MainTable->ComponentList[i]))
			state_of_messages(s, box);
	render::Fields(s);
}

// Which table this is and how many bytes each of its parts takes, as one number
static uint32_t table_number()
{
	std::vector<uint8_t> none;
	uint32_t sum = checksum(&SAVE_VERSION, sizeof SAVE_VERSION);
	auto add = [&](uint32_t value) { sum = checksum(&value, sizeof value, sum); };
	add(pb::FullTiltTable), add(pb::FullTiltMode), add(static_cast<uint32_t>(edges.size()));
	saved_state rest(saved_state::Measure, none);
	state_of_the_rest(rest);
	pb::MainTable->Fields(rest);
	add(static_cast<uint32_t>(rest.position()));
	for (auto part : pb::MainTable->ComponentList)
	{
		// Balls come and go; their size is the ball the table starts with
		if (dynamic_cast<TBall*>(part) && part != pb::MainTable->BallList[0])
			continue;
		saved_state one(saved_state::Measure, none);
		part->Fields(one);
		add(static_cast<uint32_t>(one.position()));
		add(static_cast<uint32_t>(part->GroupIndex));
		if (part->GroupName)
			sum = checksum(part->GroupName, strlen(part->GroupName), sum);
	}
	return sum;
}

bool pin_save_state(const char* filename)
{
	auto table = pb::MainTable;
	number_everything();
	std::vector<uint8_t> data;
	data.reserve(100 * 1024);
	saved_state s(saved_state::Write, data);
	save_head head{{'P', 'I', 'N', 'S'}, SAVE_VERSION, table_number(), static_cast<uint32_t>(table->ComponentList.size()),
		static_cast<uint32_t>(table->BallList.size()), 0, 0};
	everything(s, table->ComponentList.size());
	forget_numbers();
	if (!s.good())
		return false;
	head.Size = static_cast<uint32_t>(data.size());
	head.Check = checksum(data.data(), data.size());
	auto file = fopen(filename, "wb");
	if (!file)
		return false;
	bool written = fwrite(&head, 1, sizeof head, file) == sizeof head && fwrite(data.data(), 1, data.size(), file) == data.size();
	return fclose(file) == 0 && written;
}

int pin_load_state(const char* filename)
{
	auto table = pb::MainTable;
	auto file = fopen(filename, "rb");
	if (!file)
		return PIN_LOAD_MISSING;
	save_head head{};
	std::vector<uint8_t> data;
	bool whole = fread(&head, 1, sizeof head, file) == sizeof head && !memcmp(head.Magic, "PINS", 4) &&
		head.Size < 1024 * 1024;
	if (whole)
	{
		data.resize(head.Size);
		whole = fread(data.data(), 1, data.size(), file) == data.size() && checksum(data.data(), data.size()) == head.Check;
	}
	fclose(file);
	if (!whole)
		return PIN_LOAD_DAMAGED;

	number_everything();
	// Everything but the extra balls must be there already, in the same order
	bool same = head.Version == SAVE_VERSION && head.Table == table_number() && head.Balls >= 1 && head.Balls <= 8 &&
		head.Parts - head.Balls == table->ComponentList.size() - table->BallList.size();
	if (!same)
	{
		forget_numbers();
		return PIN_LOAD_OTHER;
	}
	while (table->BallList.size() > head.Balls)
	{
		auto ball = table->BallList.back();
		table->BallList.pop_back();
		render::remove_ball(ball->RenderSprite, true);
		delete ball; // which takes it off the list of parts
	}
	while (table->BallList.size() < head.Balls)
		table->BallList.push_back(new TBall(table));
	number_everything();

	saved_state s(saved_state::Read, data);
	everything(s, head.Parts);
	forget_numbers();
	if (!s.good() || s.position() != data.size())
		pin_fatal("The saved game does not fit this table."); // cannot happen after the checks above; no way back if it does

	render::paint_everything();
	score::update(table->CurScoreStruct);
	if (table->BallCount > 0)
		score::update(table->ScoreBallcount);
	else
		score::erase(table->ScoreBallcount, 1);
	score::update(table->ScorePlayerNumber1);
	for (auto part : table->ComponentList)
		if (auto box = dynamic_cast<TTextBox*>(part))
			box->Repaint();
	render::repaint_balls();

	// The tune starts from its beginning, as it does after a pause
	midi::music_stop();
	if (pb::FullTiltTable)
		midi::play_track(pb::FullTiltTable == 1 ? ft_dragon::music_wanted : ft_pirates::music_wanted, true);
	if (options::Options.Music && !winmain::single_step)
		midi::play_pb_theme();
	return PIN_LOAD_DONE;
}
