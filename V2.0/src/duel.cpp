#include "ui.hpp"

namespace jz {
// 每个字符的前景和背景分别承载上下两点。短版独立绘制，窄屏也保留整个轮廓。
void drawPortrait(Frame& f,const Portrait& art,int x,int y,int w,int h,bool small) {
    auto span=[](const vector<string>& lines) {
        size_t n=0;
        for(const auto& row:lines) n=std::max(n,row.size());
        return int(n);
    };
    auto fits=[&](const vector<string>& lines) {
        return !lines.empty() && int(lines.size())<=2*h && span(lines)<=w;
    };
    const auto& lines=small?art.small:fits(art.full)?art.full:fits(art.medium)?art.medium:art.small;
    int cols=span(lines),rows=(int(lines.size())+1)/2;
    if(w<cols || h<rows) return;
    x+=(w-cols)/2;y+=(h-rows)/2;
    auto ink=[&](int i,int j) {
        return i<int(lines.size()) && j<int(lines[i].size()) ? int(Ink.find(lines[i][j])) : int(Black);
    };
    for(int i=0;i<rows;++i) for(int j=0;j<cols;++j) {
        int a=ink(2*i,j),b=ink(2*i+1,j);
        if(a==Black && b==Black) continue;
        if(a==b) f.put(x+j,y+i,"█",a);
        else if(a==Black) f.put(x+j,y+i,"▄",b);
        else f.put(x+j,y+i,"▀",a,b);
    }
}
namespace {
struct Panel {
    Frame& f;
    int x,top,w,h;
    // 两侧文字各自垂直居中。体力和状态紧挨，身份与行动留出空行。
    int row(int i) const {
        int gap=h>=12?2:h>=9?1:0;
        int lines=6+2*gap;
        return top+(h-lines)/2+i+gap*((i>=1)+(i>=4));
    }
    void name(const string& role,const string& who,const string& label,int bg,int tint) const {
        int end=f.put(x,row(0)," "+role+" ",White,bg);
        end=f.put(end+2,row(0),who,White,Black,w-8);
        if(!label.empty()) f.put(end+2,row(0),label,tint,Black,x+w-end-2);
    }
    void health(int hp,int maxHP,int color,int atRisk) const {
        string value=to_string(hp)+"/"+to_string(maxHP);
        int y=row(1),n=w-8-std::max(10,width(value));
        auto length=[&](int amount) {
            if(amount>=maxHP) return n;
            if(amount<=0) return 0;
            return std::clamp((amount*n+maxHP/2)/maxHP,1,n-1);
        };
        int lit=length(hp),safe=length(hp-atRisk);
        // 斜纹仍然属于当前体力。小于一格的变化也标出，确切数值看行动行。
        if(atRisk>0 && safe==lit && lit>0) --safe;
        f.put(x,y,"体力",Silver);
        f.put(x+5,y,"[",Gray);
        for(int j=0;j<n;++j) {
            if(j<safe) f.put(x+6+j,y,"█",color);
            else if(j<lit) f.put(x+6+j,y,"░",Black,color==Red?Gold:Red);
            else f.put(x+6+j,y,"·",Gray);
        }
        f.put(x+6+n,y,"]",Gray);
        f.put(x+8+n,y,value,color);
    }
    void stats(int line,const vector<std::pair<string,int>>& data) const {
        int used=0;
        for(const auto& [key,n]:data) used+=width(key)+width(to_string(n));
        int gap=std::clamp((w-used-int(data.size()))/std::max(1,int(data.size())-1),1,4);
        int pos=x;
        for(const auto& [key,n]:data) {
            pos=f.put(pos,row(line),key,Silver,Black,x+w-pos);
            pos=f.put(pos+1,row(line),to_string(n),n?White:Gray,Black,x+w-pos-1)+gap;
        }
    }
    void text(int i,const string& msg,int color) const {
        f.put(x,row(i),msg,color,Black,w);
    }
};
void enemyPanel(Panel p,const Game& g,const Incoming& hit,int damage) {
    const auto& b=*g.battle;
    string tag;
    if(!g.event.empty()) {
        auto& kind=g.current().kind;
        if(kind=="elite" || kind=="boss") tag=kindLabel(kind);
        if(g.action().key=="arena") tag="问道台";
    }
    p.name("敌方",g.foe().name,tag,Maroon,Red);
    p.health(b.hp,b.maxHP,Red,damage);
    p.stats(2,{{"守势",b.armor},{"攻势",b.power+b.scale},{"卸力",b.weak}});
    auto m=g.intention();
    string intent=m.name;
    if(m.damage) intent+="  伤害 "+to_string(m.damage)+(m.hits>1?"×"+to_string(m.hits):"");
    if(m.block) intent+="  守势+"+to_string(m.block);
    if(m.power) intent+="  攻势+"+to_string(m.power);
    if(m.jam) intent+="  混乱+"+to_string(m.jam);
    p.text(4,"意图  "+intent,Gold);
    bool lethal=hit.total()>=g.p.hp;
    string hitText=hit.total()?"我方体力 -"+to_string(std::min(g.p.hp,hit.total())):
        m.damage?"我方可全部挡下":"我方不会受伤";
    if(lethal) hitText+="  危险！";
    if(hit.cold) hitText+="  含寒伤 "+to_string(hit.cold);
    if(hit.rebound>=b.hp) hitText+="  反震制敌";
    else if(hit.rebound && !lethal) hitText+="  反震 "+to_string(hit.rebound);
    p.text(5,"若收功  "+hitText,lethal?Red:hit.total()?White:Green);
}
void playerPanel(Panel p,const Game& g,const Incoming& hit,const Effect& eff,int damage) {
    const auto& b=*g.battle;
    auto root=rootOf(g.p.roll);
    bool lent=b.enemy=="flood" && g.p.has("bait");
    string rank=g.p.has("ascend")?"飞升":realm(g.p.level);
    p.name("我方",g.p.name,rank+"  "+(lent?"灵根已借出":root.name),Navy,Cyan);
    p.health(g.p.hp,g.p.maxHP(),Green,hit.total());
    int maxMP=g.p.maxMP(),y=p.row(2);
    int pos=p.f.put(p.x,y,"灵力  ",Silver);
    for(int i=0;i<std::min(maxMP,10);++i)
        pos=p.f.put(pos,y,i<b.mp?"◆ ":"◇ ",i<b.mp?Cyan:Gray);
    pos=p.f.put(pos+1,y,to_string(b.mp)+"/"+to_string(maxMP),Cyan);
    if(b.mp>maxMP) p.f.put(pos+2,y,"额外 +"+to_string(b.mp-maxMP),Gold,Black,p.x+p.w-pos-2);
    vector<std::pair<string,int>> status={{"守势",b.block},{"攻势",b.atk},{"免伤",b.wards}};
    if(b.thorn) status.emplace_back("反震",b.thorn);
    if(b.carry) status.emplace_back("蓄灵",b.carry);
    p.stats(3,status);
    string chain=b.last.empty()?"金 > 水 > 木 > 火 > 土 > 金   相生回灵 1":"上张属"+b.last;
    if(b.linked) chain+="  本回合已相生";
    else if(!b.last.empty()) {
        for(string el:{"金","木","水","火","土"}) if(generates(b.last,el)) chain+="  接"+el+"回灵 1";
    }
    p.text(4,chain,Cyan);
    if(std::none_of(b.hand.begin(),b.hand.end(),[&](int card){return g.effect(card).reason.empty();})) {
        p.text(5,"已无可出手牌，按 E 收功。",Gold);
        return;
    }
    if(!eff.reason.empty()) {p.text(5,eff.reason,Red);return;}
    string effect="出牌后  灵力 "+to_string(b.mp-eff.cost+eff.energy+int(eff.chain));
    if(eff.damage && eff.hits) {
        effect+=damage>=b.hp?"  可击败对手":damage?"  敌方体力 -"+to_string(damage):"  未破防";
    }
    if(eff.block) effect+="  守势 "+to_string(b.block+eff.block);
    if(eff.heal || eff.loss) effect+="  体力 "+to_string(std::min(g.p.maxHP(),g.p.hp+eff.heal-eff.loss));
    if(eff.power) effect+="  攻势 "+to_string(b.atk+eff.power);
    if(eff.wards) effect+="  免伤 "+to_string(b.wards+eff.wards);
    if(eff.weak) effect+="  卸力 "+to_string(b.weak+eff.weak);
    if(eff.thorn) effect+="  反震 "+to_string(b.thorn+eff.thorn);
    if(eff.carry) effect+="  蓄灵 "+to_string(b.carry+eff.carry);
    if(width(effect)>p.w) replaceAll(effect,"  "," ");
    if(width(effect)>p.w) replaceAll(effect,"敌方体力","敌血");
    if(width(effect)>p.w) replaceAll(effect,"出牌后 ","");
    p.text(5,effect,White);
}
void roundLine(Frame& f,const Game& g,int mid) {
    const auto& b=*g.battle;
    string line="  第 "+to_string(b.turn)+" 回合  ·  "+g.room().name;
    if(b.climate=="水下") line+="  ·  水下  闭气诀 "+to_string(b.played)+"/3";
    if(b.climate=="风雪") {
        line+="  ·  风雪  ";
        line+=b.warm?"余温 "+to_string(b.warm)+" 回合":b.diverse?"已御寒":"出两种主属性免寒伤";
    }
    f.horizontal(2,mid,f.w-4,'-',Gray);
    f.center(2,mid,f.w-4,line+"  ",b.climate=="水下"&&b.played>=3?Gold:Cyan);
}
void battleLog(Frame& f,const Game& g,const Layout& l) {
    const auto& b=*g.battle;
    int x=l.split+2,y=l.bottom+1,w=f.w-x-2;
    f.vertical(l.split,y,f.h-y-1,'|');
    string title="战报   牌堆 "+to_string(b.pile.size())+"  弃牌 "+to_string(b.discard.size());
    f.put(x,y++,title,Gold,Black,w);
    // 倒着找到本场遭遇，变化的窗口始终优先显示最新的出牌与承伤。
    vector<Log> lines;
    int rows=f.h-y-1;
    for(auto it=g.log.rbegin();it!=g.log.rend() && int(lines.size())<rows;++it) {
        auto parts=wrap(it->text,w);
        for(auto i=parts.rbegin();i!=parts.rend() && int(lines.size())<rows;++i) lines.push_back({*i,it->color});
        if(it->text.rfind("遭遇 ",0)==0) break;
    }
    for(auto it=lines.rbegin();it!=lines.rend();++it) f.put(x,y++,it->text,it->color,Black,w);
}
} // namespace

void drawCombat(Frame& f,const Game& g,const Layout& l,View v) {
    const int mid=l.bottom/2,artW=std::min(40,f.w-48),infoW=f.w-6-artW;
    const int upper=mid-1,lower=l.bottom-mid-1;
    drawPortrait(f,g.db.portrait(g.battle->enemy),f.w-1-artW,1,artW,upper);
    drawPortrait(f,g.db.portrait("player"),1,mid+1,artW,lower);
    const auto hit=g.forecast();
    int card=selectedCard(g,v.selected);
    const auto eff=card>=0?g.effect(card):Effect{};
    int damage=eff.reason.empty()?std::max(0,eff.damage*eff.hits-g.battle->armor):0;
    enemyPanel({f,3,1,infoW,upper},g,hit,damage);
    playerPanel({f,artW+3,mid+1,infoW,lower},g,hit,eff,damage);
    roundLine(f,g,mid);
    f.horizontal(1,l.bottom,f.w-2,'=',Silver);
    string last=g.event=="practice"?"B 停手":"F 服丹 ("+to_string(g.p.pills)+")";
    f.center(1,l.bottom,f.w-2,"  W S 选牌    回车 出牌    E 收功    "+last+"    J 回看  ",White);
    battleLog(f,g,l);
}
} // namespace jz
