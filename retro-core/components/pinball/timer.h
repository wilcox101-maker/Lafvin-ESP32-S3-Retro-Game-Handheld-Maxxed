#pragma once

struct timer_struct
{
	int TargetTime;
	void* Caller;
	void (* Callback)(int, void*);
	timer_struct* NextTimer;
	int TimerId;
};

class timer
{
public:
	static void Fields(class saved_state& s);
	static int init(int count);
	static void uninit();
	static int kill(int timerId);
	static int set(float time, void* caller, void (* callback)(int, void*));
	static int check();
	static float time_left(int timerId); // seconds until it fires; 0 when there is no such timer

private:
	static int SetCount;
	static timer_struct* ActiveList;
	static int MaxCount;
	static int Count;
	static timer_struct* FreeList;
	static timer_struct* TimerBuffer;
};
