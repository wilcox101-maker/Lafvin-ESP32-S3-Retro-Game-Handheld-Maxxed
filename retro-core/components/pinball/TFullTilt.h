#pragma once
// Table parts that only Full Tilt! Pinball's other two tables use (Dragon's Keep, Skulduggery).
// Written from a study of how the original parts behave; the tables' own files are never part of this repository.
// Copyright (C) 2026 wilcox101-maker. Licence: MIT, as the engine (see LICENSE).
#include "TCollisionComponent.h"
#include "TEdgeManager.h"
#include "maths.h"

class TLine;

// What these parts tell the table's rules (control::handler codes). Collision is 63 and "timer ran out" is 60,
// as for every other part.
enum ft_event
{
	FtLevelDown = 85, // a level trigger was crossed towards its first level
	FtLevelUp = 86, // ... towards its second level; a ramp reports it for a ball that takes it
	FtBlockerReached = 87, // a blocker has finished walking to the state it was sent to
};

// Messages the rules send to these parts
enum ft_message
{
	FtBlockerStepTo = 70, // walk one state at a time to state "value", then report 61
	FtBlockerSetState = 71, // jump to state "value" (-1: no wall, no picture)
	FtBlockerReportIn = 72, // report 60 after "value" seconds
	FtPartOff = 73, // diverter, magnet: stop acting on the ball
	FtPartOn = 74,
	FtHoleRelease = 75, // hole: let the held ball go after "value" seconds
	FtTimerLeft = 76, // timer: returns the milliseconds left (0: not running)
	FtSweepStart = 77, // light sweep: run sweep number "value"
	// lights, for a show: look lit or dark whatever the light's real state ("value" seconds, 0: until ended)
	FtLiteShowLit = -24,
	FtLiteShowDark = -25,
	FtLiteShowEnd = -26,
};

// Type 1035: a line across a lane that moves the ball from one collision level to the other, both ways
class TLevelTrigger : public TCollisionComponent
{
public:
	TLevelTrigger(TPinballTable* table, int groupIndex);
	void Collision(TBall* ball, vector_type* nextPosition, vector_type* direction, float coef,
	               TEdgeSegment* edge) override;
	TLine* FirstLine{};
	int FirstLevel{}, SecondLevel{};
};

// Type 1036: a gate the ball passes; once through, the ball is thrown on along a fixed direction
class TAccelerator : public TCollisionComponent
{
public:
	void Fields(class saved_state& s) override;
	TAccelerator(TPinballTable* table, int groupIndex);
	void Collision(TBall* ball, vector_type* nextPosition, vector_type* direction, float coef,
	               TEdgeSegment* edge) override;
	int FieldEffect(TBall* ball, vector_type* vecDst) override;
	TBall* Caught{};
	vector_type ThrowDirection{};
	float ThrowAngle{}, ThrowSpeed{}, ThrowSpread{};
	field_effect_type Field{};
};

// Type 1043: a wall that is solid from one side and lets the ball through from the other while it is switched on
class TDiverter : public TCollisionComponent
{
public:
	void Fields(class saved_state& s) override;
	TDiverter(TPinballTable* table, int groupIndex);
	void Collision(TBall* ball, vector_type* nextPosition, vector_type* direction, float coef,
	               TEdgeSegment* edge) override;
	int Message(int code, float value) override;
	void Show(int picture);
	static void TimerExpired(int timerId, void* caller);
	float FlashTime{};
	int Timer{};
	char PlayerActive[4]{};
};

// Type 1011 on these two tables: a wall with up to eight shapes ("states"), one of them in place at a time
class TStateBlocker : public TCollisionComponent
{
public:
	void Fields(class saved_state& s) override;
	TStateBlocker(TPinballTable* table, int groupIndex);
	int Message(int code, float value) override;
	void SetState(int state);
	static void StepTimer(int timerId, void* caller);
	static void ReportTimer(int timerId, void* caller);
	char StateActive[8]{};
	int State{-1}, StartState{-1}, Target{-1}, StateCount{};
	int Timer{}, MoveTimer{};
	float StepTime{};
	int UpTime{55}, WarnTime{5}; // seconds the rules keep it up, and how many of the last ones they warn for
	int RaiseSound{}, LowerSound{};
	int PlayerState[4]{};
};

// Type 1042: a magnet under the table. While the rules have it switched on it pulls a ball inside its circle towards
// the centre; a ball that gets there is reported as a hit and the pull rests for a moment
class TMagnet : public TCollisionComponent
{
public:
	void Fields(class saved_state& s) override;
	TMagnet(TPinballTable* table, int groupIndex);
	int Message(int code, float value) override;
	void Collision(TBall* ball, vector_type* nextPosition, vector_type* direction, float coef,
	               TEdgeSegment* edge) override;
	int FieldEffect(TBall* ball, vector_type* vecDst) override;
	static void RestOver(int timerId, void* caller);
	circle_type Circle{};
	float Pull{};
	int Resting{}, Timer{};
	field_effect_type Field{};
};

// Type 1038: a ring of lights that grows from a point of the table (or shrinks to it), a few times over
class TLightSweep : public TPinballComponent
{
public:
	void Fields(class saved_state& s) override;
	TLightSweep(TPinballTable* table, int groupIndex);
	int Message(int code, float value) override;
	void Stop();
	void FileLights();
	bool Filed{};
	void Step();
	void Ring(int radius);
	void Cell(int column, int row);
	static void StepTimer(int timerId, void* caller);
	static const int Columns = 15, Rows = 25;
	std::vector<TPinballComponent*> Cells[Columns * Rows];
	float MinX{}, MinY{}, CellW{1}, CellH{1};
	int GroupIndex{}, Timer{};
	float StepTime{}, LitTime{};
	int CenterColumn{}, CenterRow{}, Outwards{}, PassesLeft{}, Radius{}, MaxRadius{};
};
