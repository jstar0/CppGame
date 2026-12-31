#include "game.hpp"

namespace jz {
string Effect::summary(int lineWidth) const {
    string s;
    int used=0;
    auto part=[&](const string& a) {
        int n=width(a);
        if(used && lineWidth>0 && used+2+n>lineWidth) {s+='\n';used=0;}
        if(used) {s+="  ";used+=2;}
        s+=a;used+=n;
    };
    if(loss) part("耗血"+to_string(loss));
    if(damage>0 && hits>0) part("伤"+to_string(damage)+(hits>1?"x"+to_string(hits):""));
    if(block) part("守+"+to_string(block));
    if(power) part("攻势+"+to_string(power));
    if(heal) part("疗"+to_string(heal));
    if(draw) part("抽"+to_string(draw));
    if(energy) part("回灵"+to_string(energy));
    if(weak) part("减伤"+to_string(weak)+"/击");
    if(wards) part("免伤"+to_string(wards)+"次");
    if(thorn) part("反震"+to_string(thorn)+"/击");
    if(carry) part("下回合灵+"+to_string(carry));
    if(seek) part("寻攻牌"+to_string(seek));
    if(purge) part("清混乱");
    if(discard) part("弃"+to_string(discard));
    if(chain) part("相生回灵1");
    return s.empty()?"此时无收益":s;
}
void Game::beginBattle(const string& id) {
    const auto& enemy=db.enemies.at(id);
    battle.emplace();
    auto& b=*battle;
    b.enemy=id; b.climate=room().climate;
    b.maxHP=enemy.hp;
    if(action().key=="arena") {
        b.scale=p.level/6;
        b.maxHP+=p.level*5;
        b.climate=id=="seaMirror"?"水下":id=="snowMirror"?"风雪":"";
    }
    b.hp=b.maxHP;
    b.pile=p.deck;
    std::shuffle(b.pile.begin(),b.pile.end(),rng);
    if(p.has("ginger") && b.climate=="风雪") b.warm=2;
    if(id=="flood" && p.has("channel") && p.has("timed")) b.warm+=2;
    message("遭遇 "+enemy.name,Red);
    if(b.climate=="水下") message("闭气诀：每回合至多打出三张牌。",Cyan);
    if(b.climate=="风雪") message("风雪：本回合打出两种主属性可御寒。",Cyan);
    nextTurn();
}
Move Game::intention() const {
    auto& b=*battle;
    auto& list=foe().moves;
    Move intent=list.at((b.turn-1)%list.size());
    if(intent.damage>0) intent.damage=std::max(0,intent.damage+b.power+b.scale-b.weak);
    return intent;
}
int Game::chill() const {
    auto& b=*battle;
    return b.climate=="风雪" && !b.diverse && !b.warm ? 6:0;
}
void Game::nextTurn() {
    auto& b=*battle;
    ++b.turn; b.played=0;
    b.mp=p.maxMP()+b.carry; b.carry=0;
    b.block=0; b.weak=0; b.thorn=0;
    b.linked=b.diverse=false; b.last.clear();
    draw(5);
    message("第 "+to_string(b.turn)+" 回合 · "+intention().name,Cyan);
}
int Game::draw(int n,bool seek) {
    auto& b=*battle;
    int added=0;
    while(added<n && b.hand.size()<MaxHand) {
        auto attack=[&](int c){return db.cards.at(c).attack();};
        if(b.pile.empty() || (seek && std::none_of(b.pile.begin(),b.pile.end(),attack))) {
            if(b.discard.empty()) break;
            b.pile.insert(b.pile.end(),b.discard.begin(),b.discard.end());
            b.discard.clear();
            std::shuffle(b.pile.begin(),b.pile.end(),rng);
        }
        if(seek) {
            auto it=std::find_if(b.pile.begin(),b.pile.end(),attack);
            if(it==b.pile.end()) break;
            std::iter_swap(it,b.pile.end()-1);
        }
        b.hand.push_back(b.pile.back()); b.pile.pop_back(); ++added;
    }
    return added;
}

// 牌面和实际出牌共用这次计算。先按当前气血/守势求基础值，灵根只增强已有的属性。
Effect Game::effect(int cardId) const {
    auto& c=db.cards.at(cardId);
    auto r=rootOf(p.roll);
    auto b=battle?&*battle:nullptr;
    bool suppressed=b && b->enemy=="flood" && p.has("bait");
    bool sky=r.sky && !suppressed;
    bool match=!suppressed && r.grade && c.element.find(r.element)!=string::npos;
    int missing=p.maxHP()-p.hp;
    Effect f;
    f.cost=std::max(0,c.cost-(r.empty&&!suppressed?1:0));
    f.damage=c.damage; f.hits=c.hits; f.block=c.block; f.draw=c.draw; f.heal=c.heal;
    f.power=c.power; f.energy=c.energy; f.weak=c.weak;
    f.chain=b && !b->linked && generates(b->last,c.primary());
    auto& rule=c.rule;
    int other=b?std::max(0,int(b->hand.size())-1):0;
    if(rule=="discard") {
        f.discard=1;
        if(b && !other) f.reason="没有可供炼化的手牌。";
    } else if(rule=="hold") { f.discard=other; f.block*=other; }
    else if(rule=="ward") f.wards=1;
    else if(rule=="sun") f.hits=p.hp/9;
    else if(rule=="yang") f.power*=p.hp/10;
    else if(rule=="ox") f.damage=p.hp/2;
    else if(rule=="full" && !missing) f.damage*=2;
    else if(rule=="yin") f.hits=missing/8;
    else if(rule=="thunder") f.power*=missing/8;
    else if(rule=="demon") {
        f.loss=p.maxHP()/2;
        if(p.hp<=f.loss) f.reason="体力不足，无法承受血魔功。";
    } else if(rule=="lastLife") f.loss=p.hp-1;
    else if(rule=="alone" && b && other) f.reason="手里只剩此牌时才能使用。";
    else if(rule=="bash" && b) f.damage+=b->block;
    else if(rule=="thorn") f.thorn=6;
    else if(rule=="seek") f.seek=1;
    else if(rule=="carry") f.carry=2;
    else if(rule=="purge") f.purge=true;
    else if(rule=="combo" && b) f.damage+=3*b->played;
    else if(rule=="link" && (f.chain || (b && b->linked))) {f.damage+=10;f.block+=7;}
    else if(rule=="frost" && b && b->climate=="风雪") f.block+=8;
    else if(rule=="ebb" && b && b->climate=="水下") f.damage+=12;
    else if(rule=="jam") {f.reason="混乱不可打出，回合结束自行散去。";return f;}
    // 先按牌的条件算出本次收益，再加灵根。牌框提示取这里实际生效的数值。
    auto enhance=[&](int& value,const char* element,const char* label,int amount,bool multiply=false) {
        if(value<=0 || !(sky || (match && r.element==element))) return;
        if(multiply) value*=amount;
        else value+=amount;
        f.rootBonus=sky?r.name+" 生效":r.name+" "+label+(multiply?"×":"+")+to_string(amount);
    };
    bool first=r.grade==1;
    enhance(f.power,"金","攻势",first?3:2,true);
    enhance(f.block,"土","守势",first?10:5);
    enhance(f.heal,"木","治疗",first?10:5);
    enhance(f.draw,"水","抽牌",first?6:3);
    enhance(f.damage,"火",first?"基伤":"每击",first?2:5,first);
    if(f.cost<c.cost) f.rootBonus=r.name+" 耗灵-1";
    // 本牌刚获得的攻势从下一招生效。火灵根也只翻倍基础伤害。
    if(b && f.damage>0) f.damage+=b->atk;
    if(b && b->mp<f.cost) f.reason="灵力不足。";
    if(b && b->climate=="水下" && b->played>=3) f.reason="闭气诀已到极限，本回合最多三张。";
    return f;
}
bool Game::play(int index) {
    if(mode()!=Mode::Combat) return false;
    auto& b=*battle;
    if(index<0 || index>=int(b.hand.size())) return false;
    int id=b.hand[index]; const auto& c=db.cards.at(id);
    auto f=effect(id);
    if(!f.reason.empty()) {message(f.reason,Red);return false;}
    b.mp-=f.cost;
    b.hand.erase(b.hand.begin()+index);
    // 本回合打出的牌在回合结束才进入弃牌堆。零费牌无法把自身无限抽回。
    b.spent.push_back(id);
    ++b.played;
    if(!b.last.empty() && c.primary()!=b.last) b.diverse=true;
    if(f.chain) {
        b.linked=true; ++b.mp;
        message(b.last+"生"+c.primary()+"，灵力 +1",Cyan);
    }
    b.last=c.primary();
    p.hp-=f.loss;
    int healing=std::min(f.heal,p.maxHP()-p.hp);
    p.hp+=healing;
    b.mp+=f.energy;
    b.atk+=f.power; b.block+=f.block; b.weak+=f.weak; b.wards+=f.wards;
    b.thorn+=f.thorn; b.carry+=f.carry;
    int before=b.hp;
    for(int i=0;i<f.hits && b.hp>0 && f.damage>0;++i) {
        int absorb=std::min(b.armor,f.damage); b.armor-=absorb;
        b.hp=std::max(0,b.hp-f.damage+absorb);
    }
    if(f.purge) {
        auto clearJam=[](vector<int>& v){v.erase(std::remove(v.begin(),v.end(),99),v.end());};
        clearJam(b.hand);clearJam(b.pile);clearJam(b.discard);
    }
    for(int i=0;i<f.discard && !b.hand.empty();++i) {
        if(b.hand.back()!=99) b.spent.push_back(b.hand.back());
        b.hand.pop_back();
    }
    int got=draw(f.seek,true);
    got+=draw(f.draw);
    string dealt=c.name;
    auto note=[&](const string& what,int n){if(n) dealt+=" "+what+to_string(n);};
    note("伤",before-b.hp); note("守+",f.block); note("攻+",f.power);
    note("血+",healing); note("血-",f.loss); note("抽",got); note("灵+",f.energy);
    note("卸力",f.weak); note("免伤",f.wards); note("反震",f.thorn); note("蓄灵",f.carry);
    if(before==b.hp && f.damage>0) dealt+=" 未破防";
    message(dealt,Green);
    if(b.hp==0) won();
    return true;
}
Incoming Game::forecast() const {
    const auto& b=*battle;
    auto m=intention();
    Incoming hit;
    for(int i=0;i<m.hits && m.damage>0 && hit.damage<p.hp;++i) {
        if(hit.wards<b.wards) ++hit.wards;
        else {
            int absorb=std::min(b.block-hit.guard,m.damage);
            hit.guard+=absorb;
            hit.damage+=m.damage-absorb;
        }
        if(hit.damage<p.hp && b.thorn) {
            hit.rebound+=std::min(b.hp-hit.rebound,b.thorn);
            if(hit.rebound==b.hp) return hit;
        }
    }
    if(hit.damage<p.hp) hit.cold=chill();
    return hit;
}
void Game::endTurn() {
    if(mode()!=Mode::Combat) return;
    auto& b=*battle;
    auto m=intention();
    auto hit=forecast();
    b.armor=m.block;
    b.wards-=hit.wards;
    b.block-=hit.guard;
    b.hp-=hit.rebound;
    p.hp=std::max(0,p.hp-hit.total());
    for(int i=0;i<hit.wards;++i) message("铜头铁臂，挡下一击。",Gold);
    int lost=hit.damage,rebound=hit.rebound;
    message(m.name+(lost?"，失去 "+to_string(lost)+" 体力。":"，毫发无伤。"),lost?Red:Silver);
    if(rebound) message("反震 "+to_string(rebound)+" 点。",Green);
    if(!b.hp) {won();return;}
    if(hit.cold) message("寒气入体，损失 "+to_string(hit.cold)+" 体力。",Cyan);
    if(b.warm>0) --b.warm;
    if(p.hp==0 && event=="practice") {finishPractice(false);return;}
    if(p.hp==0) {
        ++p.deaths;
        message("保命符亮起，耗尽 "+to_string(p.gold)+" 灵石。",Red);
        p.gold=0;
        return;
    }
    b.power+=m.power;
    if(m.jam) {
        for(int j=0;j<m.jam;++j) b.pile.push_back(99);
        message("下次摸牌时混入 "+to_string(m.jam)+" 张混乱。",Purple);
    }
    for(int id:b.hand) if(id!=99) b.discard.push_back(id);
    b.discard.insert(b.discard.end(),b.spent.begin(),b.spent.end());
    b.hand.clear(); b.spent.clear();
    nextTurn();
}
void Game::finishPractice(bool success) {
    if(event!="practice"||!battle) return;
    if(success) p.flags.insert("lessonWon");
    else p.flags.erase("lessonWon");
    battle.reset();
    rest();++step;line=0;resolve();
}
void Game::won() {
    if(event=="practice") {finishPractice(true);return;}
    auto& enemy=foe();
    message("你打败了"+enemy.name+"！",Gold);
    ++p.wins;
    bool trial=action().key=="arena";
    if(trial) {
        ++p.trial;
        if(enemy.id=="heaven") p.flags.insert("ascend");
    }
    // 退回地图整牌后可以重打前一阶段，但不能反复领取其奖励。
    bool award=current().repeat || p.flags.insert("won."+event+"."+to_string(step)).second;
    int xp=trial?threshold(p.level)*3:enemy.xp;
    battle.reset();
    if(award) gain(xp,enemy.gold);
    int heal=std::min(p.maxHP()-p.hp, p.maxHP()/10);
    if(heal) {p.hp+=heal;message("收功调息，体力 +"+to_string(heal),Green);}
    ++step; line=0; resolve();
}
void Game::recover(bool retry) {
    if(mode()!=Mode::Defeat) return;
    string id=battle->enemy;
    battle.reset(); rest();
    if(retry) beginBattle(id);
    else {
        if(event=="keeper")
            for(auto flag:{"bait","channel","timed","hasty"}) p.flags.erase(flag);
        event.clear(); step=line=0;
        message("从险地脱身，整顿功法后再试。",Gold);
    }
}
} // namespace jz
