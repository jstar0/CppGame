#include "game.hpp"
#include <json.hpp>
#include <sstream>
#include <queue>

namespace jz {
namespace {
using json=nlohmann::json;

void ensure(bool ok,const string& why) {
    if(!ok) throw std::runtime_error(why);
}
json readJson(const string& path) {
    try { return json::parse(readFile(path)); }
    catch(const std::exception& ex) {throw std::runtime_error(path+" · "+ex.what());}
}
Step parseStep(const json& t) {
    Step s;
    s.need=t.value("if","");
    ensure(t.is_object(),"事件步骤必须是对象");
    for(auto it=t.begin();it!=t.end();++it) {
        auto key=it.key();
        if(key=="if"||key=="options") continue;
        ensure(s.op.empty(),"每步只能绑定一个动作");
        s.op=key;
    }
    auto& v=t.at(s.op);
    if(s.op=="pick") {
        s.key=v.get<string>();
        for(auto& item:t.at("options")) {
            auto a=item.get<vector<string>>();
            ensure(a.size()==2||a.size()==4,"选项需包含标题和标记，可追加条件与提示");
            a.resize(4);s.choices.push_back({a[0],a[1],a[2],a[3]});
        }
    } else if(s.op=="shop") {
        for(auto& item:v) s.goods.push_back({item.at(0),item.at(1),item.at(2)});
    } else if(s.op=="give") {
        s.xp=v.value("xp",0); s.gold=v.value("gold",0); s.pills=v.value("pills",0);
        s.cards=v.value("cards",vector<int>{});
    } else if(s.op=="move") s.to={v.at(0),v.at(1),v.at(2)};
    else if(s.op=="draft") s.cards=v.get<vector<int>>();
    else if(s.op=="say"||s.op=="fight"||s.op=="flag") s.key=v.get<string>();
    else ensure((s.op=="rest"||s.op=="end") && v==true,"无法识别动作 "+s.op);
    return s;
}
void loadBindings(Catalog& db,const json& root) {
    ensure(root.is_object() && root.size()==db.rooms.size()+size_t(root.contains("portraits")),"地图绑定表版本不符");
    if(root.contains("portraits")) db.costumes=root.at("portraits").get<map<string,string>>();
    for(auto& [id,room]:db.rooms) {
        room.bindings.clear();
        auto& list=root.at(to_string(id));
        ensure(list.is_array(),"缺少场景绑定 "+room.name);
        for(auto& item:list) {
            ensure(item.is_array() && item.size()==3,"场景组件格式错误 "+room.name);
            room.bindings.push_back({item.at(0),item.at(1),item.at(2).get<string>()});
        }
    }
}
} // namespace

void Catalog::load(bool customized) {
    *this=Catalog{};
    const auto config=readJson("data/cards.json");
    starter=config.at("starter").get<vector<int>>();
    for(auto& a:config.at("cards")) {
        Card c;
        c.id=a.at("id"); c.cost=a.at("cost"); c.rarity=a.at("rarity");
        c.name=a.at("name").get<string>(); c.element=a.at("element").get<string>();
        c.style=a.at("style").get<string>(); c.rule=a.value("rule","");
        c.desc=a.at("desc").get<string>();
        c.damage=a.value("damage",0); c.hits=a.value("hits",1);
        c.block=a.value("block",0); c.power=a.value("power",0); c.draw=a.value("draw",0);
        c.heal=a.value("heal",0); c.energy=a.value("energy",0); c.weak=a.value("weak",0);
        ensure(cards.emplace(c.id,c).second,"重复卡牌编号 "+to_string(c.id));
    }
    for(auto& a:readJson("data/enemies.json")) {
        Enemy e;
        e.id=a.at("id").get<string>(); e.name=a.at("name").get<string>();
        e.hp=a.at("hp"); e.xp=a.at("xp"); e.gold=a.at("gold"); e.loss=a.at("loss").get<string>();
        for(auto& v:a.at("moves")) {
            e.moves.push_back({v.at("name").get<string>(),v.value("damage",0),v.value("hits",1),
                               v.value("block",0),v.value("power",0),v.value("jam",0)});
        }
        ensure(enemies.emplace(e.id,e).second,"重复敌人 "+e.id);
    }
    auto portraitsFile=readJson("data/portraits.json");
    for(auto& item:portraitsFile.at("art")) {
        auto id=item.at("id").get<string>();
        Portrait art{item.at("label").get<string>(),item.value("back",false),
            item.at("full").get<vector<string>>(),item.at("small").get<vector<string>>(),
            item.value("medium",vector<string>{})};
        ensure(!id.empty()&&portraits.emplace(id,std::move(art)).second,"重复的战斗形象 "+id);
    }
    costumes=portraitsFile.at("bindings").get<map<string,string>>();
    for(int i=1;i<=3;++i) {
        string id,row;
        std::istringstream stream(readFile("data/story-"+to_string(i)+".txt"));
        while(std::getline(stream,row)) {
            row=trim(row); if(row.empty()) continue;
            if(row.front()=='[' && row.back()==']') {
                id=row.substr(1,row.size()-2);
                ensure(stories.emplace(id,vector<string>{}).second,"重复剧情段 "+id);
            } else {
                ensure(!id.empty() && validText(row),"剧情段含无效字符 "+id);
                stories.at(id).push_back(row);
            }
        }
    }
    for(auto& a:readJson("data/events.json")) {
        Event e;
        e.id=a.at("id").get<string>(); e.kind=a.at("kind").get<string>();
        e.label=a.at("label").get<string>(); e.need=a.value("need","");
        e.blocked=a.value("blocked",""); e.show=a.value("show",""); e.repeat=a.value("repeat",false);
        for(auto& item:a.at("steps")) e.steps.push_back(parseStep(item));
        ensure(events.emplace(e.id,e).second,"重复事件 "+e.id);
    }
    for(auto& a:readJson("data/goals.json"))
        goals.push_back({a.at("need").get<string>(),a.at("target").get<string>(),a.at("text").get<string>()});
    auto palette=readJson("data/terrain.json");
    for(auto it=palette.begin();it!=palette.end();++it) {
        auto& a=it.value();
        tiles.emplace(it.key(),Tile{a.at(0),a.at(1),a.at(2),a.at(3).get<string>()});
    }
    for(auto& a:readJson("data/maps.json")) {
        Room r;
        r.id=a.at("id"); r.chapter=a.at("chapter"); r.name=a.at("name").get<string>();
        r.intro=a.at("intro").get<string>(); r.climate=a.value("climate",""); r.gate=a.value("gate","");
        ensure(a.at("exits").size()==4,"需指定北南西东四个出口 "+r.name);
        r.exits=a.at("exits").get<std::array<int,4>>();
        ensure(a.at("tiles").size()==MapH,"房间不是23行 "+r.name);
        for(int i=0;i<MapH;++i) {
            auto row=glyphs(a.at("tiles").at(i).get<string>());
            ensure(row.size()==MapW,"房间行宽错误 "+r.name+" 第"+to_string(i+1)+"行");
            for(int x=0;x<MapW;++x) {
                ensure(tiles.count(row[x]),"未知地形 "+row[x]);
                r.tiles[i][x]=row[x];
            }
        }
        ensure(rooms.emplace(r.id,r).second,"重复房间编号 "+to_string(r.id));
    }
    string line;
    std::istringstream title(readFile("data/title.txt"));
    while(std::getline(title,line)) {
        if(!line.empty()&&line.back()=='\r') line.pop_back();
        logo.push_back(line);
    }
    auto original=readJson("data/bindings.json");
    loadBindings(*this,original);
    validate();
    if(customized && fileExists("save/bindings.json")) {
        auto defaults=costumes;
        try {
            loadBindings(*this,readJson("save/bindings.json"));
            auto issue=checkBindings();
            ensure(issue.empty(),issue);
        } catch(const std::exception& ex) {
            costumes=std::move(defaults);
            loadBindings(*this,original);
            warning=string("自设地图未启用，已回到原布局。")+ex.what();
        }
    }
}
bool Catalog::floor(Location l) const {
    auto room=rooms.find(l.room);
    return l.xy().valid() && room!=rooms.end() && !tiles.at(room->second.tiles[l.y][l.x]).wall;
}
const Binding* Catalog::object(Location l) const {
    if(!l.xy().valid() || !rooms.count(l.room)) return nullptr;
    for(auto& o:rooms.at(l.room).bindings)
        if(o.y==l.y && o.x<=l.x && l.x<o.x+events.at(o.event).cells()) return &o;
    return nullptr;
}
std::optional<Location> Catalog::locate(const string& id) const {
    for(auto& [n,r]:rooms) for(auto& b:r.bindings)
        if(b.event==id) return Location{n,b.x,b.y};
    return {};
}
string Catalog::checkBindings() const {
    if(costumes.size()!=enemies.size()+1||!costumes.count("player")) return "战斗形象绑定不完整。";
    for(auto& [actor,art]:costumes) {
        if(actor!="player"&&!enemies.count(actor)) return "未知角色 "+actor;
        if(!portraits.count(art)) return actor+" 的形象不存在。";
        if(portraits.at(art).back!=(actor=="player")) return "背影须绑定给玩家，正面须绑定给对手。";
    }
    set<string> present;
    set<Location> taken;
    vector<Location> spawns={{14,12,20},{0,12,19},{20,12,20},{30,12,20}};
    for(auto& [key,e]:events) for(auto& s:e.steps) if(s.op=="move") spawns.push_back(s.to);
    for(auto& [n,r]:rooms) {
        for(auto& b:r.bindings) {
            if(!events.count(b.event)) return r.name+" 含无效组件 "+b.event;
            auto& e=events.at(b.event);
            string name=r.name+" "+e.label;
            if(!present.insert(b.event).second) return name+" 重复绑定。";
            if(!Point{b.x,b.y}.valid()) return name+" 超出地图。";
            for(int i=0;i<e.cells();++i) {
                Location pos{n,b.x+i,b.y};
                if(!floor(pos)) return name+" 占用障碍或超出边界。";
                if(!taken.insert(pos).second) return name+" 与其他物件重叠。";
            }
        }
    }
    for(auto l:spawns) if(!floor(l)||taken.count(l)) return "房间 "+to_string(l.room)+" 的落脚点被占用。";
    for(auto& [id,e]:events) if(!present.count(id)) return e.label+" 还没有绑定。";
    // 分阶段看出口；不能把楼梯当作普通地面，也不能跨过尚未解除的守卫。
    set<string> reachable;
    auto survey=[&](const Game& probe) {
        set<Location> seen;
        std::queue<Location> q;
        auto add=[&](Location l){if(seen.insert(l).second) q.push(l);};
        add(probe.p.pos);
        while(!q.empty()) {
            auto cur=q.front();q.pop();
            if(auto obj=probe.here(cur)) {
                reachable.insert(obj->id);
                if(obj->kind=="door"&&obj->repeat&&probe.p.meets(obj->need)) {
                    for(auto& s:obj->steps) if(s.op=="move"&&probe.p.meets(s.need)) add(s.to);
                }
                // 铁门可从外部打破，里面还有需要救援的修士。
                if(obj->id!="prisonGate" && !(cur==probe.p.pos)) continue;
            }
            for(int d=0;d<4;++d) if(auto l=probe.neighbour(cur,d)) add(*l);
        }
    };
    // 模拟主线走格，另行检查目标顺序、地图传送和楼梯。
    Game test(*this);
    test.start("校勘",2,1);
    for(auto& g:goals) {
        survey(test);
        auto target=locate(g.target);
        if(!target) return "无主线目标 "+g.target;
        const auto& e=events.at(g.target);
        bool arrived=false;
        for(int tries=0; tries<8 && !arrived;++tries) {
            string dest=test.waypoint(g.target);
            if(dest.empty()) break;
            auto steps=test.pathTo(dest);
            auto* under=test.here(test.p.pos);
            if(steps.empty() && (!under||under->id!=dest)) break;
            for(int d:steps) {
                auto next=test.neighbour(test.p.pos,d);
                if(!next) return "路径已阻塞。";
                test.p.pos=*next;
            }
            arrived=dest==g.target;
            if(!arrived) test.p.pos=events.at(dest).steps.at(0).to;
        }
        if(!arrived) return rooms.at(target->room).name+" 的"+e.label+" 无法从主线抵达。";
        test.p.flags.insert(g.target);
        for(auto& step:e.steps) {
            if(step.op=="move") test.p.pos=step.to;
            if(step.op=="flag") test.p.flags.insert(step.key);
        }
    }
    for(auto& [id,e]:events) if(!reachable.count(id))
        return rooms.at(locate(id)->room).name+" 的"+e.label+" 无法走到，请换一个落点。";
    return "";
}
void Catalog::saveBindings() const {
    auto problem=checkBindings();
    ensure(problem.empty(),problem);
    json out=json::object();
    out["portraits"]=costumes;
    for(auto& [id,r]:rooms) {
        auto& list=out[to_string(id)];list=json::array();
        for(auto& b:r.bindings) list.push_back({b.x,b.y,b.event});
    }
    writeAtomic("save/bindings.json",out.dump(2)+"\n");
}

void Catalog::validate() const {
    for(auto& [id,art]:portraits) {
        ensure(!art.label.empty()&&validText(art.label),"形象缺少名称 "+id);
        for(auto drawing:{&art.full,&art.small,&art.medium}) {
            if(drawing==&art.medium && drawing->empty()) continue;
            bool small=drawing==&art.small, nonempty=false;
            int height=small?12:drawing==&art.medium?18:24;
            ensure(!drawing->empty() && int(drawing->size())<=height,"战斗形象超高 "+id);
            for(auto& row:*drawing) {
                ensure(int(row.size())<=(small?24:32)&&row.find_first_not_of(Ink)==string::npos,
                       "战斗形象超宽或含未知色号 "+id);
                nonempty|=row.find_first_not_of('.')!=string::npos;
            }
            ensure(nonempty,"空白战斗形象 "+id);
        }
    }
    const set<string> rules={"","discard","hold","ward","sun","yang","ox","full","yin","thunder",
        "demon","lastLife","alone","bash","thorn","seek","carry","purge","combo","link","frost","ebb","jam"};
    const set<string> kinds={"npc","item","door","shop","enemy","elite","boss","rest"};
    set<string> flags={"plain","five","sky","empty","金","木","水","火","土","ascend","lessonWon"};
    for(auto& [id,e]:events) {
        flags.insert(id);
        for(auto& s:e.steps) {
            if(s.op=="flag") flags.insert(s.key);
            for(auto& o:s.choices) flags.insert(o.flag);
        }
    }
    auto cond=[&](const string& s) {
        for(auto& c:split(s,' ')) for(auto f:split(c,'/')) {
            if(!f.empty()&&f.front()=='!') f.erase(f.begin());
            ensure(flags.count(f),"引用未知标记 "+f);
        }
    };
    ensure(starter.size()==15 && cards.count(99),"初始牌组不完整");
    for(int id:{8,10,14,16,26,9,12,20,33,36})
        ensure(cards.count(id),"缺少试章的预置功法 "+to_string(id));
    for(int c:starter) ensure(cards.count(c)&&c!=99,"初始牌号无效");
    ensure(std::count_if(starter.begin(),starter.end(),[&](int c){return cards.at(c).attack();})>=2,"初始牌组需有两张攻击牌");
    for(auto& [glyph,t]:tiles) {
        ensure(t.color>=0&&t.color<=15&&t.bg>=0&&t.bg<=15,"地形色号超出范围 "+glyph);
        ensure(validText(glyph)&&glyphs(glyph).size()==1&&(glyph=="."||width(glyph)==2),"地形字形无效 "+glyph);
        ensure(validText(t.hint),"地形提示含无效字符 "+glyph);
    }
    for(auto& [id,c]:cards) {
        ensure(id>=0&&0<=c.cost&&c.cost<=99 && c.rarity>=0&&c.rarity<=4 && !c.name.empty() &&
            validText(c.name)&&validText(c.desc)&&validText(c.style)&&((id==99)==(c.rule=="jam")) &&
            c.hits>0 && c.hits<=100 && rules.count(c.rule),"卡牌参数无效 "+c.name);
        ensure(!c.element.empty() && width(c.element)<=4,"缺少五行 "+c.name);
        for(auto& ch:glyphs(c.element)) ensure(string("金木水火土无").find(ch)!=string::npos,"未知属性 "+ch);
        for(int x:{c.damage,c.block,c.power,c.draw,c.heal,c.energy,c.weak}) ensure(x>=0&&x<=500,"卡牌数值异常 "+c.name);
    }
    for(auto& [id,e]:enemies) {
        ensure(e.hp>0 && e.hp<=100000 && e.xp>=0&&e.xp<=1000000 && e.gold>=0&&e.gold<=1000000 &&
               !e.moves.empty()&&validText(e.name)&&validText(e.loss),"敌人参数无效 "+id);
        for(auto& m:e.moves) {
            ensure(m.hits>0 && m.hits<=100 && m.jam<=5,"意图参数无效 "+m.name);
            for(int v:{m.damage,m.block,m.power,m.jam}) ensure(v>=0&&v<=500,"意图数值异常 "+m.name);
        }
    }
    for(auto& [id,e]:events) {
        ensure(!e.steps.empty() && !id.empty() && !e.label.empty() && kinds.count(e.kind)&&validText(e.label)&&
               validText(e.blocked)&&width(e.label)==int(glyphs(e.label).size())*2,"无效事件或组件名 "+id);
        if(e.kind=="door"&&e.repeat) ensure(e.steps.size()==1&&e.steps.front().op=="move","常驻通道应只含一个传送动作 "+id);
        cond(e.need);cond(e.show);
        for(auto& s:e.steps) {
            cond(s.need);
            if(s.op=="fight") ensure(enemies.count(s.key)||s.key=="arena","无效战斗 "+s.key);
            if(s.op=="say") ensure(stories.count(s.key)&&!stories.at(s.key).empty(),"缺少剧情 "+s.key);
            if(s.op=="move") ensure(floor(s.to),"落脚点无效 "+id);
            if(s.op=="pick") ensure(!s.choices.empty()&&s.choices.size()<=9&&
                std::any_of(s.choices.begin(),s.choices.end(),[](auto& o){return o.need.empty();}),"选项可能锁死 "+id);
            for(auto& o:s.choices) cond(o.need);
            if(s.op=="draft") ensure(!s.cards.empty()&&s.cards.size()<=8,"功法选择数量无效 "+id);
            if(s.op=="give") ensure(s.gold>=0&&s.gold<=1000000&&s.xp>=0&&s.xp<=1000000&&s.pills>=0&&s.pills<=999,"奖励数值无效 "+id);
            if(s.op=="shop") ensure(!s.goods.empty()&& &s==&e.steps.front(),"商店库存应置于组件首步 "+id);
            for(auto& g:s.goods) ensure(g.price>0 && g.count>0 && (g.id==-1 || (cards.count(g.id)&&g.id!=99)),"商店物品无效 "+id);
            for(int c:s.cards) ensure(cards.count(c)&&c!=99,"无效功法 "+to_string(c));
        }
    }
    for(auto& [id,r]:rooms) {
        cond(r.gate);
        ensure(validText(r.name)&&validText(r.intro)&&!r.name.empty(),"无效房间名称或说明 "+to_string(id));
        ensure(r.climate.empty()||r.climate=="风雪"||r.climate=="水下","未知环境 "+r.climate);
        ensure(r.chapter>=0 && r.chapter<=3,"房间章节错误 "+r.name);
        for(int i=0;i<4;++i) if(r.exits[i]!=-1)
            ensure(rooms.count(r.exits[i]) && rooms.at(r.exits[i]).exits[i^1]==id,"出口未连通 "+r.name);
    }
    for(auto& g:goals) {cond(g.need);ensure(events.count(g.target),"主线事件无效 "+g.target);}
    string issue=checkBindings();
    ensure(issue.empty(),issue);
}
} // namespace jz
