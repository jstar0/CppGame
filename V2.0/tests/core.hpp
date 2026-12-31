#pragma once
#include "journey.hpp"
#include <cstdio>
#include <cstdint>
namespace check {
template<class F> inline void rejects(F fn,const string& s) {
    try {fn();} catch(const std::exception&) {return;}
    throw std::runtime_error("本应拒绝 "+s);
}
inline void rules(const Catalog& db) {
    Game g(db);
    const vector<int> rolls={1,2,50,59,68,77,86,95,96,97,98,99,100};
    map<string,int> stats;
    for(int i=1;i<=100;++i) {
        g.start("霜序",i,7);
        ok(g.p.hp==80 && g.p.maxMP()==3 && g.p.deck.size()==15,"初始状态");
        ++stats[rootOf(i).name];
        g.validate();
    }
    ok(stats.size()==13 && stats["空灵根"]==1 && stats["废灵根"]==48 && stats["极品天灵根"]==1,"验灵分布");
    for(int i=2;i<=6;++i) {
        auto r=rootOf(rolls[i]);
        ok(stats[r.name]==9&&stats[rootOf(rolls[i+5]).name]==1&&r.element==rootOf(rolls[i+5]).element,"五行区间");
    }
    rejects([]{rootOf(0);},"零点");rejects([]{rootOf(101);},"越界");
    g.start("安",1,1);g.gain(1);ok(!g.p.xp&&g.p.halfXP,"修为半点不丢失");
    g.gain(1);ok(g.p.xp==1&&!g.p.halfXP,"两次半点合并");
    ok(g.effect(0).cost==0&&g.effect(6).cost==0&&g.effect(11).cost==0,"减费下限");
    for(int i=2;i<13;++i) {
        g.start("辛",rolls[i],1);
        auto r=rootOf(rolls[i]);
        ok(g.effect(3).block==(r.sky||i==6?9:i==11?14:4),"土阵壁受土灵根加成");
        ok(g.effect(1).power==(r.sky||i==2?2:i==7?3:1),"铸铁受金灵根加成");
        ok(g.effect(30).heal==(r.sky||i==3?8:i==8?13:3),"木系回复");
        ok(g.effect(2).draw==(r.sky||i==4?5:i==9?8:2),"水系抽牌");
        ok(g.effect(0).damage==(r.sky||i==5?11:i==10?12:6),"火系伤害");
        ok(!g.effect(0).heal&&!g.effect(0).draw&&!g.effect(0).block,"不新增属性");
    }
    g.start("测试",2,8,1);
    g.p.hp=3;g.gain(31);ok(g.p.level==3&&g.p.xp==1&&g.p.hp==13,"连续升级结转");
    g.gain(419);ok(realm(g.p.level)=="筑基"&&g.p.hp==g.p.maxHP(),"破境");
    for(int i=0;i<100;++i) g.gain(3000);
    ok(g.p.level==100&&g.p.xp==0&&g.p.maxMP()==7,"等级上限");
    g.validate();
    ok(generates("土","金")&&generates("火","土")&&!generates("水","金"),"相生顺序");
    ok(!validName("丹\n青")&&!validName("一二三四五六七")&&validName("温小满"),"姓名长度");
    std::cout<<"[OK] 100 rolls, 13 roots, XP and realms\n";
}
inline void metalAndEarth(const Catalog& db) {
    ok(db.cards.at(1).element=="金"&&db.cards.at(3).element=="土","入门攻守牌应为单属性");
    ok(rootOf(50).rule.find("攻势")!=string::npos&&rootOf(95).rule.find("攻势")!=string::npos&&
       rootOf(86).rule.find("守势")!=string::npos&&rootOf(99).rule.find("守势")!=string::npos,"灵根谱与功法不符");
    Game g(db);
    auto prepare=[&](int roll,vector<int> cards)->Battle& {
        g.start("听泉",roll,44);g.event="door";g.step=1;g.beginBattle("lock");
        auto& b=*g.battle;
        b.hand=std::move(cards);b.hp=b.maxHP=1000;b.mp=8;
        g.p.hp=56; // 既可打出血魔功，也能触发阴雷。
        return b;
    };
    int metal=0,earth=0;
    for(auto& [id,c]:db.cards) {
        bool gold=c.element.find("金")!=string::npos,soil=c.element.find("土")!=string::npos;
        if(!gold&&!soil) continue;
        if(gold) ++metal;
        if(soil) ++earth;
        prepare(2,{id,0,1});
        auto base=g.effect(id);
        ok((base.power>0)==gold&&(base.block>0)==soil,"金系应叠攻势、土系应叠守势 "+c.name);
        for(int roll:{50,58,86,94,95,99}) {
            auto& b=prepare(roll,{id,0,1});
            int power=base.power*(roll==95?3:roll<=58?2:1);
            int block=base.block+(soil?(roll==99?10:roll==86||roll==94?5:0):0);
            auto e=g.effect(id);
            ok(e.power==power&&e.block==block&&e.damage==base.damage,"金土加成串系 "+c.name);
            ok(g.play(0)&&b.atk==power&&b.block==block,"金土加成没有落实到出牌 "+c.name);
        }
    }
    auto& chain=prepare(95,{3,1,52});
    ok(g.play(0)&&g.effect(1).chain&&g.play(0)&&chain.linked&&chain.mp==7,"土生金回灵");
    ok(chain.atk==3&&chain.block==4&&g.play(0)&&chain.hp==982&&chain.atk==6,
       "凿冰的两击只计算此前攻势，新攻势留给下一张");
    auto& wall=prepare(86,{3,34});
    ok(g.play(0)&&wall.block==9&&g.play(0)&&wall.hp==985&&wall.block==17,
       "伏虎式先借守势打伤害，再补守势");
    g.endTurn();ok(wall.block==0,"土灵根不使守势跨回合保留");
    prepare(86,{13,0,1});ok(g.effect(13).block==11,"坚守弃牌后仅加一次守势");
    prepare(99,{13});ok(!g.effect(13).block,"无牌可弃不能凭空加守");
    prepare(95,{22});g.p.hp=g.p.maxHP();ok(!g.effect(22).power,"满血阴雷不加攻势");
    for(int roll:{95,99}) {
        auto& b=prepare(roll,{14,50});
        b.climate="风雪";
        ok(g.effect(50).block==(roll==99?23:13),"寒炉应先计风雪再计兼修");
        b.enemy="flood";g.p.flags.insert("bait");
        ok(g.effect(14).power==2&&g.effect(14).block==2,"借出灵根后仍增强剑衣");
        g.p.flags.erase("bait");
        ok(g.effect(14).power==(roll==95?6:2)&&g.effect(14).block==(roll==99?12:2),"剑衣兼修");
    }
    std::cout<<"[OK] "<<metal<<" metal and "<<earth<<" earth arts including dual elements, scaling and combat order\n";
}
inline void battles(const Catalog& db) {
    Game g(db);
    auto deal=[&](vector<int> hand,int roll=2,string weather="",int hp=80)->Battle& {
        g.start("霜序",roll,9);g.p.hp=hp;g.event="door";g.step=1;
        g.beginBattle("lock");auto& b=*g.battle;
        b.hand=hand;b.pile.clear();b.discard.clear();
        b.climate=weather;b.hp=b.maxHP=300;
        return b;
    };
    deal({0,3,1,2});
    ok(g.play(0)&&g.effect(3).chain&&g.play(0)&&g.battle->mp==2,"相生回灵");
    ok(!g.effect(1).chain&&g.play(0)&&g.battle->mp==1,"每回合一次");
    g.endTurn();ok(!g.battle->linked&&g.battle->last.empty()&&g.battle->atk==1&&g.battle->block==0,"回合清理");
    deal({6,6,6,6},1,"水下");
    for(int i=0;i<3;++i) ok(g.play(0),"闭气诀");
    ok(!g.play(0)&&g.battle->played==3&&g.battle->hand.size()==1,"零费也计入闭气");
    deal({3,3,0},2,"风雪");
    ok(g.chill()==6&&g.play(0)&&g.play(0)&&g.chill()==6,"相同主属性不能御寒");
    ok(g.play(0)&&g.chill()==0,"异色御寒");
    deal({13});ok(g.play(0)&&!g.battle->block,"独牌坚守");
    deal({7});ok(!g.play(0)&&g.battle->mp==3,"无牌炼化不能扣费");
    deal({23},2,"",40);ok(!g.play(0)&&g.p.hp==40,"血魔功不能致死");
    deal({24});ok(g.play(0)&&g.p.hp==1,"走火入魔");
    deal({11});g.battle->enemy="crabGuard";
    ok(g.play(0)&&g.battle->wards==1&&g.battle->block==2,"铜头铁臂的免伤与守势");
    g.endTurn();ok(g.p.hp==76&&!g.battle->wards,"先免疫首击，第二击抵去两点");
    // 蟹将两次各六点，免伤挡第一击，守势抵去第二击中的四点。
    auto& snowy=deal({0},2,"风雪");snowy.enemy="crabGuard";
    snowy.wards=1;snowy.block=4;snowy.thorn=6;
    auto threat=g.forecast();
    ok(threat.wards==1&&threat.guard==4&&threat.damage==2&&threat.cold==6&&threat.rebound==12,
       "多段攻击与寒伤预告");
    ok(snowy.wards==1&&snowy.block==4&&snowy.hp==300&&g.p.hp==80,"预告不应消耗战斗资源");
    g.endTurn();
    ok(g.p.hp==72&&g.battle->hp==288,"行动和预告不一致");
    auto& rebound=deal({0},2,"风雪");rebound.enemy="crabGuard";
    rebound.hp=5;rebound.thorn=6;rebound.wards=1;
    threat=g.forecast();
    ok(threat.total()==0&&threat.rebound==5&&threat.wards==1,"反震制敌后不再受到后续攻击和寒伤");
    auto& last=deal({0},2,"风雪",6);last.enemy="crabGuard";last.thorn=6;
    threat=g.forecast();
    ok(threat.damage==6&&threat.cold==0&&!threat.rebound,"先倒下不能反震或再受寒伤");
    deal({41,99,99});g.battle->pile={0,99};g.battle->discard={99};
    ok(g.play(0)&&g.battle->hand==vector<int>{0}&&g.battle->discard.empty(),"解鱼毒");
    deal({2,2,2,2,2},1);ok(g.play(0)&&g.battle->hand.size()==4,"不能零费抽回自身");
    deal({2,2,2,2,2},97);g.battle->pile=vector<int>(10,0);
    ok(g.play(0)&&g.battle->hand.size()==10&&g.battle->pile.size()==4,"手牌上限");
    deal({25},98);g.battle->enemy="flood";g.p.flags.insert("bait");
    ok(g.effect(25).damage==5,"借出灵根");
    g.p.flags.erase("bait");ok(g.effect(25).damage==10,"灵根归还");
    deal({0},2,"",1);g.p.gold=110;g.battle->enemy="crabGuard";g.endTurn();
    ok(g.mode()==Mode::Defeat&&!g.p.gold&&g.p.deaths==1,"保命符");
    g.recover(true);ok(g.mode()==Mode::Combat&&g.p.hp==g.p.maxHP()&&g.battle->turn==1,"重试");
    deal({0},2,"",80);g.event="dragon";g.battle->enemy="white";g.battle->hp=1;
    ok(g.play(0),"白龙第一阶段");g.advance(true);ok(g.battle&&g.battle->enemy=="rage","白龙第二阶段");
    g.p.hp=1;g.battle->turn=2;g.endTurn();g.recover(false);
    ok(g.mode()==Mode::Explore&&g.p.gold==0,"撤退");
    g.step=1;g.event="dragon";g.beginBattle("white");g.battle->hp=1;g.battle->hand={0};
    int xp=g.p.xp;g.play(0);ok(g.p.xp==xp&&g.p.gold==0,"不能重复刷白龙一阶段奖励");
    std::cout<<"[OK] weather, combos, draw, enemy phases and retry\n";
}
inline void allCards(const Catalog& db) {
    int count=0;
    for(int roll:{1,2,50,59,68,77,86,95,96,97,98,99,100}) for(auto& [id,c]:db.cards) {
        if(id==99) continue;
        Game g(db);g.start("试招",roll,56);
        g.p.hp=56;g.p.deck.push_back(id);
        g.event="door";g.step=1;g.beginBattle("lock");
        auto& b=*g.battle;
        b.pile=db.starter;b.hand={id};
        if(c.rule!="alone") {
            b.hand.push_back(b.pile.back());b.pile.pop_back();
            b.hand.push_back(b.pile.back());b.pile.pop_back();
        }
        b.hp=b.maxHP=10000;b.atk=2;b.block=7;
        b.climate=c.rule=="ebb"?"水下":"风雪";
        b.mp=6;
        auto f=g.effect(id);
        ok(f.reason.empty()&&g.play(0),"无法使用 "+c.name);
        ok(b.hp==10000-f.damage*f.hits && b.atk==2+f.power && b.block==7+f.block,"牌面攻防不符 "+c.name);
        ok(g.p.hp==std::min(80,56-f.loss+f.heal)&&b.mp==6-f.cost+f.energy,"气血或灵力不符 "+c.name);
        ok(b.played==1&&b.last==c.primary(),"主属性登记错误 "+c.name);
        g.validate();g.endTurn();g.validate();
        ++count;
    }
    ok(count==13*65,"可用功法数量");
    std::cout<<"[OK] "<<count<<" root/card pairs, actual effects and card conservation\n";
}
inline void commerce(const Catalog& db) {
    Game g(db);
    g.start("店家",2,8,1);
    ok(g.trigger("shopS")&&!g.buy(1),"缺钱");
    g.p.gold=300;
    ok(g.buy(1)&&g.remaining(1)==0&&!g.buy(1)&&g.buy(0)&&g.p.pills==1,"商店限购");
    g.advance();ok(g.trigger("shopS")&&!g.buy(1),"再次进入商店");
    g.advance();
    ok(g.transfer(false,0)&&g.transfer(false,0)&&!g.transfer(false,0),"攻击牌下限");
    while(g.p.deck.size()>10) ok(g.transfer(false,2),"移至书匣");
    ok(!g.transfer(false,2)&&g.transfer(true,0),"牌组下限");
    while(g.p.deck.size()<30) g.learn(8);
    auto size=g.p.reserve.size();g.learn(10);
    ok(g.p.reserve.size()==size+1&&!g.transfer(true,0),"满牌组自动入匣");
    g.validate(); std::cout<<"[OK] deck, reserve and shops\n";
}
inline void practice(const Catalog& db) {
    Traveler t(db);t.g.start("关山",1,34);
    t.visit("practice");
    ok(t.g.p.has("lessonWon")&&!t.g.p.wins&&!t.g.p.xp&&!t.g.p.gold,"练习胜利不应给奖励");
    t.go("practice");t.g.advance(true);t.g.choose(0);t.g.advance(true);
    ok(t.g.mode()==Mode::Combat&&t.g.battle->enemy=="dummy","可重复练习");
    t.g.finishPractice(false);t.settle();
    ok(!t.g.p.has("lessonWon")&&t.g.p.hp==80,"可随时收手");
    t.go("practice");t.g.advance(true);t.g.choose(0);t.g.advance(true);
    t.g.p.hp=1;t.g.p.gold=30;t.g.endTurn();t.g.endTurn();
    ok(t.g.mode()==Mode::Story&&!t.g.p.deaths&&t.g.p.hp==80&&t.g.p.gold==30,"练习战败保护");
    t.settle();t.go("practice");t.g.advance(true);t.g.choose(1);
    ok(t.g.mode()==Mode::Explore&&t.g.goal()->target=="master","跳过练习");
    std::cout<<"[OK] repeatable practice and protected resources\n";
}
inline void saves(const Catalog& db) {
    // 在测试进程的隔离工作目录进行，永远不用玩家的 slot.json。
    const string a="check-v2-roundtrip.json",b="check-v2-other.json",old="check-legacy.data";
    Traveler t(db);t.g.start("哈欠",1,981);t.mercy=false;t.bypass=true;
    set<string> tested;
    int samples=0;
    t.sample=[&](const Game& current){
        current.validate();
        string id=current.event+"."+to_string(current.step);
        if(current.battle) id+="."+to_string(current.battle->played);
        if(!tested.insert(id).second) return;
        ++samples;
        current.save(a);
        Game next(db);next.load(a);next.save(b);
        ok(readFile(a)==readFile(b)&&current.rng==next.rng,"存读档不同 "+id);
        if(current.mode()==Mode::Combat) {
            Game copy=current;copy.endTurn();next.endTurn();
            copy.save(a);next.save(b);
            ok(readFile(a)==readFile(b),"读档改变摸牌顺序 "+id);
        }
    };
    t.campaign(true);
    ok(t.g.p.has("timed")&&t.g.p.has("complete")&&tested.count("dragon.3.0"),"未检查到白龙二阶段和正确开闸");
    t.g.save(a);
    t.g.save(a);
    string good=readFile(a);
    writeAtomic(a,"{",false);
    rejects([&]{t.g.load(a);},"截断存档");
    ok(t.g.p.has("complete"),"坏档覆盖了进度");
    writeAtomic(a,"{}",false);
    t.g.save(a);
    ok(readFile(a+".bak")==good,"损坏的 JSON 覆盖备份");
    string raw;
    auto add=[&](uint32_t v){for(int i=0;i<4;++i){char c=char((v>>(8*i))&255);if(c=='\n') raw+='\r';raw+=c;}};
    for(int i:{86,100,5,220,10,4,3,11,0,0,0,1,1,1,2,2,3,3,10,22,16,4}) add(i);
    writeAtomic(old,raw,false);
    Game legacy(db);legacy.importOld(old,"外门",1,3);
    ok(legacy.p.pos==Location{4,11,16}&&legacy.p.deck.size()==11&&legacy.p.hp==86&&
       legacy.p.maxHP()==100&&legacy.p.maxMP()==5&&legacy.p.gold==220&&legacy.p.has("door"),"旧版读档");
    legacy.validate();ok(readFile(old)==raw,"旧档不应改动");
    for(auto path:{a,b,old}) for(auto suffix:{"",".bak"}) std::remove((path+suffix).c_str());
    std::cout<<"[OK] "<<samples<<" snapshots, restored RNG, valid backup, V1 CRLF import\n";
}
inline void chapters(const Catalog& db) {
    for(int i=0;i<12;++i) {
        Traveler t(db); t.bypass=(i/2)%2;t.mercy=i%2;t.proper=i%3;t.g.start("冬至",i%3==0?1:i%3==1?32:100,233+i,i%4,t.mercy);
        t.campaign(i%4==0||i%4==2);
        if(t.bypass) ok(t.g.p.has(t.proper?"timed":"hasty"),"敲锣时机");
        if(i==1||i==3) {
            for(int n=0;n<90&&!t.g.p.has("ascend");++n) {
                t.visit("endRest");t.visit("trial");
            }
            ok(t.g.p.has("ascend")&&t.g.p.has("seenSky")&&t.g.p.level==100,"天劫");
            t.visit("trial");
        }
    }
    std::cout<<"[OK] campaign, chapter jumps, choices, side quests and ascension\n";
}
} // namespace check
