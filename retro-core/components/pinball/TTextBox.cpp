#include "pch.h"
#include "TTextBox.h"

#include "control.h"
#include "fullscrn.h"
#include "loader.h"
#include "pb.h"
#include "render.h"
#include "score.h"
#include "timer.h"


TTextBox::TTextBox(TPinballTable* table, int groupIndex) : TPinballComponent(table, groupIndex, true)
{
	OffsetX = 0;
	OffsetY = 0;
	Width = 0;
	Height = 0;
	BgBmp = render::background_bitmap;
	Font = score::msg_fontp;
	Message1 = nullptr;
	Message2 = nullptr;
	Timer = 0;

	if (groupIndex > 0)
	{
		/*Full tilt: text box dimensions index is offset by resolution*/
		int arrLength;
		auto dimensions = loader::query_iattribute(groupIndex + fullscrn::GetResolution(), 1500, &arrLength);
		OffsetX = dimensions[0];
		OffsetY = dimensions[1];
		Width = dimensions[2];
		Height = dimensions[3];
		if (!dsi::isDSi())
		{
			OffsetX /= 2;
			OffsetY /= 2;
			Width /= 2;
			Height /= 2;
		}
	}
}

TTextBox::~TTextBox()
{
	if (Timer)
	{
		if (Timer != -1)
			timer::kill(Timer);
		Timer = 0;
	}
	while (Message1)
	{
		TTextBoxMessage* message = Message1;
		TTextBoxMessage* nextMessage = message->NextMessage;
		delete message;
		Message1 = nextMessage;
	}
}

int TTextBox::Message(int code, float value)
{
	return 0;
}

void TTextBox::TimerExpired(int timerId, void* caller)
{
	auto tb = static_cast<TTextBox*>(caller);
	TTextBoxMessage* message = tb->Message1;
	tb->Timer = 0;
	if (message)
	{
		TTextBoxMessage* nextMessage = message->NextMessage;
		delete message;
		tb->Message1 = nextMessage;
		tb->Draw();
		control::handler(60, tb);
	}
}

void TTextBox::Clear()
{
	gdrv_bitmap8* bmp = BgBmp;
	if (bmp)
		gdrv::copy_bitmap(
			render::vscreen,
			Width,
			Height,
			OffsetX,
			OffsetY,
			bmp,
			OffsetX,
			OffsetY);
	else
		gdrv::fill_bitmap(render::vscreen, Width, Height, OffsetX, OffsetY, 0);	
	render::get_dirty_regions().push_back({OffsetX, OffsetY, Width, Height});

	if (Timer)
	{
		if (Timer != -1)
			timer::kill(Timer);
		Timer = 0;
	}
	while (Message1)
	{
		TTextBoxMessage* message = Message1;
		TTextBoxMessage* nextMessage = message->NextMessage;
		delete message;
		Message1 = nextMessage;
	}
}

void TTextBox::Display(const char* text, float time, bool picture)
{
	if (picture && !score::pic_fontp)
		return;

	if (!text)
		return;

	//printf("\x1b[2J");
	//printf("\x1b[1;1H%s\n", text);

	if (Message1 && Message2->Picture == picture && !strcmp(text, Message2->Text))
	{
		Message2->Refresh(time);
		if (Message2 == Message1)
		{
			if (Timer && Timer != -1)
				timer::kill(Timer);
			if (time == -1.0f)
				Timer = -1;
			else
				Timer = timer::set(time, this, TimerExpired);
		}
	}
	else
	{
		if (Timer == -1)
			Clear();

		auto message = new TTextBoxMessage(text, time, picture);
		if (message)
		{
			if (message->Text)
			{
				if (Message1)
					Message2->NextMessage = message;
				else
					Message1 = message;
				Message2 = message;
				if (Timer == 0)
					Draw();
			}
			else
			{
				delete message;
			}
		}
	}
}

void TTextBox::Erase()
{
	auto bmp = BgBmp;
	if (bmp)
		gdrv::copy_bitmap(
			render::vscreen,
			Width,
			Height,
			OffsetX,
			OffsetY,
			bmp,
			OffsetX,
			OffsetY);
	else
		gdrv::fill_bitmap(render::vscreen, Width, Height, OffsetX, OffsetY, 0);
	render::get_dirty_regions().push_back({OffsetX, OffsetY, Width, Height});
}

// Draws the message on show again, its time untouched (after a saved game has been read)
void TTextBox::Repaint()
{
	Erase();
	if (Timer && Message1)
		Paint();
}

void TTextBox::Draw()
{
	Erase();

	bool display = false;
	while (Message1)
	{
		if (Message1->Time == -1.0f)
		{
			if (!Message1->NextMessage)
			{
				Timer = -1;
				display = true;
				break;
			}
		}
		else if (Message1->TimeLeft() >= -2.0f)
		{
			Timer = timer::set(std::max(Message1->TimeLeft(), 0.25f), this, TimerExpired);
			display = true;
			break;
		}

		auto tmp = Message1;
		Message1 = Message1->NextMessage;
		delete tmp;
	}

	if (display)
		Paint();
}

void TTextBox::Paint()
{
	auto font = Message1->Picture && score::pic_fontp ? score::pic_fontp : Font;
	if (!font)
	{
		gdrv::grtext_draw_ttext_in_box(
			Message1->Text,
			render::vscreen->XPosition + OffsetX,
			render::vscreen->YPosition + OffsetY,
			Width,
			Height,
			255);
		return;
	}

	// Laid out a line at a time, then drawn; Full Tilt! centres its message box both ways (after the current
	// k4zmu2a/SpaceCadetPinball TTextBox::Draw and LayoutTextLine)
	struct line_type
	{
		char *start, *end;
		int width;
	};
	std::vector<line_type> lines;
	int textHeight = 0;
	for (char* text = Message1->Text; *text && textHeight + font->Height <= Height; textHeight += font->Height)
	{
		line_type line{text, text, 0};
		char* wordEnd = nullptr;
		int wordWidth = 0;
		for (;; ++line.end)
		{
			auto maskedChar = *line.end & 0x7F;
			if (!maskedChar || maskedChar == '\n')
				break;
			auto charBmp = font->Chars[maskedChar];
			if (!charBmp)
				continue;
			auto width = line.width + charBmp->Width + font->GapWidth;
			if (width > Width)
			{
				if (wordEnd)
				{
					line.end = wordEnd;
					line.width = wordWidth;
				}
				break;
			}
			if (maskedChar == ' ')
			{
				wordEnd = line.end;
				wordWidth = line.width;
			}
			line.width = width;
		}
		if (line.start == line.end && (*line.end & 0x7F) != '\n')
			break;
		lines.push_back(line);
		text = line.end;
		while ((*text & 0x7F) == ' ')
			++text;
		if ((*text & 0x7F) == '\n')
			++text;
	}

	bool centred = pb::FullTiltMode || pb::FullTiltTable;
	auto y = OffsetY + (centred ? (Height - textHeight) / 2 : 0);
	for (auto& line : lines)
	{
		auto offX = OffsetX + (centred ? (Width - line.width) / 2 : 0);
		for (auto text = line.start; text < line.end; text++)
		{
			auto charBmp = font->Chars[*text & 0x7F];
			if (!charBmp)
				continue;
			auto height = std::min(charBmp->Height, OffsetY + Height - y);
			auto width = charBmp->Width;
			if (render::background_bitmap)
				gdrv::copy_bitmap_w_transparency(render::vscreen, width, height, offX, y, charBmp, 0, 0);
			else
				gdrv::copy_bitmap(render::vscreen, width, height, offX, y, charBmp, 0, 0);
			render::get_dirty_regions().push_back({offX, y, width, height});
			offX += charBmp->Width + font->GapWidth;
		}
		y += font->Height;
	}
}
