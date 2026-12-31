#include "console.hpp"
#include <cstdio>
#include <cstdlib>
#include <iostream>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <unistd.h>
#include <termios.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <cerrno>
#include <filesystem>
#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif
#endif
namespace jz {
Frame::Frame(Size size):buffer(std::clamp(size.w,1,101)*std::clamp(size.h,1,42)),
    w(std::clamp(size.w,1,101)),h(std::clamp(size.h,1,42)) {}
void Frame::erase(int x,int y) {
    Cell& old=buffer[y*w+x];
    if(!old.c && x>0) buffer[y*w+x-1]=Cell{};
    if(columns(old.c)==2 && x+1<w) buffer[y*w+x+1]=Cell{};
    old=Cell{};
}
int Frame::put(int x,int y,const string& text,int fg,int bg,int limit) {
    int edge=std::min(w,x+limit);
    if(y<0 || y>=h || x>=edge) return x;
    for(size_t i=0;i<text.size();) {
        auto ch=nextChar(text,i);
        if(ch<32 || (ch>=127&&ch<=159)) ch=' ';
        int n=columns(ch);
        if(x+n>edge) break;
        if(x>=0) {
            for(int k=0;k<n;++k) erase(x+k,y);
            buffer[y*w+x]={ch,fg,bg};
            if(n==2) buffer[y*w+x+1]={0,fg,bg};
        }
        x+=n;
    }
    return x;
}
void Frame::center(int x,int y,int length,const string& text,int fg,int bg) {
    string s=clip(text,length);
    put(x+(length-width(s))/2,y,s,fg,bg,length);
}
void Frame::fill(int x,int y,int length,int height,int bg) {
    if(length<1) return;
    string line(length,' ');
    for(int i=0;i<height;++i) put(x,y+i,line,Silver,bg);
}
void Frame::horizontal(int x,int y,int length,char ch,int color) {
    if(length>0) put(x,y,string(length,ch),color);
}
void Frame::vertical(int x,int y,int length,char ch,int color) {
    for(int i=0;i<length;++i) put(x,y+i,string(1,ch),color);
}
void Frame::box(int x,int y,int length,int height,int color) {
    if(length<2||height<2) return;
    string bar;
    for(int n=0;n<length-2;++n) bar+="─";
    put(x,y,"┌"+bar+"┐",color);
    put(x,y+height-1,"└"+bar+"┘",color);
    for(int dy=1;dy<height-1;++dy) {
        put(x,y+dy,"│",color);
        put(x+length-1,y+dy,"│",color);
    }
}
string Frame::plain() const {
    string out;
    for(int y=0;y<h;++y) {
        for(int x=0;x<w;++x) if(at(x,y).c) out+=utf8(at(x,y).c);
        out+='\n';
    }
    return out;
}
string Frame::ansi(int row) const {
    static const int code[]={30,34,32,36,31,35,33,37,90,94,92,96,91,95,93,97};
    int fg=-1,bg=-1;
    string out;
    for(int x=0;x<w;++x) {
        const auto& c=at(x,row);
        if(!c.c) continue;
        if(fg!=c.fg||bg!=c.bg) {
            fg=c.fg; bg=c.bg;
            out+="\x1b["+to_string(code[fg])+";"+to_string(code[bg]+10)+"m";
        }
        out+=utf8(c.c);
    }
    return out;
}
int direction(int k) {
    if(k==Up||k=='w') return 0;
    if(k==Down||k=='s') return 1;
    if(k==Left||k=='a') return 2;
    if(k==Right||k=='d') return 3;
    return -1;
}
int moveSelection(int i,int count,int k,int page) {
    if(count<=1) return 0;
    if(k==PageUp) return std::max(0,i-page);
    if(k==PageDown) return std::min(count-1,i+page);
    if(k==Home) return 0;
    if(k==End) return count-1;
    if(direction(k)==0) return (i+count-1)%count;
    if(direction(k)==1) return (i+1)%count;
    return std::clamp(i,0,count-1);
}
bool confirmKey(int k) {return k==Enter||k==' ';}
bool backKey(int k) {return k==Escape||k==Backspace;}

namespace {
#ifdef _WIN32
std::wstring wide(const string& text) {
    int n=MultiByteToWideChar(CP_UTF8,0,text.data(),int(text.size()),nullptr,0);
    std::wstring out(n,L' ');
    if(n) MultiByteToWideChar(CP_UTF8,0,text.data(),int(text.size()),&out[0],n);
    return out;
}
void writeWide(HANDLE handle,const string& s) {
    auto ws=wide(s);
    size_t at=0;
    while(at<ws.size()) {
        DWORD n=0;
        if(!WriteConsoleW(handle,ws.data()+at,DWORD(std::min<size_t>(8192,ws.size()-at)),&n,nullptr)||!n) break;
        at+=n;
    }
}
int special(WORD k) {
    switch(k) {
        case VK_UP:return Up;case VK_DOWN:return Down;
        case VK_LEFT:return Left;case VK_RIGHT:return Right;
        case VK_HOME:return Home;case VK_END:return End;
        case VK_PRIOR:return PageUp;case VK_NEXT:return PageDown;
        case VK_DELETE:return Delete;case VK_RETURN:return Enter;
        case VK_BACK:return Backspace;case VK_ESCAPE:return Escape;case VK_TAB:return Tab;
        default:return 0;
    }
}
#endif
class NativeTerminal final:public Terminal {
    vector<string> last;
    int lastWidth=0;
#ifdef _WIN32
    HANDLE input=GetStdHandle(STD_INPUT_HANDLE),output=GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD savedInput=0,savedOutput=0;
    CONSOLE_CURSOR_INFO savedCursor{};
    CONSOLE_SCREEN_BUFFER_INFO savedInfo{};
    bool vt=false;
    void send(const string& s) {writeWide(output,s);}
    void legacyRow(const Frame& f,int row) {
        int fg=-1,bg=-1;
        string run;
        SetConsoleCursorPosition(output,COORD{0,SHORT(row)});
        for(int x=0;x<f.w;++x) {
            const Cell& c=f.at(x,row);
            if(!c.c) continue;
            if(c.fg!=fg||c.bg!=bg) {
                send(run);run.clear();
                fg=c.fg;bg=c.bg; SetConsoleTextAttribute(output,WORD(fg|(bg<<4)));
            }
            run+=utf8(c.c);
        }
        send(run);
    }
    int readKey() {
        for(;;) {
            INPUT_RECORD in{}; DWORD n=0;
            if(!ReadConsoleInputW(input,&in,1,&n)||!n) return EndInput;
            if(in.EventType==WINDOW_BUFFER_SIZE_EVENT) return Resize;
            if(in.EventType!=KEY_EVENT) continue;
            auto& k=in.Event.KeyEvent;
            if(!k.bKeyDown && k.wVirtualKeyCode!=VK_MENU) continue;
            if(int key=special(k.wVirtualKeyCode)) return key;
            auto c=k.uChar.UnicodeChar;
            if(c==3||c==4) return EndInput;
            if(c>=32&&c!=127&&!(c>=0xd800&&c<=0xdfff)) return int(c);
        }
    }
#else
    termios original{};
    void send(const string& s) {std::cout<<s<<std::flush;}
    int readKey() {
        // Check the window even while idle. No process-wide signal handler needed.
        pollfd fds{STDIN_FILENO,POLLIN,0};
        for(;;) {
            auto current=size();
            if(std::clamp(current.w,1,101)!=lastWidth ||
               std::clamp(current.h,1,42)!=int(last.size())) return Resize;
            int status=::poll(&fds,1,150);
            if(status>0) break;
            if(status<0 && errno!=EINTR) return EndInput;
        }
        unsigned char c=0;
        if(::read(0,&c,1)!=1||c==3||c==4) return EndInput;
        if(c=='\n') return Enter;
        if(c==127) return Backspace;
        if(c==Escape) {
            string seq;
            while(seq.size()<6&&::poll(&fds,1,30)>0&&::read(0,&c,1)==1) {
                seq+=char(c);if(seq.size()>1 && c>=0x40 && c<=0x7e) break;
            }
            static const map<string,int> codes={{"[A",Up},{"[B",Down},{"[C",Right},{"[D",Left},
                {"OA",Up},{"OB",Down},{"OC",Right},{"OD",Left},{"OH",Home},{"OF",End},
                {"[1~",Home},{"[4~",End},{"[H",Home},{"[F",End},{"[5~",PageUp},{"[6~",PageDown},{"[3~",Delete}};
            auto it=codes.find(seq);return it==codes.end()?Escape:it->second;
        }
        if(c<128) return c;
        string s(1,char(c));size_t n=c>=240?4:c>=224?3:2;
        while(s.size()<n && ::read(0,&c,1)==1) s+=char(c);
        size_t i=0;return int(nextChar(s,i));
    }
#endif
public:
    NativeTerminal() {
#ifdef _WIN32
        if(!GetConsoleMode(input,&savedInput)||!GetConsoleMode(output,&savedOutput))
            throw std::runtime_error("请在 Windows 终端中启动 Game.exe。文本预览请用 --preview。");
        GetConsoleCursorInfo(output,&savedCursor);
        GetConsoleScreenBufferInfo(output,&savedInfo);
        // 保留窗口和字体，退出时恢复所有修改。Win10+ 先启用 VT；老控制台走 Win32。
        SetConsoleMode(input,ENABLE_EXTENDED_FLAGS|ENABLE_WINDOW_INPUT);
        vt=SetConsoleMode(output,ENABLE_PROCESSED_OUTPUT|0x0004)!=0;
        if(!vt) {
            SetConsoleMode(output,ENABLE_PROCESSED_OUTPUT);
            CONSOLE_CURSOR_INFO hide{20,FALSE};SetConsoleCursorInfo(output,&hide);
            return;
        }
#else
        if(!isatty(STDOUT_FILENO)||tcgetattr(STDIN_FILENO,&original)<0)
            throw std::runtime_error("请从终端启动。文本预览请用 --preview。");
        auto raw=original;raw.c_iflag&=~(IXON|ISTRIP);
        raw.c_lflag&=~(ICANON|ECHO|ISIG|IEXTEN);raw.c_cc[VMIN]=1;raw.c_cc[VTIME]=0;
        if(tcsetattr(0,TCSAFLUSH,&raw)<0) throw std::runtime_error("无法设置终端输入模式。");
#endif
        send("\x1b[?1049h\x1b[?25l\x1b[?7l\x1b[0m\x1b[2J\x1b[H");
    }
    ~NativeTerminal() override {
#ifdef _WIN32
        if(vt) send("\x1b[0m\x1b[?7h\x1b[?25h\x1b[?1049l");
        else {
            SetConsoleTextAttribute(output,savedInfo.wAttributes);
            SetConsoleCursorPosition(output,savedInfo.dwCursorPosition);
        }
        SetConsoleCursorInfo(output,&savedCursor);
        SetConsoleMode(input,savedInput);
        SetConsoleMode(output,savedOutput);
#else
        send("\x1b[0m\x1b[?7h\x1b[?25h\x1b[?1049l");
        tcsetattr(0,TCSAFLUSH,&original);
#endif
    }
    Size size() const override {
#ifdef _WIN32
        CONSOLE_SCREEN_BUFFER_INFO info{};
        if(GetConsoleScreenBufferInfo(output,&info))
            return {info.srWindow.Right-info.srWindow.Left+1,info.srWindow.Bottom-info.srWindow.Top+1};
#else
        winsize info{};
        if(ioctl(1,TIOCGWINSZ,&info)==0) return {info.ws_col,info.ws_row};
#endif
        return {};
    }
    void show(const Frame& f) override {
        bool reset=lastWidth!=f.w||int(last.size())!=f.h;
        if(reset) {last.assign(f.h,"");lastWidth=f.w;}
        string bytes=reset?"\x1b[2J":"";
        for(int y=0;y<f.h;++y) {
            string current=f.ansi(y);
            if(last[y]==current) continue;
            last[y]=current;
#ifdef _WIN32
            if(!vt) {legacyRow(f,y); continue;}
#endif
            bytes+="\x1b["+to_string(y+1)+";1H"+current;
        }
#ifdef _WIN32
        if(!vt) return;
#endif
        if(!bytes.empty()) send(bytes+"\x1b[0m\x1b[H");
    }
    int key(bool literal) override {
        int k=readKey();
        if(k==Resize) last.clear();
        if(!literal && k>='A' && k<='Z') k+='a'-'A';
        return k;
    }
};
}
std::unique_ptr<Terminal> openTerminal() {return std::make_unique<NativeTerminal>();}
void enterGameFolder(const char* argv0) {
#ifdef _WIN32
    (void)argv0;
    std::wstring file(32768,0);
    DWORD length=GetModuleFileNameW(nullptr,&file[0],DWORD(file.size()));
    if(!length||length>=file.size()) throw std::runtime_error("无法确定游戏目录。");
    file.resize(length);
    if(!SetCurrentDirectoryW(file.substr(0,file.find_last_of(L"\\/")).c_str()))
        throw std::runtime_error("无法切换到游戏目录。");
#else
    // argv[0] may be a bare command found through PATH.
    namespace fs=std::filesystem;
    fs::path file=argv0;
#if defined(__APPLE__)
    uint32_t length=0;
    _NSGetExecutablePath(nullptr,&length);
    vector<char> path(length);
    if(_NSGetExecutablePath(path.data(),&length)!=0)
        throw std::runtime_error("无法确定游戏目录。");
    file=path.data();
#elif defined(__linux__)
    std::error_code error;
    auto path=fs::read_symlink("/proc/self/exe",error);
    if(!error) file=path;
#endif
    fs::current_path(fs::canonical(file).parent_path());
#endif
}
void printText(const string& data) {
#ifdef _WIN32
    auto handle=GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode=0;
    if(GetConsoleMode(handle,&mode)) {
        string windows=data;replaceAll(windows,"\n","\r\n");
        bool vt=windows.find('\x1b')!=string::npos && SetConsoleMode(handle,mode|ENABLE_PROCESSED_OUTPUT|0x0004);
        writeWide(handle,windows);
        if(vt) SetConsoleMode(handle,mode);
        return;
    }
#endif
    std::cout<<data<<std::flush;
}
} // namespace jz
