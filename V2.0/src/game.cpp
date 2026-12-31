#include "game.hpp"
#include <queue>
#include <cmath>

namespace jz {
Root rootOf(int roll) {
    if(roll<1 || roll>100) throw std::invalid_argument("验灵点数须为 1 至 100");
    if(roll==1) return {"空灵根","修为折半，所有功法少耗 1 灵力，最低 0。","",0,false,true};
    if(roll<=49) return {"废灵根","没有先天加成。五行相生依旧能回灵，照样可以渡劫。","",0,false,false};
    if(roll==100) return {"极品天灵根","每击伤害、守势、治疗各加 5，抽牌加 3，攻势翻倍。","",0,true,false};
    const string elements[]={"金","木","水","火","土"};
    const string first[]={"获得的攻势变为三倍","回复量加 10","额外抽 6 张","基础伤害翻倍","守势加 10"};
    const string second[]={"获得的攻势翻倍","回复量加 5","额外抽 3 张","每击伤害加 5","守势加 5"};
    int ix=roll>=95?roll-95:(roll-50)/9;
    string el=elements[ix];
    return {(roll>=95?"一品":"二品")+el+"灵根",el+"系功法"+(roll>=95?first[ix]:second[ix])+"。",el,roll>=95?1:2,false,false};
}
string lessonFor(int roll) {
    auto r=rootOf(roll);
    if(r.empty) return "别人一口气打三张，你能把手里的全打光。可别光顾着快，先打铸铁，再出烈焰斩。";
    if(r.sky) return "人家说你是天纵奇才。那我问你，先打铸铁再放烈焰连弹，多出来的攻势到底算几回？四回！";
    if(r.element=="金") return string("你使一回铸铁，攻势就添")+(r.grade==1?"三":"两")+
        "点。再使烈焰连弹，四弹合起来便多打"+(r.grade==1?"十二":"八")+"点。先磨刀，后砍柴，懂了罢？";
    if(r.element=="木") return "挨了打再用生生不息，别刚上来就给自己治伤。治好了接烈焰斩，木生火。";
    if(r.element=="水") return "铸铁属金，打完接行云流水。手上最多十张牌，空几个位置再抽。";
    if(r.element=="火") return r.grade==1?"烈焰斩的六分力到了你手里便是十二分。记住，翻倍的是招式本身。":"烈焰连弹分四下打。你每下多打五分，四下可就是二十分。";
    if(r.element=="土") return string("旁人的土阵壁只能挡四点，你这一堵能挡")+(r.grade==1?"十四":"九")+
        "点。先使烈焰斩，再起土阵壁，火生土，还能回一点灵力。";
    return "那石头测的是灵根，又没测你肯不肯学。铸铁、行云流水、生生不息、烈焰斩，四张牌，三点灵力就够了。";
}
string realm(int level) {
    static const string names[]={"炼气","筑基","结丹","元婴","化神","炼虚","合体","大乘","渡劫","渡劫圆满","天劫临身"};
    return names[std::clamp(level/10,0,10)];
}
int threshold(int level) {return level>=100?0:10*level+(level<10?0:level*level/5);}
int maxHealth(int level) {return 80+5*(level-1)+5*std::max(0,level-29);}
int maxEnergy(int level) {return 3+std::min(4,level/20);}
int elementColor(const string& e) {
    if(e=="木") return Green;
    if(e=="火") return Red;
    if(e=="水") return Cyan;
    if(e=="金") return Gold;
    if(e=="土") return Ochre;
    return Gray;
}
bool generates(const string& a,const string& b) {
    return !a.empty() && !b.empty() && string("金水木火土金").find(a+b)!=string::npos;
}
bool Player::meets(const string& condition) const {
    // 空格表示“且”，斜线分隔可选项，感叹号表示尚未完成。
    for(auto& clause:split(condition,' ')) {
        if(clause.empty()) continue;
        bool ok=false;
        for(auto& f:split(clause,'/')) {
            if(!f.empty() && (f[0]=='!'?!has(f.substr(1)):has(f))) ok=true;
        }
        if(!ok) return false;
    }
    return true;
}
void Game::start(string name,int roll,unsigned seed,int chapter,bool plea) {
    if(chapter<0||chapter>3) throw std::invalid_argument("章节不存在。");
    if(!validName(name)) throw std::invalid_argument("请用汉字、字母或数字取名，最长六个汉字。");
    auto root=rootOf(roll);
    p=Player{}; rng.seed(seed); event.clear(); step=line=0; battle.reset();
    log.clear(); seen.clear(); preview=chapter>0;
    p.name=name; p.roll=roll; p.deck=db.starter;
    p.flags.insert(roll==1?"empty":roll<50?"plain":roll==100?"sky":"five");
    if(!root.element.empty()) p.flags.insert(root.element);
    if(chapter>=1) {
        p.flags.insert("master");
        p.pos={0,12,19};
    }
    if(chapter>=2) {
        p.flags.insert({"yu","door","night","zhuo","leaveSouth","poison"});
        p.level=11; p.gold=160; p.pills=2;
        for(int c:{8,10,14,16,26}) p.deck.push_back(c);
        p.pos={20,12,20};
    }
    if(chapter>=3) {
        p.flags.insert({"porter","board","doctor","storm","shrimp","crab","dragon","north",plea?"plea":"charge"});
        p.level=21; p.gold=270; p.pills=3;
        for(int c:{9,12,20,33,36}) p.deck.push_back(c);
        p.pos={30,12,20};
    }
    p.hp=p.maxHP();
    message(name+" · "+root.name,Gold);
    message(root.rule,Green);
    if(preview) message("独立试章，不覆盖正篇存档。",Purple);
    enter(p.pos);
    message("WASD 走格，走到人或物上就能交互。");
    message("G 寻路，H 帮助，斜杠输入指令。",Cyan);
}
void Game::message(const string& s,int color) {
    log.push_back({s,color});
    if(log.size()>128) log.erase(log.begin(),log.begin()+16);
}
void Game::gain(int xp,int gold,int pills) {
    if(p.roll==1) {
        int halves=xp+p.halfXP;
        p.halfXP=halves%2;
        xp=halves/2;
    }
    p.gold=std::min(9999999,p.gold+gold);
    p.pills=std::min(999,p.pills+pills);
    if(p.level==100) xp=0;
    string info;
    if(xp>0) info+="修为 +"+to_string(xp)+"  ";
    if(gold>0) info+="灵石 +"+to_string(gold)+"  ";
    if(pills>0) info+="回春丹 +"+to_string(pills);
    if(!info.empty()) message(info,Gold);
    p.xp+=xp;
    int prev=p.level,oldHP=p.maxHP();
    while(p.level<100 && p.xp>=threshold(p.level)) {
        p.xp-=threshold(p.level);
        p.level++;
    }
    if(p.level==100) p.xp=0;
    if(p.level>prev) {
        p.hp+=p.maxHP()-oldHP;
        message("升至 "+to_string(p.level)+" 级，体力上限 +"+to_string(p.maxHP()-oldHP),Green);
        if(realm(prev)!=realm(p.level)) {
            p.hp=p.maxHP();
            message("破境！"+realm(p.level)+"，气血回满。",Purple);
            if(maxEnergy(p.level)>maxEnergy(prev)) message("每回合灵力 +1",Cyan);
        }
    }
}
void Game::learn(int id) {
    bool stash=p.deck.size()>=MaxDeck;
    (stash?p.reserve:p.deck).push_back(id);
    message("习得《"+db.cards.at(id).name+"》"+(stash?"，已存入书匣。":"，已入牌组。"),Green);
}
bool Game::transfer(bool fromReserve,int index) {
    if(mode()!=Mode::Explore) return false;
    auto& src=fromReserve?p.reserve:p.deck;
    if(index<0 || index>=int(src.size())) return false;
    if(fromReserve && p.deck.size()>=MaxDeck) { message("牌组最多 30 张。",Red); return false; }
    if(!fromReserve) {
        if(p.deck.size()<=MinDeck) {message("至少保留 10 张功法。",Red); return false;}
        int attacks=0;
        for(int i=0;i<int(p.deck.size());++i) if(i!=index && db.cards.at(p.deck[i]).attack()) ++attacks;
        if(attacks<2) {message("至少保留两张攻击功法。",Red); return false;}
    }
    (fromReserve?p.deck:p.reserve).push_back(src[index]);
    message(db.cards.at(src[index]).name+(fromReserve?" 已入牌组。":" 收入书匣。"),Cyan);
    src.erase(src.begin()+index);
    return true;
}
bool Game::drink() {
    if(mode()!=Mode::Explore && mode()!=Mode::Combat) return false;
    if(!p.pills) { message("身上没有回春丹。",Red); return false; }
    if(p.hp==p.maxHP()) {message("气血充盈，省着点儿用。");return false;}
    --p.pills;
    int add=std::min(p.maxHP()-p.hp,p.maxHP()/3);
    p.hp+=add;
    message("服下回春丹，体力 +"+to_string(add),Green);
    return true;
}
void Game::rest() {
    p.hp=p.maxHP();
    message("调息完毕，体力已满。",Green);
}
Mode Game::mode() const {
    if(event.empty()) return Mode::Explore;
    if(battle) return p.hp==0?Mode::Defeat:Mode::Combat;
    auto& s=action();
    if(s.op=="say") return Mode::Story;
    if(s.op=="pick") return Mode::Choose;
    if(s.op=="draft") return Mode::Draft;
    if(s.op=="shop") return Mode::Shop;
    if(s.op=="end") return Mode::Finish;
    throw std::logic_error("未完成事件 "+event);
}
string Game::format(string s) const {
    const auto root=rootOf(p.roll);
    replaceAll(s,"{名}",p.name);
    replaceAll(s,"{灵根}",root.name);
    replaceAll(s,"{根效}",root.rule);
    if(s.find("{根诀}")!=string::npos) replaceAll(s,"{根诀}",lessonFor(p.roll));
    replaceAll(s,"{境界}",p.has("ascend")?"飞升":realm(p.level));
    replaceAll(s,"{求情}",p.has("plea")?"替白龙求情":"细数白龙的罪行");
    replaceAll(s,"{次数}",to_string(p.trial));
    return s;
}
string Game::story() const { return format(db.stories.at(action().key).at(line)); }
const Objective* Game::goal() const {
    for(auto& goal:db.goals) if(p.meets(goal.need)) return &goal;
    return nullptr;
}
bool Game::visible(const Event& e) const {
    return (e.repeat || !p.has(e.id)) && p.meets(e.show);
}
const Event* Game::here(Location l) const {
    auto obj=db.object(l);
    if(!obj) return nullptr;
    auto& e=db.events.at(obj->event);
    return visible(e)?&e:nullptr;
}
std::optional<Location> Game::neighbour(Location at,int d) const {
    if(d<0||d>3) return {};
    Location next{at.room,at.x+Delta[d].x,at.y+Delta[d].y};
    if(next.xy().valid()) return db.floor(next)?std::optional<Location>(next):std::nullopt;
    if(!p.meets(db.rooms.at(at.room).gate)) return {};
    int target=db.rooms.at(at.room).exits.at(d);
    if(target<0) return {};
    next.room=target;
    next.x=(next.x+MapW)%MapW; next.y=(next.y+MapH)%MapH;
    // 门洞宽窄不同时，在对面边缘寻找最近的落脚处，不能穿墙。
    for(int offset=0;offset<std::max(MapW,MapH);++offset) for(int sign:{1,-1}) {
        Location t=next;
        (d<2?t.x:t.y)+=sign*offset;
        if(db.floor(t) && !here(t)) return t;
    }
    return {};
}
vector<int> Game::pathTo(const string& id,bool allRooms) const {
    std::queue<Location> todo;
    std::map<Location,std::pair<Location,int>> prev;
    todo.push(p.pos); prev[p.pos]={p.pos,-1};
    while(!todo.empty()) {
        auto cur=todo.front(); todo.pop();
        auto obj=here(cur);
        if(obj && obj->id==id) {
            vector<int> result;
            while(!(cur==p.pos)) {
                auto& it=prev.at(cur);
                result.push_back(it.second); cur=it.first;
            }
            std::reverse(result.begin(),result.end());
            return result;
        }
        if(obj && !(cur==p.pos)) continue;
        for(int d=0;d<4;++d) {
            auto next=neighbour(cur,d);
            if(!next || (!allRooms && next->room!=p.pos.room) || prev.count(*next)) continue;
            prev[*next]={cur,d}; todo.push(*next);
        }
    }
    return {};
}
void Game::enter(Location pos) {
    if(!db.floor(pos)) throw std::logic_error("无法落脚的传送位置");
    p.pos=pos;
    p.visited.insert(pos.room);
    message("进入房间 "+room().name,Red);
    message(room().intro);
}
// 只把常驻楼梯视作可寻路的传送点。不会自动替玩家打怪或选分支。
string Game::waypoint(const string& id) const {
    auto target=db.locate(id);
    if(!target) return "";
    std::queue<std::pair<int,string>> q;
    set<int> visited;
    q.push({p.pos.room,""}); visited.insert(p.pos.room);
    while(!q.empty()) {
        auto [cur,via]=q.front(); q.pop();
        if(cur==target->room) return via.empty()?id:via;
        auto& r=db.rooms.at(cur);
        if(p.meets(r.gate)) for(int adj:r.exits)
            if(adj>=0 && visited.insert(adj).second) q.push({adj,via});
        for(auto& obj:r.bindings) {
            const auto& portal=db.events.at(obj.event);
            if(portal.kind!="door"||!portal.repeat||!visible(portal)) continue;
            for(auto& s:portal.steps) if(s.op=="move" && visited.insert(s.to.room).second)
                q.push({s.to.room,via.empty()?obj.event:via});
        }
    }
    return "";
}
bool Game::walk(int d) {
    if(mode()!=Mode::Explore || d<0 || d>3) return false;
    auto next=neighbour(p.pos,d);
    if(!next) {
        auto v=Delta[d]; Point z{p.pos.x+v.x,p.pos.y+v.y};
        string hint=z.valid()?db.tiles.at(room().tiles[z.y][z.x]).hint:
            (!p.meets(room().gate) && goal()?goal()->text:"这边没有路。");
        if(!hint.empty() && (log.empty()||log.back().text!=hint)) message(hint);
        return false;
    }
    if(next->room!=p.pos.room) enter(*next);
    else if(auto obj=here(*next)) {
        // 战败或未达到条件时仍在原地，不能从关卡守卫身上走过去。
        if(!obj->repeat) return trigger(obj->id);
        p.pos=*next;
        return trigger(obj->id);
    } else p.pos=*next;
    return true;
}
bool Game::interact() {
    if(mode()!=Mode::Explore) return false;
    if(auto obj=here(p.pos)) return trigger(obj->id);
    for(auto delta:Delta) {
        Location l{p.pos.room,p.pos.x+delta.x,p.pos.y+delta.y};
        if(auto obj=here(l)) return trigger(obj->id);
    }
    message(room().intro);
    return false;
}
bool Game::trigger(const string& id) {
    if(!event.empty()) return false;
    auto& e=db.events.at(id);
    if(!visible(e)) return false;
    if(!p.meets(e.need)) { message(e.blocked,Gold); return false; }
    event=id; step=line=0;
    if(id=="keeper"&&p.flags.erase("deferred")) {
        while(step<int(e.steps.size())&&e.steps[step].op!="pick") ++step;
        if(step>0&&step<int(e.steps.size())) --step;
        else step=0;
    }
    resolve();
    return true;
}
void Game::resolve() {
    while(!event.empty() && !battle) {
        if(step==int(current().steps.size())) {
            if(!current().repeat) p.flags.insert(event);
            event.clear(); step=line=0;
            return;
        }
        auto& s=action();
        if(!p.meets(s.need)) {++step; continue;}
        if(s.op=="say") {
            if(std::find(seen.begin(),seen.end(),s.key)==seen.end()) seen.push_back(s.key);
            return;
        }
        if(s.op=="fight") {
            string who=s.key;
            if(who=="arena") {
                static const vector<string> trials={"shadow","heart","blade","snowMirror","seaMirror"};
                who=p.level>=100 && !p.has("ascend")?"heaven":trials[p.trial%trials.size()];
            }
            beginBattle(who); return;
        }
        if(s.op=="pick"||s.op=="draft"||s.op=="shop"||s.op=="end") return;
        if(s.op=="rest") rest();
        else if(s.op=="give") {
            gain(s.xp,s.gold,s.pills);
            for(int c:s.cards) learn(c);
        } else if(s.op=="flag") p.flags.insert(s.key);
        else if(s.op=="move") enter(s.to);
        else throw std::logic_error("未知事件动作 "+s.op);
        ++step;
    }
}
void Game::advance(bool skip) {
    auto m=mode();
    if(m==Mode::Story) {
        if(!skip && ++line<int(db.stories.at(action().key).size())) return;
    } else if(m!=Mode::Shop && m!=Mode::Finish) return;
    ++step; line=0; resolve();
}
bool Game::canDefer() const {
    return event=="keeper" && mode()==Mode::Choose && action().choices.front().flag=="bait";
}
void Game::defer() {
    if(!canDefer()) return;
    p.flags.insert("deferred");
    event.clear();step=line=0;
    message("沈停舟：去罢，这里我再守一阵。",Cyan);
}
bool Game::choose(int index) {
    auto m=mode();
    if(m==Mode::Choose) {
        if(index<0 || index>=int(action().choices.size())) return false;
        auto& opt=action().choices[index];
        if(!p.meets(opt.need)) {message(opt.hint,Gold);return false;}
        for(auto& other:action().choices) p.flags.erase(other.flag);
        p.flags.insert(opt.flag);
        message("你选择了"+opt.title,Cyan);
    } else if(m==Mode::Draft) {
        if(index<0 || index>int(action().cards.size())) return false;
        if(index<int(action().cards.size())) learn(action().cards[index]);
        else gain(0,20);
    } else return false;
    ++step; line=0; resolve(); return true;
}
int Game::remaining(int i) const {
    auto it=p.sold.find(event+"."+to_string(i));
    return action().goods.at(i).count-(it==p.sold.end()?0:it->second);
}
bool Game::buy(int i) {
    if(mode()!=Mode::Shop || i<0 || i>=int(action().goods.size())) return false;
    auto& g=action().goods[i];
    if(remaining(i)<=0) {message("这件已经售罄。",Gray);return false;}
    if(p.gold<g.price) {message("灵石不足。",Red);return false;}
    if(g.id==-1 && p.pills>=999) {message("丹药袋已满。");return false;}
    p.gold-=g.price; ++p.sold[event+"."+to_string(i)];
    if(g.id==-1) gain(0,0,1);
    else learn(g.id);
    return true;
}
} // namespace jz
