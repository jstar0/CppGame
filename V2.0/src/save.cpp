#include "game.hpp"
#include <json.hpp>
#include <cstdint>
#include <array>
#include <fstream>
#include <cstdio>
#include <climits>
#include <cerrno>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <direct.h>
#else
#include <sys/stat.h>
#endif

namespace jz {
using json=nlohmann::json;
namespace {
void require(bool ok,const string& why) {
    if(!ok) throw std::runtime_error(why);
}
void range(int n,int lo,int hi,const string& key) {
    require(n>=lo && n<=hi,"存档数值不正确 "+key);
}
bool replaceFile(const string& from,const string& to) {
#ifdef _WIN32
    return MoveFileExA(from.c_str(),to.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
#else
    return std::rename(from.c_str(),to.c_str())==0;
#endif
}
void writeTemp(const string& path,const string& data) {
    std::ofstream out(path,std::ios::binary|std::ios::trunc);
    require(bool(out),"无法创建 "+path+"，请确认目录可写。");
    out.write(data.data(),std::streamsize(data.size()));
    out.close();
    require(bool(out),"写入失败，旧存档仍保留。");
}
}
bool fileExists(const string& path) {
    return std::ifstream(path,std::ios::binary).good();
}
string readFile(const string& path,size_t limit) {
    std::ifstream f(path,std::ios::binary|std::ios::ate);
    require(bool(f),"无法打开 "+path);
    auto n=f.tellg();
    require(n>=0 && size_t(n)<=limit,"文件大小异常 "+path);
    string data(size_t(n),'\0');
    f.seekg(0);
    if(n>0) f.read(data.data(),n);
    require(bool(f),"读取失败 "+path);
    if(data.compare(0,3,"\xef\xbb\xbf")==0) data.erase(0,3);
    return data;
}
void writeAtomic(const string& path,const string& bytes,bool backup) {
    if(path.rfind("save/",0)==0) {
#ifdef _WIN32
        int status=_mkdir("save");
#else
        int status=mkdir("save",0755);
#endif
        require(status==0 || errno==EEXIST,"存档目录无法创建。");
    }
    string tmp=path+".tmp";
    writeTemp(tmp,bytes);
    if(backup && fileExists(path)) {
        string old=readFile(path);
        // 上一份写坏的 JSON 不应挤掉可用的备份。
        if(json::accept(old)) {
            writeTemp(path+".bak.tmp",old);
            require(replaceFile(path+".bak.tmp",path+".bak"),"备份失败，原文件未动。");
        }
    }
    require(replaceFile(tmp,path),"保存失败，原文件未动。");
}

// 不持久化指针或对象内存。房间、事件、卡牌使用稳定编号。
void to_json(json& j,const Location& l) { j=json::array({l.room,l.x,l.y}); }
void from_json(const json& j,Location& l) { l={j.at(0),j.at(1),j.at(2)}; }
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Log,text,color)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Player,name,roll,level,xp,halfXP,hp,gold,pills,hpBonus,mpBonus,
                                  wins,deaths,trial,pos,deck,reserve,visited,flags,sold)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Battle,enemy,climate,last,hp,maxHP,power,armor,weak,turn,mp,atk,block,
                                  played,wards,warm,thorn,carry,scale,linked,diverse,pile,hand,discard,spent)
void Game::validate() const {
    require(validName(p.name),"玩家姓名无效");
    range(p.roll,1,100,"灵根");range(p.level,1,100,"境界");
    auto root=rootOf(p.roll);
    require(p.has("sky")==root.sky&&p.has("empty")==root.empty&&p.has("five")==bool(root.grade)&&
            p.has("plain")==(!root.sky&&!root.empty&&!root.grade),"验灵点数与灵根不符");
    for(string el:{"金","木","水","火","土"}) require(p.has(el)==(el==root.element),"灵根属性不符");
    require(!(p.has("plea")&&p.has("charge"))&&!(p.has("bait")&&p.has("channel"))&&
            !(p.has("timed")&&p.has("hasty")),"剧情选项互相冲突");
    require(!p.has("dragon")||p.has("plea")||p.has("charge"),"缺少白龙案的证词");
    require(!p.has("complete")||p.has("bait")||p.has("channel"),"缺少闸心的抉择");
    require(!p.has("ascend")||(p.level==100&&p.has("complete")),"渡劫进度异常");
    range(p.hpBonus,0,2000,"体力修正");range(p.mpBonus,0,20,"灵力修正");
    range(p.hp,battle?0:1,p.maxHP(),"体力");range(p.xp,0,std::max(0,threshold(p.level)-1),"修为");
    range(p.halfXP,0,1,"半点修为");range(p.gold,0,9999999,"灵石");range(p.pills,0,999,"回春丹");
    range(p.wins,0,10000000,"胜场");range(p.deaths,0,10000000,"败场");range(p.trial,0,p.wins,"问道台");
    require(db.floor(p.pos) && p.visited.count(p.pos.room),"存档落脚点无效");
    for(int room:p.visited) require(db.rooms.count(room),"存档房间已不存在");
    for(auto& row:log) {
        range(row.color,0,15,"颜色");
        require(validText(row.text)&&row.text.size()<=2048,"消息记录无效");
    }
    for(auto& key:seen) require(db.stories.count(key),"存档剧情已不存在");
    require(p.deck.size()>=MinDeck&&p.deck.size()<=MaxDeck&&p.reserve.size()<=10000,"牌组大小异常");
    int attacks=0;
    for(int id:p.deck) {
        require(db.cards.count(id)&&id!=99,"牌组里有未知功法");
        if(db.cards.at(id).attack()) ++attacks;
    }
    require(attacks>=2,"缺少攻击功法");
    for(int id:p.reserve) require(id!=99 && db.cards.count(id),"书匣中有未知功法");
    for(auto& [id,count]:p.sold) {
        auto pos=id.find_last_of('.');
        require(pos!=string::npos && db.events.count(id.substr(0,pos)),"店铺编号错误");
        auto& e=db.events.at(id.substr(0,pos));
        int index=std::stoi(id.substr(pos+1));
        require(index>=0 && id==e.id+"."+to_string(index) && index<int(e.steps.front().goods.size()),"商品编号错误");
        range(count,0,e.steps.front().goods.at(index).count,"库存");
    }
    if(event.empty()) {
        require(step==0&&line==0&&!battle,"存档事件未收尾");
        return;
    }
    require(db.events.count(event),"存档事件已不存在");
    range(step,0,int(current().steps.size())-1,"演出步骤");
    auto& s=action();
    require(p.meets(s.need),"存档与剧情条件不匹配");
    if(s.op=="say") range(line,0,int(db.stories.at(s.key).size())-1,"对白位置");
    else require(line==0,"对白游标异常");
    require((s.op=="fight")==bool(battle),"战斗状态异常");
    if(battle) {
        auto& b=*battle;
        require(db.enemies.count(b.enemy) && (s.key==b.enemy || s.key=="arena"),"未知敌人");
        require(b.climate!="水下"||b.played<=3,"水下出牌超过上限");
        require((b.played==0)==b.last.empty(),"上张功法属性与出牌数不符");
        range(b.maxHP,1,1000000,"敌人体力上限");range(b.hp,1,b.maxHP,"敌人体力");
        range(b.turn,1,10000000,"回合");
        for(int v:{b.mp,b.atk,b.block,b.weak,b.power,b.armor,b.played,b.wards,b.warm,b.thorn,b.carry,b.scale})
            range(v,0,10000000,"战斗数值");
        require(b.hand.size()<=MaxHand && b.played<=MaxDeck,"手牌数量错误");
        vector<int> actual,expected=p.deck;
        for(auto list:{&b.hand,&b.pile,&b.discard,&b.spent}) for(int id:*list)
            if(id!=99) actual.push_back(id);
        std::sort(actual.begin(),actual.end());std::sort(expected.begin(),expected.end());
        require(actual==expected,"战斗卡牌数量不守恒");
        require((b.last.empty()|| (width(b.last)==2&&string("金水木火土").find(b.last)!=string::npos))&&
                (b.climate.empty()||b.climate=="水下"||b.climate=="风雪"),"战斗环境不正确");
    }
    (void)mode();
}
void Game::save(const string& path) const {
    validate();
    std::ostringstream engine; engine<<rng;
    json j={{"version",2},{"player",p},{"rng",engine.str()},{"event",event},{"step",step},{"line",line},
            {"preview",preview},{"log",log},{"seen",seen}};
    if(battle) j["battle"]=*battle;
    bool backup=fileExists(path);
    if(backup) {
        // 语法正确的残档也不能覆盖上一次能读的备份。
        try { Game previous(db); previous.load(path); }
        catch(const std::exception&) {backup=false;}
    }
    writeAtomic(path,j.dump()+"\n",backup);
}
void Game::load(const string& path) {
    Game fresh(db);
    try {
        auto j=json::parse(readFile(path));
        require(j.at("version")==2,"存档版本不匹配");
        // JSON 过大的整数禁止静默窄化。
        std::function<void(const json&)> checkNumber=[&](const json& v) {
            if(v.is_number()) require(v.is_number_integer() && v.get<double>()>=INT_MIN && v.get<double>()<=INT_MAX,"存档数字超界");
            else if(v.is_structured()) for(auto& item:v) checkNumber(item);
        };
        checkNumber(j);
        fresh.p=j.at("player").get<Player>();
        fresh.event=j.at("event").get<string>(); fresh.step=j.at("step");fresh.line=j.at("line");
        fresh.preview=j.at("preview");
        fresh.log=j.at("log").get<vector<Log>>();
        fresh.seen=j.at("seen").get<vector<string>>();
        if(j.contains("battle")) fresh.battle=j.at("battle").get<Battle>();
        std::istringstream engine(j.at("rng").get<string>());
        require(bool(engine>>fresh.rng),"无法复原洗牌状态");
        fresh.validate();
    } catch(const json::exception&) {
        throw std::runtime_error("存档内容不完整，请尝试上一份备份。");
    }
    p=std::move(fresh.p); event=std::move(fresh.event); step=fresh.step; line=fresh.line;
    preview=fresh.preview; log=std::move(fresh.log); seen=std::move(fresh.seen);
    battle=std::move(fresh.battle); rng=fresh.rng;
}

void Game::importOld(const string& path,string name,int roll,unsigned seed) {
    // V1.0 以 Windows 文本模式写入二进制 int，十进制的 10 可能多出一个 CR。
    string raw=readFile(path,8192),normalized=raw;
    replaceAll(normalized,"\r\n","\n");
    const string* bytes=nullptr;
    auto number=[](const string& s,int i) {
        size_t n=size_t(i)*4;
        uint32_t v=0;
        for(int j=0;j<4;++j) v|=uint32_t(static_cast<unsigned char>(s.at(n+j)))<<(j*8);
        return int32_t(v);
    };
    for(auto candidate:{&raw,&normalized}) {
        if(candidate->size()<44 || candidate->size()%4) continue;
        int count=number(*candidate,7);
        if(count>=1&&count<=1000&&candidate->size()==size_t(11+count)*4) {bytes=candidate;break;}
    }
    require(bytes,"旧档长度不正确。");
    auto get=[&](int i){return number(*bytes,i);};
    int count=get(7),room=get(10+count);
    if(room==12||room==13) room-=12;
    require(room==14 || (room>=0&&room<=11),"旧档房间编号不正确");
    range(get(1),1,2000,"旧档体力");range(get(2),1,20,"旧档灵力");
    range(get(6),1,100,"旧档等级"); range(get(9+count),0,22,"旧档纵坐标");range(get(8+count),0,48,"旧档横坐标");
    Game fresh(db); fresh.start(name,roll,seed);
    auto& q=fresh.p;
    q.level=get(6);q.hpBonus=std::max(0,get(1)-q.maxHP());q.mpBonus=std::max(0,get(2)-q.maxMP());
    q.hp=std::clamp(get(0),1,q.maxHP());q.gold=std::clamp(get(3),0,9999999);
    q.xp=std::clamp(get(5),0,std::max(0,threshold(q.level)-1));
    q.deck.clear();
    for(int i=0;i<count;++i) {
        int id=get(8+i);
        if(id==66 || id==99) continue;
        require(id>=0 && id<30 && db.cards.count(id),"旧档含未知功法");
        (q.deck.size()<MaxDeck?q.deck:q.reserve).push_back(id);
    }
    while(q.deck.size()<MinDeck) q.deck.push_back(0);
    auto enough=[&]{return std::count_if(q.deck.begin(),q.deck.end(),[&](int id){return db.cards.at(id).attack();})>=2;};
    while(!enough()) {
        if(q.deck.size()==MaxDeck) {q.reserve.push_back(q.deck.front());q.deck.erase(q.deck.begin());}
        q.deck.push_back(0);
    }
    if(room!=14) q.flags.insert("master");
    if(room!=14 && room!=0) q.flags.insert("yu");
    if(room!=14 && room!=0 && (room!=4||get(9+count)>14)) q.flags.insert("door");
    Location dest{room,get(8+count)/2,get(9+count)};
    if(!db.floor(dest) || db.object(dest)) {
        int best=1000;
        for(int y=0;y<MapH;++y) for(int x=0;x<MapW;++x) {
            Location c{room,x,y};
            int d=std::abs(x-get(8+count)/2)+std::abs(y-get(9+count));
            if(d<best && db.floor(c) && !db.object(c)) {dest=c;best=d;}
        }
    }
    fresh.enter(dest);
    fresh.validate();
    p=std::move(q);rng=fresh.rng;event.clear();battle.reset();line=step=0;
    preview=false;log=std::move(fresh.log);seen.clear();
    message("旧档已导入。V1.0 未保存地图事件，按落脚房间恢复。",Gold);
}
} // namespace jz
