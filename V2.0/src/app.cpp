#include "screens.hpp"
#include <chrono>
namespace jz {
namespace {
string slot(bool trial,bool manual) {
    if(trial) return manual?"save/preview-slot.json":"save/preview.json";
    return manual?"save/slot.json":"save/auto.json";
}
string forkSlot(bool trial,bool gate) {
    return string(trial?"save/preview-":"save/story-")+(gate?"gate.json":"dragon.json");
}
void preserveChoice(const Game& g) {
    if(g.mode()!=Mode::Choose) return;
    auto& first=g.action().choices.front().flag;
    if(first=="plea"||first=="bait") g.save(forkSlot(g.preview,first=="bait"));
}
string describe(const Game& g) {
    return g.p.name+"  "+rootOf(g.p.roll).name+"  "+to_string(g.p.level)+"级  "+g.room().name+"  "+modeLabel(g.mode());
}
unsigned seedNow() {
    auto t=std::chrono::high_resolution_clock::now().time_since_epoch().count();
    return static_cast<unsigned>(t)^static_cast<unsigned>(t>>32);
}
class App {
    Catalog& db;
    Screens ui;
    Game g;
    View view;
    std::mt19937 dice{seedNow()};
    bool active=false,quit=false,problem=false;
public:
    App(Catalog& data,Terminal& t):db(data),ui{t},g(db) {}
    int loop() {
        try {
            if(!db.warning.empty()) ui.info("地图提示",db.warning,Red);
            int selected=fileExists(slot(false,false))?1:0;
            while(!quit) {
                if(active) {play();continue;}
                string resume;
                if(selected==1) {
                    for(bool trial:{false,true}) {
                        if(!fileExists(slot(trial,false))) continue;
                        try {
                            Game last(db);last.load(slot(trial,false));
                            resume=string(last.preview?"试章  ":"正篇  ")+last.p.name+"  "+last.room().name+"  "+modeLabel(last.mode());
                            break;
                        } catch(const std::exception&) {resume="可在存档列表选择备份。";}
                    }
                }
                auto f=ui.frame();drawTitle(f,db,selected,resume);
                int k=ui.read(f);
                if(k==Escape||k=='q') break;
                if(k=='h') {ui.help();continue;}
                if(k>='1'&&k<='7') selected=k-'1';
                else if(!confirmKey(k)) {
                    if(direction(k)>=2) k=direction(k)==2?Up:Down;
                    selected=moveSelection(selected,7,k);continue;
                }
                switch(selected) {
                    case 0:newGame(false,false);break;
                    case 1:loadSlots();break;
                    case 2:newGame(true,false);break;
                    case 3:newGame(false,true);break;
                    case 4:ui.editor(db);break;
                    case 5:ui.help();break;
                    case 6:quit=true;break;
                }
                if(active) selected=1;
            }
        } catch(const Closed&) {
            if(active && !save(false)) return 2;
        }
        return 0;
    }
private:
    bool save(bool manual) {
        try {
            g.save(slot(g.preview,manual));
            if(manual) g.message(g.preview?"试章已手动存档。":"正篇已手动存档。",Green);
            problem=false;
            return true;
        } catch(const std::exception& ex) {
            if(manual||!problem) g.message(string("存档失败。")+ex.what(),Red);
            problem=true;return false;
        }
    }
    void loadSlots() {
        vector<string> files,labels;
        for(bool backup:{false,true}) for(bool trial:{false,true}) for(bool manual:{false,true}) {
            string path=slot(trial,manual)+(backup?".bak":"");
            if(!fileExists(path)) continue;
            string desc=(trial?string("试章 "):string("正篇 "))+(manual?"手动":"自动")+(backup?" 备份  ":"       ");
            try {
                Game probe(db);probe.load(path);
                desc+=describe(probe);
            } catch(const std::exception&) {desc+="内容不完整，请选备份";}
            files.push_back(path);labels.push_back(desc);
        }
        for(bool trial:{false,true}) for(bool gate:{false,true}) {
            string path=forkSlot(trial,gate);
            for(string suffix:{"",".bak"}) {
                if(!fileExists(path+suffix)) continue;
                try {
                    Game probe(db);probe.load(path+suffix);
                    string label=string(trial?"试章 ":"正篇 ")+(gate?"闭春关抉择  ":"白龙案证词  ");
                    files.push_back(path+suffix);labels.push_back(label+describe(probe));break;
                } catch(const std::exception&) {}
            }
        }
        if(files.empty()) {ui.info("继续修行","还没有存档。可从标题开始新的旅程，或用章节试炼先试一段。");return;}
        for(;;) {
            int i=ui.select("继续修行",labels,"备份为上一次可读取的进度。白龙案和闭春关另有分支存档，可回到选择前。");
            if(i<0) return;
            if(active&&!ui.confirm("读取存档","要回到所选的进度吗？下次自动存档会记录读档后的进度。")) return;
            try {
                Game check(db);check.load(files[i]);
                if(check.preview!=(files[i].find("preview")!=string::npos)) throw std::runtime_error("存档类型与文件不符。");
                g.load(files[i]);
                view={};active=true;problem=false;
                g.message("读档成功。",Green);return;
            } catch(const std::exception& ex) {ui.info("读档失败",ex.what(),Red);}
        }
    }
    void newGame(bool trial,bool legacy) {
        int chapter=0;
        bool plea=true;
        string old;
        if(legacy) {
            for(auto name:{"save/legacy.data","save/save.data","../V1.0/save/save.data"})
                if(fileExists(name)) {old=name;break;}
            if(old.empty()) {ui.info("导入旧档","找不到旧存档。请将一代的 save/save.data 复制为本目录下的 save/legacy.data。");return;}
            if(!ui.confirm("导入旧档","已找到 "+old+"。|保留体力、灵力、等级、牌库和落脚处。原档没有任务标记，按所在房间推断进度。|本次只读旧文件，结果写入正篇自动档。")) return;
        }
        if(trial) {
            chapter=ui.select("章节试炼",{"第一章  太平盛世","第二章  大洋迷踪","第三章  春风不度"},
                "使用预置等级和功法，保存在独立试章栏。第一章从山门广场开始。")+1;
            if(!chapter) return;
            if(chapter==3) {
                int i=ui.select("前情  ·  白龙一案",{"你替白龙求情","你细数白龙的罪行"},"这份证词会随仙舟抵达北津渡。");
                if(i<0) return;
                plea=i==0;
            }
        }
        string name;
        for(;;) {
            auto text=ui.input("小错峰  ·  留名","师父：额，内个谁，你叫啥来着？||输入姓名，至多六个汉字或十二个字母。直接回车用“无名”。",12);
            if(!text) return;
            name=text->empty()?"无名":*text;
            if(validName(name)) break;
            ui.info("师父揉了揉眼睛","用汉字、字母、数字或间隔号取名罢。",Gold);
        }
        int roll=std::uniform_int_distribution<int>(1,100)(dice);
        const vector<int> table={1,2,50,59,68,77,86,95,96,97,98,99,100};
        int rootIndex=int(std::upper_bound(table.begin(),table.end(),roll)-table.begin())-1;
        for(;;) {
            auto f=ui.frame();
            auto r=rootOf(roll);
            window(f,trial?"章节试炼  ·  "+chapterTitle(chapter):"小错峰  ·  验灵",
                trial?"A D 更换灵根    回车 入章    Esc 返回":"回车 下山    Esc 返回");
            int top=std::max(6,f.h/2-6);
            f.center(1,top,f.w-2,name+"  把手搁在了测灵石上。",White);
            f.center(1,top+2,f.w-2,"验灵  "+to_string(roll)+" / 100",Cyan);
            f.center(1,top+4,f.w-2,"【"+r.name+"】",r.sky?Gold:r.element.empty()?White:elementColor(r.element));
            f.center(1,top+6,f.w-2,r.rule,Green);
            if(!trial && !legacy) f.center(1,top+8,f.w-2,"炼气 1 级    体力 80    灵力 3    初始功法 15 张",Silver);
            else if(trial) f.center(1,top+8,f.w-2,"独立试章，保留正篇进度。",Silver);
            else f.center(1,top+8,f.w-2,"旧档的体力、灵力与功法将随你一同下山。",Silver);
            f.center(1,top+10,f.w-2,"师父：为师还教过你什么？对了，迷路就按 G。",Gold);
            int key=ui.read(f);
            if(backKey(key)) return;
            if(trial&&direction(key)>=2) {
                rootIndex=(rootIndex+(direction(key)==2?12:1))%13;
                roll=table[rootIndex];
            }
            if(confirmKey(key)) break;
        }
        if(fileExists(slot(trial,false))&&!ui.confirm("已有自动存档",
            string("新进度会接替")+(trial?"试章":"正篇")+"的自动档。手动档会保留，是否继续？")) return;
        try {
            if(legacy) g.importOld(old,name,roll,dice());
            else g.start(name,roll,dice(),chapter,plea);
            active=true;view={};problem=false;
            save(false);
        } catch(const std::exception& ex) {ui.info("未能下山",ex.what(),Red);}
    }
    void pause() {
        int i=ui.select(g.preview?"试章  ·  歇脚":"歇脚",{"继续","手动存档","读取进度","游戏帮助","存档并回标题","存档并退出游戏"},
            "Q 手动存档与自动档分开。战斗中也能存档，读回时保留手牌、对手意图和牌堆。");
        if(i==1) save(true);
        if(i==2) loadSlots();
        if(i==3) ui.help();
        if(i>=4) {
            if(!save(false)&&!ui.confirm("本次存档失败","若继续离开，会失去最近一次成功存档之后的进度。要放弃这些进度吗？")) return;
            active=false;quit=i==5;
        }
    }
    void travel(const string& dest) {
        if(dest.empty()) return;
        if(g.mode()!=Mode::Explore) {g.message("先处理眼前的事。",Gold);return;}
        auto& e=db.events.at(dest);
        if(!g.p.meets(e.need)) {g.message(e.blocked,Gold);return;}
        for(int hops=0;hops<8;++hops) {
            string via=g.waypoint(dest);
            if(via.empty()) break;
            auto path=g.pathTo(via);
            if(path.empty()) {
                auto at=g.here(g.p.pos);
                if(!at||at->id!=via) break;
                g.interact();
            } else {
                for(int d:path) if(!g.walk(d)) return;
            }
            if(via==dest||g.mode()!=Mode::Explore) return;
        }
        g.message("暂时过不去，看看附近有没有守卫或尚未打开的门。",Gold);
    }
    int command() {
        auto response=ui.input("输入指令","看  北  南  西  东  交互  去 主线  去 旅店  地图  服丹|功法  人物  回看  出 1  收功  存档  读档  帮助");
        if(!response||response->empty()) return 0;
        string text=*response;
        for(char& c:text) if(c>='A'&&c<='Z') c+='a'-'A';
        if(text[0]=='/') text=trim(text.substr(1));
        replaceAll(text,"　"," ");
        if(text=="帮助"||text=="help"||text=="?") return 'h';
        if(text=="人物"||text=="灵根"||text=="status") return 'p';
        if(text=="功法"||text=="牌组"||text=="deck") return 'c';
        if(text=="存档"||text=="save") return 'q';
        if(text=="读档"||text=="load") return 'l';
        if(text=="回看"||text=="log") return 'j';
        if(text=="服丹"||text=="pill") return 'f';
        if(text=="看"||text=="look") {
            g.message(g.room().name+"  "+g.room().intro,Cyan);
            if(g.goal()) g.message(g.goal()->text,Gold);
            return 0;
        }
        if(g.mode()==Mode::Combat) {
            if(text=="收功"||text=="结束"||text=="end") return 'e';
            for(string verb:{"出","出牌","play"}) if(text.rfind(verb,0)==0) {
                auto item=trim(text.substr(verb.size()));
                for(int i=0;i<int(g.battle->hand.size());++i)
                    if(item==to_string(i+1)||item==db.cards.at(g.battle->hand[i]).name) return '0'+(i+1)%10;
            }
        }
        if(g.mode()==Mode::Explore) {
            if(text=="地图"||text=="map") return 'm';
            if(text=="环顾") return 'v';
            for(string verb:{"看 ","look "}) if(text.rfind(verb,0)==0) {
                travel(ui.look(g,trim(text.substr(verb.size()))));return 0;
            }
            if(text=="交互"||text=="talk") return Enter;
            string key="nswe";
            int arrow[]={Up,Down,Left,Right};
            for(int i=0;i<4;++i)
                if(text==Directions[i]||text=="向"+Directions[i]||text==string(1,key[i])) return arrow[i];
            if(text=="主线"||text=="go") return 'g';
            for(string verb:{"去","go "}) if(text.rfind(verb,0)==0) {
                auto target=trim(text.substr(verb.size()));
                if(target=="主线") return 'g';
                auto options=destinations(g);
                for(auto& id:options) if(db.events.at(id).label==target) {travel(id);return 0;}
                for(auto& id:options) if(db.rooms.at(db.locate(id)->room).name==target) {travel(id);return 0;}
                g.message("眼下去不了那里。按 M 看看能去的地方。",Gold);return 0;
            }
        }
        g.message("这会儿用不了这条指令。按 H 查看帮助。",Gold);return 0;
    }
    void act(int key,const Frame& frame) {
        auto m=g.mode();
        if(key=='h'||key=='?') {ui.help();return;}
        if(key=='j') {ui.journal(g);return;}
        if(key=='p') {ui.profile(g);return;}
        if(key=='c') {ui.deck(g);return;}
        if(key=='q') {save(true);return;}
        if(key=='l') {loadSlots();return;}
        if(key=='f') {g.drink();return;}
        if(key==Escape) {
            if(m==Mode::Shop) g.advance();
            else pause();
            return;
        }
        if(m==Mode::Explore) {
            if(key=='m') travel(ui.atlas(g));
            else if(key=='v') travel(ui.look(g));
            else if(key=='g'&&g.goal()) travel(g.goal()->target);
            else if(direction(key)>=0) g.walk(direction(key));
            else if(confirmKey(key)||key=='e') g.interact();
            return;
        }
        if(m==Mode::Story) {
            if(key=='x') {g.advance(true);view={};}
            else if(key==Backspace||direction(key)==0||direction(key)==2) {
                if(view.page>0) --view.page;
                else if(g.line>0) {--g.line;view.page=storyPages(frame,g)-1;}
            } else if(key=='e'||confirmKey(key)||direction(key)==1||direction(key)==3) {
                if(++view.page>=storyPages(frame,g)) {g.advance();view.page=0;}
            }
            return;
        }
        if(m==Mode::Finish) {if(confirmKey(key)||key=='e') g.advance();return;}
        if(m==Mode::Shop && (key=='e'||key==Backspace)) {g.advance();return;}
        if(m==Mode::Combat && key=='e') {g.endTurn();view={};return;}
        if(key=='b' && m==Mode::Combat && g.event=="practice") {g.finishPractice(false);return;}
        if(key=='b' && g.canDefer()) {g.defer();view={};return;}
        int n=optionCount(g);
        if(!n) return;
        int& cursor=view.selected;
        if(key>='0'&&key<='9'&&m!=Mode::Shop) {
            int idx=key=='0'?9:key-'1';
            if(idx>=n) return;
            cursor=idx;
        } else if(!confirmKey(key)) {
            cursor=moveSelection(cursor,n,key,std::max(4,Layout(frame).bottom-6));return;
        }
        if(m==Mode::Combat) g.play(cursor);
        else if(m==Mode::Defeat) g.recover(cursor==0);
        else if(m==Mode::Shop) g.buy(cursor);
        else g.choose(cursor);
        view.selected=std::min(cursor,std::max(0,optionCount(g)-1));
    }
    void play() {
        auto f=ui.frame();drawGame(f,g,view);
        if(problem) f.center(1,0,f.w-2," 自动存档失败 · 请检查目录写入权限 ",White,Maroon);
        int k=ui.read(f);
        if(k==Resize) {view.page=0;return;}
        auto oldMode=g.mode();auto oldEvent=g.event;
        int oldStep=g.step,oldLine=g.line,room=g.p.pos.room,health=g.p.hp;
        int played=g.battle?g.battle->played:-1,turn=g.battle?g.battle->turn:-1;
        int funds=g.p.gold;auto deck=g.p.deck;
        if(k=='/') k=command();
        if(k!=0) act(k,f);
        if(!active) return;
        bool change=oldMode!=g.mode()||oldStep!=g.step||oldEvent!=g.event;
        if(change) {
            view={};
            try {preserveChoice(g);}
            catch(const std::exception& ex) {g.message(string("分支存档失败。")+ex.what(),Red);}
        }
        if(k=='l'||(k==Escape&&oldMode!=Mode::Shop)) return;
        if(change||oldLine!=g.line||room!=g.p.pos.room||health!=g.p.hp||funds!=g.p.gold||deck!=g.p.deck||
           (g.battle && (played!=g.battle->played||turn!=g.battle->turn))||k=='g'||k=='m'||k=='c')
            save(false);
    }
};
}
int run(Catalog& db,Terminal& term) {return App(db,term).loop();}
} // namespace jz
