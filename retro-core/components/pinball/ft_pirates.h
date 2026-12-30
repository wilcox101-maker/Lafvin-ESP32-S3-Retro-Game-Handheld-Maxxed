#pragma once
// The rules of Skulduggery (Full Tilt! Pinball), see ft_pirates.cpp.
// Copyright (C) 2026 wilcox101-maker. Licence: MIT, as the engine (see LICENSE).

class TPinballTable;
class TPinballComponent;

class saved_state;

namespace ft_pirates
{
	void make_links(TPinballTable* table);
	void clear_links();
	void handler(int code, TPinballComponent* part);
	void table_event(int code);
	void fields(saved_state& s); // the rules' own notes, for save and load
	// The tune the rules want (number N of SOUND/TABBN.MID); the music player picks it up
	extern int music_wanted;
}
