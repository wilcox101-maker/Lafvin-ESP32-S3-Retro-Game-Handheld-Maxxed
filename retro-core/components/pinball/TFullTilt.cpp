// Table parts that only Full Tilt! Pinball's other two tables use. See TFullTilt.h.
// Copyright (C) 2026 wilcox101-maker. Licence: MIT, as the engine (see LICENSE).
#include "pch.h"
#include "TFullTilt.h"

#include "control.h"
#include "loader.h"
#include "render.h"
#include "TBall.h"
#include "TCircle.h"
#include "TLight.h"
#include "TLightGroup.h"
#include "TLine.h"
#include "timer.h"
#include "TPinballTable.h"
#include "TTableLayer.h"

static void pass_through(TBall* ball, vector_type* nextPosition, float coef, TEdgeSegment* edge)
{
	ball->not_again(edge);
	ball->Position.X = nextPosition->X;
	ball->Position.Y = nextPosition->Y;
	ball->RayMaxDistance -= coef;
}

static void show(TPinballComponent* part, int picture)
{
	if (picture < 0 || !part->ListBitmap || picture >= static_cast<int>(part->ListBitmap->size()))
	{
		render::sprite_set_bitmap(part->RenderSprite, nullptr);
		return;
	}
	auto bmp = part->ListBitmap->at(picture);
	auto zMap = part->ListZMap && picture < static_cast<int>(part->ListZMap->size()) ? part->ListZMap->at(picture) : nullptr;
	render::sprite_set(part->RenderSprite, bmp, zMap, bmp->XPosition - part->PinballTable->XOffset,
	                   bmp->YPosition - part->PinballTable->YOffset);
}

// ---- Level trigger. Attribute 1301: first level, second level, 2, x1, y1, x2, y2 ----

TLevelTrigger::TLevelTrigger(TPinballTable* table, int groupIndex) : TCollisionComponent(table, groupIndex, false)
{
	auto attr = loader::query_float_attribute(groupIndex, 0, 1301);
	if (!attr)
		return;
	FirstLevel = 1 << static_cast<int>(floor(attr[0]));
	SecondLevel = 1 << static_cast<int>(floor(attr[1]));
	vector_type p1{attr[3], attr[4], 0}, p2{attr[5], attr[6], 0};

	// A ball on the first level meets the first line, a ball on the second level the same line seen from behind
	FirstLine = new TLine(this, &ActiveFlag, FirstLevel, &p1, &p2);
	FirstLine->Offset(table->CollisionCompOffset);
	FirstLine->place_in_grid();
	EdgeList.push_back(FirstLine);

	auto back = new TLine(this, &ActiveFlag, SecondLevel, &p2, &p1);
	back->Offset(-table->CollisionCompOffset);
	back->place_in_grid();
	EdgeList.push_back(back);
}

void TLevelTrigger::Collision(TBall* ball, vector_type* nextPosition, vector_type* direction, float coef,
                              TEdgeSegment* edge)
{
	pass_through(ball, nextPosition, coef, edge);
	if (edge == FirstLine)
	{
		ball->FieldFlag = SecondLevel;
		control::handler(FtLevelUp, this);
	}
	else
	{
		ball->FieldFlag = FirstLevel;
		control::handler(FtLevelDown, this);
	}
}

// ---- Accelerator ----

TAccelerator::TAccelerator(TPinballTable* table, int groupIndex) : TCollisionComponent(table, groupIndex, true)
{
	visualStruct visual{};
	loader::query_visual(groupIndex, 0, &visual);
	ThrowDirection = visual.Kicker.ThrowBallAcceleration;
	ThrowAngle = visual.Kicker.ThrowBallAngleMult;
	ThrowSpeed = visual.Kicker.Boost;
	ThrowSpread = visual.Kicker.ThrowBallMult * 0.01f;

	// The throw happens in the "field" step, so the part also owns a round field around its gate
	circle_type circle{};
	if (visual.FloatArrCount == 2)
	{
		auto f = visual.FloatArr;
		circle.Center.X = (f[0] + f[2]) * 0.5f;
		circle.Center.Y = (f[1] + f[3]) * 0.5f;
		float radius = std::max(std::fabs(f[0] - f[2]), std::fabs(f[1] - f[3])) / 1.8f;
		circle.RadiusSq = radius * radius;
		Field.Flag2Ptr = &ActiveFlag;
		Field.CollisionComp = this;
		Field.Mask = visual.CollisionGroup;
		TTableLayer::edges_insert_circle(&circle, nullptr, &Field);
	}
}

void TAccelerator::Collision(TBall* ball, vector_type* nextPosition, vector_type* direction, float coef,
                             TEdgeSegment* edge)
{
	pass_through(ball, nextPosition, coef, edge);
	if (PinballTable->TiltLockFlag)
		return;
	Caught = ball;
	loader::play_sound(SoftHitSoundId);
	control::handler(63, this);
}

int TAccelerator::FieldEffect(TBall* ball, vector_type* vecDst)
{
	if (Caught == ball)
	{
		Caught = nullptr;
		TBall::throw_ball(ball, &ThrowDirection, ThrowAngle, ThrowSpeed, ThrowSpread);
	}
	return 0;
}

// ---- Magnet. Visual circle x, y, radius; attribute 305: strength; attribute 306: share of the radius that counts
// as "at the centre" (0.1 when absent) ----

TMagnet::TMagnet(TPinballTable* table, int groupIndex) : TCollisionComponent(table, groupIndex, false)
{
	visualStruct visual{};
	loader::query_visual(groupIndex, 0, &visual);
	ActiveFlag = 0;
	Pull = loader::query_float_attribute(groupIndex, 0, 305, 0.0f);
	float share = loader::query_float_attribute(groupIndex, 0, 306, 0.1f);
	Circle.Center.X = visual.FloatArr[0];
	Circle.Center.Y = visual.FloatArr[1];
	float inner = share * visual.FloatArr[2];
	auto centre = new TCircle(this, &ActiveFlag, visual.CollisionGroup, reinterpret_cast<vector_type*>(visual.FloatArr),
	                          inner > 0.0f ? inner : 0.001f);
	centre->place_in_grid();
	EdgeList.push_back(centre);

	Circle.RadiusSq = visual.FloatArr[2] * visual.FloatArr[2];
	Field.Flag2Ptr = &ActiveFlag;
	Field.CollisionComp = this;
	Field.Mask = visual.CollisionGroup;
	TTableLayer::edges_insert_circle(&Circle, nullptr, &Field);
}

int TMagnet::Message(int code, float value)
{
	switch (code)
	{
	case FtPartOn:
		ActiveFlag = 1;
		break;
	case FtPartOff:
	case 1011:
	case 1024:
		ActiveFlag = 0;
		Resting = 0;
		if (Timer)
			timer::kill(Timer);
		Timer = 0;
		break;
	default:
		break;
	}
	return 0;
}

void TMagnet::Collision(TBall* ball, vector_type* nextPosition, vector_type* direction, float coef, TEdgeSegment* edge)
{
	pass_through(ball, nextPosition, coef, edge);
	if (Resting)
		return;
	Resting = 1;
	Timer = timer::set(1.0f, this, RestOver);
	if (!PinballTable->TiltLockFlag)
		control::handler(63, this);
}

int TMagnet::FieldEffect(TBall* ball, vector_type* vecDst)
{
	if (Resting)
		return 0;
	vector_type direction{};
	direction.X = Circle.Center.X - ball->Position.X;
	direction.Y = Circle.Center.Y - ball->Position.Y;
	if (direction.Y * direction.Y + direction.X * direction.X > Circle.RadiusSq)
		return 0;
	maths::normalize_2d(&direction);
	vecDst->X = direction.X * Pull - ball->Acceleration.X * ball->Speed;
	vecDst->Y = direction.Y * Pull - ball->Acceleration.Y * ball->Speed;
	return 1;
}

void TMagnet::RestOver(int, void* caller)
{
	auto magnet = static_cast<TMagnet*>(caller);
	magnet->Timer = 0;
	magnet->Resting = 0;
}

// ---- Diverter. Attribute 604: records of "2, x1, y1, x2, y2, z", closed by a 0 ----

static void diverter_line(TDiverter* part, float* record, int group)
{
	float offset = part->PinballTable->CollisionCompOffset;
	vector_type p1{record[1], record[2], 0}, p2{record[3], record[4], 0};
	auto solid = new TLine(part, &part->ActiveFlag, group, &p1, &p2);
	solid->Offset(offset);
	solid->place_in_grid();
	part->EdgeList.push_back(solid);

	auto open = new TLine(part, &part->ActiveFlag, group, &p2, &p1);
	open->WallValue = reinterpret_cast<void*>(1);
	open->Offset(-offset * 0.8f);
	open->place_in_grid();
	part->EdgeList.push_back(open);
}

TDiverter::TDiverter(TPinballTable* table, int groupIndex) : TCollisionComponent(table, groupIndex, false)
{
	visualStruct visual{};
	loader::query_visual(groupIndex, 0, &visual);
	FlashTime = loader::query_float_attribute(groupIndex, 0, 407, 0.1f);
	if (visual.FloatArrCount == 2)
	{
		diverter_line(this, visual.FloatArr - 1, visual.CollisionGroup);
	}
	else
	{
		auto record = loader::query_float_attribute(groupIndex, 0, 604);
		for (; record && *record == 2.0f; record += 6)
			diverter_line(this, record, visual.CollisionGroup);
	}
	Show(0);
}

void TDiverter::Show(int picture)
{
	show(this, ListBitmap ? picture : -1);
}

void TDiverter::Collision(TBall* ball, vector_type* nextPosition, vector_type* direction, float coef,
                          TEdgeSegment* edge)
{
	if (!edge->WallValue)
	{
		if (maths::basic_collision(ball, nextPosition, direction, Elasticity, Smoothness, 1000000000.0f, 0) > 0.2f)
			loader::play_sound(SoftHitSoundId);
		return;
	}
	pass_through(ball, nextPosition, coef, edge);
	if (PinballTable->TiltLockFlag)
		return;
	loader::play_sound(HardHitSoundId);
	control::handler(63, this);
	if (ListBitmap && ListBitmap->size() > 1)
	{
		Show(1);
		if (Timer)
			timer::kill(Timer);
		Timer = timer::set(FlashTime, this, TimerExpired);
	}
}

void TDiverter::TimerExpired(int timerId, void* caller)
{
	auto part = static_cast<TDiverter*>(caller);
	part->Timer = 0;
	part->Show(part->ActiveFlag ? 0 : -1);
}

int TDiverter::Message(int code, float value)
{
	switch (code)
	{
	case FtPartOff:
	case FtPartOn:
		ActiveFlag = code == FtPartOn;
		if (!Timer)
			Show(ActiveFlag ? 0 : -1);
		break;
	case 1020:
		PlayerActive[PinballTable->CurrentPlayer] = ActiveFlag;
		Message(PlayerActive[static_cast<int>(floor(value))] ? FtPartOn : FtPartOff, 0);
		break;
	case 1024:
		for (auto& active : PlayerActive)
			active = 1;
		Message(FtPartOn, 0);
		break;
	default:
		break;
	}
	return 0;
}

// ---- Blocker with states. Attributes: 600 per state (its wall), 409 start state, 903 time per step ----

TStateBlocker::TStateBlocker(TPinballTable* table, int groupIndex) : TCollisionComponent(table, groupIndex, false)
{
	visualStruct visual{};
	loader::query_visual(groupIndex, 0, &visual);
	RaiseSound = visual.SoundIndex4;
	LowerSound = visual.SoundIndex3;
	StateCount = std::min<int>(loader::query_visual_states(groupIndex), 8);
	for (int state = 0; state < StateCount; state++)
	{
		auto wall = loader::query_float_attribute(groupIndex, state, 600, NAN);
		if (!std::isnan(wall))
			TEdgeSegment::install_wall(loader::query_float_attribute(groupIndex, state, 600), this,
			                           &StateActive[state], visual.CollisionGroup, table->CollisionCompOffset, 0);
	}
	StepTime = loader::query_float_attribute(groupIndex, 0, 903, 0.1f);
	if (!std::isnan(loader::query_float_attribute(groupIndex, 0, 407, NAN)))
	{
		auto times = loader::query_float_attribute(groupIndex, 0, 407);
		UpTime = static_cast<int>(times[0]);
		WarnTime = static_cast<int>(times[1]);
	}
	StartState = static_cast<int>(loader::query_float_attribute(groupIndex, 0, 409, -1.0f));
	Threshold = 1000000000.0f;
	SetState(StartState);
}

void TStateBlocker::SetState(int state)
{
	if (state >= StateCount)
		state = StateCount - 1;
	for (auto& active : StateActive)
		active = 0;
	State = state;
	if (state >= 0)
		StateActive[state] = 1;
	show(this, state);
}

int TStateBlocker::Message(int code, float value)
{
	switch (code)
	{
	case 1020:
		PlayerState[PinballTable->CurrentPlayer] = State;
		// fall through
	case 1011:
	case 1024:
		if (Timer)
			timer::kill(Timer);
		if (MoveTimer)
			timer::kill(MoveTimer);
		Timer = MoveTimer = 0;
		if (code == 1024)
			for (auto& state : PlayerState)
				state = StartState;
		SetState(code == 1020 ? PlayerState[static_cast<int>(floor(value))] : StartState);
		break;
	case 51: // lower, as the plain blocker
		if (MoveTimer)
			timer::kill(MoveTimer);
		MoveTimer = 0;
		SetState(-1);
		loader::play_sound(LowerSound);
		break;
	case 52: // raise to the last state
		if (MoveTimer)
			timer::kill(MoveTimer);
		MoveTimer = 0;
		SetState(StateCount - 1);
		loader::play_sound(RaiseSound);
		break;
	case FtBlockerSetState:
		if (MoveTimer)
			timer::kill(MoveTimer);
		MoveTimer = 0;
		SetState(static_cast<int>(floor(value)));
		break;
	case FtBlockerStepTo:
		Target = static_cast<int>(floor(value));
		if (MoveTimer)
			timer::kill(MoveTimer);
		MoveTimer = timer::set(StepTime, this, StepTimer);
		break;
	case FtBlockerReportIn:
		if (Timer)
			timer::kill(Timer);
		Timer = value < 0.0f ? 0 : timer::set(value, this, ReportTimer);
		break;
	default:
		break;
	}
	return 0;
}

void TStateBlocker::StepTimer(int timerId, void* caller)
{
	auto part = static_cast<TStateBlocker*>(caller);
	part->MoveTimer = 0;
	if (part->Target == part->State)
	{
		control::handler(FtBlockerReached, part);
		return;
	}
	part->SetState(part->State + (part->Target > part->State ? 1 : -1));
	part->MoveTimer = timer::set(part->StepTime, part, StepTimer);
}

void TStateBlocker::ReportTimer(int timerId, void* caller)
{
	auto part = static_cast<TStateBlocker*>(caller);
	part->Timer = 0;
	control::handler(60, part);
}

// ---- light sweep ----
// The table is cut into 15 by 25 cells and every light is filed under the cell it sits in. A sweep walks a ring of
// cells outwards from its centre (or inwards to it), one cell of radius per step, and each light on the ring looks
// lit for a moment.

TLightSweep::TLightSweep(TPinballTable* table, int groupIndex) : TPinballComponent(table, groupIndex, false)
{
	GroupIndex = groupIndex;
}

// Done at the first sweep, when every light of the table exists
void TLightSweep::FileLights()
{
	auto table = PinballTable;
	Filed = true;
	// the lights' own positions give the area to cut up
	float maxX = -1e9f, maxY = -1e9f;
	MinX = MinY = 1e9f;
	for (auto light : table->LightGroup->List)
	{
		auto pos = loader::query_float_attribute(light->GroupIndex, 0, 501, NAN);
		if (std::isnan(pos))
			continue;
		auto xy = loader::query_float_attribute(light->GroupIndex, 0, 501);
		MinX = std::min(MinX, xy[0]);
		maxX = std::max(maxX, xy[0]);
		MinY = std::min(MinY, xy[1]);
		maxY = std::max(maxY, xy[1]);
	}
	if (maxX <= MinX || maxY <= MinY)
		return;
	CellW = (maxX - MinX) / Columns;
	CellH = (maxY - MinY) / Rows;
	for (auto light : table->LightGroup->List)
	{
		if (std::isnan(loader::query_float_attribute(light->GroupIndex, 0, 501, NAN)))
			continue;
		auto xy = loader::query_float_attribute(light->GroupIndex, 0, 501);
		int column = std::max(0, std::min(Columns - 1, static_cast<int>((xy[0] - MinX) / CellW)));
		int row = std::max(0, std::min(Rows - 1, static_cast<int>((xy[1] - MinY) / CellH)));
		Cells[row * Columns + column].push_back(light);
	}
}

void TLightSweep::Stop()
{
	if (Timer)
		timer::kill(Timer);
	Timer = 0;
}

int TLightSweep::Message(int code, float value)
{
	switch (code)
	{
	case 1011:
	case 1020:
	case 1024:
		Stop();
		break;
	case FtSweepStart:
		{
			Stop();
			if (!Filed)
				FileLights();
			// sweep N's settings are in the Nth group after this part's own
			int sweep = static_cast<int>(value);
			StepTime = loader::query_float_attribute(GroupIndex, sweep, 1602, 0.1f);
			LitTime = loader::query_float_attribute(GroupIndex, sweep, 1604, StepTime);
			CenterColumn = CenterRow = 0;
			if (!std::isnan(loader::query_float_attribute(GroupIndex, sweep, 1600, NAN)))
			{
				auto xy = loader::query_float_attribute(GroupIndex, sweep, 1600);
				CenterColumn = std::max(0, std::min(Columns - 1, static_cast<int>((xy[0] - MinX) / CellW)));
				CenterRow = std::max(0, std::min(Rows - 1, static_cast<int>((xy[1] - MinY) / CellH)));
			}
			Outwards = static_cast<int>(loader::query_float_attribute(GroupIndex, sweep, 1601, 0.0f)) != 0;
			PassesLeft = static_cast<int>(loader::query_float_attribute(GroupIndex, sweep, 1603, 1.0f));
			// far enough to reach the farthest corner
			int dx = std::max(CenterColumn, Columns - 1 - CenterColumn), dy = std::max(CenterRow, Rows - 1 - CenterRow);
			MaxRadius = static_cast<int>(sqrtf(static_cast<float>(dx * dx + dy * dy)));
			Radius = Outwards ? 0 : MaxRadius;
			Step();
			break;
		}
	default:
		break;
	}
	return 0;
}

void TLightSweep::Step()
{
	bool passDone = false;
	if (Outwards)
		passDone = ++Radius > MaxRadius;
	else
		passDone = --Radius < 0;
	if (passDone)
	{
		if (--PassesLeft <= 0)
		{
			control::handler(60, this);
			return;
		}
		Radius = Outwards ? 0 : MaxRadius;
	}
	Ring(Radius);
	Timer = timer::set(StepTime, this, StepTimer);
}

void TLightSweep::StepTimer(int timerId, void* caller)
{
	auto sweep = static_cast<TLightSweep*>(caller);
	sweep->Timer = 0;
	sweep->Step();
}

void TLightSweep::Cell(int column, int row)
{
	if (column < 0 || column >= Columns || row < 0 || row >= Rows)
		return;
	for (auto light : Cells[row * Columns + column])
		light->Message(FtLiteShowLit, LitTime);
}

// The cells of a circle, by the usual midpoint walk around one eighth of it
void TLightSweep::Ring(int radius)
{
	int x = 0, y = radius, error = 1 - radius;
	while (x <= y)
	{
		Cell(CenterColumn + x, CenterRow - y);
		Cell(CenterColumn - x, CenterRow - y);
		Cell(CenterColumn + x, CenterRow + y);
		Cell(CenterColumn - x, CenterRow + y);
		Cell(CenterColumn + y, CenterRow - x);
		Cell(CenterColumn - y, CenterRow - x);
		Cell(CenterColumn + y, CenterRow + x);
		Cell(CenterColumn - y, CenterRow + x);
		x++;
		if (error < 0)
			error += 2 * x + 1;
		else
		{
			y--;
			error += 2 * (x - y) + 1;
		}
	}
}
