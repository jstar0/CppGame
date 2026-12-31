#pragma once
#include "text.hpp"
#include <array>
#include <map>
#include <set>
#include <random>
#include <optional>

namespace jz {
using std::map;
using std::set;
constexpr int MapW=25, MapH=23, MaxHand=10, MinDeck=10, MaxDeck=30;
enum Color { Black, Navy, Forest, Teal, Maroon, Plum, Ochre, Silver, Gray, Blue, Green, Cyan, Red, Purple, Gold, White };
struct Log {string text; int color=Silver;};
struct Point {
    int x=0,y=0;
    bool operator==(Point o) const {return x==o.x && y==o.y;}
    bool valid() const {return x>=0 && x<MapW && y>=0 && y<MapH;}
};
struct Location {
    int room=14,x=12,y=20;
    Point xy() const {return {x,y};}
    bool operator==(Location o) const {return room==o.room && xy()==o.xy();}
    bool operator<(Location o) const {return std::tie(room,x,y)<std::tie(o.room,o.x,o.y);}
};
inline constexpr std::array<Point,4> Delta={{{0,-1},{0,1},{-1,0},{1,0}}};
inline const std::array<string,4> Directions={"北","南","西","东"};
struct Tile {int color=Silver,bg=Black; bool wall=false; string hint;};
struct Binding {int x=0,y=0; string event;};
struct Room {
    int id=0,chapter=0;
    string name,intro,climate,gate;
    std::array<int,4> exits{{-1,-1,-1,-1}};
    std::array<std::array<string,MapW>,MapH> tiles;
    vector<Binding> bindings;
};
struct Card {
    int id=0, cost=0, rarity=1;
    string name,element,rule,style,desc;
    int damage=0,hits=1,block=0,power=0,draw=0,heal=0,energy=0,weak=0;
    bool attack() const {return damage>0 || rule=="ox" || rule=="bash";}
    string primary() const {return glyphs(element).at(0);}
};
struct Move {
    string name;
    int damage=0,hits=1,block=0,power=0,jam=0;
};
struct Enemy {
    string id,name,loss;
    int hp=1,xp=0,gold=0;
    vector<Move> moves;
};
struct Option {string title,flag,need,hint;};
struct Goods {int id=0,price=0,count=0;};
struct Step {
    string op,key,need;
    int xp=0,gold=0,pills=0;
    Location to;
    vector<int> cards;
    vector<Option> choices;
    vector<Goods> goods;
};
struct Event {
    string id,label,kind,need,blocked,show;
    bool repeat=false;
    vector<Step> steps;
    int cells() const {return (width(label)+1)/2;}
};
struct Objective {string need,target,text;};
// 一格字符可显示上下两笔。两种尺寸都由美术表提供，缩小窗口时不裁切或缩放。
inline const string Ink=".bgcrpyskBGCRPYW";
struct Portrait {
    string label;
    bool back=false;
    vector<string> full,small,medium;
};
struct Catalog {
    map<int,Room> rooms;
    map<string,Tile> tiles;
    map<string,Event> events;
    map<string,vector<string>> stories;
    map<string,Enemy> enemies;
    map<string,Portrait> portraits;
    map<string,string> costumes;
    const Portrait& portrait(const string& actor) const {return portraits.at(costumes.at(actor));}
    map<int,Card> cards;
    vector<int> starter;
    vector<Objective> goals;
    vector<string> logo;
    string warning;
    void load(bool customized=true);
    void validate() const;
    string checkBindings() const;
    void saveBindings() const;
    bool floor(Location l) const;
    const Binding* object(Location l) const;
    std::optional<Location> locate(const string& event) const;
};
struct Root {
    string name,rule,element;
    int grade=0;
    bool sky=false,empty=false;
};
Root rootOf(int roll);
string lessonFor(int roll);
string realm(int level);
int threshold(int level);
int maxHealth(int level);
int maxEnergy(int level);
bool generates(const string& a,const string& b);
int elementColor(const string& element);
struct Player {
    string name="无名";
    int roll=2,level=1,xp=0,halfXP=0,hp=80,gold=0,pills=0,hpBonus=0,mpBonus=0;
    int wins=0,deaths=0,trial=0;
    Location pos;
    vector<int> deck,reserve;
    set<int> visited;
    set<string> flags;
    map<string,int> sold;
    int maxHP() const {return maxHealth(level)+hpBonus;}
    int maxMP() const {return maxEnergy(level)+mpBonus;}
    bool has(const string& s) const {return flags.count(s)>0;}
    bool meets(const string& condition) const;
};
struct Battle {
    string enemy,climate,last;
    int hp=0,maxHP=0,power=0,armor=0,weak=0,turn=0,mp=0,atk=0,block=0,played=0;
    int wards=0,warm=0,thorn=0,carry=0,scale=0;
    bool linked=false,diverse=false;
    vector<int> pile,hand,discard,spent;
};
// 一次敌方行动实际消耗的防御、伤害和反震。预告与收功共用同一次序。
struct Incoming {
    int wards=0,guard=0,damage=0,rebound=0,cold=0;
    int total() const {return damage+cold;}
};
struct Effect {
    int cost=0,damage=0,hits=1,block=0,power=0,draw=0,heal=0,energy=0,weak=0,loss=0;
    int discard=0,wards=0,thorn=0,carry=0,seek=0;
    bool chain=false,purge=false;
    string reason,rootBonus;
    string summary(int lineWidth=0) const;
};
enum class Mode { Explore, Story, Combat, Defeat, Choose, Draft, Shop, Finish };
struct Game {
    const Catalog& db;
    Player p;
    std::mt19937 rng;
    vector<Log> log;
    vector<string> seen;
    string event;
    int step=0,line=0;
    std::optional<Battle> battle;
    bool preview=false;
    explicit Game(const Catalog& d):db(d),rng(1) {}
    void start(string name,int roll,unsigned seed,int chapter=0,bool plea=true);
    void message(const string& s,int color=Silver);
    void gain(int xp,int gold=0,int pills=0);
    void learn(int id);
    bool transfer(bool fromReserve,int index);
    bool drink();
    void rest();
    const Room& room() const {return db.rooms.at(p.pos.room);}
    const Event& current() const {return db.events.at(event);}
    const Step& action() const {return current().steps.at(step);}
    Mode mode() const;
    string format(string s) const;
    string story() const;
    const Objective* goal() const;
    bool visible(const Event& e) const;
    const Event* here(Location pos) const;
    std::optional<Location> neighbour(Location at,int direction) const;
    vector<int> pathTo(const string& id,bool allRooms=true) const;
    string waypoint(const string& id) const;
    bool walk(int d);
    bool interact();
    bool trigger(const string& id);
    void enter(Location pos);
    void resolve();
    void advance(bool skip=false);
    bool choose(int index);
    bool canDefer() const;
    void defer();
    int remaining(int index) const;
    bool buy(int index);
    void beginBattle(const string& id);
    const Enemy& foe() const {return db.enemies.at(battle->enemy);}
    Move intention() const;
    Incoming forecast() const;
    int chill() const;
    void nextTurn();
    int draw(int n,bool seek=false);
    Effect effect(int cardId) const;
    bool play(int index);
    void endTurn();
    void won();
    void finishPractice(bool success);
    void recover(bool retry);
    void validate() const;
    void save(const string& path) const;
    void load(const string& path);
    void importOld(const string& path,string name,int roll,unsigned seed);
};
string readFile(const string& path,size_t limit=1024*1024);
void writeAtomic(const string& path,const string& bytes,bool backup=true);
bool fileExists(const string& path);
} // namespace jz
