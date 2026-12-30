#pragma once
// A game in progress, written out whole or put back whole (saved_state.cpp has the format and the reasons).
// Copyright (C) 2026 wilcox101-maker. Licence: MIT, as the engine (see LICENSE).
#include <type_traits>
#include <vector>

class TPinballComponent;
class TEdgeSegment;

// Every part of the game has one function that names its changing fields; the same function measures, writes and reads
class saved_state
{
public:
	enum way { Measure, Write, Read };

	saved_state(way what, std::vector<uint8_t>& data) : What(what), Data(data) {}

	template <class... Ts>
	void operator()(Ts&... fields)
	{
		int each[] = {(field(fields), 0)...};
		(void)each;
	}
	void raw(void* bytes, size_t count);
	// Pointers go in as numbers
	void part(TPinballComponent*& component);
	template <class T>
	void part_as(T*& component)
	{
		TPinballComponent* plain = component;
		part(plain);
		component = static_cast<T*>(plain);
	}
	void edge(TEdgeSegment*& segment);

	bool reading() const { return What == Read; }
	bool measuring() const { return What == Measure; }
	void fail() { Good = false; }
	bool good() const { return Good; }
	size_t position() const { return At; }

private:
	template <class T>
	void field(T& value)
	{
		static_assert(std::is_trivially_copyable<T>::value, "only plain values can be saved");
		static_assert(!std::is_pointer<typename std::remove_all_extents<T>::type>::value, "a pointer needs part() or edge()");
		raw(&value, sizeof value);
	}

	way What;
	std::vector<uint8_t>& Data;
	size_t At = 0;
	bool Good = true;
};
