#pragma once
#include "console.hpp"

namespace jz {
struct Layout {
    int split,bottom,compass,status,half;
    explicit Layout(const Frame& f);
    int rows() const {return bottom-7;}
};
struct View {
    int selected=0,page=0;
};
string chapterTitle(int chapter);
string modeLabel(Mode mode);
string kindLabel(const string& kind);
int kindColor(const string& kind);
int rarityColor(int rarity);
int listStart(int index,int count,int rows);
void border(Frame& f);
void listRow(Frame& f,int x,int y,int length,const string& text,bool chosen,int color=Silver);
int paragraph(Frame& f,int x,int y,int length,int rows,const string& text,int color=Silver);
void window(Frame& f,const string& title,const string& keys);
void drawTitle(Frame& f,const Catalog& db,int selected,const string& resume="",bool plain=false);
void drawMap(Frame& f,const Catalog& db,Location focus,int x,int y,int w,int h,
             const Game* game=nullptr,const string& moving="",bool inspect=false);
int storyPages(const Frame& f,const Game& g);
int optionCount(const Game& g);
int selectedCard(const Game& g,int index);
void drawCard(Frame& f,const Game& g,int id,int x,int y,int w,int h);
void drawPortrait(Frame& f,const Portrait& art,int x,int y,int w,int h,bool small=false);
void drawCombat(Frame& f,const Game& g,const Layout& l,View v);
void drawGame(Frame& f,const Game& g,View view={});
void drawSmall(Frame& f);
} // namespace jz
