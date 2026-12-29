#include "../App/App/EntrancePuzzle.h"
#include "../App/App/SceneManager.h"
#include "../App/App/TempleTrap.h"
#include "../App/App/EscapePuzzle.h"
#include "../App/App/JungleTerrain.h"
#include "../App/App/FloodShake.h"
#include <cstdio>
#include <cstdlib>

void check(bool condition,const char* message) {
    if(!condition) { std::fprintf(stderr,"FAIL: %s\n",message); std::exit(1); }
}

// Independent graph walk checks reciprocal ports, rather than following a single outgoing path.
bool referenceRoute(const EscapePuzzle& puzzle) {
    if(!(puzzle.mask(3)&8)) return false;
    bool seen[9]={}; int queue[9]={3}; int head=0,tail=1; seen[3]=true;
    const int dx[]={0,1,0,-1},dy[]={-1,0,1,0};
    while(head<tail) {
        int tile=queue[head++];
        if(tile==5 && (puzzle.mask(tile)&2)) return true;
        for(int direction=0;direction<4;++direction) {
            int row=tile/3+dy[direction],col=tile%3+dx[direction];
            if(row<0 || row>=3 || col<0 || col>=3) continue;
            int neighbor=row*3+col;
            if(!seen[neighbor] && (puzzle.mask(tile)&(1<<direction)) && (puzzle.mask(neighbor)&(1<<((direction+2)%4)))) {
                seen[neighbor]=true; queue[tail++]=neighbor;
            }
        }
    }
    return false;
}

int main() {
    int solutions=0;
    for(int a=0;a<3;++a) for(int b=0;b<3;++b) for(int c=0;c<3;++c) {
        EntrancePuzzle puzzle;
        int combination[]={a,b,c};
        for(int i=0;i<3;++i) {
            puzzle.select(i);
            for(int turns=0;turns<3 && puzzle.symbol(i)!=combination[i];++turns) puzzle.rotate();
        }
        bool expected=a==EntrancePuzzle::Sun && b==EntrancePuzzle::Moon && c==EntrancePuzzle::Wave;
        check(puzzle.submit()==expected,"combination validation");
        if(puzzle.solved()) {
            ++solutions;
            puzzle.select(0); puzzle.rotate();
            check(puzzle.symbol(0)==EntrancePuzzle::Sun && puzzle.solved(),"solved state remains latched");
        } else {
            check(puzzle.result()==EntrancePuzzle::Result::Incorrect,"incorrect feedback");
            puzzle.rotate(-1);
            check(puzzle.result()==EntrancePuzzle::Result::None,"editing clears incorrect feedback");
        }
    }
    check(solutions==1,"exactly one valid combination");
    EntrancePuzzle puzzle;
    puzzle.moveSelection(-1); check(puzzle.selected()==2,"selection wraps left");
    puzzle.moveSelection(1); check(puzzle.selected()==0,"selection wraps right");
    puzzle.rotate(1); check(puzzle.symbol(0)==EntrancePuzzle::Sun,"symbol wraps forward");
    puzzle.rotate(-1); check(puzzle.symbol(0)==EntrancePuzzle::Wave,"symbol wraps backward");
    puzzle.update(1); check(puzzle.angle(0)==0,"dial animation settles");
    check(EntrancePuzzle::nearControls(4,2,-5.5f),"lock reachable from in front");
    check(!EntrancePuzzle::nearControls(4,7,-5.5f),"lock cannot be used high above it");
    check(!EntrancePuzzle::nearControls(0,2,16),"lock cannot be used from spawn");
    check(EntrancePuzzle::nearClue(-3.6f,2,-1.5f),"clue reachable from in front");

    SceneManager scenes;
    check(!scenes.travel(),"unsolved entrance rejects travel");
    check(!scenes.busy() && scenes.doorOpening()==0,"locked attempt leaves door closed");
    check(scenes.travel(true),"solved entrance permits travel");
    check(!scenes.travel(true),"cannot start overlapping transitions");
    int switches=0;
    for(int i=0;i<200;++i) if(scenes.update(0.016f)) {
        ++switches; check(scenes.opacity()==1,"scene switches only at full black");
    }
    check(switches==1 && scenes.scene()==Scene::Interior && !scenes.busy(),"entry finishes once");
    check(scenes.travel(),"interior exit is available independently of entrance check");
    for(int i=0;i<100;++i) if(scenes.update(0.016f)) ++switches;
    check(switches==2 && scenes.scene()==Scene::Exterior && !scenes.busy(),"exit finishes once");
    check(scenes.doorOpening()==1,"door remains open on return");
    check(scenes.travel(true),"unlocked entrance allows re-entry");
    TempleTrap trap;
    check(!trap.collected() && !trap.exitLocked() && trap.waterHeight()==0,"chamber starts safe");
    check(TempleTrap::nearAltar(0,2,3.7f),"mask reachable outside dais collision footprint");
    check(!TempleTrap::nearAltar(0,2,9.4f),"mask cannot be collected from entrance");
    check(!TempleTrap::nearAltar(0,7,3.7f),"mask cannot be collected from ceiling");
    check(trap.collect() && !trap.collect(),"pickup triggers once");
    check(trap.exitLocked(),"exit locks immediately on collection");
    for(int i=0;i<90;++i) trap.update(0.016f);
    check(trap.phase()==TempleTrap::Phase::Sealing && trap.waterHeight()==0,"water waits for doors to close");
    check(trap.doorY()<12 && trap.doorY()>2.5f,"doors animate down");
    for(int i=0;i<40;++i) trap.update(0.016f);
    check(trap.phase()==TempleTrap::Phase::Flooding && trap.doorY()==2.5f,"doors finish at floor before flood");
    float previous=trap.waterHeight();
    for(int i=0;i<8000;++i) {
        trap.update(0.016f);
        check(trap.waterHeight()>=previous && trap.waterHeight()<=TempleTrap::MAX_WATER,"water rises monotonically within chamber");
        previous=trap.waterHeight();
    }
    check(trap.phase()==TempleTrap::Phase::Full && trap.fillFraction()==1,"full chamber caps water");
    check(trap.fatal() && trap.healthFraction()==0,"full chamber is fatal with zero health");
    trap.reset();
    check(!trap.collected() && !trap.exitLocked() && trap.waterHeight()==0 && trap.doorY()==12,"retry restores mask, doors and dry chamber");
    check(trap.collect(),"retry permits collection again");
    check(trap.healthFraction()==1 && !trap.fatal(),"new attempt begins at full health");
    TempleTrap fast,slow;
    fast.collect(); slow.collect();
    for(int i=0;i<101;++i) {fast.update(0.02f);slow.update(0.02f);}
    for(int i=0;i<1500;++i) fast.update(0.02f);
    for(int i=0;i<750;++i) slow.update(0.04f);
    check(std::fabs(fast.waterHeight()-slow.waterHeight())<0.002f,"fill rate independent of update frequency");
    SceneManager sealedScene;
    sealedScene.travel(true);
    for(int i=0;i<200;++i) sealedScene.update(0.016f);
    check(!sealedScene.travel(true,false) && !sealedScene.busy(),"sealed interior cannot fade outside");
    check(sealedScene.travel(true,true),"reset restores interior exit");
    EscapePuzzle escape;
    check(!escape.aligned() && !escape.submit(true) && escape.attempted(),"escape starts scrambled and rejects disconnected route");
    escape.rotate(); check(!escape.attempted(),"rotation clears escape feedback");
    escape.select(0); escape.move(-1,0); check(escape.selected()==2,"escape selection wraps within row");
    escape.move(0,-1); check(escape.selected()==8,"escape selection wraps within column");
    check(EscapePuzzle::nearby(7.6f,2,9.4f),"podium reachable outside its collider");
    check(!EscapePuzzle::nearby(0,2,9.4f) && !EscapePuzzle::nearby(9.4f,7,9.4f),"podium range and height enforced");
    const int route[]={6,12,5,9,5,6,5,3,9};
    for(int tile=0;tile<9;++tile) {
        escape.select(tile);
        for(int turn=0;turn<4 && escape.mask(tile)!=route[tile];++turn) escape.rotate();
        check(escape.mask(tile)==route[tile],"known route can be constructed");
    }
    check(escape.aligned() && !escape.submit(false) && !escape.solved(),"preview cannot solve dormant mechanism");
    check(escape.submit(true) && escape.solved(),"active connected route solves puzzle");
    int oldMask=escape.mask(8); escape.rotate(); check(escape.mask(8)==oldMask,"solved channels stay fixed");
    escape.reset(); check(!escape.solved() && !escape.aligned(),"retry scrambles spillway again");

    int validRoutes=0;
    for(int combination=0;combination<(1<<18);++combination) {
        EscapePuzzle candidate;
        for(int tile=0;tile<9;++tile) {
            candidate.select(tile);
            for(int turn=0;turn<((combination>>(tile*2))&3);++turn) candidate.rotate();
        }
        check(candidate.aligned()==referenceRoute(candidate),"route validation matches independent graph walk");
        if(candidate.aligned()) ++validRoutes;
    }
    check(validRoutes>0,"escape puzzle has reachable solutions");
    TempleTrap drain;
    check(!drain.release(),"dormant trap cannot release");
    drain.collect(); for(int i=0;i<602;++i) drain.update(0.1f);
    float beforeDrain=drain.waterHeight();
    float savedHealth=drain.healthFraction();
    check(std::fabs(savedHealth-(1-beforeDrain/TempleTrap::MAX_WATER))<0.001f,"rising water reduces health proportionally");
    check(drain.release() && !drain.release(),"spillway releases exactly once");
    check(drain.exitLocked(),"exit waits for door to lift");
    for(int i=0;i<21;++i) drain.update(0.1f);
    check(!drain.exitLocked() && drain.waterHeight()<beforeDrain && drain.doorY()==12,"opening restores exit while water drains");
    for(int i=0;i<200;++i) drain.update(0.1f);
    check(drain.phase()==TempleTrap::Phase::Cleared && drain.waterHeight()==0 && drain.collected(),"drain finishes dry with mask retained");
    check(drain.healthFraction()==savedHealth && !drain.fatal(),"solving stops damage without restoring lost health");
    check(!drain.collect() && !drain.release(),"cleared trap cannot retrigger");
    TempleTrap tooLate; tooLate.collect();
    for(int i=0;i<1300;++i) tooLate.update(0.1f);
    check(tooLate.phase()==TempleTrap::Phase::Full && !tooLate.release(),"full chamber rejects late solution");
    tooLate.reset(); check(tooLate.collect() && tooLate.release(),"retry permits another escape attempt");
    SceneManager restartScene;
    restartScene.travel(true);
    for(int i=0;i<200;++i) restartScene.update(0.016f);
    restartScene.travel(true,true); // An in-progress transition must also be cancelled safely.
    restartScene.restart();
    check(restartScene.scene()==Scene::Exterior && restartScene.doorOpening()==0 && restartScene.opacity()==1,"new game returns outside with closed entrance and black fade");
    int restartSwitches=0;
    for(int i=0;i<100;++i) if(restartScene.update(0.016f)) ++restartSwitches;
    check(!restartScene.busy() && restartSwitches==0 && restartScene.opacity()==0,"respawn fade never fires a travel-spawn callback");
    check(!restartScene.travel(),"fresh exterior rejects entry without solving entrance again");
    FloodShake shake;
    auto still=shake.offset();check(still.yaw==0 && still.pitch==0 && still.roll==0,"camera starts steady");
    for(int i=0;i<600;++i) {
        shake.update(0.016f,true,i/599.0f);
        auto motion=shake.offset();
        check(std::fabs(motion.yaw)<=0.281f && std::fabs(motion.pitch)<=0.221f && std::fabs(motion.roll)<=0.101f,"flood shake stays within restrained angular bounds");
    }
    for(int i=0;i<500;++i) shake.update(0.016f,false,1);
    auto settled=shake.offset();
    check(std::fabs(settled.yaw)+std::fabs(settled.pitch)+std::fabs(settled.roll)<0.00001f,"solving lets camera shake settle");
    shake.update(0.1f,true,1);shake.reset();
    auto fresh=shake.offset();check(fresh.yaw==0 && fresh.pitch==0 && fresh.roll==0,"new game clears camera shake immediately");
    for(int step=0;step<=300;++step) {
        float z=-8+step*0.1f;
        float x=JungleTerrain::pathCenter(z);
        check(std::fabs(JungleTerrain::height(x,z))<0.0001f,"path remains level for entrance approach");
        check(JungleTerrain::insideBoundary(x,z,0.67f),"entire approach stays inside boundary");
    }
    check(JungleTerrain::height(4,-7.3f)==0 && JungleTerrain::height(-3.6f,-3)==0,"puzzle foundations remain level");
    check(JungleTerrain::height(0,16)==0 && JungleTerrain::height(0,-5.2f)==0,"both exterior spawns remain level");
    for(int step=0;step<720;++step) {
        float angle=step*2*JungleTerrain::PI/720;
        float r=JungleTerrain::boundaryRadius(angle);
        check(JungleTerrain::insideBoundary((r-0.9f)*std::cos(angle),3+(r-0.9f)*std::sin(angle),0.67f),"inner cliff margin remains navigable");
        check(!JungleTerrain::insideBoundary((r+0.2f)*std::cos(angle),3+(r+0.2f)*std::sin(angle),0.67f),"outer cliff cannot be crossed");
    }
    check(std::fabs(JungleTerrain::boundaryRadius(-JungleTerrain::PI)-JungleTerrain::boundaryRadius(JungleTerrain::PI))<0.0001f,"boundary has no angular seam");
    for(int z=-10;z<=24;++z) for(int x=-23;x<=23;++x) {
        float h=JungleTerrain::height(float(x),float(z));
        check(std::isfinite(h) && h>-0.2f && h<1.1f,"terrain height bounded and finite");
        check(std::fabs(JungleTerrain::height(x+0.01f,float(z))-h)<0.02f,"camera ground following has no abrupt steps");
    }
    std::printf("PASS: health, flood failure, respawn fade, camera shake, terrain and 262144 channel arrangements (%d valid routes).\n",validRoutes);
}
