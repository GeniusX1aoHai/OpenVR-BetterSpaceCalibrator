#include "stdafx.h"
#include "AutoChaperone.h"
#include "Calibration.h"
#include "Configuration.h"
#include "RoomData.h"
#include <GLFW/glfw3.h>
#include <optional>

// Target-relative standing pose: F-19-F/OpenVR-SpaceCalibrator 1.5.2-chaperone
// (ae9205d), adapted to hyblocker v1.5.1. No TCP or Guardian API required.
Eigen::Affine3f GetCurrentBaseToRawTransform() {
    Eigen::Vector3d a=CalCtx.calibratedRotation*(EIGEN_PI/180.0);
    auto q=Eigen::AngleAxisd(a[0],Eigen::Vector3d::UnitZ())*Eigen::AngleAxisd(a[1],Eigen::Vector3d::UnitY())
          *Eigen::AngleAxisd(a[2],Eigen::Vector3d::UnitX());
    return (Eigen::Translation3d(CalCtx.calibratedTranslation*.01)*q).cast<float>();
}
namespace AutoChaperone {
namespace {
using namespace ac;
using E=AutoChaperoneError;
using S=AutoChaperoneState;
using namespace AutoChaperoneLogic;
constexpr char key[]="Software\\SpaceCalibrator-AutoChaperone";
AutoChaperoneStatus st;
Room saved;
std::optional<Pose> lastApplied;
StabilityTimer timer;
bool roomSetup=false;

bool store(const char* name,const std::string& bytes) {
    return RegSetKeyValueA(HKEY_CURRENT_USER,key,name,REG_BINARY,bytes.data(),DWORD(bytes.size()))==ERROR_SUCCESS;
}
std::string load(const char* name) {
    DWORD bytes=0;
    if(RegGetValueA(HKEY_CURRENT_USER,key,name,RRF_RT_REG_BINARY,nullptr,nullptr,&bytes)!=ERROR_SUCCESS) return {};
    if(!bytes || bytes>2*1024*1024) return "!";
    std::string text(bytes,'\0');
    if(RegGetValueA(HKEY_CURRENT_USER,key,name,RRF_RT_REG_BINARY,nullptr,text.data(),&bytes)!=ERROR_SUCCESS) return "!";
    return text;
}
void idle() {
    timer.Cancel(); st.elapsedSeconds=0; st.trackingLost=false; st.error=E::None;
    st.state=!st.savedRoom?S::Unconfigured:!st.autoApply?S::Disabled:S::Ready;
}
bool fail(E e,bool suspend=false) {
    timer.Cancel();st.elapsedSeconds=0; st.error=e;st.state=S::Error;st.suspended|=suspend;
    std::cerr<<"Auto Chaperone error "<<int(e)<<std::endl;return false;
}
bool setPrefs(bool on,float delay) {
    if(!store("RoomSettings",std::to_string((on?1000:0)+int(std::lround(delay*10))))) return fail(E::SaveFailed,true);
    st.autoApply=on;st.settleSeconds=delay;return true;
}
struct SteamRoom {
    vr::IVRChaperoneSetup* setup;
    E reason=E::ReadRoomFailed;
    bool read(Room& r) {
        if(!setup){reason=E::SetupUnavailable;return false;}
        setup->RevertWorkingCopy();
        uint32_t count=0;
        setup->GetLiveCollisionBoundsInfo(nullptr,&count);
        if(!count){reason=E::NoBounds;return false;}
        if(count>4096){reason=E::InvalidRoom;return false;}
        Room live;live.walls.resize(count);vr::HmdMatrix34_t center{};
        if(!setup->GetLiveCollisionBoundsInfo(live.walls.data(),&count) || count!=live.walls.size()
            || !setup->GetWorkingStandingZeroPoseToRawTrackingPose(&center)
            || !setup->GetWorkingPlayAreaSize(&live.width,&live.depth)) return false;
        live.center=fromVr(center);
        if(!valid(live)){reason=E::InvalidRoom;return false;}
        r=std::move(live);return true;
    }
    bool backup(const Room& before) {
        const auto data=encode(before);
        if(!store("RoomBackup",data) || load("RoomBackup")!=data) return false;
        st.hasBackup=true;return true;
    }
    bool commit(const Room& r) {
        auto walls=r.walls;auto center=toVr(r.center);
        setup->RevertWorkingCopy();
        setup->SetWorkingCollisionBoundsInfo(walls.data(),uint32_t(walls.size()));
        setup->SetWorkingStandingZeroPoseToRawTrackingPose(&center);
        setup->SetWorkingPlayAreaSize(r.width,r.depth);
        bool ok=setup->CommitWorkingCopy(vr::EChaperoneConfigFile_Live);
        setup->RevertWorkingCopy();return ok;
    }
};
bool writeRoom(const Room& room) {
    if(roomSetup) return fail(E::RoomSetupActive);
    SteamRoom io{vr::VRChaperoneSetup()};
    switch(replace(io,room)) {
    case Result::Success: return true;
    case Result::Read:return fail(io.reason,true);
    case Result::Backup:return fail(E::SaveFailed,true);
    case Result::Commit:return fail(E::CommitFailed,true);
    case Result::Verify:return fail(E::VerifyFailed,true);
    case Result::Rollback:return fail(E::RestoreFailed,true);
    default:return fail(E::InvalidRoom,true);
    }
}
bool tracking(double now) {
    auto ok=[&](int id) {
        if(id<0 || id>=vr::k_unMaxTrackedDeviceCount) return false;
        const auto& pose=CalCtx.devicePoses[id];
        double age=now-CalCtx.poseUpdated[id];
        return pose.poseIsValid && pose.deviceIsConnected && pose.result==vr::TrackingResult_Running_OK
            && CalCtx.poseUpdated[id]>0 && age>=0 && age<.75;
    };
    return ok(0) && ok(CalCtx.referenceID) && ok(CalCtx.targetID);
}
bool check(bool needRoom) {
    if(roomSetup) return fail(E::RoomSetupActive);
    if(needRoom && !st.savedRoom) return fail(E::NoSavedRoom);
    if(!CalCtx.validProfile || !CalCtx.enabled || !CalCtx.hasAppliedCalibrationResult) return fail(E::NoCalibration);
    if(CalCtx.referenceTrackingSystem.empty() || CalCtx.targetTrackingSystem.empty() ||
        CalCtx.referenceTrackingSystem==CalCtx.targetTrackingSystem || (needRoom &&
        (saved.reference!=CalCtx.referenceTrackingSystem || saved.target!=CalCtx.targetTrackingSystem))) return fail(E::WrongSystem);
    if(!std::isfinite(CalCtx.calibratedScale) || std::abs(CalCtx.calibratedScale-1.)>1e-6) return fail(E::UnsupportedScale);
    return rigid(GetCurrentBaseToRawTransform()) || fail(E::InvalidCalibration);
}
bool apply(const Pose& t) {
    if(!check(true)) return false;
    Room wanted=saved;wanted.center=ExpectedStandingToRaw(t,saved.center);
    if(!writeRoom(wanted)) return false;
    lastApplied=t;idle();st.state=S::Aligned;st.suspended=false;return true;
}
void lost() {
    idle();st.trackingLost=true;st.state=S::TrackingLost;st.error=E::TrackingUnavailable;
}
}
void Load() {
    st={}; saved={};timer.Reset();lastApplied.reset();
    Room backup;st.hasBackup=decode(load("RoomBackup"),backup);
    const auto data=load("SavedRoom");
    if(!data.empty()) {
        if(!decode(data,saved) || saved.reference.empty() || saved.target.empty()) {fail(E::ConfigLoadFailed,true);return;}
        st.savedRoom=true;
    }
    const auto pref=load("RoomSettings");
    if(!pref.empty()) {
        if(pref.size()>4 || pref.find_first_not_of("0123456789")!=std::string::npos) {fail(E::ConfigLoadFailed,true);return;}
        int v=std::stoi(pref);
        if(v>1100 || (v>100 && v<1000)) {fail(E::ConfigLoadFailed,true);return;}
        st.autoApply=st.savedRoom && v>=1000;st.settleSeconds=(v%1000)*.1f;
    }
    if(st.autoApply) CalCtx.chaperone.autoApply=false;
    idle();
}
bool SaveRoom() {
    if(!check(false)) return false;
    if(CalCtx.state==CalibrationState::Continuous && !tracking(glfwGetTime())) {lost();return false;}
    SteamRoom io{vr::VRChaperoneSetup()};Room room;
    if(!io.read(room))return fail(io.reason);
    room.reference=CalCtx.referenceTrackingSystem;room.target=CalCtx.targetTrackingSystem;
    room.center=SavedStandingInBase(GetCurrentBaseToRawTransform(),room.center);
    if(!valid(room))return fail(E::InvalidRoom);
    const auto data=encode(room);
    if(!store("SavedRoom",data) || load("SavedRoom")!=data)return fail(E::SaveFailed,true);
    saved=std::move(room);st.savedRoom=true;st.suspended=false;lastApplied.reset();idle();return true;
}
bool ApplyNow() {
    if(!check(true))return false;
    if(CalCtx.state==CalibrationState::Continuous && !tracking(glfwGetTime())) {lost();return false;}
    return apply(GetCurrentBaseToRawTransform());
}
bool RestoreBackup() {
    Room before;
    if(!decode(load("RoomBackup"),before))return fail(E::NoBackup);
    if(!setPrefs(false,st.settleSeconds))return false;
    CalCtx.chaperone.autoApply=false; SaveProfile(CalCtx);
    if(!writeRoom(before))return false;
    idle();st.suspended=false;lastApplied.reset();return true;
}
void SetAutoApply(bool on) {
    if(on && !st.savedRoom){fail(E::NoSavedRoom);return;}
    if(!setPrefs(on,st.settleSeconds))return;
    if(on && CalCtx.chaperone.autoApply){CalCtx.chaperone.autoApply=false;SaveProfile(CalCtx);}
    lastApplied.reset();st.suspended=false;idle();
}
void SetSettleSeconds(float seconds) {
    if(std::isfinite(seconds))setPrefs(st.autoApply,std::round(std::clamp(seconds,0.f,10.f)*10.f)*.1f);
}
void BeginCalibration(){lastApplied.reset();CancelPending();}
void SetRoomSetup(bool active){
    // CommitWorkingCopy can produce a finish event on its own.
    if(roomSetup==active)return;
    roomSetup=active;CancelPending();
    if(active && !st.suspended)fail(E::RoomSetupActive);
}
void CancelPending(){if(!st.suspended)idle();else timer.Cancel();}
const AutoChaperoneStatus& Status(){return st;}
void OnCalibrationResult(const Pose& t,bool continuous,double now) {
    if(!st.autoApply || st.suspended || !check(true))return;
    if(!rigid(t)){fail(E::InvalidCalibration);return;}
    if(!tracking(now)){lost();return;}
    if(!continuous){apply(t);return;}
    if(lastApplied && !ExceedsApplyThreshold(*lastApplied,t)) {idle();st.state=S::Aligned;return;}
    st.trackingLost=false;st.error=E::None;timer.NoteCandidate(t,now);st.state=S::WaitingForStability;
}
void Tick(double now) {
    if(!timer.IsPending())return;
    // Never let a suspended application count as a stable tracking interval.
    if(now-CalCtx.timeLastTick>.75) {lost();return;}
    if(CalCtx.state!=CalibrationState::Continuous || !st.autoApply || st.suspended){CancelPending();return;}
    if(!tracking(now)){lost();return;}
    st.elapsedSeconds=float(timer.Elapsed(now));
    if(timer.IsReady(now,st.settleSeconds)) {
        const auto candidate=timer.Candidate();
        if(!candidate.matrix().isApprox(GetCurrentBaseToRawTransform().matrix(),1e-5f)) {CancelPending();return;}
        apply(candidate);
    }
}
bool CaptureLegacy() {
    SteamRoom io{vr::VRChaperoneSetup()};Room room;
    if(roomSetup)return fail(E::RoomSetupActive);
    if(!io.read(room))return fail(io.reason);
    auto& c=CalCtx.chaperone;c.standingCenter=toVr(room.center);c.geometry=room.walls;
    c.playSpaceSize={{room.width,room.depth}};c.valid=true;return true;
}
bool ApplyLegacy() {
    const auto& c=CalCtx.chaperone;
    if(!c.valid || st.autoApply || st.suspended)return false;
    Room r;r.center=fromVr(c.standingCenter);r.walls=c.geometry;
    r.width=c.playSpaceSize.v[0];r.depth=c.playSpaceSize.v[1];return writeRoom(r);
}
}
