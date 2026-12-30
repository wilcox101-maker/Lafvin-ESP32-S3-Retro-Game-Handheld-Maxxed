// Tips for Getting Started: 
//   1. Use the Solution Explorer window to add/manage files
//   2. Use the Team Explorer window to connect to source control
//   3. Use the Output window to see build output and other messages
//   4. Use the Error List window to view errors
//   5. Go to Project > Add New Item to create new code files, or Project > Add Existing Item to add existing code files to the project
//   6. In the future, to open this project again, go to File > Open > Project and select the .sln file

#ifndef PCH_H
#define PCH_H


// GCC does not have *_s functions
#define _CRT_SECURE_NO_WARNINGS

// TODO: add headers that you want to pre-compile here
#include <cstdio>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <type_traits> /*For control template*/
//#include <iomanip>
#include <cstdlib>
#include <cstdarg>
#include <new>
#include <vector>
#include <algorithm>
#include <cstring>
#include <string>
#include <map>

#include "platform.h"

typedef char* LPSTR;
typedef const char* LPCSTR;

constexpr char PathSeparator =
#ifdef _WIN32
'\\';
#else
'/';
#endif


/*Use (void) to silent unused warnings.*/
#define assertm(exp, msg) assert(((void)msg, exp))


inline size_t pgm_save(int width, int height, char* data, FILE* outfile)
{
	size_t n = 0;
	n += fprintf(outfile, "P5\n%d %d\n%d\n", width, height, 0xFF);
	n += fwrite(data, 1, width * height, outfile);
	return n;
}

extern uint32_t pin_random_seed;
inline int RandInt() // 0 to 32767
{
	// Our own generator (Numerical Recipes' "quick and dirty" one), so that a saved game can hold its state
	pin_random_seed = pin_random_seed * 1664525u + 1013904223u;
	return static_cast<int>(pin_random_seed >> 17);
}

inline float RandFloat() // 0 to 1
{
	return static_cast<float>(RandInt()) / 32767.0f;
}

#endif //PCH_H
