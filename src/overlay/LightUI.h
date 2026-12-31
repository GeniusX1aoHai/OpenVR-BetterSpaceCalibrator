#pragma once
#include <imgui/imgui.h>
#include <string>
#include <algorithm>
#include <cmath>

// Fixed, 1200 x 800 logical canvas shared by desktop and OpenVR.
namespace Light {
using V=ImVec2;
using Color=ImU32;
constexpr Color ink=IM_COL32(27,31,36,255), secondary=IM_COL32(92,99,109,255),
    subdued=IM_COL32(108,116,127,255), line=IM_COL32(232,235,240,255),
    paper=IM_COL32(255,255,255,255), red=IM_COL32(245,19,22,255),
    darkRed=IM_COL32(207,16,20,255), soft=IM_COL32(255,236,236,255),
    track=IM_COL32(241,243,246,255), green=IM_COL32(14,132,70,255), mint=IM_COL32(233,249,240,255);
enum class Icon { None, Headset, Target, Room, Save, Apply, Restore, Settings, Wave, Check, Speed, Sliders, Back, Stop, Play, Loop, Device, Info, Edit, Trash, Globe, Chart };
enum class Kind { Normal, Primary, Quiet, Alert, Active, Tab };
void Setup(const std::string& dir, ImTextureID appIcon);
void Canvas();
void Page(int key);
void EndPage();
void at(float x,float y);
void card(float x,float y,float w,float h,float radius=20);
void rule(float x,float y,float w);
void glyph(Icon icon,float x,float y,float size,Color color);
void text(float x,float y,const char* value,Color color=ink,int font=1,float width=0);
void note(float x,float y,const char* value,float w,Color color=secondary);
bool button(const char* id,float x,float y,float w,float h,const char* label,Kind kind=Kind::Normal,Icon icon=Icon::None,bool enabled=true);
bool toggle(const char* id,float x,float y,float w,const char* label,bool on,bool enabled=true,bool compact=false);
void section(float x,float y,Icon icon,const char* title);
void badge(float x,float y,const char* label,bool ok);
void ring(float x,float y,float ratio,bool aligned);
void nav(float x,float w,const char* const* labels,const Icon* icons,int count,int& selected);
void segment(const char* id,float x,float y,float w,const char* const* labels,int count,int& selected);
void Next(float x,float y,float width);
ImFont* font(int index);
// SteamVR can send multiple discrete events per frame. Discard bursts, never
// queue a long tail that can carry the next panel to the end of its list.
inline float wheel(float delta,double now,double& last) {
    if(!std::isfinite(delta) || delta==0 || now-last<.105) return 0;
    last=now;return std::copysign(std::clamp(std::abs(delta)*2.f,.30f,.55f),delta);
}
}
