#include "stdafx.h"
#include "LightUI.h"
#include "Version.h"
#include "UserInterface.h"
#include "Localization.h"
#include "EmbeddedFiles.h"
#include <implot/implot.h>
#include <imgui/imgui_internal.h>
#include <stdexcept>
#include <filesystem>

namespace Light {
namespace {
ImFont* fonts[4]{};
ImTextureID logoTexture{};
float rise=0;
float opacity=1;
V pos(float x,float y){return ImGui::GetWindowPos()+V(x,y+rise);}
ImDrawList* draw(){return ImGui::GetWindowDrawList();}
Color tone(Color col,float alpha=1) {
    float v=opacity*alpha*ImGui::GetStyle().Alpha;
    return (col&0xffffff)|(ImU32(((col>>24)&255)*v+.5f)<<24);
}
Color blend(Color a,Color b,float t) {
    return ImGui::ColorConvertFloat4ToU32(ImLerp(ImGui::ColorConvertU32ToFloat4(a),ImGui::ColorConvertU32ToFloat4(b),ImClamp(t,0.f,1.f)));
}
float smooth(ImGuiID id,float value,float rate=18.f) {
    auto* data=ImGui::GetStateStorage();float prev=data->GetFloat(id,value);
    float next=value+(prev-value)*expf(-rate*std::min(ImGui::GetIO().DeltaTime,.048f));
    if(fabsf(next-value)>.002f)RequestImmediateRedraw();else next=value;
    data->SetFloat(id,next);return next;
}
void box(float x,float y,float w,float h,Color col,float r=12,float a=1) {
    draw()->AddRectFilled(pos(x,y),pos(x+w,y+h),tone(col,a),r);
}
void shadow(float x,float y,float w,float h,float r,float strength=1) {
    for(int i=5;i>=1;--i)box(x-i*.65f,y+2-i*.36f,w+1.3f*i,h+.95f*i,ink,r+i*.55f,(6-i)*.0035f*strength);
}
void labelAt(float x,float y,const char* label,Color c,int idx,float maxW) {
    auto* f=fonts[idx];float sz=f->FontSize;
    const char* end=label+strlen(label); V a=pos(x,y);
    if(maxW>0 && f->CalcTextSizeA(sz,FLT_MAX,0,label,end).x>maxW) {
        const char* clip=nullptr;f->CalcTextSizeA(sz,std::max(1.f,maxW-sz),0,label,end,&clip);
        std::string cropped(label,clip);cropped+="…";draw()->AddText(f,sz,a,tone(c),cropped.c_str());
        if(ImGui::IsMouseHoveringRect(a,a+V(maxW,sz)) && ImGui::IsWindowHovered())ImGui::SetTooltip("%s",label);
    } else draw()->AddText(f,sz,a,tone(c),label,end);
}
}
ImFont* font(int i){return fonts[i];}
void Setup(const std::string& dir, ImTextureID appIcon) {
    logoTexture=appIcon;
    auto& io=ImGui::GetIO();io.ConfigWindowsMoveFromTitleBarOnly=true;
    const float sizes[]={18,22,24,30};
    static const ImWchar ranges[]={0x2000,0x206f,0x3000,0x303f,0x3400,0x9fff,0xff00,0xffef,0};
    wchar_t win[MAX_PATH]{};GetWindowsDirectoryW(win,MAX_PATH);
    for(int i=0;i<4;++i) {
        const auto path=std::filesystem::path(win)/L"Fonts"/(i<2?L"segoeui.ttf":L"seguisb.ttf");
        std::error_code ec;
        if(std::filesystem::exists(path,ec)) {
            auto name=path.u8string();fonts[i]=io.Fonts->AddFontFromFileTTF(reinterpret_cast<const char*>(name.c_str()),sizes[i]);
        }
        if(!fonts[i])fonts[i]=io.Fonts->AddFontFromMemoryCompressedTTF(DroidSans_compressed_data,DroidSans_compressed_size,sizes[i]);
        ImFontConfig cfg{};cfg.MergeMode=true;cfg.OversampleH=2;cfg.OversampleV=1;
        cfg.RasterizerMultiply=i>=2?1.24f:1.05f;
        // Noto CJK's ascender is taller than Segoe UI. Align optical centres.
        cfg.GlyphOffset=V(0,1);
        if(!io.Fonts->AddFontFromFileTTF((dir+"\\Chinese.ttf").c_str(),sizes[i]*1.23f,&cfg,ranges))
            throw std::runtime_error(L("Missing Chinese font. Reinstall Auto Chaperone.","缺少中文字体，请重新安装自动导护对齐版。"));
    }
    io.FontDefault=fonts[1];
    ImGui::StyleColorsLight();ImPlot::StyleColorsLight();auto& s=ImGui::GetStyle();
    s.WindowPadding={16,14};s.FramePadding={13,9};s.ItemSpacing={10,8};s.ItemInnerSpacing={9,8};s.CellPadding={9,5};
    s.FrameRounding=11;s.WindowRounding=22;s.PopupRounding=16;s.GrabRounding=12;s.ChildRounding=15;
    s.ScrollbarSize=21;s.ScrollbarRounding=14;s.GrabMinSize=22;s.WindowBorderSize=0;s.PopupBorderSize=1;s.ChildBorderSize=0;
    auto set=[&](int i,Color c){s.Colors[i]=ImGui::ColorConvertU32ToFloat4(c);};
    set(ImGuiCol_Text,ink);set(ImGuiCol_TextDisabled,subdued);set(ImGuiCol_Border,line);
    set(ImGuiCol_WindowBg,paper);set(ImGuiCol_PopupBg,IM_COL32(255,255,255,252));set(ImGuiCol_ChildBg,0);
    set(ImGuiCol_FrameBg,track);set(ImGuiCol_FrameBgHovered,IM_COL32(230,233,238,255));set(ImGuiCol_FrameBgActive,soft);
    set(ImGuiCol_Button,track);set(ImGuiCol_ButtonHovered,soft);set(ImGuiCol_ButtonActive,IM_COL32(255,212,213,255));
    set(ImGuiCol_Header,soft);set(ImGuiCol_HeaderHovered,IM_COL32(255,225,225,255));set(ImGuiCol_HeaderActive,IM_COL32(255,211,212,255));
    set(ImGuiCol_NavCursor,red);set(ImGuiCol_Separator,line);set(ImGuiCol_SliderGrab,IM_COL32(255,116,118,255));set(ImGuiCol_SliderGrabActive,red);
    set(ImGuiCol_CheckMark,red);set(ImGuiCol_PlotHistogram,red);set(ImGuiCol_ScrollbarBg,track);set(ImGuiCol_ScrollbarGrab,IM_COL32(188,194,203,255));
    set(ImGuiCol_ScrollbarGrabHovered,IM_COL32(148,154,165,255));set(ImGuiCol_ScrollbarGrabActive,darkRed);set(ImGuiCol_ModalWindowDimBg,IM_COL32(15,22,35,82));
    auto& plot=ImPlot::GetStyle();
    plot.PlotPadding=V(7,6);plot.PlotBorderSize=0;plot.LineWeight=1.9f;plot.PlotMinSize=V(80,65);
    plot.LegendPadding=V(6,6);plot.LegendInnerPadding=V(5,3);plot.LegendSpacing=V(6,1);
    plot.Colors[ImPlotCol_FrameBg]=plot.Colors[ImPlotCol_PlotBg]=ImVec4(1,1,1,1);
    plot.Colors[ImPlotCol_AxisText]=ImGui::ColorConvertU32ToFloat4(secondary);
    plot.Colors[ImPlotCol_InlayText]=plot.Colors[ImPlotCol_LegendText]=ImGui::ColorConvertU32ToFloat4(ink);
    plot.Colors[ImPlotCol_AxisGrid]=ImVec4(.89f,.905f,.925f,1);
    plot.Colors[ImPlotCol_AxisTick]=ImVec4(.75f,.78f,.82f,1);
    plot.Colors[ImPlotCol_LegendBg]=ImVec4(1,1,1,.92f);
    plot.Colors[ImPlotCol_LegendBorder]=ImGui::ColorConvertU32ToFloat4(line);
}
void Canvas(){
    rise=0;opacity=1;
    draw()->AddRectFilledMultiColor(pos(0,0),pos(1200,800),paper,IM_COL32(255,248,248,255),IM_COL32(243,245,248,255),IM_COL32(246,248,251,255));
    // Diffuse red reflection behind the translucent navigation surface.
    for(int k=0;k<19;k++)draw()->AddCircleFilled(pos(1070,-44),260.f-10*k,IM_COL32(255,105,110,1),64);
    box(0,0,1200,82,paper,0,.67f);rule(0,82,1200);
    shadow(34,19,44,44,14);
    draw()->AddImage(logoTexture,pos(34,19),pos(78,63));
    text(91,14,"Better Space Calibrator",ink,2);text(92,42,"Auto Chaperone   /   " SPACECAL_VERSION_STRING,secondary,0);
}
void Page(int key){
    static int last=-1;static float age=0;
    if(last!=key){last=key;age=0;}
    age+=std::min(.04f,ImGui::GetIO().DeltaTime);float k=1-std::min(1.f,age/.22f);
    if(k>0)RequestImmediateRedraw();rise=roundf(9*k*k*k);opacity=1-.48f*k*k;
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha,opacity);opacity=1;
}
void EndPage(){ImGui::PopStyleVar();rise=0;}
void at(float x,float y){ImGui::SetCursorPos(V(x,y+rise));}
void Next(float x,float y,float width){at(x,y);ImGui::SetNextItemWidth(width);}
void card(float x,float y,float w,float h,float r) {
    shadow(x,y,w,h,r,.65f);box(x,y,w,h,paper,r,.977f);draw()->AddRect(pos(x,y),pos(x+w,y+h),tone(line),r);
}
void rule(float x,float y,float w){draw()->AddLine(pos(x,y),pos(x+w,y),tone(line));}
void text(float x,float y,const char* value,Color c,int i,float width){labelAt(x,y,value,c,i,width);}
void note(float x,float y,const char* value,float width,Color c){draw()->AddText(fonts[0],fonts[0]->FontSize,pos(x,y),tone(c),value,nullptr,width);}
void glyph(Icon icon,float x,float y,float size,Color color) {
    float u=size/24.f,t=1.85f*u;auto c=tone(color);auto* d=draw();
    auto p=[&](float a,float b){return pos(x+a*u,y+b*u);};
    auto l=[&](float a,float b,float e,float f){d->AddLine(p(a,b),p(e,f),c,t);};
    auto o=[&](float a,float b,float r){d->AddCircle(p(a,b),r*u,c,32,t);};
    auto rect=[&](float a,float b,float e,float f,float r){d->AddRect(p(a,b),p(e,f),c,r*u,0,t);};
    auto arc=[&](float a,float b,float r,float start,float end){d->PathArcTo(p(a,b),r*u,start,end,24);d->PathStroke(c,0,t);};
    switch(icon){
    case Icon::Room:l(3,7,12,2);l(12,2,21,7);l(21,7,21,17);l(21,17,12,22);l(12,22,3,17);l(3,17,3,7);l(3,7,12,12);l(12,12,21,7);l(12,12,12,22);break;
    case Icon::Headset:rect(2,7,22,18,4);l(8,18,11,15);l(11,15,13,15);l(13,15,16,18);l(6,7,8,4);l(8,4,16,4);l(16,4,18,7);break;
    case Icon::Target:o(12,12,8);o(12,12,3);l(12,1,12,6);l(12,18,12,23);l(1,12,6,12);l(18,12,23,12);break;
    case Icon::Apply:case Icon::Check:l(4,12,10,18);l(10,18,21,6);break;
    case Icon::Save:rect(4,3,20,21,3);l(8,3,8,9);l(8,9,16,9);l(16,9,16,3);rect(8,14,16,21,1);break;
    case Icon::Restore:arc(12,12,8.5f,-2.74f,2.5f);l(3,3,3,9);l(3,9,9,9);l(12,7,12,12);l(12,12,16,14);break;
    case Icon::Back:l(14,4,6,12);l(6,12,14,20);break;
    case Icon::Sliders:case Icon::Settings:for(int i=0;i<3;i++){float a=i==1?9:15,b=5+7.f*i;l(3,b,a-3,b);l(a+3,b,21,b);o(a,b,2.5f);}break;
    case Icon::Wave:l(2,12,6,12);l(6,12,9,4);l(9,4,14,20);l(14,20,17,12);l(17,12,22,12);break;
    case Icon::Speed:arc(12,14,9,-3.55f,.4f);l(12,14,17,8);o(12,14,1.7f);l(4,19,20,19);break;
    case Icon::Play:d->AddTriangleFilled(p(7,4),p(20,12),p(7,20),c);break;
    case Icon::Loop:arc(12,12,8.5f,-1.27f,1.3f);arc(12,12,8.5f,1.86f,4.47f);l(15,16,15,21);l(15,21,21,21);l(9,8,9,3);l(9,3,3,3);break;
    case Icon::Stop:d->AddRectFilled(p(5,5),p(19,19),c,3*u);break;
    case Icon::Device:rect(6,3,18,21,5);o(12,9,2);l(10,17,14,17);break;
    case Icon::Info:o(12,12,9);l(12,11,12,17);d->AddCircleFilled(p(12,7.5f),1.25f*u,c);break;
    case Icon::Edit:l(4,16,16,4);l(16,4,20,8);l(20,8,8,20);l(8,20,3,21);l(3,21,4,16);l(13,7,17,11);break;
    case Icon::Trash:l(3,6,21,6);l(9,3,15,3);rect(6,6,18,21,2);l(10,10,10,17);l(14,10,14,17);break;
    case Icon::Globe:o(12,12,9);l(3,12,21,12);d->AddEllipse(p(12,12),V(4*u,9*u),c,0,32,t);break;
    case Icon::Chart:for(int i=0;i<3;i++)d->AddRectFilled(p(4+6.f*i,i==1?4:i?8:12),p(8+6.f*i,20),c,2*u);break;
    default:break;
    }
}
bool button(const char* id,float x,float y,float w,float h,const char* label,Kind kind,Icon icon,bool enabled) {
    at(x,y);auto key=ImGui::GetID(id);ImGui::BeginDisabled(!enabled);
    bool click=ImGui::InvisibleButton(id,V(w,h),ImGuiButtonFlags_EnableNav);
    bool hover=ImGui::IsItemHovered();float over=smooth(key^0x9413,hover?1.f:0.f,23),press=smooth(key^0x71bf,ImGui::IsItemActive()?1.f:0.f,29);
    if(hover)ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    float b=press*1.6f;bool primary=kind==Kind::Primary,alert=kind==Kind::Alert,active=kind==Kind::Active,tab=kind==Kind::Tab;
    auto fill=primary?blend(red,darkRed,over):active?soft:alert?blend(soft,IM_COL32(255,218,218,255),over):blend(track,IM_COL32(225,229,235,255),over);
    auto fg=primary?paper:alert||active?darkRed:tab?blend(secondary,ink,over):ink;
    if(primary && enabled)box(x+1,y+3,w-2,h,red,13,.10f);
    if(!tab)box(x+b,y+b,w-2*b,h-2*b,fill,13,kind==Kind::Quiet?over*.8f:1.f);
    const bool has=icon!=Icon::None;int fi=h>=50?2:1;
    float len=fonts[fi]->CalcTextSizeA(fonts[fi]->FontSize,FLT_MAX,0,label).x;
    const float space=has?30.f:0;float left=x+(w-std::min(w-12,len+space))*.5f;
    float mid=y+h*.5f+roundf(press);
    if(has)glyph(icon,left,mid-11,22,fg);
    text(roundf(left+space),roundf(mid-fonts[fi]->FontSize*.5f),label,fg,fi,w-12-space);
    ImGui::EndDisabled();return click;
}
bool toggle(const char* id,float x,float y,float w,const char* label,bool on,bool enabled,bool compact) {
    // Keep the whole row clickable even with a compact switch.
    const float height=compact?40.f:46.f, cy=y+height/2;
    const float tw=compact?44.f:52.f, r=compact?12.f:14.f;
    const int fi=compact?0:1;
    at(x,y);auto key=ImGui::GetID(id);ImGui::BeginDisabled(!enabled);
    bool clicked=ImGui::InvisibleButton(id,{w,height},ImGuiButtonFlags_EnableNav);
    float over=smooth(key^0x17,ImGui::IsItemHovered()?1.f:0.f);float a=smooth(key^0xe4,on?1.f:0.f,21);
    if(ImGui::IsItemHovered())ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    box(x-7,y,w+14,height,track,12,over*.82f);
    text(x,cy-fonts[fi]->FontSize*.5f,label,compact?secondary:ink,fi,w-tw-10);
    float right=x+w;box(right-tw,cy-r,tw,2*r,blend(IM_COL32(205,210,217,255),red,a),r);
    float x0=right-tw+r+a*(tw-2*r);draw()->AddCircleFilled(pos(x0,cy+1),r-2.3f,tone(ink,.13f),32);
    draw()->AddCircleFilled(pos(x0,cy),r-2.7f,tone(paper),32);
    ImGui::EndDisabled();return clicked;
}
void section(float x,float y,Icon ico,const char* label){glyph(ico,x,y+1,24,red);text(x+35,y,label,ink,2);}
void badge(float x,float y,const char* label,bool ok){float w=fonts[0]->CalcTextSizeA(18,FLT_MAX,0,label).x+37;box(x-w,y,w,30,ok?mint:track,15);draw()->AddCircleFilled(pos(x-w+15,y+15),4,tone(ok?green:subdued),16);text(x-w+26,y+6,label,ok?green:secondary,0);}
void ring(float x,float y,float ratio,bool aligned){
    auto c=aligned?green:red;auto p=pos(x,y);draw()->AddCircleFilled(p,33,tone(aligned?mint:soft),56);
    draw()->AddCircle(p,33,tone(c,.12f),56,3);
    if(ratio>0){draw()->PathArcTo(p,33,-IM_PI*.5f,(-.5f+2.f*std::min(1.f,ratio))*IM_PI,72);draw()->PathStroke(tone(c),0,3);}
    glyph(Icon::Room,x-16,y-16,32,c);
}
static void segments(const char* id,float x,float y,float w,float h,const char* const* labels,const Icon* icons,int n,int& selected) {
    ImGui::PushID(id);box(x,y,w,h,IM_COL32(236,239,243,255),h*.34f,.93f);
    float slot=(w-8)/n;float sx=x+4+smooth(ImGui::GetID("selected"),float(selected),25)*slot;
    shadow(sx,y+4,slot,h-8,12);box(sx,y+4,slot,h-8,paper,12);
    for(int i=0;i<n;i++){
        ImGui::PushID(i);float px=x+4+i*slot;
        if(button("##pick",px,y+4,slot,h-8,labels[i],Kind::Tab,icons?icons[i]:Icon::None))selected=i;
        if(i==selected)box(px+slot*.39f,y+h-7,slot*.22f,3,red,1.5f);
        ImGui::PopID();
    }
    ImGui::PopID();
}
void nav(float x,float w,const char* const* labels,const Icon* icons,int n,int& sel){segments("navigation",x,15,w,52,labels,icons,n,sel);}
void segment(const char* id,float x,float y,float w,const char* const* labels,int n,int& sel){segments(id,x,y,w,52,labels,nullptr,n,sel);}
}
