#include "screens.hpp"
using namespace jz;
namespace {
// 只建立内存中的战斗，保留对应房间的气候和问道台的特殊规则。
void previewBattle(Game& g,const string& enemy) {
    string arena;
    int arenaStep=0;
    auto start=[&](const string& event,int step) {
        auto pos=g.db.locate(event).value();
        g.start("小错",50,33,g.db.rooms.at(pos.room).chapter);
        g.enter(pos);
        g.event=event;g.step=step;
        g.beginBattle(enemy);
    };
    for(auto& [id,e]:g.db.events) for(int i=0;i<int(e.steps.size());++i) {
        auto& s=e.steps[i];
        if(s.op!="fight") continue;
        if(s.key==enemy) {start(id,i);return;}
        if(s.key=="arena") {arena=id;arenaStep=i;}
    }
    start(arena,arenaStep);
}
}
int main(int argc,char** argv) {
    try {
        enterGameFolder(argv[0]);
        Catalog db;db.load();
        string cmd=argc>1?argv[1]:"";
        if(cmd=="--check") {
            printText("九州仙途 2.0  数据检查通过\n"+
                to_string(db.rooms.size())+" 个房间，"+to_string(db.events.size())+" 个交互点，"+
                to_string(db.stories.size())+" 段剧情，"+to_string(db.cards.size()-1)+" 张功法，"+
                to_string(db.enemies.size())+" 种敌人，"+to_string(db.portraits.size())+" 组战斗形象。\n");
            if(!db.warning.empty()) {printText(db.warning+"\n");return 1;}
            return 0;
        }
        if(cmd=="--preview") {
            string scene=argc>2?argv[2]:"map";
            Size size;
            string enemy="lock";
            bool color=false;
            for(int i=3;i<argc;++i) {
                string option=argv[i];
                if(option=="small") size={80,24};
                else if(option=="medium") size={101,30};
                else if(option=="color") color=true;
                else if(scene=="battle" && db.enemies.count(option)) enemy=option;
                else {printText("未知的预览参数 "+option+"\n");return 1;}
            }
            Frame f(size);
            if(scene=="title") drawTitle(f,db,0,"",!color);
            else {
                Game g(db);
                int chapter=scene=="3"||scene=="story"?3:scene=="2"?2:scene=="map"?1:0;
                if(scene=="battle") previewBattle(g,enemy);
                else g.start("小错",50,33,chapter);
                if(scene=="map") {g.p.flags.insert({"yu","door"});g.enter({5,12,12});}
                if(scene=="story") g.trigger("arrival");
                drawGame(f,g);
            }
            if(color) {
                string out;
                for(int row=0;row<f.h;++row) out+=f.ansi(row)+"\x1b[0m\n";
                printText(out);
            } else printText(f.plain());
            return 0;
        }
        if(!cmd.empty()) {
            string usage="Game.exe   启动终端游戏\nGame.exe --check   检查资源\nGame.exe --preview [title|map|2|3|story|battle] [small|medium] [color]   终端预览\nGame.exe --preview battle white color   预览白龙，敌人编号见 data/enemies.json\n";
#ifndef _WIN32
            replaceAll(usage,"Game.exe","./Game");
#endif
            printText(usage);
            return cmd=="--help"?0:1;
        }
        auto terminal=openTerminal();
        return run(db,*terminal);
    } catch(const std::exception& ex) {
        printText(string("九州仙途无法继续运行。请确认游戏程序与 data 文件夹在一起。\n")+ex.what()+"\n");return 1;
    }
}
