// Rules for Full Tilt! Pinball's other two tables. For now this is "free play": every part works, balls are served
// and counted, and each hit scores a flat amount; the tables' own missions are not here yet.
// Copyright (C) 2026 wilcox101-maker. Licence: MIT, as the engine (see LICENSE).
#include "pch.h"
#include "control.h"

#include "ft_dragon.h"

#include "pb.h"
#include "pinball.h"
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
}

void ft_rules::clear_links()
{
	table = nullptr;
	ft_dragon::clear_links();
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
	if (code == 1024)
		game_over = false;
}
