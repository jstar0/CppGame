#include "screens.hpp"
namespace jz {
int Screens::read(Frame& f,bool literal) {
    if(!term.size().fits()) {
        while(!term.size().fits()) {
            Frame small(term.size());drawSmall(small);term.show(small);
            int k=term.key();
            if(k==Escape||k==EndInput) throw Closed{};
        }
        return Resize;
    }
    term.show(f);
    int k=term.key(literal);
    if(k==EndInput) throw Closed{};
    return k;
}
int Screens::select(const string& title,const vector<string>& opts,const string& note,int cursor) {
    if(opts.empty()) return -1;
    int count=int(opts.size());
    int longest=14;
    for(auto& s:opts) longest=std::max(longest,width(s));
    for(;;) {
        auto f=frame();
        int itemWidth=std::max(1,std::min(f.w-8,longest+8));
        int x=(f.w-itemWidth)/2;
        int rows=std::max(1,f.h-(note.empty()?10:14));
        int space=count*2<=rows?2:1;
        int first=listStart(cursor,count,rows);
        int top=6+std::max(0,rows-count*space)/2;
        window(f,title,"W S / 方向键 选择    回车 确认    Esc 返回");
        for(int i=first;i<std::min(first+rows,count);++i)
            listRow(f,x,top+(i-first)*space,itemWidth,"  "+to_string(i+1)+". "+opts[i],i==cursor,White);
        if(!note.empty()) paragraph(f,5,f.h-8,f.w-10,4,note,Cyan);
        if(count>rows) f.put(f.w-12,2,to_string(cursor+1)+"/"+to_string(count),Gray);
        int k=read(f);
        if(backKey(k)) return -1;
        if(confirmKey(k)) return cursor;
        if(k>='1'&&k<='9'&&k-'1'<count&&count<=9) return k-'1';
        cursor=moveSelection(cursor,count,k,rows);
    }
}
bool Screens::confirm(const string& title,const string& text) {
    for(;;) {
        auto f=frame();window(f,title,"Y 确认     N / Esc 取消");
        paragraph(f,7,f.h/2-3,f.w-14,8,text,White);
        int key=read(f);
        if(key=='y') return true;
        if(backKey(key)||key=='n') return false;
    }
}
void Screens::info(const string& title,const string& msg,int color) {
    for(;;) {
        auto f=frame(); window(f,title,"回车 / Esc 返回");
        paragraph(f,6,7,f.w-12,f.h-12,msg,color);
        int k=read(f);
        if(confirmKey(k)||backKey(k)) return;
    }
}
std::optional<string> Screens::input(const string& title,const string& hint,int cells) {
    string value;
    for(;;) {
        auto f=frame(); window(f,title,"回车 确认    退格 删除一个字    Esc 取消");
        int x=7,y=f.h/2-1;
        paragraph(f,x,6,f.w-14,y-6,hint,Silver);
        f.box(x,y,f.w-2*x,3,White);
        int tail=f.put(x+2,y+1,"> "+value,Green,Black,f.w-2*x-5);
        f.put(tail,y+1,"_",White);
        f.put(x+2,y+4,to_string(width(value))+" / "+to_string(cells),Gray);
        int k=read(f,true);
        if(k==Escape) return {};
        if(k==Enter) return trim(value);
        if(k==Backspace && !value.empty()) {
            size_t pos=value.size()-1;
            while(pos>0 && (static_cast<unsigned char>(value[pos])&192)==128) --pos;
            value.resize(pos);
        } else if(k>=32 && k<=0x10ffff && validText(utf8(k)) && width(value)+columns(k)<=cells)
            value+=utf8(k);
    }
}
void Screens::book(const string& title,const vector<Log>& entries,bool tail) {
    int pos=tail?1000000:0;
    for(;;) {
        auto f=frame();
        int lines=std::max(1,f.h-10);
        vector<Log> rows;
        for(auto& e:entries) for(auto& s:wrap(e.text,std::max(3,f.w-10))) rows.push_back({s,e.color});
        int bottom=std::max(0,int(rows.size())-lines);
        pos=std::clamp(pos,0,bottom);
        window(f,title,"W S 逐行    PgUp / PgDn 翻页    Home / End 首尾    Esc 返回");
        if(bottom) f.put(f.w-14,2,to_string(pos+1)+"/"+to_string(bottom+1),Gray);
        for(int i=0;i<lines&&i+pos<int(rows.size());++i)
            f.put(5,5+i,rows[i+pos].text,rows[i+pos].color,Black,f.w-10);
        int k=read(f);
        if(backKey(k)||k=='j'||k=='p'||k=='h') return;
        if(k==Enter||k==' ') {if(pos==bottom) return; pos+=lines;continue;}
        if(k==PageUp||direction(k)==2) pos-=lines;
        if(k==PageDown||direction(k)==3) pos+=lines;
        if(k==Home) pos=0;
        if(k==End) pos=bottom;
        if(direction(k)==0) --pos;
        if(direction(k)==1) ++pos;
    }
}
void Screens::help() {
    book("九州仙途    行走江湖须知",{
        {"一  下山",Gold},
        {"W A S D 或方向键走格。蓝底的“我”是你。墙不可过，空是房间出口，点线表示视野外仍有地形。"},
        {"走到人或物上会触发事件，回车也能与脚下或相邻的目标交互。绿色是人物与歇脚处，红色是敌人，青色是通道，金色是宝物或商铺。"},
        {"V 环顾本房间。用 WASD 移动观察光标，Tab 轮换目标。此时不会动到角色，回车才前往。"},
        {"G 走到当前主线目标。M 查地图、支线和商店，回车前往。打牌和剧情选择都由你决定。",Cyan},
        {"P 查看灵根、修为与信物。C 整理功法。J 回看对白与消息。F 服回春丹。"},
        {"剧情用回车、E 或空格翻页，W 回翻，X 跳过本段。商店 Esc 退出。"},
        {"Q 手动存档，L 读档，Esc 打开菜单。正篇和试章独立保存。换房、剧情、出牌后会自动存档。白龙案和闭春关还会各留一份选择前的进度。"},
        {""},{"二  斗法",Gold},
        {"小错峰的木人可以反复练手。师父会根据你的灵根教一招，练习时按 B 随时停手。"},
        {"每回合摸五张，手牌上限十张。W S 选牌，回车或空格出牌，数字 1 至 9 和 0 可直接打出第 1 至 10 张。E 收功，弃掉余牌，敌人按意图出招。"},
        {"敌方在上，我方在下。上方的「若收功」会算入守势、免伤、反震和寒伤。下方的「出牌后」随选中的手牌变化。"},
        {"体力条上的纹理标出预计损失。敌方金纹对应打出所选牌，我方红纹对应现在按 E 收功。两种操作分开预览。"},
        {"牌面写基础效果，绿色数字计入当前加成，牌框底边显示生效的灵根。攻势给后续每一击加伤。守势抵伤，到下回合清空。免伤只抵一击。"},
        {"金生水，水生木，木生火，火生土，土生金。相邻两张主属性相生，每回合首次回 1 灵力。牌名旁的 + 表示能接上。",Cyan},
        {"金系叠攻势，持续整场。二品金灵根让本次获得的攻势翻倍，一品变为三倍。土系叠守势，二品土灵根额外加 5，一品加 10。"},
        {"双属性牌的第一个字决定相生。比如剑衣属金兼土，金灵根增强攻势，土灵根增强守势。先有足够灵力才能出牌。"},
        {"水下每回合限三张，零费也算。风雪中要打出两种主属性，否则收功后失去 6 体力。余温能暂时御寒。"},
        {"体力耗尽会失去灵石。可在原阶段重试，也可返回地图整牌。每次获胜回复一成体力，破境时恢复至满。"},
        {""},{"三  访市与修行",Gold},
        {"战后可选功法或换灵石。牌组限 10 至 30 张，至少有两张攻击功法。满组后收入书匣，探索时按 C 调整。客栈和火盆免费调息。"},
        {"每十级破境。每二十级增加一点回合灵力，最多四点。三章后可继续上问道台，百级引来天劫。"},
        {""},{"四  文字指令",Gold},
        {"按 / 后输入。看、北、南、西、东、交互、去 主线、去 旅店、去 寒鸦、地图、功法、人物、回看、服丹、出 2、收功、存档、读档、帮助。"},
        {"也支持 look、n、s、w、e、go、deck、map、play 1、end、save、load。命令里的方向按英文方位，与走格键分开。"},
        {""},{"五  场景编辑",Gold},
        {"按 P 查看战斗形象。W S 选角色，A D 切换图样，回车把形象绑定到草稿。左边按 Tab 切换常规和中等尺寸，右边是小窗口版。"},
        {"从标题进入。用 [ ] 换房，WASD 走光标。回车抓取已有组件，也可用 B 从本房间的组件表挑选。移到目标格后回车绑定，放到其他物件上可交换。"},
        {"Q 校验并保存到 save/bindings.json。U 撤销，R 恢复默认草稿，Esc 取消。游戏原始数据和存档分开存放。"}
    });
}
string chapterResult(const Game& g) {
    if(!g.p.has("complete")) return "尚在途中";
    return g.p.has("channel")?"故道重开":"渡口泥像";
}
void Screens::profile(const Game& g) {
    auto& p=g.p;auto r=rootOf(p.roll);
    vector<Log> rows={
        {"小错峰关门弟子  "+p.name+"     "+(p.has("ascend")?"飞升":realm(p.level))+"  "+to_string(p.level)+" 级",White},
        {r.name+"     验灵 "+to_string(p.roll)+" / 100",Purple},{r.rule,Cyan},
        {"师父说过  "+lessonFor(p.roll),Silver},
        {"体力 "+to_string(p.hp)+"/"+to_string(p.maxHP())+"    回合灵力 "+to_string(p.maxMP())+
            "    灵石 "+to_string(p.gold)+"    回春丹 "+to_string(p.pills)},
        {p.level==100?"百级圆满。":"修为 "+to_string(p.xp)+(p.halfXP?".5":"")+" / "+to_string(threshold(p.level))+
            "    距升级还差 "+to_string(threshold(p.level)-p.xp-(p.halfXP?1:0))+(p.halfXP?".5":"")+" 点。"},
        {"交手 "+to_string(p.wins+p.deaths)+" 场    胜 "+to_string(p.wins)+"    败 "+to_string(p.deaths)+"    问道台胜 "+to_string(p.trial)+" 场"},
        {"踏足 "+to_string(p.visited.size())+" 处    所得功法 "+to_string(p.deck.size()+p.reserve.size())+" 张"},
        {""},{"随身与见闻",Gold}
    };
    for(auto& note:vector<std::pair<string,string>>{
        {"master","师父的保命符，危急时会耗尽灵石。"},{"master !yu","太平天门百年校庆请帖。"},
        {"night !zhuo","主殿腰牌，夜磨子给你的。"},{"poison !doctor","身中鱼毒，东行求医。"},
        {"doctor","夏思瑾传授的解毒法。"},{"shrimp !crab","半面鳞符，另一半在哪儿呢？"},
        {"crab !dragon","一枚完整的鳞符。"},{"parcel","拾回了海底的药包。"},
        {"plea","你在张长老面前替白龙求了情。"},{"charge","你向张长老细数了白龙的罪行。"},
        {"arrival !pharmacy","一包寄往回春堂的药。"},{"ginger","回春堂的姜汤，风雪战斗开场有两回合余温。"},
        {"counter","落闸的铜销。"},{"gong","烙饼摊的铜锣。"},{"oldRiver","从故道拓下的碑文。"},
        {"complete","北津旧事 · "+chapterResult(g)},{"ascend","第九道天雷已过。"}})
        if(p.meets(note.first)) rows.push_back({"  "+note.second});
    if(g.goal()) {rows.push_back({""});rows.push_back({"眼下  "+g.goal()->text,Green});}
    rows.push_back({""});rows.push_back({"灵根谱  ·  一百枚签",Gold});
    for(auto& row:vector<std::pair<int,string>>{{1,"1"},{2,"2-49"},{50,"50-58"},{59,"59-67"},{68,"68-76"},{77,"77-85"},{86,"86-94"},
        {95,"95"},{96,"96"},{97,"97"},{98,"98"},{99,"99"},{100,"100"}}) {
        auto root=rootOf(row.first);
        rows.push_back({row.second+string(8-row.second.size(),' ')+root.name+"  "+root.rule,root.name==r.name?Green:Silver});
    }
    book("人物  ·  "+p.name,rows);
}
void Screens::journal(const Game& g) {
    vector<Log> history;
    int index=0;
    for(auto& id:g.seen) {
        auto& lines=g.db.stories.at(id);
        int n=int(lines.size());
        if(g.mode()==Mode::Story&&g.action().key==id) n=std::min(n,g.line+1);
        history.push_back({"第 "+to_string(++index)+" 段",Gold});
        for(int i=0;i<n;++i) history.push_back({g.format(lines[i])});
        history.push_back({""});
    }
    int k=select("行旅录",{"剧情回看","最近消息"},"回看不会改变已选的分支。");
    if(k==0) {
        if(history.empty()) info("剧情回看","先去见一见师父罢。");
        else book("剧情回看",history,true);
    } else if(k==1) book("最近消息",g.log,true);
}
void Screens::deck(Game& g) {
    bool reserve=false;
    int pos[2]={0,0};
    string feedback;
    for(;;) {
        auto f=frame();auto& cards=reserve?g.p.reserve:g.p.deck;
        int& i=pos[int(reserve)];int count=int(cards.size());
        i=std::clamp(i,0,std::max(0,count-1));
        bool mutableDeck=g.mode()==Mode::Explore;
        string title="牌组 "+to_string(g.p.deck.size())+" / 30      书匣 "+to_string(g.p.reserve.size())+"      "+
            (reserve?"正在翻阅书匣":"正在翻阅牌组");
        window(f,title,"A D / Tab 换栏    W S 选择    "+string(mutableDeck?"回车 移动功法":"战斗与剧情中只读")+"    Esc 返回");
        int x=f.w/2-2,rows=std::max(1,f.h-12),start=listStart(i,count,rows);
        f.put(5,5,"编号   灵力   功法     五行",Gray);
        for(int j=start;j<std::min(count,start+rows);++j) {
            auto& c=g.db.cards.at(cards[j]);
            auto name=to_string(j+1);
            name+=string(std::max(1,7-width(name)),' ')+to_string(g.effect(c.id).cost)+"费    "+c.name;
            name+=string(std::max(1,23-width(name)),' ')+c.element;
            listRow(f,4,6+j-start,x-6," "+name,i==j,rarityColor(c.rarity));
        }
        if(count) {
            drawCard(f,g,cards[i],x+2,6,f.w-x-6,std::min(13,std::max(4,f.h-14)));
            if(f.h>=29) paragraph(f,x+3,20,f.w-x-8,4,rootOf(g.p.roll).rule,Cyan);
        } else {
            f.put(5,8,"书匣还是空的。",Gray);
            paragraph(f,x+3,8,f.w-x-8,4,"在牌组里按回车，暂不用的牌就收在这里。",Cyan);
        }
        f.center(1,f.h-6,f.w-2,feedback.empty()?"功法最少十张，须保留两张攻击功法。":feedback,Gold);
        int k=read(f);
        if(backKey(k)||k=='c') return;
        if(k==Tab||direction(k)>=2) {reserve=!reserve;feedback.clear();}
        else if(confirmKey(k)&&mutableDeck&&count) {
            g.transfer(reserve,i);
            feedback=g.log.back().text;
        } else i=moveSelection(i,count,k,rows);
    }
}
string Screens::look(const Game& g,string target) {
    auto& r=g.room();
    vector<Location> choices;
    Location cursor=g.p.pos;
    for(auto& b:r.bindings) {
        auto& e=g.db.events.at(b.event);
        if(!g.visible(e)) continue;
        choices.push_back({r.id,b.x,b.y});
        if(!target.empty()&&e.label==target) {cursor=choices.back();target.clear();}
    }
    if(!target.empty()) {info("环顾","此处未见"+target+"。按 M 查看别处的目标。",Gold);return "";}
    for(;;) {
        auto f=frame();
        int split=std::min(60,f.w-24),x=split+2,w=f.w-x-2;
        border(f);f.vertical(split,1,f.h-2,'|');
        f.center(1,1,split-1,"环顾  ·  "+r.name+"   "+to_string(cursor.x+1)+", "+to_string(cursor.y+1),Gold);
        drawMap(f,g.db,cursor,1,2,split-1,f.h-6,&g,"",true);
        f.horizontal(1,f.h-4,f.w-2,'=');
        f.center(1,f.h-2,f.w-2,"WASD 移动光标    Tab 下个目标    回车 前往    V / Esc 返回",Cyan);
        auto obj=g.here(cursor);
        auto ch=r.tiles[cursor.y][cursor.x];
        auto& tile=g.db.tiles.at(ch);
        int row=2;
        if(obj) {
            row=paragraph(f,x,row,w,2,kindLabel(obj->kind)+"  "+obj->label,Gold);
            string desc;
            if(!g.p.meets(obj->need)) desc=obj->blocked;
            else if(g.goal()&&g.goal()->target==obj->id) desc=g.goal()->text;
            else if(obj->kind=="rest") desc="可在这里免费调息，恢复全部体力。";
            else if(obj->kind=="shop") desc="可用灵石购买功法或回春丹。";
            else if(obj->kind=="door"&&obj->repeat) desc="通往"+g.db.rooms.at(obj->steps.front().to.room).name+"。";
            else desc="回车走近"+obj->label+"。";
            row=paragraph(f,x,row+1,w,5,desc,g.p.meets(obj->need)?Silver:Red);
        } else {
            string what=cursor==g.p.pos?g.p.name+" 所在处":ch=="."?"空地":ch=="朱"?"柱":ch=="界"?"墙":ch;
            row=paragraph(f,x,row,w,2,what,Gold);
            row=paragraph(f,x,row+1,w,4,tile.hint.empty()?(tile.wall?"无法通过。":"可以通行。"):tile.hint);
        }
        row=paragraph(f,x,row+2,w,5,r.intro,Silver)+1;
        for(int d=0;d<4&&row<f.h-4;++d) if(r.exits[d]>=0)
            f.put(x,row++,Directions[d]+"  "+g.db.rooms.at(r.exits[d]).name,Cyan,Black,w);
        int k=read(f);
        if(backKey(k)||k=='v') return "";
        if(k==Home) cursor=g.p.pos;
        else if(k==Tab&&!choices.empty()) {
            size_t i=0;
            if(obj) {
                auto it=std::find(choices.begin(),choices.end(),*g.db.locate(obj->id));
                if(it!=choices.end()) i=(size_t(it-choices.begin())+1)%choices.size();
            }
            cursor=choices[i];
        } else if(confirmKey(k)&&obj) return obj->id;
        else if(direction(k)>=0) {
            auto d=Delta[direction(k)];
            cursor.x=std::clamp(cursor.x+d.x,0,MapW-1);cursor.y=std::clamp(cursor.y+d.y,0,MapH-1);
        }
    }
}
vector<string> destinations(const Game& g) {
    vector<string> result;
    auto add=[&](const Room& room) {
        for(auto& b:room.bindings) {
            auto& e=g.db.events.at(b.event);
            if(g.visible(e)&&!g.waypoint(e.id).empty()) result.push_back(b.event);
        }
    };
    add(g.room());
    for(auto& [id,r]:g.db.rooms) if(id!=g.p.pos.room&&r.chapter==g.room().chapter) add(r);
    return result;
}
string Screens::atlas(const Game& g) {
    auto opts=destinations(g);
    auto* goal=g.goal();
    if(opts.empty()) {info("行路图",g.room().intro);return "";}
    int pos=0;
    if(goal) {
        auto it=std::find(opts.begin(),opts.end(),goal->target);
        if(it!=opts.end()) pos=int(it-opts.begin());
    }
    for(;;) {
        auto f=frame();
        window(f,"行路图    "+chapterTitle(g.room().chapter),"W S 选择    PgUp / PgDn 翻页    回车 前往    Esc 返回");
        int split=f.w/2+4,rows=std::max(1,f.h-12);
        int first=listStart(pos,int(opts.size()),rows);
        f.put(4,5,"房间             类别    目标",Gray);
        f.vertical(split,5,f.h-10,'|',Gray);
        for(int i=first;i<std::min(first+rows,int(opts.size()));++i) {
            auto& e=g.db.events.at(opts[i]);auto dest=*g.db.locate(e.id);
            auto& r=g.db.rooms.at(dest.room);
            string cell=(dest.room==g.p.pos.room?"* ":"  ")+r.name;
            cell+=string(std::max(1,17-width(cell)),' ')+kindLabel(e.kind)+"    "+e.label;
            if(goal&&e.id==goal->target) cell+="  主";
            if(!g.p.meets(e.need)) cell+=" 锁";
            listRow(f,2,6+i-first,split-3,cell,i==pos,kindColor(e.kind));
        }
        auto& e=g.db.events.at(opts[pos]);auto dest=*g.db.locate(e.id);
        auto& target=g.db.rooms.at(dest.room);
        int x=split+3,w=f.w-x-3;
        f.put(x,6,target.name+"  "+e.label,Gold,Black,w);
        f.put(x,8,"横 "+to_string(dest.x+1)+"  纵 "+to_string(dest.y+1),Silver);
        int next=paragraph(f,x,10,w,4,target.intro,White);
        bool enabled=g.p.meets(e.need);
        string comment=enabled?(goal&&goal->target==e.id?goal->text:"回车寻路，抵达后触发事件。"):e.blocked;
        paragraph(f,x,next+1,w,f.h-6-next,comment,enabled?Cyan:Red);
        f.put(3,f.h-6,"* 现在所在房间    "+to_string(pos+1)+" / "+to_string(opts.size()),Gray);
        int key=read(f);
        if(backKey(key)||key=='m') return "";
        if(confirmKey(key)) {
            if(!enabled) {info(e.label,e.blocked,Gold);continue;}
            return opts[pos];
        }
        pos=moveSelection(pos,int(opts.size()),key,rows);
    }
}
} // namespace jz
