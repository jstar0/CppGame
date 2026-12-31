#include "screens.hpp"

namespace jz {
namespace {
struct Snapshot {
    map<int,vector<Binding>> rooms;
    map<string,string> costumes;
};
Snapshot snapshot(const Catalog& db) {
    Snapshot result;
    for(auto& [id,r]:db.rooms) result.rooms[id]=r.bindings;
    result.costumes=db.costumes;
    return result;
}
void restore(Catalog& db,const Snapshot& s) {
    for(auto& [id,bindings]:s.rooms) db.rooms.at(id).bindings=bindings;
    db.costumes=s.costumes;
}
// 战斗形象绑定在角色上。同一只怪出现在不同房间时，沿用同一个形象。
string actorName(const Catalog& db,const string& actor) {
    if(actor=="player") return "玩家背影";
    if(actor=="lock") return "接待室牢门";
    if(actor=="cage") return "牢房铁门";
    return db.enemies.at(actor).name;
}
bool choosePortrait(Screens& ui,Catalog& db,const string& event,string& status) {
    vector<string> actors={"player"},backs,fronts;
    for(auto& [id,art]:db.portraits) (art.back?backs:fronts).push_back(id);
    // 表中依次列出各章对手，最后补上问道台等由剧情选择的对手。
    set<string> listed;
    for(int chapter=0;chapter<=3;++chapter)
        for(const auto& [id,r]:db.rooms) if(r.chapter==chapter)
            for(const auto& binding:r.bindings)
                for(const auto& s:db.events.at(binding.event).steps)
                    if(s.op=="fight" && db.enemies.count(s.key) && listed.insert(s.key).second)
                        actors.push_back(s.key);
    for(auto& [id,e]:db.enemies) if(!listed.count(id)) actors.push_back(id);
    int who=0,index=0;
    bool medium=false;
    if(!event.empty()) {
        for(const auto& s:db.events.at(event).steps) if(s.op=="fight" && db.enemies.count(s.key)) {
            who=int(std::find(actors.begin(),actors.end(),s.key)-actors.begin());
            break;
        }
    }
    auto focus=[&] {
        const auto& choices=who?fronts:backs;
        auto& current=db.costumes.at(actors[who]);
        index=int(std::find(choices.begin(),choices.end(),current)-choices.begin());
    };
    focus();
    for(;;) {
        auto f=ui.frame();
        const auto& choices=who?fronts:backs;
        const string& actor=actors[who];
        const string& selected=choices[index];
        const auto& art=db.portraits.at(selected);
        int count=int(actors.size()),rows=f.h-10,first=listStart(who,count,rows);
        int split=std::min(26,f.w-59),x=split+1,w=f.w-x-1,top=6,h=f.h-top-6;
        window(f,"战斗形象  ·  "+actorName(db,actor)+"    "+to_string(who+1)+"/"+to_string(count),
            "W S 选角色    A D 换形象    回车 绑定至草稿    Esc 返回");
        f.vertical(split,5,f.h-9,'|');
        for(int i=first;i<std::min(first+rows,count);++i)
            listRow(f,2,5+i-first,split-3," "+actorName(db,actors[i]),i==who,i?Silver:Cyan);
        int narrow=(w-8)/2;
        f.center(x,5,w-narrow,medium?"中等   Tab 切换":"常规   Tab 切换",Cyan);
        f.center(x+w-narrow,5,narrow,"小窗口",Cyan);
        int preview=medium?9:h;
        drawPortrait(f,art,x,top+(h-preview)/2,w-narrow,preview);
        drawPortrait(f,art,x+w-narrow,top,narrow,h,true);
        f.center(x,f.h-6,w,"<  "+art.label+"  >  "+to_string(index+1)+"/"+to_string(choices.size()),Gold);
        bool same=db.costumes.at(actor)==selected;
        f.center(x,f.h-5,w,same?"当前绑定":"原形象  "+db.portrait(actor).label,same?Green:Silver);
        int key=ui.read(f),dir=direction(key);
        if(backKey(key)) return false;
        if(key==Tab) {medium=!medium;continue;}
        if(confirmKey(key)) {
            if(same) return false;
            db.costumes[actor]=selected;
            status=actorName(db,actor)+"已绑定「"+art.label+"」，按 Q 保存生效。";
            return true;
        }
        if(dir==2 || dir==3) {
            int n=int(choices.size());
            index=(index+(dir==2?n-1:1))%n;
        } else {
            int next=moveSelection(who,count,key,rows);
            if(next!=who) {who=next;focus();}
        }
    }
}
// 一个组件只有一个锚点。挪到占用格即交换绑定，不改变组件本身的剧情、战斗或商店内容。
string bindAt(Catalog& db,const string& selected,Location dest) {
    auto& r=db.rooms.at(dest.room);
    auto it=std::find_if(r.bindings.begin(),r.bindings.end(),[&](auto& b){return b.event==selected;});
    if(it==r.bindings.end()) return "请先在本房间选择组件。";
    auto target=db.object(dest);
    if(it->x==dest.x&&it->y==dest.y) return "这是原位置。换一格，或按 Esc 放下。";
    auto old=r.bindings;
    if(target&&target->event!=selected) {
        for(auto& b:r.bindings) if(&b==target) {std::swap(b.event,it->event);break;}
    } else {it->x=dest.x;it->y=dest.y;}
    set<Location> taken;
    string issue;
    for(auto& b:r.bindings) {
        auto& e=db.events.at(b.event);
        for(int i=0;i<e.cells();++i) {
            Location here{r.id,b.x+i,b.y};
            if(!db.floor(here)) issue=e.label+" 将占用障碍或越界。";
            else if(!taken.insert(here).second) issue=e.label+" 将与其他组件重叠。";
        }
    }
    if(!issue.empty()) r.bindings=std::move(old);
    return issue;
}
string stepName(const Catalog& db,const Step& s) {
    if(s.op=="fight") return "战斗  "+(s.key=="arena"?"问道台":db.enemies.at(s.key).name);
    if(s.op=="move") return "传送  "+db.rooms.at(s.to.room).name;
    if(s.op=="pick") return "分支  "+s.key;
    if(s.op=="give") return "奖励  功法 "+to_string(s.cards.size())+" 张  丹 "+to_string(s.pills)+"  修为 "+to_string(s.xp)+"  灵石 "+to_string(s.gold);
    if(s.op=="shop") return "商店  "+to_string(s.goods.size())+" 项";
    if(s.op=="say") return "剧情  "+s.key;
    if(s.op=="flag") return "标记  "+s.key;
    if(s.op=="draft") return "功法选择  "+to_string(s.cards.size())+" 选一";
    if(s.op=="rest") return "调息";
    return "章终";
}
vector<Log> inspect(const Catalog& db,const Event& e) {
    vector<Log> result={{e.label+"   "+e.id+"   "+kindLabel(e.kind)+"   占 "+to_string(e.cells())+" 格",Gold},
        {e.repeat?"可重复触发":"一次性事件",Cyan}};
    if(!e.need.empty()) result.push_back({"需要标记  "+e.need});
    if(!e.show.empty()) result.push_back({"显示条件  "+e.show});
    if(!e.blocked.empty()) result.push_back({e.blocked,Gold});
    int i=0;
    for(auto& s:e.steps) result.push_back({to_string(++i)+". "+stepName(db,s)+(s.need.empty()?"":"  条件 "+s.need)});
    return result;
}
}
bool Screens::editor(Catalog& db) {
    Catalog draft=db;
    vector<int> rooms;
    vector<string> names;
    for(int chapter=0;chapter<4;++chapter)
        for(auto& [id,r]:db.rooms) if(r.chapter==chapter) {
            rooms.push_back(id);
            names.push_back(chapterTitle(chapter)+"    "+r.name);
        }
    int index=0;
    vector<Snapshot> history;
    string moving,status="回车抓取组件，移到新位置后按回车绑定。";
    bool modified=false,applied=false;
    Location cursor;
    auto focus=[&]() {
        auto& r=draft.rooms.at(rooms[index]);
        cursor={r.id,12,11};moving.clear();
        if(!r.bindings.empty()) {cursor.x=r.bindings[0].x;cursor.y=r.bindings[0].y;}
    };
    focus();
    for(;;) {
        auto& r=draft.rooms.at(cursor.room);
        auto f=frame();
        border(f);
        int split=std::min(60,f.w-28),y=f.h-7;
        f.horizontal(1,3,f.w-2,'=');
        f.vertical(split,4,y-4,'|');f.horizontal(1,y,f.w-2,'=');
        f.center(1,1,f.w-2,"场景编辑  ·  "+r.name+"  "+to_string(index+1)+"/"+to_string(rooms.size())+(modified?"  * 未保存":""),Gold);
        f.center(1,2,f.w-2,"[ ] 换房   M 房间表   WASD 移光标   Tab 定位   P 战斗形象   H 帮助",Cyan);
        drawMap(f,draft,cursor,1,4,split-1,y-4,nullptr,moving);
        int x=split+2,w=f.w-x-2;
        f.put(x,5,"光标  "+to_string(cursor.x+1)+", "+to_string(cursor.y+1),Cyan,Black,w);
        f.put(x,6,draft.floor(cursor)?"可落脚":"障碍物",draft.floor(cursor)?Green:Red);
        auto* at=draft.object(cursor);
        string inspecting=moving.empty()?(at?at->event:""):moving;
        if(!inspecting.empty()) {
            auto& e=draft.events.at(inspecting);
            f.put(x,8,(moving.empty()?"选中  ":"待绑定  ")+e.label,Gold,Black,w);
            f.put(x,9,e.id,Silver,Black,w);
            f.put(x,10,kindLabel(e.kind)+"  "+to_string(e.cells())+" 格  "+(e.repeat?"重复":"一次"),White,Black,w);
            f.put(x,11,"I 查看组件详情",Cyan,Black,w);
            int row=13;
            for(auto& s:e.steps) {
                if(row>=y-1) break;
                f.put(x,row++,stepName(draft,s),Silver,Black,w);
            }
        } else paragraph(f,x,8,w,y-9,"当前格没有组件。按 B 从本房间的组件表里选一个绑定到此处。");
        if(!moving.empty() && at && at->event!=moving) f.put(x,y-1,"将交换 "+draft.events.at(at->event).label,Gold,Black,w);
        f.put(3,y+1,status,White,Black,f.w-6);
        f.put(3,y+2,"回车 抓取 / 绑定    B 组件表    I 详情    U 撤销    R 还原草稿",Silver);
        f.put(3,y+3,"Q 检查并保存    Esc 放下 / 返回    只写入 save/bindings.json",Cyan);
        f.put(3,y+5,"同房间组件可交换。位置从左上角 (1, 1) 数起，长名称向右占多格。",Gray,Black,f.w-6);
        int k=read(f);
        if(direction(k)>=0) {
            auto d=Delta[direction(k)];
            cursor.x=std::clamp(cursor.x+d.x,0,MapW-1);cursor.y=std::clamp(cursor.y+d.y,0,MapH-1);
            continue;
        }
        if(backKey(k)) {
            if(!moving.empty()) {moving.clear();status="已放下组件，未改动位置。";continue;}
            if(!modified||confirm("返回标题","草稿尚未保存。确定放弃这些改动吗？")) return applied;
        } else if(k=='h') help();
        else if(k=='p') {
            auto old=snapshot(draft);
            if(choosePortrait(*this,draft,inspecting,status)) {
                history.push_back(std::move(old));modified=true;
                if(history.size()>50) history.erase(history.begin());
            }
        }
        else if(k=='i'&&!inspecting.empty()) book("组件详情",inspect(draft,draft.events.at(inspecting)));
        else if(k=='m'||k=='['||k==']'||k==PageUp||k==PageDown) {
            if(!moving.empty()) {status="组件只能在本房间绑定。按 Esc 放下后再切换。";continue;}
            int size=int(rooms.size());
            if(k=='m') {
                int i=select("选择房间",names,"",index);
                if(i<0) continue;
                index=i;
            } else index=(index+(k=='['||k==PageUp?-1:1)+size)%size;
            focus();status="可用 Tab 依次查看本房间的组件。";
        } else if(k==Tab&&!r.bindings.empty()) {
            int i=0;
            if(at) i=(int(at-r.bindings.data())+1)%int(r.bindings.size());
            cursor.x=r.bindings[i].x;cursor.y=r.bindings[i].y;
        } else if(k=='b'||(confirmKey(k)&&moving.empty()&&!at)) {
            vector<string> opts;
            for(auto& b:r.bindings) {
                auto& e=draft.events.at(b.event);
                opts.push_back(kindLabel(e.kind)+"  "+e.label+"  ("+to_string(b.x+1)+", "+to_string(b.y+1)+")  "+e.id);
            }
            int i=select("本房间的组件",opts,"选中后在地图上按回车，将组件绑定到光标所在格。");
            if(i>=0) {moving=r.bindings[i].event;status="按回车绑定。放到已有组件上可交换。";}
        } else if(confirmKey(k)&&!moving.empty()) {
            auto old=snapshot(draft);
            auto why=bindAt(draft,moving,cursor);
            if(why.empty()) {
                history.push_back(std::move(old));modified=true;
                if(history.size()>50) history.erase(history.begin());
                status="已绑定 "+draft.events.at(moving).label+"。按 Q 保存生效。";
                moving.clear();
            } else status=why;
        } else if(confirmKey(k)&&at) {
            moving=at->event;status="移动光标，回车绑定，Esc 取消。";
        } else if(k=='u') {
            if(history.empty()) status="没有可以撤销的改动。";
            else {
                restore(draft,history.back());history.pop_back();moving.clear();
                modified=!history.empty();status="已撤销上次绑定。";
            }
        } else if(k=='r'&&confirm("恢复默认","将全部房间布局和战斗形象恢复为默认草稿。仍需按 Q 保存，可用 U 撤销。")) {
            Catalog original;original.load(false);
            history.push_back(snapshot(draft));draft=std::move(original);moving.clear();modified=true;
            status="已恢复默认草稿，按 Q 后生效。";
        } else if(k=='q') {
            if(!moving.empty()) {status="先绑定，或按 Esc 放下。";continue;}
            try {
                draft.saveBindings();
                draft.warning.clear();db=draft;modified=false;applied=true;history.clear();
                status="检查通过，已保存。返回标题后生效。";
            } catch(const std::exception& ex) {info("未保存场景绑定",ex.what(),Red);}
        }
    }
}
} // namespace jz
