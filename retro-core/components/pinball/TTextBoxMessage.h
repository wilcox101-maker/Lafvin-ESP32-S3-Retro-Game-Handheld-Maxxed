#pragma once
class TTextBoxMessage
{
public:
	TTextBoxMessage* NextMessage;
	char* Text;
	float Time;
	int EndTicks;
	bool Picture;

	TTextBoxMessage(const char* text, float time, bool picture = false);
	~TTextBoxMessage();
	float TimeLeft() const;
	void Refresh(float time);
};
