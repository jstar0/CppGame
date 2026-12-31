#pragma once
#include "game.hpp"
#include <iostream>
#include <cmath>
#include <functional>
#include <stdexcept>

namespace check {
using namespace jz;
inline void ok(bool pass, const string& reason) {
    if(!pass) throw std::runtime_error(reason);
}
struct Traveler {
    Game g;
    bool mercy=true, bypass=false, proper=true, optimized=true;
    int retries=0, rounds=0, moves=0;
    std::function<void(const Game&)> sample;
    explicit Traveler(const Catalog& d):g(d) {}
    void go(const string& target) {
        for(int attempts=0;attempts<6;++attempts) {
            ok(g.mode()==Mode::Explore,"行动时仍在 "+g.event);
            auto via=g.waypoint(target);
            ok(!via.empty(),"找不到从 "+g.room().name+" 到 "+target+" 的路径");
            auto path=g.pathTo(via);
            if(path.empty()) {
                auto* obj=g.here(g.p.pos);
                ok(obj && obj->id==via && g.interact(),"原地交互失败 "+via);
            }
            for(int d:path) {
                ++moves;
                ok(g.walk(d),"走格失败 "+g.room().name+" -> "+via+" "+g.log.back().text);
            }
            if(via==target) return;
        }
        throw std::runtime_error(target+" 楼梯过多");
    }
    int select() {
        auto& b=*g.battle;
        int answer=-1; double best=-1;
        for(int i=0;i<int(b.hand.size());++i) {
            int id=b.hand[i];
            auto f=g.effect(id);
            if(!f.reason.empty() || id==24 || id==23) continue;
            if(!optimized) {
                if(f.damage*f.hits>0) return i;
                if(f.power>0 || f.block>0 || f.draw>0 || f.heal>0) answer=i;
                continue;
            }
            const auto m=g.intention();
            int danger=std::max(0,m.hits*m.damage-b.block);
            int powerValue=std::clamp((b.hp+b.armor)/16,1,8);
            double s=f.damage*f.hits+f.power*powerValue+std::min(f.block+f.weak*m.hits,danger)*0.85
                +std::min(f.heal,g.p.maxHP()-g.p.hp)*0.65+std::min({f.draw,MaxHand-int(b.hand.size())+1,3})*1.5+f.seek*5+f.energy*7+
                (f.chain?8:0)+f.thorn*(m.damage?m.hits:0)+f.wards*m.damage+f.carry*4;
            if(f.damage*f.hits>=b.hp+b.armor) s+=2000;
            if(g.chill() && !b.last.empty() && g.db.cards.at(id).primary()!=b.last) s+=4;
            s/=std::max(0.48,double(f.cost));
            if(s>best) {best=s;answer=i;}
        }
        return answer;
    }
    void settle() {
        int limit=2500;
        while(g.mode()!=Mode::Explore && --limit>0) {
            if(sample) sample(g);
            switch(g.mode()) {
                case Mode::Story: g.advance(false);break;
                case Mode::Shop: g.advance();break;
                case Mode::Choose: {
                    string first=g.action().choices[0].flag;
                    int chosen= first=="plea"?!mercy:first=="bait"?bypass:first=="hasty"?proper:0;
                    ok(g.choose(chosen),"选项锁定 "+first);
                    break;
                }
                case Mode::Draft: g.choose(0);break;
                case Mode::Combat: {
                    if(g.p.hp<g.p.maxHP()/3 && g.p.pills) g.drink();
                    auto i=select();
                    if(i<0) {g.endTurn();++rounds;}
                    else ok(g.play(i),"牌面与出牌不符");
                    break;
                }
                case Mode::Defeat:
                    if(++retries>15) throw std::runtime_error("多次战败 "+g.battle->enemy);
                    g.recover(true);break;
                case Mode::Finish: g.advance();break;
                default: break;
            }
        }
        ok(limit>0,"事件未结束 "+g.event);
        g.validate();
    }
    void visit(const string& id) {go(id);settle();}
    void campaign(bool side=false) {
        for(int i=0;!g.p.has("complete") && i<30;++i) {
            auto goal=g.goal();ok(goal,"缺少主线目标");
            if(side && goal->target=="night") {
                for(auto id:{"prisonGate","injured","ratE","ratB","sleepS","fishN","fishS","wardrobe",
                             "ratW","note","ratA","ledger","evilE","evilW","bigRat"}) visit(id);
            }
            if(side && goal->target=="zhuo") for(auto id:{"coffer","sleepS","spirit"}) visit(id);
            if(side && goal->target=="crab") for(auto id:{"octopus","cash","ink","shell","prawn","parcel",
                                                            "lantern","drum","sentry","pearls"}) visit(id);
            if(goal->target=="keeper") {
                if(side) for(auto id:{"crow","snow","paper","iceCrow","rope"}) visit(id);
                if(bypass) {
                    visit(mercy?"gong":"oldRiver");
                    visit(mercy?"oldRiver":"gong");
                }
                if(side) visit("warm");
            }
            visit(goal->target);
            ok(g.p.has(goal->target),"未完成主线 "+goal->target);
        }
        ok(g.p.has("complete"),"未触发结局");
        ok(g.p.has("plea")==mercy && g.p.has("charge")!=mercy,"证词分支错误");
        ok(g.p.has("channel")==bypass&&g.p.has("bait")!=bypass,"开闸分支错误");
    }
};
} // namespace check
