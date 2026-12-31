#pragma once
#include "journey.hpp"
#include "screens.hpp"
#include <deque>
#include <cstdio>

namespace check {
inline void inspectFrame(const Frame& f,bool game=false,bool combat=false) {
    Layout layout(f);
    for(int y=0;y<f.h;++y) for(int x=0;x<f.w;++x) {
        auto& c=f.at(x,y);
        ok(c.fg>=0&&c.fg<=15&&c.bg>=0&&c.bg<=15,"无效颜色");
        if(!c.c) ok(x>0&&columns(f.at(x-1,y).c)==2,"孤立的宽字符尾格");
        if(columns(c.c)==2) ok(x+1<f.w&&!f.at(x+1,y).c,"宽字符被截断");
        if(game&&(x==0||x==f.w-1||y==0||y==f.h-1)) ok(c.c=='#',"边界被覆盖");
        if(game&&x==layout.split&&y>(combat?layout.bottom:0)&&y<f.h-1) ok(c.c=='|',"分栏被覆盖");
        if(combat&&x==layout.half&&y>layout.bottom&&y<f.h-1) ok(c.c=='|',"手牌分栏被覆盖");
        if(combat&&x==layout.split&&y>0&&y<layout.bottom) ok(c.c!='|',"战场不应再有方位栏竖线");
    }
    auto lines=split(f.plain(),'\n');
    ok(int(lines.size())==f.h+1,"屏幕行数");
    for(int y=0;y<f.h;++y) ok(width(lines[y])==f.w,"屏幕列数");
}
struct Script: Terminal {
    Size dim{80,24};
    std::deque<int> keys;
    vector<string> frames;
    void add(const string& text) {
        for(size_t pos=0;pos<text.size();) keys.push_back(int(nextChar(text,pos)));
    }
    Size size() const override {return dim;}
    void show(const Frame& frame) override {inspectFrame(frame);frames.push_back(frame.plain());}
    bool shown(const string& what) const {
        for(auto& f:frames) if(f.find(what)!=string::npos) return true;
        return false;
    }
    int key(bool literal) override {
        if(keys.empty()) return EndInput;
        int k=keys.front();keys.pop_front();
        if(!literal&&k>='A'&&k<='Z') return k+32;
        if(k==Resize) dim={101,42};
        return k;
    }
};
inline void titleFrames(const Catalog& db) {
    int count=0;
    for(int w=80;w<=101;++w) for(int h=24;h<=42;++h) {
        Frame f({w,h});drawTitle(f,db,count%7,"正篇  小错  小错峰  行走");
        inspectFrame(f);++count;
        auto text=f.plain();
        for(string key:{"九 州 仙 途","新的旅程","继续修行","章节试炼","导入旧档","场景编辑","游戏帮助","退出游戏","小错峰"})
            ok(text.find(key)!=string::npos,"标题菜单被覆盖 "+key);
        // 在半行坐标里测量实际画出的色块，不计中文标题和菜单高亮。
        int left=w,right=-1,top=2*h,bottom=-1,firstWhite=w,lastWhite=-1;
        int stop=w>=100?h-7:h-2;
        for(int y=0;y<stop*2;++y) for(int x=0;x<(w>=100?w:42);++x) {
            const auto& c=f.at(x,y/2);
            bool front=(c.c==U'▀'&&y%2==0)||(c.c==U'▄'&&y%2==1);
            int color=front?c.fg:c.bg;
            if(color==Gold) {
                left=std::min(left,x);right=std::max(right,x);
                top=std::min(top,y);bottom=std::max(bottom,y);
            }
            if(color==White) {firstWhite=std::min(firstWhite,x);lastWhite=std::max(lastWhite,x);}
        }
        int scale=w>=100&&h>=40?2:1;
        ok(right-left+1==30*scale&&bottom-top+1==33*scale,"封面人物比例失真");
        if(w>=100) {
            ok(lastWhite-firstWhite+1==50*scale,"封面英文宽度失真");
            ok(std::abs(firstWhite+lastWhite+1-w)<=1,"封面未居中");
        }
    }
    std::cout<<"[OK] "<<count<<" title sizes, original 30:33 portrait and menu placement\n";
}
inline void rendering(const Catalog& db) {
    Frame test;
    test.put(0,1,"测验");test.put(1,1,"AB");
    ok(test.at(0,1).c==' '&&test.at(3,1).c==' ',"覆盖双宽字");
    test.put(100,2,"测");ok(test.at(100,2).c==' ',"末列越界");
    ok(width("九州X1") == 6&&clip("山门",3)=="山","中文列计量");
    set<Mode> modes;
    set<string> sampled;
    int frames=0;
    auto sample=[&](const Game& g) {
        modes.insert(g.mode());
        string state=g.event+"."+to_string(g.step);
        if(g.mode()==Mode::Story) state+="."+to_string(g.line);
        if(g.mode()==Mode::Explore) state=to_string(g.p.pos.room);
        if(g.mode()==Mode::Defeat) state+=".defeat";
        if(!sampled.insert(state).second) return;
        for(Size dim:{Size{80,24},Size{101,30},Size{101,42}}) {
            Frame probe(dim);
            int pages=g.mode()==Mode::Story?storyPages(probe,g):1;
            ok(pages>0&&pages<=8,"异常分页");
            for(int n=0;n<pages;++n) {
                Frame f(dim);drawGame(f,g,{std::max(0,optionCount(g)-1),n});inspectFrame(f,true,g.mode()==Mode::Combat);++frames;
                if(g.mode()==Mode::Story) {
                    auto lines=wrap(g.story(),Layout(f).split-8);
                    int rows=Layout(f).rows();
                    string output=f.plain();
                    for(int j=n*rows;j<std::min((n+1)*rows,int(lines.size()));++j)
                        ok(output.find(lines[j])!=string::npos,"对白丢字 "+g.action().key+" "+lines[j]);
                }
            }
        }
    };
    for(int i=0;i<4;++i) {
        Traveler t(db);t.mercy=i%2;t.bypass=i/2;t.proper=i==2;
        t.g.start("一二三四五六",i==1?1:i==2?50:2,47+i);
        t.sample=sample;t.campaign(i==0||i==3);
    }
    Game g(db);g.start("程A",2,14);
    for(auto& [id,r]:db.rooms) {
        g.p.pos={id,12,11};g.event.clear();sample(g);
        for(auto& obj:r.bindings) {
            g.event=obj.event;
            auto& steps=g.current().steps;
            for(int i=0;i<int(steps.size());++i) {
                g.step=i;g.line=0;
                if(steps[i].op=="shop"||steps[i].op=="draft"||steps[i].op=="pick") sample(g);
                if(steps[i].op=="say") {
                    int n=int(db.stories.at(steps[i].key).size());
                    for(g.line=0;g.line<n;++g.line) sample(g);
                    g.line=0;
                }
            }
        }
    }
    g.start("何小满",2,15);g.event="door";g.step=1;g.beginBattle("lock");
    g.p.hp=1;g.endTurn();sample(g);
    ok(modes.size()==8,"缺少界面状态");
    for(int w=80;w<=101;++w) for(int h=24;h<=42;++h) {
        Frame f({w,h});drawGame(f,g);inspectFrame(f,true);++frames;
    }
    std::cout<<"[OK] "<<frames<<" TUI frames, 8 modes, CJK wrapping and screen borders\n";
}
inline void combatFrames(const Catalog& db) {
    int count=0;
    set<vector<string>> full,small;
    auto pose=[&](const Frame& f,const Portrait& art,int x,int y,int w,int h) {
        const auto& lines=int(art.full.size())<=h*2?art.full:
            (!art.medium.empty() && int(art.medium.size())<=h*2)?art.medium:art.small;
        int span=0;
        for(auto& line:lines) span=std::max(span,int(line.size()));
        int dx=x+(w-span)/2,dy=y+(h-(int(lines.size())+1)/2)/2;
        for(int i=0;i<h;++i) for(int j=0;j<w;++j) {
            auto& c=f.at(x+j,y+i);
            ok(c.c==' '||c.c==U'▀'||c.c==U'▄'||c.c==U'█',"状态文字进入战斗形象区域 "+art.label);
            for(int part=0;part<2;++part) {
                int row=2*(y+i-dy)+part,col=x+j-dx;
                int ink=Black;
                if(row>=0&&row<int(lines.size())&&col>=0&&col<int(lines[row].size()))
                    ink=int(Ink.find(lines[row][col]));
                int got=c.c==U'█'||(c.c==U'▀'&&!part)||(c.c==U'▄'&&part)?c.fg:c.bg;
                ok(got==ink,"战斗形象错位或缺色 "+art.label);
            }
        }
    };
    Game g(db);
    for(auto& [id,enemy]:db.enemies) {
        const auto& art=db.portrait(id);
        ok(!art.back&&db.portrait("player").back,"对手与玩家视角错误");
        ok(full.insert(art.full).second && small.insert(art.small).second,"对手缺少独立形象 "+id);
        g.start("一二三四五六",98,43,3);
        g.event="keeper";g.step=1;g.beginBattle(id);
        auto& b=*g.battle;
        b.armor=12;b.thorn=6;b.carry=2;b.atk=11;b.block=12;b.wards=1;
        b.last="金";b.hand={0,3,4,5,0,3,4,5,0,3};
        if(id=="flood") g.p.flags.insert("bait");
        auto rng=g.rng;
        for(Size dim:{Size{80,24},Size{80,30},Size{101,30},Size{80,42},Size{101,42}}) {
            Frame f(dim);drawGame(f,g,{9,0});inspectFrame(f,true,true);++count;
            Layout l(f);
            int mid=l.bottom/2,artW=std::min(40,f.w-48);
            pose(f,art,f.w-1-artW,1,artW,mid-1);
            pose(f,db.portrait("player"),1,mid+1,artW,l.bottom-mid-1);
            auto lines=split(f.plain(),'\n');
            string top,base,bottom;
            for(int j=1;j<mid;++j) top+=lines[j];
            for(int j=mid+1;j<l.bottom;++j) base+=lines[j];
            for(int j=l.bottom+1;j<f.h-1;++j) bottom+=lines[j];
            for(string key:vector<string>{"敌方",enemy.name,"体力","守势 12","意图",g.intention().name,"若收功"})
                ok(top.find(key)!=string::npos,"敌方情报缺失 "+id+" "+key);
            ok(lines[mid].find("第 1 回合")!=string::npos,"回合分隔错误");
            for(string key:{"我方","一二三四五六","体力","灵力","守势 12","攻势 11","免伤 1","反震 6","蓄灵 2","上张属金","接水回灵"})
                ok(base.find(key)!=string::npos,"我方情报缺失 "+id+" "+key);
            ok(base.find(id=="flood"?"灵根已借出":"一品火灵根")!=string::npos,"灵根状态");
            ok(bottom.find("战报")!=string::npos&&bottom.find("牌堆")!=string::npos&&
               bottom.find(db.cards.at(3).name)!=string::npos&&bottom.find("0 1费")!=string::npos,"底栏状态缺失");
            ok(bottom.find("WASD")==string::npos&&base.find("敌方  ")==string::npos,"混入探索信息");
        }
        ok(g.rng==rng&&b.turn==1&&b.hand.size()==MaxHand,"画面预览改变了战斗");
    }
    g.start("小错",1,43,2);g.event="dragon";g.step=1;g.beginBattle("white");
    auto& b=*g.battle;
    b.turn=3;b.hand={0};b.climate="水下";b.played=3;
    for(int w=80;w<=101;++w) for(int h=24;h<=42;++h) {
        Frame f({w,h});drawGame(f,g);inspectFrame(f,true,true);++count;
        auto text=f.plain();
        ok(text.find("闭气诀 3/3")!=string::npos&&text.find("已无可出手牌")!=string::npos,"水下出牌提醒");
    }
    b.hand.clear();b.climate="风雪";g.p.hp=1;
    Frame danger({80,24});drawGame(danger,g);inspectFrame(danger,true,true);
    ok(danger.plain().find("危险")!=string::npos && danger.plain().find("手里没有牌")!=string::npos,"致命提示及空手牌");
    b.hand={99};b.mp=0;
    Frame jam({80,24});drawGame(jam,g);inspectFrame(jam,true,true);
    ok(jam.plain().find("混乱")!=string::npos,"混乱牌提示");
    g.start("小错",2,25);g.event="door";g.step=1;g.beginBattle("lock");
    auto& duel=*g.battle;
    duel.hand={0,3};duel.armor=2;
    auto marked=[](const Frame& frame,int color) {
        int n=0;
        for(int y=1;y<Layout(frame).bottom;++y)
            for(int x=1;x<frame.w-1;++x)
                if(frame.at(x,y).c==U'░'&&frame.at(x,y).bg==color) ++n;
        return n;
    };
    Frame attack({80,24});drawGame(attack,g);
    ok(attack.plain().find("敌方体力 -4")!=string::npos && attack.plain().find("我方体力 -5")!=string::npos &&
        marked(attack,Gold)&&marked(attack,Red),"预告纹理及破防伤害");
    Frame defense({80,24});drawGame(defense,g,{1,0});
    ok(!marked(defense,Gold)&&marked(defense,Red)&&defense.plain().find("灵力 2  守势 4")!=string::npos,
       "换选守势牌后不能保留攻击预告");
    g.play(1);
    Frame guarded({80,24});drawGame(guarded,g);
    ok(guarded.plain().find("我方体力 -1")!=string::npos,"出牌后应刷新收功预告");
    g.play(0);g.endTurn();
    ok(g.p.hp==79&&duel.hp==28,"出牌与收功结果和预告不一致");
    duel.hand={8};duel.mp=1;duel.armor=3;duel.atk=1;
    Frame multi({80,24});drawGame(multi,g);
    ok(multi.plain().find("敌方体力 -9")!=string::npos,"多段攻击只扣一次总守势");
    duel.mp=0;
    Frame blocked({80,24});drawGame(blocked,g);
    ok(!marked(blocked,Gold),"无法打出的牌不能预告伤害");
    for(int roll:{50,86,95,99}) {
        g.start("小错",roll,6,2);g.event="dragon";g.step=1;g.beginBattle("white");
        auto& fight=*g.battle;
        bool metal=roll==50||roll==95;
        string bonus=rootOf(roll).name+(metal?(roll==95?" 攻势×3":" 攻势×2"):(roll==99?" 守势+10":" 守势+5"));
        auto screen=[&](Size size,int choice) {
            Frame f(size);drawGame(f,g,{choice,0});inspectFrame(f,true,true);++count;
            return f.plain();
        };
        fight.hand={14,16,1,3};
        for(Size size:{Size{80,24},Size{101,42}}) {
            auto text=screen(size,0);
            string totals=metal?(roll==95?"守+2  攻势+6":"守+2  攻势+4"):(roll==99?"守+12  攻势+2":"守+7  攻势+2");
            ok(text.find("剑衣 金土")!=string::npos&&text.find("卧石逆蝶 土金")!=string::npos,"手牌未列出兼修属性");
            ok(text.find(bonus)!=string::npos&&text.find(totals)!=string::npos,"兼修功法预告和灵根提示不符");
            ok(screen(size,metal?3:2).find(bonus)==string::npos,"换选异系牌后仍提示灵根加成");
        }
        fight.enemy="flood";g.p.flags.insert("bait");
        auto lent=screen({80,24},0);
        ok(lent.find("灵根已借出")!=string::npos&&lent.find(bonus)==string::npos&&
           lent.find("守+2  攻势+2")!=string::npos,"借出灵根后牌面应显示原值");
        g.p.flags.erase("bait");fight.enemy="white";
        fight.hp=fight.maxHP=10000;fight.atk=98;fight.block=98;fight.mp=4;
        fight.hand={49,56};fight.last=metal?"土":"火";
        auto narrow=screen({80,24},metal?0:1);
        ok(narrow.find(metal?"卸力 3":"卸力 5")!=string::npos&&
           narrow.find(metal?"减伤3/击":"减伤5/击")!=string::npos&&narrow.find("相生回灵1")!=string::npos,
           "窄窗里的出牌预告应完整显示卸力和相生");
    }
    std::cout<<"[OK] "<<count<<" duel screens, "<<full.size()<<" opponents, all poses and combat regions\n";
}
inline void cardPreviews(const Catalog& db) {
    // 最窄窗口同时显示三位数、兼修、相生和灵根加成，确保结算预告换行时不丢字。
    int count=0;
    Game g(db);
    for(int roll:{1,2,50,59,68,77,86,95,96,97,98,99,100}) {
        g.start("小错",roll,6,3);g.event="keeper";g.step=1;g.beginBattle("keeper");
        g.p.hp=g.p.maxHP()-15;
        auto& b=*g.battle;
        b.hp=b.maxHP=10000;b.mp=7;b.atk=98;b.block=98;b.weak=6;b.thorn=12;b.carry=4;b.climate="风雪";
        for(const auto& [id,c]:db.cards) {
            if(id==99) continue;
            b.hand={id,1,2,3,4};
            if(c.rule=="alone") b.hand.resize(1);
            for(string el:{"金","木","水","火","土"}) if(generates(el,c.primary())) b.last=el;
            auto e=g.effect(id);
            ok(e.reason.empty()&&e.chain,"未能预览相生 "+c.name);
            Frame f({80,24});drawGame(f,g);
            auto out=f.plain();
            auto visible=[&out,&name=c.name](const string& s){ok(out.find(s)!=string::npos,name+" 预告缺字 "+s);};
            visible(c.name+" "+c.element+" +");
            if(!e.rootBonus.empty()) visible(e.rootBonus);
            int columns=Layout(f).split-Layout(f).half-5;
            for(const auto& line:wrap(c.desc,columns)) visible(line);
            for(const auto& line:split(e.summary(columns),'\n')) visible(line);
            if(e.power) visible("攻势 "+to_string(b.atk+e.power));
            if(e.block) visible("守势 "+to_string(b.block+e.block));
            if(e.weak) visible("卸力 "+to_string(b.weak+e.weak));
            if(e.thorn) visible("反震 "+to_string(b.thorn+e.thorn));
            if(e.carry) visible("蓄灵 "+to_string(b.carry+e.carry));
            ++count;
        }
    }
    std::cout<<"[OK] "<<count<<" narrow card previews with full root bonuses, chains and outcomes\n";
}
inline void editor(Catalog& db) {
    ok(fileExists(".test-world"),"编辑器测试需要隔离目录");
    for(string path:{"save/bindings.json","save/bindings.json.bak"}) std::remove(path.c_str());
    auto first=db.locate("master");
    auto fail=db;
    fail.rooms.at(14).bindings.front().x=0;ok(!fail.checkBindings().empty(),"墙上绑定未被拒绝");
    fail=db;fail.rooms.at(14).bindings.front().x=12;fail.rooms.at(14).bindings.front().y=20;
    ok(!fail.checkBindings().empty(),"出生点仍可被占用");
    fail=db;fail.rooms.at(14).bindings.front().x=15;fail.rooms.at(14).bindings.front().y=13;
    ok(!fail.checkBindings().empty(),"重叠的组件");
    fail=db;fail.rooms.at(4).bindings.front().x=10;fail.rooms.at(4).bindings.front().y=0;
    ok(!fail.checkBindings().empty(),"不可达的牢门");
    Script terminal;
    terminal.add("\r\t\ru");          // 交换师父与木人，再撤销
    terminal.add("\tsb1\rq\x1b");      // 把师父向南移一格，保存
    Screens ui{terminal};ok(ui.editor(db),"编辑器未应用");
    ok(terminal.shown("已撤销")&&terminal.shown("检查通过"),"撤销或保存提示未显示");
    Catalog fresh;fresh.load();
    ok(fresh.locate("master")==db.locate("master")&&fresh.locate("master")->y==first->y+1,"重启后绑定丢失");
    auto defaults=db.costumes;
    Script change;
    change.add("pd\t\ru");                  // 换装、切换中图并撤回
    change.add("pd\r\tpd\rq\x1b");       // 玩家与木人各换一次，保存
    Screens style{change};
    ok(style.editor(db)&&change.keys.empty(),"形象编辑器未完成");
    ok(change.shown("雨笠青衫")&&change.shown("中等")&&change.shown("已撤销"),"形象预览或撤销失败");
    fresh.load();
    ok(db.costumes.at("player")=="rain" && db.costumes.at("dummy")!=defaults.at("dummy")&&
       db.costumes==fresh.costumes && db.locate("master")==fresh.locate("master"),"形象绑定保存或重载失败");
    fail=db;fail.costumes["player"]="white";ok(!fail.checkBindings().empty(),"不能把白龙绑给玩家");
    fail=db;fail.costumes.erase("dummy");ok(!fail.checkBindings().empty(),"不允许缺少对手");
    Script cancel;cancel.add("pd\x1b\x1b");Screens choose{cancel};
    ok(!choose.editor(db)&&db.costumes==fresh.costumes,"取消预览不应修改绑定");
    Script reset;reset.add("ryq\x1b");Screens ui2{reset};ui2.editor(db);
    ok(db.locate("master")==first&&db.costumes==defaults,"恢复默认");
    writeAtomic("save/bindings.json",readFile("data/bindings.json"),false);
    fresh.load();
    ok(fresh.warning.empty()&&fresh.costumes==defaults,"兼容无形象字段的旧场景绑定");
    writeAtomic("save/bindings.json","{}",false);
    fresh.load();
    ok(!fresh.warning.empty()&&fresh.locate("master")==first,"非法覆盖表应回到默认绑定");
    for(string path:{"save/bindings.json","save/bindings.json.bak"}) std::remove(path.c_str());
    std::cout<<"[OK] TUI editor, maps, portraits, undo, persistence and legacy bindings\n";
}
inline void interaction(Catalog& db) {
    ok(fileExists(".test-world"),"按键回放需要测试隔离目录");
    auto clear=[]{
        for(string path:{"save/preview-slot.json","save/preview.json","save/slot.json","save/auto.json",
                         "save/story-dragon.json","save/story-gate.json","save/preview-dragon.json","save/preview-gate.json"})
            for(string suffix:{"",".bak",".tmp",".bak.tmp"}) std::remove((path+suffix).c_str());
    };
    clear();
    Script s;
    s.add("1小错A\r\rgqx");s.keys.push_back(Resize);
    s.add("gxp\x1b");     // 从人物页退回
    s.add("\x1b" "5");     // 回标题
    s.add("331冬至\rdd\r");
    s.add("v\tv/看 船夫\r\rxxx/去 温小满\rxx");
    s.add("c\r\t\rc");
    s.add("m\rxq");         // 钟楼的战斗
    s.add("1el");           // 手动档读取
    s.add("4y");
    s.add("\x1b" "6");
    ok(run(db,s)==0&&s.keys.empty(),"模拟输入未正常完成");
    ok(s.shown("小错A")&&s.shown("北津渡")&&s.shown("钟楼")&&s.shown("读档成功"),"未经过预期画面");
    Game normal(db),trial(db),manual(db);
    normal.load("save/auto.json");trial.load("save/preview.json");manual.load("save/preview-slot.json");
    ok(!normal.preview&&normal.p.name=="小错A"&&normal.p.has("yu"),"正篇档串档");
    ok(trial.preview&&trial.p.name=="冬至"&&trial.battle&&trial.battle->enemy=="counter","试章档未进入钟楼");
    ok(trial.battle->turn==1&&trial.battle->hand==manual.battle->hand&&trial.rng==manual.rng,"回合还原");
    ok(trial.p.deck.size()==27&&trial.p.reserve.empty(),"牌组操作");
    clear();
    for(bool gate:{false,true}) {
        Traveler t(db);t.g.start("小满",2,71,gate?3:2);
        for(int n=0;n<16&&t.g.goal()->target!=(gate?"keeper":"dragon");++n) t.visit(t.g.goal()->target);
        t.go(gate?"keeper":"dragon");
        string before=gate?"breach":"zhang";
        int guard=200;
        while(--guard>0) {
            if(t.g.mode()==Mode::Story&&t.g.action().key==before) break;
            if(t.g.mode()==Mode::Story) t.g.advance(true);
            else if(t.g.mode()==Mode::Combat) {int play=t.select();if(play<0)t.g.endTurn();else t.g.play(play);}
            else if(t.g.mode()==Mode::Defeat) t.g.recover(true);
            else break;
        }
        ok(guard>0&&t.g.mode()==Mode::Story&&t.g.action().key==before,"未到抉择前");
        t.g.save("save/preview.json");
        Script c;c.add("21x1");c.keys.push_back(Escape);c.add("6");
        ok(run(db,c)==0&&c.keys.empty(),"分支存档模拟中断");
        Game beforeChoice(db);beforeChoice.load(gate?"save/preview-gate.json":"save/preview-dragon.json");
        ok(beforeChoice.mode()==Mode::Choose&&beforeChoice.action().choices[0].flag==(gate?"bait":"plea"),"分支存档位置");
        clear();
    }
    Script tiny;tiny.dim={60,20};tiny.keys.push_back(Resize);tiny.add("7");
    ok(run(db,tiny)==0&&tiny.shown("请将终端放大"),"小窗口调整");
    std::cout<<"[OK] scripted new game, names, commands, deck, map and independent slots\n";
}
inline void detour(const Catalog& db) {
    Traveler t(db);
    t.g.start("晚舟",2,99,3);
    for(auto id:{"arrival","pharmacy","counter"}) t.visit(id);
    t.go("keeper");
    int bound=150;
    while(!t.g.canDefer()&&--bound>0) {
        if(t.g.mode()==Mode::Story) t.g.advance(true);
        else if(t.g.mode()==Mode::Combat) {int play=t.select();if(play<0)t.g.endTurn();else t.g.play(play);}
        else if(t.g.mode()==Mode::Defeat) t.g.recover(true);
        else break;
    }
    ok(t.g.canDefer()&&!t.g.choose(1),"未收齐线索却能绕行");
    int wins=t.g.p.wins;t.g.defer();t.g.validate();
    t.visit("gong");t.visit("oldRiver");t.go("keeper");
    ok(t.g.mode()==Mode::Story&&t.g.action().key=="altBreach","补线索后未接回剧情");
    t.g.advance(true);ok(t.g.choose(1)&&t.g.p.wins==wins+1,"补线索不应重战沈停舟");
    t.bypass=true;t.settle();t.visit("epilogue");
    ok(t.g.p.has("complete")&&t.g.p.has("channel"),"补线索未到结局");
    std::cout<<"[OK] deferred decision and return to the sluice\n";
}
} // namespace check
