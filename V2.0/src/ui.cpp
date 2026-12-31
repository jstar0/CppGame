#include "ui.hpp"
namespace jz {
Layout::Layout(const Frame& f):split(std::min(60,50+(f.w-80)/2)),
    bottom(f.h-(f.h>=34?12:f.h>=28?10:9)),
    compass(std::min(15,f.h/3+(f.h>=38?1:0))),status(f.h-7),half(split/2) {}
string chapterTitle(int n) {
    static const string chapters[]={"序章  小错峰","第一章  太平盛世","第二章  大洋迷踪","第三章  春风不度"};
    return chapters[std::clamp(n,0,3)];
}
string modeLabel(Mode m) {
    static const string names[]={"行走","剧情","战斗","战败","抉择","择牌","商店","章终"};
    return names[int(m)];
}
string kindLabel(const string& key) {
    static const map<string,string> names={{"npc","人物"},{"item","物件"},{"boss","首领"},{"elite","精英"},
        {"door","通道"},{"enemy","敌人"},{"rest","调息"},{"shop","商铺"}};
    return names.at(key);
}
int kindColor(const string& key) {
    static const map<string,int> colors={{"npc",Green},{"item",Gold},{"boss",White},{"elite",Purple},
        {"door",Cyan},{"enemy",Red},{"rest",Green},{"shop",Gold}};
    return colors.at(key);
}
int rarityColor(int rarity) {
    static const int colors[]={Gray,White,Cyan,Purple,Gold};return colors[rarity];
}
int listStart(int i,int count,int rows) {return std::clamp(i-rows/2,0,std::max(0,count-rows));}
void border(Frame& f) {
    f.horizontal(0,0,f.w,'#',White);f.horizontal(0,f.h-1,f.w,'#',White);
    f.vertical(0,1,f.h-2,'#',White);f.vertical(f.w-1,1,f.h-2,'#',White);
}
void listRow(Frame& f,int x,int y,int length,const string& txt,bool chosen,int color) {
    if(chosen) f.fill(x,y,length,1,White);
    f.put(x,y,txt,chosen?Black:color,chosen?White:Black,length);
}
int paragraph(Frame& f,int x,int y,int length,int rows,const string& text,int color) {
    int end=y+rows;
    for(auto& line:wrap(text,length)) {
        if(y>=end) break;
        f.put(x,y++,line,color,Black,length);
    }
    return y;
}
void window(Frame& f,const string& title,const string& keys) {
    border(f);
    f.center(1,2,f.w-2,title,Gold);
    f.horizontal(1,4,f.w-2,'=');
    f.horizontal(1,f.h-4,f.w-2,'=');
    f.center(1,f.h-2,f.w-2,keys,Cyan);
}
void drawSmall(Frame& f) {
    f.center(0,0,f.w,"九州仙途",Gold);
    f.center(0,2,f.w,"请将终端放大至 80 列 × 24 行",White);
    f.center(0,3,f.w,"当前 "+to_string(f.w)+" × "+to_string(f.h)+"   Esc 退出",Silver);
}
void drawTitle(Frame& f,const Catalog& db,int selected,const string& resume,bool plain) {
    const string choices[]={"1  新的旅程","2  继续修行","3  章节试炼","4  导入旧档","5  场景编辑","6  游戏帮助","7  退出游戏"};
    // 一代标题的有效色块在第 1..100 列、第 2..34 行（从 0 计）。
    // 像素画的一个方点占两个字符列、一行。用半格字符时，列数也要减半。
    constexpr int artCols=100,artRows=33,firstRow=2,smallRows=(artRows+1)/2;
    constexpr int portraitLeft=22,portraitCols=60;
    const int menuTop=f.h-7;
    const bool full=f.w>=artCols;
    const bool large=full&&menuTop>=artRows;
    const int artTop=large?(menuTop-artRows)/2:((full?menuTop:f.h-2)-smallRows)/2;
    if(!full) {
        border(f);
        f.vertical(42,1,f.h-2,'|');
    }
    auto pixel=[&](int x,int y)->int {
        if(y>=firstRow+artRows||y>=int(db.logo.size())||x>=int(db.logo[y].size())) return Black;
        char c=db.logo[y][x];
        return c=='#'?Gold:(full&&c=='*'?White:Black);
    };
    if(large) {
        int left=f.w-artCols;
        for(int y=0;y<artRows;++y) for(int x=0;x<artCols;++x) {
            int color=pixel(x+1,y+firstRow);
            if(color!=Black) f.put(left+x,artTop+y,plain?string(1,db.logo[y+firstRow][x+1]):" ",Black,color);
        }
    } else {
        const int cols=(full?artCols:portraitCols)/2;
        const int left=full?(f.w-cols+1)/2:(42-cols)/2;
        // 金色轮廓保留成对色块中的细线。白色字样按偶数列取样，避免相邻笔画连在一起。
        auto compact=[&](int col,int row) {
            int x=(full?2:portraitLeft)+2*col;
            int y=firstRow+row;
            return pixel(x+1,y)==Gold?int(Gold):pixel(x,y);
        };
        for(int i=0;i<smallRows;++i) for(int j=0;j<cols;++j) {
            int a=compact(j,2*i),b=compact(j,2*i+1);
            if(a==Black&&b==Black) continue;
            int x=left+j;
            if(a==b) f.put(x,artTop+i,plain?"█":" ",Black,a);
            else f.put(x,artTop+i,a==Black?"▄":"▀",a==Black?b:a,a==Black?Black:b);
        }
    }
    if(full) {
        f.put(3,large?artTop:0,"九 州 仙 途",Gold);
        f.put(84,large?artTop:0,"TUI · 2.0",Silver);
        for(int i=0;i<7;++i) {
            int left=i<4?5+24*i:17+(i-4)*24;
            listRow(f,left,menuTop+2*(i/4),18,"  "+choices[i],selected==i,White);
        }
        f.horizontal(2,f.h-4,f.w-4,'=',Gray);
        f.center(0,f.h-3,f.w,resume.empty()?"W S 选择    回车 确认    数字键直达":resume,Cyan);
        f.center(0,f.h-1,f.w,"《2024年夏·程序设计基础实践》21组   九州仙途   MUD / 卡牌",Silver);
    } else {
        int top=(f.h-21)/2+1;
        int w=f.w-44,left=43;
        f.center(left,top+1,w,"九 州 仙 途",Gold);
        f.center(left,top+3,w,"M U D   ·   卡 牌    2.0",Silver);
        for(int i=0;i<7;++i)
            listRow(f,left+(w-20)/2,top+5+i*2,20,"   "+choices[i],i==selected,White);
        f.center(left,top+19,w,"W S 选择   回车确认",Cyan);
        f.center(1,f.h-2,41,"《2024年夏·程序设计基础实践》21组",Silver);
        if(!resume.empty()) f.center(left,f.h-2,w,resume,Green);
    }
}
void drawMap(Frame& f,const Catalog& db,Location focus,int x,int y,int w,int h,const Game* g,const string& moving,bool inspect) {
    auto& r=db.rooms.at(focus.room);
    int nx=std::min(MapW,w/2-2),ny=std::min(MapH,h-2);
    int sx=std::clamp(focus.x-nx/2,0,MapW-nx),sy=std::clamp(focus.y-ny/2,0,MapH-ny);
    int ox=x+(w-2*nx-4)/2+2,oy=y+(h-ny-2)/2+1;
    auto edge=[&](int px,int py,int d,bool crop) {
        if(crop) f.put(px,py,d<2?"··":"..",Gray);
        else f.put(px,py,r.exits[d]>=0?"空":"墙",r.exits[d]>=0?White:Silver);
    };
    for(int col=0;col<nx;++col) {
        edge(ox+col*2,oy-1,0,sy>0);
        edge(ox+col*2,oy+ny,1,sy+ny<MapH);
    }
    for(int row=-1;row<=ny;++row) {
        edge(ox-2,oy+row,2,sx>0);
        edge(ox+nx*2,oy+row,3,sx+nx<MapW);
    }
    for(int row=0;row<ny;++row) for(int col=0;col<nx;++col) {
        int px=ox+2*col,py=oy+row;
        const string& tile=r.tiles[row+sy][col+sx];
        const auto& t=db.tiles.at(tile);
        if(tile!=".") f.put(px,py,tile=="朱"?"柱":tile=="界"?"墙":tile,t.color,t.bg);
    }
    for(auto& b:r.bindings) {
        auto& e=db.events.at(b.event);
        if((g&&!g->visible(e))||b.y<sy||b.y>=sy+ny) continue;
        auto label=glyphs(e.label);
        for(int i=0;i<int(label.size());++i) {
            int col=b.x+i-sx;
            if(col>=0&&col<nx) f.put(ox+2*col,oy+b.y-sy,label[i],kindColor(e.kind),
                b.event==moving?Teal:e.kind=="boss"?Maroon:Black);
        }
    }
    int fx=ox+2*(focus.x-sx),fy=oy+focus.y-sy;
    if(g && g->p.pos.room==focus.room) {
        int px=g->p.pos.x-sx,py=g->p.pos.y-sy;
        if(px>=0&&py>=0&&px<nx&&py<ny) f.put(ox+2*px,oy+py,"我",White,Blue);
    }
    if(!g||inspect) {
        auto tile=f.at(fx,fy).c;
        f.put(fx,fy,tile==' '?"＋":utf8(tile),Black,Gold);
    }
}
int storyPages(const Frame& f,const Game& g) {
    Layout l(f);
    int lines=int(wrap(g.story(),l.split-8).size());
    return std::max(1,(lines+l.rows()-1)/l.rows());
}
int optionCount(const Game& g) {
    switch(g.mode()) {
        case Mode::Combat:return int(g.battle->hand.size());
        case Mode::Choose:return int(g.action().choices.size());
        case Mode::Draft:return int(g.action().cards.size())+1;
        case Mode::Shop:return int(g.action().goods.size());
        case Mode::Defeat:return 2;
        default:return 0;
    }
}
int selectedCard(const Game& g,int index) {
    if(index<0||index>=optionCount(g)) return -2;
    if(g.mode()==Mode::Combat) return g.battle->hand[index];
    if(g.mode()==Mode::Shop) return g.action().goods[index].id;
    if(g.mode()==Mode::Draft && index<int(g.action().cards.size())) return g.action().cards[index];
    return -2;
}
void drawCard(Frame& f,const Game& g,int id,int x,int y,int w,int h) {
    if(id<0) {
        f.box(x,y,w,h,Gold);
        f.center(x+1,y+1,w-2,id==-1?"回春丹":"灵石 +20",Gold);
        paragraph(f,x+2,y+3,w-4,h-4,id==-1?"恢复体力上限的三分之一。探索或战斗时按 F 服用。":"不取本次的功法，换二十枚灵石。",Silver);
        return;
    }
    auto& c=g.db.cards.at(id);auto eff=g.effect(id);int color=rarityColor(c.rarity);
    f.box(x,y,w,h,color);
    string cost=id==99?"禁":to_string(eff.cost)+"费";
    f.center(x+1,y,w-2," "+cost+" "+c.name+" "+c.element+" ",color);
    int bottom=y+h-1;
    if(!eff.rootBonus.empty()) f.center(x+1,bottom,w-2," "+eff.rootBonus+" ",Cyan);
    if(h>=10) {
        f.center(x+1,y+1,w-2,c.style+"  "+(c.rarity?string(c.rarity,'*'):""),elementColor(c.primary()));
    }
    int row=y+(h>=10?3:1);
    row=paragraph(f,x+2,row,w-4,std::min(3,bottom-row-2),c.desc,Silver);
    if(row<bottom-2) ++row;
    if(id!=99) row=paragraph(f,x+2,row,w-4,bottom-row,eff.summary(w-4),Green);
    if(!eff.reason.empty()) {
        auto lines=wrap(eff.reason,w-4);
        row=std::min(row,bottom-int(lines.size()));
        f.fill(x+1,row,w-2,bottom-row);
        paragraph(f,x+2,row,w-4,bottom-row,eff.reason,Red);
    }
}
namespace {
void sidebar(Frame& f,const Game& g,const Layout& l) {
    int x=l.split+1,w=f.w-x-1,cy=l.compass/2;
    auto& r=g.room();
    auto name=[&](int d){return r.exits[d]>=0?g.db.rooms.at(r.exits[d]).name:"";};
    int mid=x+(w-width(r.name))/2;
    f.put(mid,cy,r.name,Blue,White);
    if(r.exits[0]>=0) {
        f.center(x,cy-2,w,name(0),White); f.center(x,cy-1,w,"↑",White);
    }
    if(r.exits[1]>=0) {
        f.center(x,cy+2,w,name(1),White);f.center(x,cy+1,w,"↓",White);
    }
    if(r.exits[2]>=0) {
        auto label=clip(name(2),mid-x-2);
        f.put(mid-width(label)-2,cy,label+"← ",White);
    }
    if(r.exits[3]>=0) {
        int pos=mid+width(r.name);
        f.put(pos,cy," →"+name(3),White,Black,x+w-pos);
    }
    if(l.compass>=10) {
        f.center(x,2,w,g.preview?"试章 · "+chapterTitle(r.chapter):chapterTitle(r.chapter),Gold);
        string place=to_string(g.p.pos.x+1)+" , "+to_string(g.p.pos.y+1);
        f.center(x,l.compass-2,w,(r.climate.empty()?"":r.climate+"  ")+place,Gray);
    }
    f.horizontal(x,l.compass,w,'=');
    f.horizontal(x,l.status,w,'=');
    vector<Log> lines;
    for(auto& msg:g.log) for(auto& line:wrap(msg.text,w-2)) lines.push_back({line,msg.color});
    int row=l.compass+1;
    for(int i=std::max(0,int(lines.size())-(l.status-row));i<int(lines.size());++i)
        f.put(x+1,row++,lines[i].text,lines[i].color,Black,w-2);
    auto& p=g.p;
    int top=l.status+1,midCol=w>=35?19:15;
    auto pair=[&](int dy,const string& a,int ac,const string& b,int bc) {
        f.put(x,top+dy,a,ac,Black,midCol); f.put(x+midCol,top+dy,b,bc,Black,w-midCol);
    };
    string hp=to_string(p.hp)+"/"+to_string(p.maxHP());
    pair(0,"体力:"+hp,Red,"灵力:"+(g.battle?to_string(g.battle->mp)+"/":"")+to_string(p.maxMP()),Cyan);
    pair(1,p.level==100?"修为:圆满":"修为:"+to_string(p.xp)+"/"+to_string(threshold(p.level)),Green,"灵石:"+to_string(p.gold),Gold);
    pair(2,"牌组:"+to_string(p.deck.size())+"张",Silver,"丹药:"+to_string(p.pills),Silver);
    pair(3,(p.has("ascend")?"飞升":realm(p.level))+" "+to_string(p.level)+"级",White,rootOf(p.roll).name,Purple);
    if(g.battle) {
        auto& b=*g.battle;
        pair(4,"牌堆:"+to_string(b.pile.size()),Gray,"弃牌:"+to_string(b.discard.size()),Gray);
    } else {
        f.put(x,top+4,(g.preview?"试章 ":"")+p.name+"  "+to_string(p.wins)+"胜 "+to_string(p.deaths)+"败",Gray,Black,w);
    }
}
void story(Frame& f,const Game& g,const Layout& l,View v) {
    int pages=storyPages(f,g);
    int page=std::clamp(v.page,0,pages-1);
    auto text=wrap(g.story(),l.split-8);
    int total=int(g.db.stories.at(g.action().key).size());
    string counter=to_string(g.line+1)+"/"+to_string(total);
    if(pages>1) counter+="  第"+to_string(page+1)+"/"+to_string(pages)+"页";
    bool opening=!text.empty() && text.front().find("章  ")!=string::npos;
    f.center(1,2,l.split-1,(opening?g.room().name:chapterTitle(g.room().chapter))+"    "+counter,Gold);
    int count=std::min(int(text.size())-page*l.rows(),l.rows());
    int gap=count*2<=l.rows()?2:1;
    int row=4+std::max(0,(l.rows()-count*gap)/3);
    for(int i=0;i<count;++i) {
        auto& s=text[page*l.rows()+i];
        auto colon=s.find("：");
        int x=4;
        if(colon!=string::npos&&colon<=24) {
            string who=s.substr(0,colon);
            x=f.put(x,row,who+"：",who=="我"?Cyan:Green);
            f.put(x,row,s.substr(colon+3),White);
        } else if(opening) f.center(1,row,l.split-1,s,s.find("章  ")!=string::npos?Gold:White);
        else f.put(x,row,s,s.rfind("（",0)==0?Cyan:Silver);
        row+=gap;
    }
    f.center(1,l.bottom-2,l.split-1,"W 上页    空格 / 回车 继续    X 跳过本段",Cyan);
}
void choice(Frame& f,const Game& g,const Layout& l,View v) {
    int n=optionCount(g),w=l.split-1;
    auto mode=g.mode();
    string title=mode==Mode::Choose?g.action().key:mode==Mode::Draft?"选取一门功法":
        mode==Mode::Defeat?"保命符已燃尽":"以灵石换取功法";
    f.center(1,2,w,title,mode==Mode::Defeat?Red:Gold);
    int top=4,rows=l.bottom-top-2,step=1;
    if(mode==Mode::Defeat) {
        paragraph(f,4,4,w-6,2,g.foe().loss,Silver);
        f.center(1,7,w,"灵石已散尽，功法和修为仍在。",Gold);
        top=9;rows=l.bottom-top-2;
    }
    if(mode==Mode::Choose||mode==Mode::Draft) step=std::min(3,std::max(1,(rows-1)/n));
    int start=listStart(v.selected,n,rows/step);
    for(int i=start;i<std::min(n,start+rows/step);++i) {
        string name;int fg=White;
        if(mode==Mode::Defeat) name=i?"暂退，回地图整顿功法":"恢复体力，重试当前阶段";
        if(mode==Mode::Choose) {
            auto& opt=g.action().choices[i];name=opt.title;
            if(!g.p.meets(opt.need)) {name+="  [锁]";fg=Gray;}
        }
        if(mode==Mode::Draft||mode==Mode::Shop) {
            int id=selectedCard(g,i);
            if(id<0) {name=id==-1?"回春丹":"不取功法，换 20 灵石";fg=Gold;}
            else {
                auto& c=g.db.cards.at(id);fg=rarityColor(c.rarity);
                name=to_string(g.effect(id).cost)+"费  "+c.name+"  "+c.element;
            }
            if(mode==Mode::Shop) {
                auto& good=g.action().goods[i];
                name+=string(std::max(1,20-width(name)),' ')+to_string(good.price)+" 灵石  "+
                    (g.remaining(i)?"余 "+to_string(g.remaining(i)):"售罄");
                if(g.remaining(i)==0) fg=Gray;
            }
        }
        string prefix=(mode==Mode::Shop?" ":to_string(i+1)+". ");
        listRow(f,3,top+(i-start)*step,w-5,prefix+name,i==v.selected,fg);
    }
    if(mode==Mode::Choose) {
        auto& opt=g.action().choices[v.selected];
        if(!g.p.meets(opt.need)) {
            string hint=opt.hint;
            if(g.canDefer()) hint=string("还缺 ")+(g.p.has("gong")?"":"钟楼的铜锣 ")+(g.p.has("oldRiver")?"":"故道的拓片");
            paragraph(f,3,l.bottom-4,w-5,2,hint,Gold);
        }
    }
    string keys=mode==Mode::Shop?to_string(v.selected+1)+"/"+to_string(n)+"  回车购买  PgDn 翻页  Esc 离开":"W S 选择    回车确认";
    if(g.canDefer()) keys+="    B 返回找线索";
    f.center(1,l.bottom-1,w,keys,Cyan);
}
void lower(Frame& f,const Game& g,const Layout& l,View v) {
    int x=2,y=l.bottom+1,w=l.half-3,h=f.h-y-1;
    int right=l.half+1,rw=l.split-right;
    int id=selectedCard(g,v.selected);
    auto m=g.mode();
    if(m==Mode::Combat) {
        int n=optionCount(g),start=listStart(v.selected,n,h);
        if(n==0) {f.put(x,y+1,"手里没有牌了。",Gray);f.put(x,y+3,"E  结束回合",Cyan);}
        for(int i=start;i<std::min(n,start+h);++i) {
            int card=g.battle->hand[i];auto& c=g.db.cards.at(card);auto e=g.effect(card);
            string cost=card==99?"--":to_string(e.cost)+"费";
            string name=to_string((i+1)%10)+" "+cost+" "+c.name+" "+c.element+(e.chain?" +":"");
            listRow(f,x,y+i-start,w,name,i==v.selected,e.reason.empty()?rarityColor(c.rarity):Gray);
        }
    } else {
        vector<string> notes;
        if(m==Mode::Explore) notes={"WASD 走格   V 环顾","回车 交互   G 寻路","M 地图    C 功法","P 人物    J 回看","F 服丹    / 指令","H 帮助    Esc 菜单","Q 存档    L 读档"};
        else if(m==Mode::Story) notes={"回车 / 空格  继续","W 上页    X 跳过本段","J 回看    H 帮助","Q 存档    Esc 菜单"};
        else if(m==Mode::Finish) notes={"回车 继续修炼","J 回看    P 人物","Q 存档    Esc 菜单"};
        else if(m==Mode::Shop||m==Mode::Draft) notes={"W S / 方向键  选择",m==Mode::Shop?"回车购买  E 离开":"回车选取  数字直达",
            "灵石 "+to_string(g.p.gold),"牌组 "+to_string(g.p.deck.size())+" / 30","书匣 "+to_string(g.p.reserve.size())+" 张","满组后自动收入书匣"};
        else notes={"W S / 方向键  选择","回车  确认","Q 存档    Esc 菜单","J 回看    H 帮助"};
        int row=y+(h-int(notes.size()))/2;
        for(auto& note:notes) if(row<y+h) f.put(x,row++,note,Silver,Black,w);
    }
    if(id>=-1||m==Mode::Draft) drawCard(f,g,id,right,y,rw,h);
    else {
        f.box(right,y,rw,h,Silver);
        auto goal=g.goal();
        f.center(right+1,y,rw-2,m==Mode::Explore?" 当前目标 ":" 提示 ",Gold);
        string desc=goal?goal->text:"四下转转。";
        if(m==Mode::Combat) desc="E 结束回合，弃掉本回合余牌，重新抽五张。";
        if(m==Mode::Choose) desc="按 Q 可在做出选择前另存一份进度。";
        if(m==Mode::Defeat) desc="若需换牌，可先退回地图。重打首领时从第一阶段开始。";
        paragraph(f,right+2,y+1,rw-4,h-3,desc,White);
        if(goal&&m==Mode::Explore) {
            auto pos=g.db.locate(goal->target);
            if(pos) f.center(right+1,y+h-2,rw-2,"G  "+g.db.rooms.at(pos->room).name,Cyan);
        }
    }
}
}
void drawGame(Frame& f,const Game& g,View v) {
    if(!Size{f.w,f.h}.fits()) {drawSmall(f);return;}
    Layout l(f);
    v.selected=std::clamp(v.selected,0,std::max(0,optionCount(g)-1));
    border(f);
    f.vertical(l.half,l.bottom+1,f.h-l.bottom-2,'|');
    if(g.mode()==Mode::Combat) {
        drawCombat(f,g,l,v);
        lower(f,g,l,v);
        return;
    }
    f.vertical(l.split,1,f.h-2,'|');
    f.horizontal(1,l.bottom,l.split-1,'=');
    sidebar(f,g,l);
    switch(g.mode()) {
        case Mode::Explore: {
            drawMap(f,g.db,g.p.pos,1,2,l.split-1,l.bottom-3,&g);
            if(l.compass<10) f.center(1,1,l.split-1,chapterTitle(g.room().chapter)+(g.preview?"  试章":""),Gold);
            break;
        }
        case Mode::Story: story(f,g,l,v);break;
        case Mode::Combat:break; // 战斗独占上区，已在分栏前绘制。
        case Mode::Choose:case Mode::Shop:case Mode::Draft:case Mode::Defeat:choice(f,g,l,v);break;
        case Mode::Finish: {
            int w=l.split-1;
            f.center(1,2,w,"第三章  春风不度    完",Gold);
            f.center(1,4,w,g.p.has("channel")?"故道重开，春风入关。":"渡口新添了一尊泥像。",White);
            f.center(1,6,w,"小错峰  "+g.p.name+"    "+rootOf(g.p.roll).name,Cyan);
            f.center(1,8,w,"胜 "+to_string(g.p.wins)+" 场   到过 "+to_string(g.p.visited.size())+" 处地方",Silver);
            f.center(1,10,w,"《2024年夏·程序设计基础实践》21组",Silver);
            f.center(1,l.bottom-2,w,"按回车继续修炼，可到问道台渡劫。",Green);
            break;
        }
    }
    lower(f,g,l,v);
}
} // namespace jz
