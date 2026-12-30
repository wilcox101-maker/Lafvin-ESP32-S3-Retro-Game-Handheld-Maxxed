#pragma once
#include "score.h"
#include "TPinballComponent.h"
#include "TTextBoxMessage.h"

class TTextBox :
	public TPinballComponent
{
public:
	void Fields(class saved_state& s) override;
	int OffsetX;
	int OffsetY;
	int Width;
	int Height;
	int Timer;
	gdrv_bitmap8* BgBmp;
	score_msg_font_type* Font;
	TTextBoxMessage* Message1;
	TTextBoxMessage* Message2;

	TTextBox(TPinballTable* table, int groupIndex);
	~TTextBox() override;
	int Message(int code, float value) override;
	void Clear();
	// "picture": the text is drawn with the table's picture font (Full Tilt!'s other tables)
	void Display(const char* text, float time, bool picture = false);
	void Draw();
	void Erase();
	void Paint();
	void Repaint();

	static void TimerExpired(int timerId, void* tb);
};
