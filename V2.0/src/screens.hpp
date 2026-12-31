#pragma once
#include "ui.hpp"

namespace jz {
struct Closed {};
struct Screens {
    Terminal& term;
    Frame frame() const {auto size=term.size();return Frame(size.fits()?size:Size{80,24});}
    int read(Frame& f,bool literal=false);
    int select(const string& title,const vector<string>& options,const string& note="",int cursor=0);
    bool confirm(const string& title,const string& text);
    void info(const string& title,const string& text,int color=Silver);
    std::optional<string> input(const string& title,const string& hint,int cells=50);
    void book(const string& title,const vector<Log>& entries,bool tail=false);
    void help();
    void profile(const Game& g);
    void journal(const Game& g);
    void deck(Game& g);
    string look(const Game& g, string target="");
    string atlas(const Game& g);
    bool editor(Catalog& db);
};
vector<string> destinations(const Game& g);
string chapterResult(const Game& g);
int run(Catalog& db,Terminal& term);
} // namespace jz
