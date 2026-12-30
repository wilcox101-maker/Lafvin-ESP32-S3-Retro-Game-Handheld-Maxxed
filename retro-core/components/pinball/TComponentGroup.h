#pragma once
#include "TPinballComponent.h"


class TComponentGroup :
	public TPinballComponent
{
public:
	void Fields(class saved_state& s) override;
	TComponentGroup(TPinballTable* table, int groupIndex);
	~TComponentGroup() override;
	int Message(int code, float value) override;
	static void NotifyTimerExpired(int timerId, void* caller);

	std::vector<TPinballComponent*> List;
	int Timer;
};
