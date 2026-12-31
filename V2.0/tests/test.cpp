#include "core.hpp"
#include "interface.hpp"
int main() {
    try {
        jz::Catalog db; db.load(false);
        check::rules(db);
        check::metalAndEarth(db);
        check::battles(db);
        check::allCards(db);
        check::commerce(db);
        check::practice(db);
        check::saves(db);
        check::chapters(db);
        check::detour(db);
        check::titleFrames(db);
        check::rendering(db);
        check::combatFrames(db);
        check::cardPreviews(db);
        check::editor(db);
        check::interaction(db);
        return 0;
    } catch(const std::exception& ex) {
        std::cerr<<"[FAIL] "<<ex.what()<<'\n'; return 1;
    }
}
