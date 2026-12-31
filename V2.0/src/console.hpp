#pragma once
#include "game.hpp"
#include <memory>

namespace jz {
struct Size {
    int w=101,h=42;
    bool fits() const {return w>=80 && h>=24;}
};
struct Cell {
    char32_t c=' ';  // 0 表示双宽字的后半格
    int fg=Silver,bg=Black;
};
class Frame {
    vector<Cell> buffer;
    void erase(int x,int y);
public:
    const int w,h;
    explicit Frame(Size size=Size{});
    const Cell& at(int x,int y) const {return buffer.at(y*w+x);}
    int put(int x,int y,const string& text,int fg=Silver,int bg=Black,int limit=1000);
    void center(int x,int y,int length,const string& text,int fg=Silver,int bg=Black);
    void fill(int x,int y,int length,int height,int bg=Black);
    void horizontal(int x,int y,int length,char ch,int color=Silver);
    void vertical(int x,int y,int length,char ch,int color=Silver);
    void box(int x,int y,int length,int height,int color=Silver);
    string plain() const;
    string ansi(int row) const;
};

enum Key {
    EndInput=-1,Resize=-2,Enter=13,Escape=27,Backspace=8,Tab=9,
    Up=0x110001,Down,Left,Right,PageUp,PageDown,Home,End,Delete
};
int direction(int key);
int moveSelection(int index,int count,int key,int page=8);
bool confirmKey(int key);
bool backKey(int key);

struct Terminal {
    virtual Size size() const=0;
    virtual void show(const Frame& f)=0;
    virtual int key(bool literal=false)=0;
    virtual ~Terminal()=default;
};
std::unique_ptr<Terminal> openTerminal();
void enterGameFolder(const char* argv0);
void printText(const string& data);
} // namespace jz
