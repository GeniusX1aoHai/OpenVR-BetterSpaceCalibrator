#pragma once
#include "AutoChaperoneLogic.h"
#include <openvr.h>
#include <picojson.h>
#include <vector>
#include <string>
#include <stdexcept>

// Room coordinates: standing -> target for the saved room, standing -> raw
// for a live snapshot. Matrices are stored as 3 rows of 4 values in JSON.
namespace ac {
using Pose = Eigen::Affine3f;
struct Room {
    Pose center = Pose::Identity();
    float width = 0, depth = 0;
    std::vector<vr::HmdQuad_t> walls;
    std::string reference, target;
};
inline bool rigid(const Pose& m) {
    const auto r = m.linear();
    return m.matrix().allFinite() && (r.transpose()*r).isApprox(Eigen::Matrix3f::Identity(), 0.002f)
        && std::abs(r.determinant()-1.f) < .002f && m.translation().norm() < 1000.f;
}
inline bool valid(const Room& r) {
    if (!rigid(r.center) || !(r.width > 0 && r.width <= 200 && r.depth > 0 && r.depth <= 200)
        || r.walls.empty() || r.walls.size() > 4096) return false;
    for (auto& wall : r.walls) for (auto& pt : wall.vCorners) for (float v : pt.v)
        if (!std::isfinite(v) || std::abs(v)>1000.f) return false;
    return true;
}
inline bool equal(const Room& a,const Room& b) {
    if (!valid(a) || !valid(b) || a.walls.size()!=b.walls.size()
        || std::abs(a.width-b.width)>.002f || std::abs(a.depth-b.depth)>.002f
        || (a.center.translation()-b.center.translation()).norm()>.002f
        || AutoChaperoneLogic::RotationDeltaDeg(a.center,b.center)>.1f) return false;
    for (size_t i=0;i<a.walls.size();++i) for(int j=0;j<4;++j) for(int k=0;k<3;++k)
        if(std::abs(a.walls[i].vCorners[j].v[k]-b.walls[i].vCorners[j].v[k])>.002f) return false;
    return true;
}
inline Pose fromVr(const vr::HmdMatrix34_t& m) {
    Pose t=Pose::Identity();
    for(int i=0;i<3;++i) for(int j=0;j<4;++j) t.matrix()(i,j)=m.m[i][j];
    return t;
}
inline vr::HmdMatrix34_t toVr(const Pose& t) {
    vr::HmdMatrix34_t m{};
    for(int i=0;i<3;++i) for(int j=0;j<4;++j) m.m[i][j]=t.matrix()(i,j);
    return m;
}
inline std::string encode(const Room& r) {
    picojson::array a;
    a.emplace_back(1.0); a.emplace_back(r.reference); a.emplace_back(r.target);
    a.emplace_back(double(r.width)); a.emplace_back(double(r.depth));
    const auto m=toVr(r.center);
    for(auto& row:m.m) for(float v:row) a.emplace_back(double(v));
    for(auto& wall:r.walls) for(auto& pt:wall.vCorners) for(float v:pt.v) a.emplace_back(double(v));
    return picojson::value(a).serialize();
}
inline bool decode(const std::string& text,Room& out) {
    picojson::value data;
    if (text.empty() || text.size()>2*1024*1024 || !picojson::parse(data,text).empty() || !data.is<picojson::array>()) return false;
    auto& a=data.get<picojson::array>();
    if(a.size()<29 || (a.size()-17)%12 || a.size()>17+4096*12 || !a[0].is<double>() || a[0].get<double>()!=1
        || !a[1].is<std::string>() || !a[2].is<std::string>()) return false;
    for(size_t i=3;i<a.size();++i) if(!a[i].is<double>() || !std::isfinite(a[i].get<double>()) || std::abs(a[i].get<double>())>1000) return false;
    Room r; r.reference=a[1].get<std::string>(); r.target=a[2].get<std::string>();
    size_t i=3; auto next=[&](){return float(a[i++].get<double>());};
    r.width=next(); r.depth=next(); vr::HmdMatrix34_t m{};
    for(auto& row:m.m) for(float& v:row) v=next();
    r.center=fromVr(m); r.walls.resize((a.size()-17)/12);
    for(auto& wall:r.walls) for(auto& pt:wall.vCorners) for(float& v:pt.v) v=next();
    if(!valid(r)) return false;
    out=std::move(r); return true;
}

enum class Result { Success, Invalid, Read, Backup, Commit, Verify, Rollback };
// An unreadable live room must never be overwritten. Back up the pre-change
// snapshot once, not during rollback. A no-op does not consume the last backup.
template<class IO> Result replace(IO& io,const Room& wanted) {
    if(!valid(wanted)) return Result::Invalid;
    Room before, after;
    if(!io.read(before) || !valid(before)) return Result::Read;
    if(equal(before,wanted)) return Result::Success;
    if(!io.backup(before)) return Result::Backup;
    const bool committed=io.commit(wanted);
    if(io.read(after) && equal(after,wanted) && committed) return Result::Success;
    if(!equal(after,before) && (!io.commit(before) || !io.read(after) || !equal(before,after))) return Result::Rollback;
    return committed? Result::Verify:Result::Commit;
}
}
