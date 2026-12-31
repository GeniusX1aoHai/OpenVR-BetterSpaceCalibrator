#include "RoomData.h"
#include <iostream>
#include <cstdlib>
using namespace ac;
using namespace AutoChaperoneLogic;
int checks=0;
#define CHECK(x) do { ++checks; if(!(x)) { std::cerr<<"failed line "<<__LINE__<<": "<<#x<<"\n"; return 1; } } while(0)
Pose pose(float dx,float degrees) {
    Pose p=Pose::Identity();p.translate(Eigen::Vector3f(dx,0,0));p.rotate(Eigen::AngleAxisf(degrees*float(EIGEN_PI/180.),Eigen::Vector3f::UnitY()));return p;
}
struct Mock {
    Room live; bool canRead=true,canBackup=true,canCommit=true,corrupt=false,failRollback=false;int backups=0,writes=0;
    bool read(Room& r){r=live;return canRead;}
    bool backup(const Room&){backups++;return canBackup;}
    bool commit(const Room& r){writes++;if(!canCommit || (writes>1 && failRollback))return false;live=r;if(corrupt && writes==1)live.width+=1;return true;}
};
int main(){
    auto old=pose(2,15),now=pose(-1,-43),standing=pose(-.5f,9);standing.translate(Eigen::Vector3f(-.2f,.7f,-1.2f));
    const auto anchor=SavedStandingInBase(old,standing);
    CHECK(ExpectedStandingToRaw(old,anchor).matrix().isApprox(standing.matrix(),1e-5f));
    for(int i=0;i<4;i++){
        Eigen::Vector3f point(i%2?2.f:-2.f,1,i/2?1.f:-1.f);
        CHECK((old.inverse()*standing*point).isApprox(now.inverse()*ExpectedStandingToRaw(now,anchor)*point,1e-5f));
    }
    StabilityTimer t;t.NoteCandidate(pose(0,0),0);t.NoteCandidate(pose(.2f,1),1.8);t.NoteCandidate(pose(.202f,1.01f),2.1);
    CHECK(!t.IsReady(2.2,2));CHECK(t.IsReady(3.81,2));CHECK(t.Candidate().translation().x()==.202f);
    t.Cancel();CHECK(!t.IsReady(30,0));t.NoteCandidate(old,30);CHECK(t.IsReady(30,0));
    t.NoteCandidate(pose(2,16),31);CHECK(!t.IsReady(32.5,2));CHECK(t.IsReady(33,2));
    t.NoteCandidate(pose(2.006f,16),33);t.NoteCandidate(pose(2.012f,16),34);CHECK(!t.IsReady(35,2));
    CHECK(!ExceedsApplyThreshold(pose(0,0),pose(.049f,9.9f)));CHECK(ExceedsApplyThreshold(pose(0,0),pose(.05f,0)));CHECK(ExceedsApplyThreshold(pose(0,0),pose(0,10.1f)));
    Room r;r.center=standing;r.target="lighthouse";r.reference="virtualdesktop";r.width=2.5f;r.depth=3.25f;r.walls.resize(5);r.walls[4].vCorners[2].v[1]=1.99f;
    Room loaded;CHECK(decode(encode(r),loaded));CHECK(equal(r,loaded));CHECK(loaded.target==r.target && loaded.reference==r.reference);
    CHECK(!decode("[]",loaded));CHECK(!decode("[1,\"x\",false]",loaded));CHECK(!decode(encode(r).substr(0,20),loaded));
    Room wanted=r;wanted.center=now;Mock m{r};CHECK(replace(m,r)==Result::Success && m.writes==0 && m.backups==0);
    m.canRead=false;CHECK(replace(m,wanted)==Result::Read && m.writes==0);m.canRead=true;m.canBackup=false;CHECK(replace(m,wanted)==Result::Backup && m.writes==0);
    m=Mock{r};m.canCommit=false;CHECK(replace(m,wanted)==Result::Commit && m.backups==1 && m.writes==1);
    m=Mock{r};m.corrupt=true;CHECK(replace(m,wanted)==Result::Verify && m.backups==1 && m.writes==2 && equal(m.live,r));
    m=Mock{r};m.corrupt=true;m.failRollback=true;CHECK(replace(m,wanted)==Result::Rollback);
    m=Mock{r};CHECK(replace(m,wanted)==Result::Success && m.backups==1 && m.writes==1 && equal(m.live,wanted));
    wanted.center.linear()(0,0)=123;CHECK(replace(m,wanted)==Result::Invalid);wanted=r;wanted.depth=NAN;CHECK(!valid(wanted));wanted=r;wanted.walls.clear();CHECK(!valid(wanted));
    std::cout<<checks<<" checks passed\n";return 0;
}
