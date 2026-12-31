#include "journey.hpp"
using namespace check;
int main(int argc,char** argv) {
    try {
        Catalog db;db.load(false);
        int count=argc>1?std::stoi(argv[1]):5;
        for(int roll:{1,2,50,59,68,77,86,95,96,97,98,99,100}) {
            int total=0,deaths=0,perfect=0,turns=0,level=0;
            for(int i=0;i<count;++i) {
                Traveler t(db); t.mercy=i%2;t.bypass=(i/2)%2;t.proper=i%3;
                t.optimized=argc<=2;
                t.g.start("小错",roll,700+i);
                t.campaign(i%7==6);
                total+=t.moves;deaths+=t.retries;perfect+=t.retries==0;turns+=t.rounds;level+=t.g.p.level;
            }
            std::cout<<rootOf(roll).name<<" n="<<count<<" no-defeat="<<perfect
                     <<" retries="<<deaths<<" turns="<<turns/count<<" steps="<<total/count<<" lv="<<level/count<<"\n";
        }
        return 0;
    } catch(const std::exception& e) {std::cerr<<"失败 "<<e.what()<<"\n";return 1;}
}
