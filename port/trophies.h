#pragma once
#include <wchar.h>
/* trophies.cpp: the game's own trophies, for the page and the notice that menu.cpp draws. */
struct P5Trophy {
    int id;
    char grade;               /* 'P' 'G' 'S' 'B' */
    bool hidden, unlocked;
    wchar_t name[128], detail[256];
};
/* A fresh copy of the list; 0 until the game has registered it. Kept until the next call. */
int p5_trophies(const P5Trophy** list, int* unlocked);
/* Goes up with each new trophy. */
unsigned p5_trophies_rev(void);
/* The notice to show now, and its number; 0 when there is none. Its time runs from the first call. */
unsigned p5_trophy_notice(P5Trophy* out);
