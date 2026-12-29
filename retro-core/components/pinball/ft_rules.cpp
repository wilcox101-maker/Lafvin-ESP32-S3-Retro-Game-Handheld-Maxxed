// Rules for Full Tilt! Pinball's other two tables: what both share (serving and counting balls, the rescue of a ball
// that is stuck or lost) and the way to each table's own rules (ft_dragon.cpp, ft_pirates.cpp). The flat-score
// "free play" below is what a table falls back on for parts its rules do not name.
// Copyright (C) 2026 wilcox101-maker. Licence: MIT, as the engine (see LICENSE).
#include "pch.h"
#include "control.h"

#include "ft_dragon.h"
#include "ft_pirates.h"

#include "pb.h"
#include "pinball.h"
#include "loader.h"
#include "render.h"
#include "TBall.h"
#include "TEdgeManager.h"
#include "TFlipper.h"
#include "TTableLayer.h"
#include "TDrain.h"
#include "TFullTilt.h"
#include "TKickout.h"
#include "TLightGroup.h"
#include "TPinballTable.h"
#include "TPlunger.h"
#include "TSink.h"
#include "TTextBox.h"

static TPinballTable* table;
static bool game_over;

void ft_rules::make_links(TPinballTable* t)
{
	table = t;
	game_over = false;
	if (pb::FullTiltTable == 1)
		ft_dragon::make_links(t);
	if (pb::FullTiltTable == 2)
		ft_pirates::make_links(t);
}

void ft_rules::clear_links()
{
	table = nullptr;
	ft_dragon::clear_links();
	ft_pirates::clear_links();
}

static void ball_drained()
{
	if (table->ExtraBalls > 0)
	{
		table->ExtraBalls--;
		return;
	}
	table->ChangeBallCount(table->BallCount - 1);
	if (table->CurrentPlayer + 1 != table->PlayerCount || table->BallCount)
		table->Message(1021, 0.0);
	else
		game_over = true;
}

void ft_rules::handler(int code, TPinballComponent* part)
{
	if (!table)
		return;
	if (pb::FullTiltTable == 1)
	{
		ft_dragon::handler(code, part);
		return;
	}
	if (pb::FullTiltTable == 2)
	{
		ft_pirates::handler(code, part);
		return;
	}
	if (dynamic_cast<TDrain*>(part))
	{
		if (code == 63)
			ball_drained();
		else if (code == 60)
		{
			if (game_over)
				table->Message(1022, 0.0);
			else
				table->Plunger->Message(1016, 0.0);
		}
		return;
	}
	if (code != 63)
		return;
	if (dynamic_cast<TKickout*>(part))
		part->Message(55, -1.0f);
	else if (dynamic_cast<TSink*>(part))
		part->Message(56, -1.0f);
	table->AddScore(500);
}

void ft_rules::table_event(int code)
{
	if (pb::FullTiltTable == 1)
	{
		ft_dragon::table_event(code);
		return;
	}
	if (pb::FullTiltTable == 2)
	{
		ft_pirates::table_event(code);
		return;
	}
	if (code == 1024)
		game_over = false;
}

// ---- a ball that lies still, or has got out of the table ----

// Is the ball within the outline of this part (plus a ball's width)? Flippers, the plunger and the lock lane are
// places where a ball may rest.
static bool ball_at(TBall* ball, TPinballComponent* part)
{
	if (!part || !part->ActiveFlag)
		return false;
	float xMin = 1e9f, yMin = 1e9f, xMax = -1e9f, yMax = -1e9f;
	auto add = [&](float x, float y, float r)
	{
		xMin = std::min(xMin, x - r);
		yMin = std::min(yMin, y - r);
		xMax = std::max(xMax, x + r);
		yMax = std::max(yMax, y + r);
	};
	if (dynamic_cast<TFlipper*>(part))
	{
		for (int attr = 800; attr <= 802; attr++)
		{
			auto circle = loader::query_float_attribute(part->GroupIndex, 0, attr);
			if (circle)
				add(circle[0], circle[1], circle[2]);
		}
	}
	else
	{
		auto shape = loader::query_float_attribute(part->GroupIndex, 0, 600);
		if (!shape)
			return false;
		int points = static_cast<int>(shape[0]);
		if (points == 1)
			add(shape[1], shape[2], shape[3]);
		else
			for (int i = 0; i < points; i++)
				add(shape[1 + i * 2], shape[2 + i * 2], 0.0f);
	}
	float margin = table->CollisionCompOffset * 1.5f;
	return ball->Position.X >= xMin - margin && ball->Position.X <= xMax + margin &&
		ball->Position.Y >= yMin - margin && ball->Position.Y <= yMax + margin;
}

static void take_and_serve_again(TBall* ball)
{
	ball->ActiveFlag = 0;
	ball->CollisionComp = nullptr;
	ball->StuckCounter = 0;
	render::sprite_set_bitmap(ball->RenderSprite, nullptr);
	table->MultiballCount--;
	table->Plunger->Message(1018, 0.0f);
}

void ft_rules::ball_stuck(TBall* ball)
{
	if (!table)
		return;
	for (auto component : table->ComponentList)
		if (dynamic_cast<TFlipper*>(component) && ball_at(ball, component))
			return;
	if (ball_at(ball, table->Plunger))
		return;
	if (pb::FullTiltTable == 2)
	{
		// Skulduggery's lock lane holds its balls at rest
		for (auto component : table->ComponentList)
			if (component->GroupName && (!strcmp(component->GroupName, "s_oneway12") ||
				!strcmp(component->GroupName, "a_kick1")) && ball_at(ball, component))
				return;
	}
	if (ball->StuckCounter > 20)
	{
		take_and_serve_again(ball);
		return;
	}
	vector_type up{0.0f, -1.0f, 0.0f};
	TBall::throw_ball(ball, &up, 90.0f, 1.0f, 0.0f);
}

// Our own safety net, not the original's: a ball that has slipped out of the table altogether is served again
void ft_rules::ball_check(TBall* ball)
{
	if (!table || !ball->ActiveFlag)
		return;
	auto grid = TTableLayer::edge_manager;
	float x = ball->Position.X, y = ball->Position.Y;
	bool inside = x >= grid->X && y >= grid->Y && x <= grid->X + grid->AdvanceX * grid->MaxBoxX &&
		y <= grid->Y + grid->AdvanceY * grid->MaxBoxY;
	if (!inside || std::isnan(x) || std::isnan(y))
		take_and_serve_again(ball);
}
