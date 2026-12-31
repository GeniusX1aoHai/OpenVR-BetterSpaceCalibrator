#include "stdafx.h"
#include "AutoChaperone.h"
#include "Localization.h"
#include "UserInterface.h"
#include "Calibration.h"
#include "Configuration.h"
#include "VRState.h"
#include "CalibrationMetrics.h"
#include "Version.h"

#include <thread>
#include <string>
#include <vector>
#include <algorithm>
#include <imgui/imgui.h>
#include "imgui_extensions.h"

#include "LightUI.h"
#include <implot/implot.h>
#include <cmath>
#include <cstdio>

using namespace Light;
namespace {
constexpr int fixedWindow=ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoResize|
    ImGuiWindowFlags_NoCollapse|ImGuiWindowFlags_NoScrollbar|ImGuiWindowFlags_NoScrollWithMouse|ImGuiWindowFlags_NoSavedSettings;
int page=0, group=0;
bool continuous=false;
static const char* RoomMessage(const AutoChaperoneStatus& s) {
    using E=AutoChaperoneError;
    using S=AutoChaperoneState;
    switch(s.error) {
    case E::NoCalibration:return L("Complete a calibration first.","请先在本次使用中完成一次校准。");
    case E::NoSavedRoom:return L("Save your room first.","请先保存房间。");
    case E::SetupUnavailable:return L("SteamVR room setup is unavailable.","SteamVR 房间接口不可用。");
    case E::NoBounds:return L("No live walls. Enable Chaperone and run Room Setup.","未检测到导护墙。请启用导护并完成 SteamVR 房间设置。");
    case E::ReadRoomFailed:return L("Cannot read the current room.","无法读取当前房间。");
    case E::InvalidRoom:return L("Invalid room data. Check your bounds.","房间数据无效，请核对导护边界。");
    case E::InvalidCalibration:return L("Invalid calibration. Recalibrate.","校准数据无效，请重新校准。");
    case E::CommitFailed:return L("SteamVR rejected the room update. Check your walls.","SteamVR 未能提交房间，请核对边界。");
    case E::VerifyFailed:return L("Room verification failed. Previous room restored.","更新后验证失败，已还原原房间。");
    case E::SaveFailed:return L("Could not save settings or backup. Check permissions.","配置或备份写入失败，请检查权限。");
    case E::ConfigLoadFailed:return L("Invalid stored room or settings. Check and save again.","保存的房间或设置无效，请核对后重新保存。");
    case E::NoBackup:return L("No valid backup available.","没有可用的备份。");
    case E::WrongSystem:return L("Tracking systems changed. Check your room and recalibrate.","追踪系统已改变，请核对房间并重新校准。");
    case E::TrackingUnavailable:return L("Tracking lost. Waiting for a new calibration.","追踪丢失，等待新的校准结果。");
    case E::RoomSetupActive:return L("Room Setup is active. Finish it first.","请先完成 SteamVR 房间设置。");
    case E::RestoreFailed:return L("Rollback failed! Stop moving and verify the physical boundaries.","还原失败！请停止移动，确认现实房间和导护墙的位置。");
    case E::UnsupportedScale:return L("Room alignment requires a playspace scale of 1.","房间对齐要求活动空间缩放为 1 倍。");
    default:break;
    }
    switch(s.state) {
    case S::Unconfigured:return L("No room saved", "未保存房间");
    case S::Disabled:return L("Room saved · Auto off", "房间已保存 · 自动对齐关闭");
    case S::WaitingForStability:return L("Waiting for stability", "等待校准稳定");
    case S::Aligned:return L("Room aligned", "房间已对齐");
    default:return L("Waiting for calibration", "等待校准");
    }
}

void Confirm(const char* id,const char* question,void (*action)()) {
    ImGui::SetNextWindowPos({600,400},ImGuiCond_Always,{.5f,.5f});
    ImGui::SetNextWindowSize({610,204},ImGuiCond_Always);
    if(ImGui::BeginPopupModal(id,nullptr,fixedWindow)) {
        ImGui::PushFont(font(2));ImGui::SetCursorPos({28,27});ImGui::PushTextWrapPos(582);
        ImGui::TextUnformatted(question);ImGui::PopTextWrapPos();ImGui::PopFont();
        if(button("cancel",26,128,264,50,L("Cancel","取消")))ImGui::CloseCurrentPopup();
        if(button("confirm",308,128,276,50,L("Confirm","确认"),Kind::Primary)) { action();ImGui::CloseCurrentPopup(); }
        ImGui::EndPopup();
    }
}
void RoomCard(float y,bool expanded=false) {
    const auto& s=AutoChaperone::Status();using S=AutoChaperoneState;
    card(32,y,1136,expanded?184.f:158.f);
    const bool waiting=s.state==S::WaitingForStability;
    const float phase=waiting && s.settleSeconds>0?s.elapsedSeconds/s.settleSeconds:0;
    const float titleX=expanded?143.f:151.f;
    ring(expanded?91.f:94.f,y+(expanded?46:78),phase,s.state==S::Aligned);
    text(titleX,y+(expanded?12:18),L("Auto Chaperone","自动导护对齐"),ink,expanded?3:2);
    char status[320];
    if(waiting)snprintf(status,sizeof status,"%s    %.1f / %.1f s",RoomMessage(s),s.elapsedSeconds,s.settleSeconds);
    else snprintf(status,sizeof status,"%s",RoomMessage(s));
    text(titleX,y+(expanded?49:52),status,s.error!=AutoChaperoneError::None?darkRed:secondary,0,expanded?761.f:974.f);
    if(toggle("RoomAuto",expanded?948.f:897.f,y+(expanded?18:8),expanded?192.f:243.f,L("Auto-align","自动对齐"),s.autoApply,s.savedRoom))
        AutoChaperone::SetAutoApply(!s.autoApply);
    const float by=y+(expanded?88:87), bh=expanded?54.f:49.f;
    if(button("SaveRoom",expanded?56.f:151.f,by,expanded?352.f:190.f,bh,L("Save room","保存房间"),Kind::Normal,Icon::Save)) {
        if(s.savedRoom)ImGui::OpenPopup("##ReplaceRoom");else AutoChaperone::SaveRoom();
    }
    if(button("ApplyRoom",expanded?424.f:353.f,by,expanded?352.f:198.f,bh,L("Apply now","立即应用"),Kind::Primary,Icon::Apply,s.savedRoom))AutoChaperone::ApplyNow();
    if(button("UndoRoom",expanded?792.f:563.f,by,expanded?352.f:207.f,bh,L("Restore backup","恢复备份"),Kind::Normal,Icon::Restore,s.hasBackup))ImGui::OpenPopup("##UndoRoom");
    const auto hint=s.suspended?L("Writes paused. Check the room before enabling again.","自动写入暂停，请核对房间后重新启用。"):
        L("Verify walls and floor first. Applying replaces floor and Space Drag offsets.","保存前请核对墙面与地板。应用将覆盖地板调整和空间拖动偏移。");
    if(expanded){
        glyph(Icon::Info,57,y+153,18,s.suspended?darkRed:subdued);
        text(84,y+153,hint,s.suspended?darkRed:secondary,0,1050);
    }else note(795,y+89,hint,344,s.suspended?darkRed:secondary);
    Confirm("##ReplaceRoom",L("Replace the saved room with the current verified bounds?","确认当前边界正确，并覆盖已保存的房间？"),[]{AutoChaperone::SaveRoom();});
    Confirm("##UndoRoom",L("Restore the previous live room and disable automatic alignment?","恢复上一次写入前的房间并关闭自动对齐？"),[]{AutoChaperone::RestoreBackup();});
}
void Speed(float x,float y,float w) {
    const char* labels[]={L("Fast","快速"),L("Slow","慢速"),L("Very slow","非常慢")};
    int v=int(CalCtx.calibrationSpeed);segment("speed",x,y,w,labels,3,v);
    CalCtx.calibrationSpeed=CalibrationContext::Speed(v);
}
void ScaleSlider(const char* id,float x,float y,float w,double& value,double scale,double lo,double hi,bool clamp=true) {
    float tmp=float(value*scale);Next(x,y,w);
    if(ImGui::SliderFloat(id,&tmp,float(lo),float(hi),"%.2f",clamp?ImGuiSliderFlags_AlwaysClamp:0))value=tmp/scale;
}
void Adjust(const char* id,float y,const char* label,double& v,double initial=0) {
    ImGui::PushID(id);text(363,y+10,label);Next(664,y,188);ImGui::InputDouble("##value",&v,0,0,"%.2f");
    if(button("down",866,y,65,42,"-"))v-=.01;
    if(button("up",940,y,65,42,"+"))v+=.01;
    if(button("reset",1015,y,112,42,L("Reset","重置"),Kind::Quiet,Icon::Restore))v=initial;
    ImGui::PopID();
}
void Settings() {
    const char* names[]={L("General","通用"),L("Calibration speed","校准速度"),L("Continuous","持续校准"),L("Offsets & scale","偏移与缩放"),L("About","关于")};
    const Icon icons[]={Icon::Globe,Icon::Speed,Icon::Loop,Icon::Sliders,Icon::Info};
    card(32,106,264,638);text(59,136,L("Settings","设置"),ink,3);
    for(int i=0;i<5;i++) {
        ImGui::PushID(i);
        if(button("group",48,198+68.f*i,232,55,names[i],group==i?Kind::Active:Kind::Quiet,icons[i]))group=i;
        ImGui::PopID();
    }
    rule(54,582,220);note(59,603,L("Reset calibration tuning only. Your saved room stays intact.","仅重置校准参数，不会删除已保存的房间。"),208);
    if(button("resetTuning",50,668,228,48,L("Reset settings","重置校准设置"),Kind::Normal,Icon::Restore))CalCtx.ResetConfig();
    Page(20+group);card(316,106,852,638);text(352,136,names[group],ink,3);rule(352,190,780);
    if(group==0) {
        section(356,222,Icon::Globe,L("Interface language","界面语言"));
        const char* choices[]={L("System default","跟随系统"),"English","简体中文"};int language=int(Loc::GetLanguage());
        segment("language",356,268,770,choices,3,language);if(language!=int(Loc::GetLanguage()))Loc::SetLanguage(UiLanguage(language));
        rule(356,359,770);section(356,398,Icon::Room,L("Chaperone delay","导护稳定等待"));
        float delay=AutoChaperone::Status().settleSeconds;
        char time[24];snprintf(time,sizeof time,"%.1f s",delay);text(1033,392,time,darkRed,3);
        if(button("minusDelay",356,462,58,48,"-"))AutoChaperone::SetSettleSeconds(delay-.1f);
        Next(430,466,618);
        if(ImGui::SliderFloat("##settle",&delay,0,10,"%.1f s",ImGuiSliderFlags_AlwaysClamp))AutoChaperone::SetSettleSeconds(delay);
        if(button("plusDelay",1064,462,62,48,"+"))AutoChaperone::SetSettleSeconds(delay+.1f);
        text(433,521,L("Immediate","立即应用"),secondary,0);text(991,521,"10 s",secondary,0);
        note(356,576,L("Only continuous room alignment waits. Larger corrections restart the timer. Tracking and manual actions are never delayed.","只影响持续校准时的自动导护对齐。新的明显修正会重新计时，不会延迟设备追踪、手动应用或单次校准。"),749);
        note(356,665,continuous?L("Room actions are on the Status tab.","保存、应用和恢复房间请前往状态页。"):L("Room actions are on the Calibration tab.","保存、应用和恢复房间请前往校准页。"),744,subdued);
    } else if(group==1) {
        auto& a=CalCtx.alignmentSpeedParams;
        text(352,222,L("Sample speed","采样速度"));Speed(582,205,550);rule(352,280,780);
        text(352,307,L("Correction","修正档位"),secondary,0);text(508,307,L("Translation · mm","平移 · 毫米"),secondary,0);
        text(735,307,L("Rotation · deg","旋转 · 度"),secondary,0);text(955,307,L("Speed","对齐速度"),secondary,0);
        const char* rows[]={L("Decel","减速"),L("Slow","低速"),L("Fast","高速")};
        double* t[]={&a.thr_trans_tiny,&a.thr_trans_small,&a.thr_trans_large};double* r[]={&a.thr_rot_tiny,&a.thr_rot_small,&a.thr_rot_large};
        double* speed[]={&a.align_speed_tiny,&a.align_speed_small,&a.align_speed_large};double deg=180/EIGEN_PI;
        for(int i=0;i<3;i++) {
            ImGui::PushID(i);float y=350+77.f*i;text(352,y+10,rows[i]);
            ScaleSlider("##translation",494,y,202,*t[i],1000,i?*t[i-1]*1000:0,i==2?50:20);
            ScaleSlider("##rotation",713,y,202,*r[i],deg,i?*r[i-1]*deg:0,5<<i);
            ScaleSlider("##rate",932,y,198,*speed[i],1,0,2,false);ImGui::PopID();
        }
        rule(352,589,780);note(352,619,L("Translation and rotation thresholds select the correction speed as drift changes. Sample speed controls how much motion is collected before calibration.","平移与旋转阈值决定漂移发生后切换到哪个修正档位。采样速度决定完成校准前需要收集的运动样本数量。"),766);
    } else if(group==2) {
        auto row=[](float y,const char* id,const char* title,float& value,float lo,float hi,const char* format,const char* hint) {
            text(356,y,title,ink,2);Next(758,y-6,363);ImGui::SliderFloat(id,&value,lo,hi,format);
            note(356,y+57,hint,758);if(y<500)rule(356,y+117,769);
        };
        row(234,"##recalibrate",L("Recalibration threshold","重新校准阈值"),CalCtx.continuousCalibrationThreshold,1.01f,10,"%.2f",L("A higher threshold requires a larger improvement before realigning trackers.","只有新校准的质量提升达到阈值才会重新对齐。数值越大，重新校准越少。"));
        row(397,"##relative",L("Maximum relative error","最大相对误差"),CalCtx.maxRelativeErrorThreshold,.01f,1,"%.3f",L("Reject relative calibration results above this error limit.","相对校准误差超过此值时，放弃本次结果。"));
        row(560,"##jitter",L("Jitter threshold","抖动阈值"),CalCtx.jitterThreshold,.1f,10,"%.1f",L("Larger values tolerate noisier tracking but may reduce accuracy.","数值越大，允许的抖动越多，但可能降低校准精度。"));
    } else if(group==3) {
        section(356,228,Icon::Target,L("Tracker offset","追踪器偏移"));
        Adjust("x",287,"X",CalCtx.continuousCalibrationOffset.x());Adjust("y",356,"Y",CalCtx.continuousCalibrationOffset.y());Adjust("z",425,"Z",CalCtx.continuousCalibrationOffset.z());
        rule(356,504,769);Adjust("scale",552,L("Playspace scale","活动空间缩放"),CalCtx.calibratedScale,1);
        note(359,633,L("Room alignment requires a playspace scale of 1.00.","导护对齐要求活动空间缩放为 1.00。"),753);
    } else {
        section(356,232,Icon::Info,"Better Space Calibrator · Auto Chaperone");text(356,282,SPACECAL_VERSION_STRING,secondary);
        note(356,346,L("An unofficial edition based on Hyblocker 1.5.1, with target-relative room alignment adapted from F-19-F.","基于 Hyblocker 1.5.1 的非官方版本，移植了 F-19-F 的房间相对对齐功能。"),740);
        rule(356,436,773);text(356,473,L("Contributors","贡献者"),ink,2);
        text(356,526,"Hyblocker   ·   F-19-F   ·   pushrax   ·   bd_   ·   ArcticFox",secondary);
        text(356,567,"tach   ·   hekky   ·   pimaker   ·   Space Calibrator contributors",secondary);
        note(356,660,L("License notices are included with this installation.","许可与第三方声明随安装包提供。"),758);
    }
    EndPage();
}
void deviceInfo(bool ref) {
    auto& dev=ref?CalCtx.referenceStandby:CalCtx.targetStandby;
    int id=ref?CalCtx.referenceID:CalCtx.targetID;
    bool good=ref?CalCtx.ReferencePoseIsValidSimple():CalCtx.TargetPoseIsValidSimple();
    const float x=ref?32.f:600.f;
    glyph(ref?Icon::Headset:Icon::Target,x+20,114,21,secondary);
    text(x+51,116,ref?L("Reference device","参考设备"):L("Target device","目标设备"),secondary,0,139);
    const float start=x+(Loc::IsChinese()?139.f:197.f);
    const char* name=dev.model.empty()?L("Waiting for device","等待设备"):dev.model.c_str();
    text(start,114,name,ink,1,x+410-start);
    badge(x+547,110,id<0?L("Not found","未找到"):good?L("Tracking","追踪正常"):L("Not tracking","未追踪"),good);
    at(x+6,99);
    ImGui::InvisibleButton(ref?"##refDetails":"##targetDetails",{556,52});
    if(ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort)) {
        ImGui::BeginTooltip();ImGui::TextUnformatted(name);
        if(!dev.trackingSystem.empty())ImGui::TextDisabled("%s",dev.trackingSystem.c_str());
        if(!dev.serial.empty())ImGui::TextUnformatted(dev.serial.c_str());
        ImGui::EndTooltip();
    }
}
void plots(int rows,float y,float h) {
    card(32,y,1136,h);at(44,y+10);
    ImGui::BeginChild("##Plots",{1112,h-20},0,fixedWindow);
    ImGui::PushFont(font(0));ShowCalibrationDebug(rows,3);ImGui::PopFont();ImGui::EndChild();
}
void StatusPage() {
    // 1200 x 800: one device strip, room controls, two compact switch rows,
    // then give all remaining space above the status line to the charts.
    card(32,96,1136,58,17);deviceInfo(true);deviceInfo(false);
    RoomCard(166,true);
    card(32,362,1136,92,17);auto& c=CalCtx;
    auto sw=[](const char* id,int col,int row,const char* label,bool& on){
        if(toggle(id,57.f+col*376,367.f+row*42,330,label,on,true,true))on=!on;
    };
    sw("hide",0,0,L("Hide tracker","隐藏追踪器"),c.quashTargetInContinuous);
    sw("static",1,0,L("Static recalibration","静态重校准"),c.enableStaticRecalibration);
    sw("logs",2,0,L("Debug logs","调试日志"),Metrics::enableLogs);
    sw("lock",0,1,L("Lock relative transform","锁定相对变换"),c.lockRelativePosition);
    sw("triggers",1,1,L("Require triggers","需要按下扳机"),c.requireTriggerPressToApply);
    sw("outliers",2,1,L("Ignore outliers","忽略异常值"),c.ignoreOutliers);
    bool debug=Metrics::enableLogs;
    plots(1,466,debug?230:286);
    if(debug) {
        if(button("break",32,704,344,43,L("Disrupt calibration","打乱校准"),Kind::Alert))ImGui::OpenPopup("##Debug");
        Confirm("##Debug",L("Disrupt tracking for debugging?","确认打乱追踪用于调试？"),[]{DebugApplyRandomOffset();});
        if(button("mark",390,704,289,43,L("Mark logs","标记日志")))Metrics::WriteLogAnnotation("MARK LOGS");
    }
    std::string summary;
    for(const auto& msg:c.messages)if(msg.type==CalibrationContext::Message::String)summary+=msg.str;
    std::replace(summary.begin(),summary.end(),'\n',' ');
    text(36,765,summary.c_str(),secondary,0,895);
}
void BuildSystemSelection(const VRState &state)
{
    if(state.trackingSystems.empty())return;
    const float paneWidth=514;
	int currentReferenceSystem = -1;
	int currentTargetSystem = -1;
	int firstReferenceSystemNotTargetSystem = -1;

	std::vector<const char *> referenceSystems;
	for (auto &str : state.trackingSystems)
	{
		if (str == CalCtx.referenceTrackingSystem)
		{
			currentReferenceSystem = (int) referenceSystems.size();
		}
		else if (firstReferenceSystemNotTargetSystem == -1 && str != CalCtx.targetTrackingSystem)
		{
			firstReferenceSystemNotTargetSystem = (int) referenceSystems.size();
		}
		referenceSystems.push_back(str.c_str());
	}

	if (currentReferenceSystem == -1 && CalCtx.referenceTrackingSystem == "")
	{
		if (CalCtx.state == CalibrationState::ContinuousStandby) {
			auto iter = std::find(state.trackingSystems.begin(), state.trackingSystems.end(), CalCtx.referenceStandby.trackingSystem);
			if (iter != state.trackingSystems.end()) {
				currentReferenceSystem = (int) (iter - state.trackingSystems.begin());
			}
		}
		else {
			currentReferenceSystem = firstReferenceSystemNotTargetSystem;
		}
	}

	at(54,166);ImGui::PushItemWidth(paneWidth);
	ImGui::Combo("##ReferenceTrackingSystem", &currentReferenceSystem, &referenceSystems[0], (int) referenceSystems.size());

	if (currentReferenceSystem != -1 && currentReferenceSystem < (int) referenceSystems.size())
	{
		CalCtx.referenceTrackingSystem = std::string(referenceSystems[currentReferenceSystem]);
		if (CalCtx.referenceTrackingSystem == CalCtx.targetTrackingSystem)
			CalCtx.targetTrackingSystem = "";
	}

	if (CalCtx.targetTrackingSystem == "") {
		if (CalCtx.state == CalibrationState::ContinuousStandby) {
			auto iter = std::find(state.trackingSystems.begin(), state.trackingSystems.end(), CalCtx.targetStandby.trackingSystem);
			if (iter != state.trackingSystems.end()) {
				currentTargetSystem = (int) (iter - state.trackingSystems.begin());
			}
		}
		else {
			currentTargetSystem = 0;
		}
	}

	std::vector<const char *> targetSystems;
	for (auto &str : state.trackingSystems)
	{
		if (str != CalCtx.referenceTrackingSystem)
		{
			if (str != "" && str == CalCtx.targetTrackingSystem)
				currentTargetSystem = (int) targetSystems.size();
			targetSystems.push_back(str.c_str());
		}
	}

	at(632,166);
	ImGui::Combo("##TargetTrackingSystem", &currentTargetSystem, targetSystems.data(), (int) targetSystems.size());

	if (currentTargetSystem != -1 && currentTargetSystem < targetSystems.size())
	{
		CalCtx.targetTrackingSystem = std::string(targetSystems[currentTargetSystem]);
	}

	ImGui::PopItemWidth();
}

void BuildDeviceSelection(const VRState &state, int &initialSelected, const std::string &system, StandbyDevice &standbyDevice)
{
	int selected = initialSelected;
	if (selected != -1)
	{
		bool matched = false;
		for (auto &device : state.devices)
		{
			if (device.trackingSystem != system)
				continue;

			if (selected == device.id)
			{
				matched = true;
				break;
			}
		}

		if (!matched)
		{
			// Device is no longer present.
			selected = -1;
		}
	}

	bool standby = CalCtx.state == CalibrationState::ContinuousStandby;

	if (selected == -1 && !standby)
	{
		for (auto &device : state.devices)
		{
			if (device.trackingSystem != system)
				continue;

			if (device.controllerRole == vr::TrackedControllerRole_LeftHand)
			{
				selected = device.id;
				break;
			}
		}

		if (selected == -1) {
			for (auto& device : state.devices)
			{
				if (device.trackingSystem != system)
					continue;
				
				selected = device.id;
				break;
			}
		}
	}

	int count=0;
    for (const auto& device:state.devices) {
        if(device.trackingSystem!=system)continue;
        ImGui::PushID(device.id);
        const bool current=selected==device.id;
        auto start=ImGui::GetCursorPos();float w=ImGui::GetContentRegionAvail().x;
        if(ImGui::Selectable("##device",current,ImGuiSelectableFlags_None,{w,41}))selected=device.id;
        auto here=ImGui::GetCursorPos();float y=start.y+9;
        glyph(current?Icon::Check:device.deviceClass==vr::TrackedDeviceClass_HMD?Icon::Headset:Icon::Device,11,y,22,current?darkRed:subdued);
        text(44,y,device.model.c_str(),current?darkRed:ink,1,w-210);
        text(w-160,y+2,device.serial.c_str(),secondary,0,151);
        ImGui::PopID();++count;
    }
    if(!count)ImGui::TextDisabled("%s",L("No devices found","未检测到设备"));
    if (selected != initialSelected) {
		const auto& device = std::find_if(state.devices.begin(), state.devices.end(), [&](const auto& d) { return d.id == selected; });
		if (device == state.devices.end()) { initialSelected=-1;return; }

		initialSelected = selected;
		standbyDevice.trackingSystem = system;
		standbyDevice.model = device->model;
		standbyDevice.serial = device->serial;
	}
}


void DeviceList(const VRState& state,bool ref) {
    float x=ref?32.f:610.f;
    at(x+18,223);ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,V(0,5));
    ImGui::BeginChild(ref?"ReferenceList":"TargetList",{522,169},0,ImGuiWindowFlags_NoMove);
    if(ref)BuildDeviceSelection(state,CalCtx.referenceID,CalCtx.referenceTrackingSystem,CalCtx.referenceStandby);
    else BuildDeviceSelection(state,CalCtx.targetID,CalCtx.targetTrackingSystem,CalCtx.targetStandby);
    ImGui::EndChild();ImGui::PopStyleVar();
}
void Home() {
    const auto state=VRState::Load();auto& c=CalCtx;
    for(int i=0;i<2;i++) {
        float x=i?610.f:32.f;card(x,102,558,307);
        section(x+23,123,i?Icon::Target:Icon::Headset,i?L("Target space","目标空间"):L("Reference space","参考空间"));
        if(state.trackingSystems.empty())text(x+23,174,L("No tracking systems","未检测到追踪系统"),secondary);
    }
    auto ref=c.referenceTrackingSystem,tar=c.targetTrackingSystem;
    BuildSystemSelection(state);
    if(ref!=c.referenceTrackingSystem || tar!=c.targetTrackingSystem){c.hasAppliedCalibrationResult=false;AutoChaperone::CancelPending();}
    DeviceList(state,true);DeviceList(state,false);
    bool ok=c.referenceID>=0 && c.targetID>=0 && c.referenceID!=c.targetID;
    card(32,425,1136,93);Speed(52,445,369);
    if(button("identify",435,446,154,50,L("Identify","识别设备"),Kind::Quiet,Icon::Device,ok)) {
        for(int i=0;i<100;i++) {
            vr::VRSystem()->TriggerHapticPulse(c.targetID,0,2000);vr::VRSystem()->TriggerHapticPulse(c.referenceID,0,2000);
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
    }
    if(button("start",605,445,242,52,L("Start calibration","单次校准"),Kind::Normal,Icon::Play,ok)) {
        ImGui::OpenPopup("##CalProgress");StartCalibration();
    }
    if(button("continuous",861,445,285,52,L("Continuous calibration","持续校准"),Kind::Primary,Icon::Loop,ok))StartContinuousCalibration();
    RoomCard(534);
    if(button("legacy",32,708,272,43,L("Copy / paste bounds","复制或粘贴导护边界"),Kind::Quiet,Icon::Room))ImGui::OpenPopup("##Legacy");
    if(c.validProfile) {
        if(button("edit",759,708,208,43,L("Edit calibration","编辑校准"),Kind::Quiet,Icon::Edit))c.state=CalibrationState::Editing;
        if(button("clear",972,708,196,43,L("Clear calibration","清除校准"),Kind::Quiet,Icon::Trash)) {
            AutoChaperone::CancelPending();c.hasAppliedCalibrationResult=false;c.Clear();SaveProfile(c);
        }
    }
    if(c.validProfile && !c.enabled)text(36,765,L("Reference headset not detected. Profile inactive.","未检测到参考头显，校准配置已停用。"),darkRed,0);
    ImGui::SetNextWindowSize({732,332},ImGuiCond_Always);ImGui::SetNextWindowPos({600,400},ImGuiCond_Always,{.5f,.5f});
    if(ImGui::BeginPopupModal("##Legacy",nullptr,fixedWindow)) {
        section(30,28,Icon::Room,L("Copy / paste bounds","复制或粘贴导护边界"));
        note(30,82,L("This is a static copy. Disable Auto Chaperone to paste it or use automatic paste.","此处保存固定的边界副本。关闭自动导护对齐后，才可粘贴或启用自动粘贴。"),654);
        bool paste=c.chaperone.valid && !AutoChaperone::Status().autoApply;
        if(button("copy",30,144,322,46,L("Copy to profile","复制到配置"),Kind::Normal,Icon::Save)){LoadChaperoneBounds();SaveProfile(c);}
        if(button("paste",365,144,332,46,L("Paste bounds","粘贴边界"),Kind::Normal,Icon::Apply,paste))ApplyChaperoneBounds();
        if(toggle("autoPaste",37,200,648,L("Paste automatically when geometry resets","边界重置时自动粘贴"),c.chaperone.autoApply,paste)){c.chaperone.autoApply=!c.chaperone.autoApply;SaveProfile(c);}
        if(button("return",497,264,202,46,L("Done","完成"),Kind::Primary))ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
}
void Progress() {
    ImGui::SetNextWindowSize({880,590},ImGuiCond_Always);ImGui::SetNextWindowPos({600,400},ImGuiCond_Always,{.5f,.5f});
    if(ImGui::BeginPopupModal("##CalProgress",nullptr,fixedWindow)) {
        section(34,31,Icon::Target,L("Calibration progress","校准进度"));
        at(34,94);ImGui::BeginChild("##Steps",{812,388},0,ImGuiWindowFlags_NoMove);
        for(auto& msg:CalCtx.messages) {
            if(msg.type==CalibrationContext::Message::String)ImGui::TextWrapped("%s",msg.str.c_str());
            else ImGui::ProgressBar(msg.target?float(msg.progress)/msg.target:0,{800,32});
        }
        ImGui::EndChild();
        if(CalCtx.state==CalibrationState::None && button("close",605,508,241,51,L("Close","关闭"),Kind::Primary))ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
}
void Editor() {
    card(32,105,1136,636);section(65,138,Icon::Edit,L("Edit calibration","编辑校准"));
    const char* axes[]={L("Yaw","偏航角"),L("Pitch","俯仰角"),L("Roll","横滚角"),"X","Y","Z",L("Scale","缩放比例")};
    int axis[]={1,2,0};
    for(int i=0;i<7;++i){float x=67.f+360*(i%3),y=220.f+125*(i/3);text(x,y,axes[i]);ImGui::PushID(i);Next(x,y+34,322);
        auto val=i<3?&CalCtx.calibratedRotation(axis[i]):i<6?&CalCtx.calibratedTranslation(i-3):&CalCtx.calibratedScale;
        ImGui::InputDouble("##edit",val,i<3?.1:i<6?1:.0001,i<3?1:i<6?10:.01,"%.8f");ImGui::PopID();}
    if(button("save",822,648,310,55,L("Save profile","保存配置"),Kind::Primary,Icon::Save)){SaveProfile(CalCtx);CalCtx.state=CalibrationState::None;}
}
}
void BuildMainWindow(bool inVR) {
    auto& c=CalCtx;
    bool live=c.state==CalibrationState::Continuous || c.state==CalibrationState::ContinuousStandby;
    if(live!=continuous){continuous=live;page=0;group=0;}
    ImGui::SetNextWindowPos({0,0});ImGui::SetNextWindowSize({1200,800});
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,V(0,0));ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding,0);
    ImGui::Begin("##SpaceCalibrator",nullptr,fixedWindow);ImGui::PopStyleVar(2);Canvas();
    const bool editing=c.state==CalibrationState::Editing;
    if(live){
        const char* labels[]={L("Status","状态"),L("Graphs","图表"),L("Settings","设置")};
        Icon icons[]={Icon::Wave,Icon::Chart,Icon::Settings};nav(485,474,labels,icons,3,page);
        if(button("stop",976,18,192,46,L("Stop","停止持续校准"),Kind::Alert,Icon::Stop))EndContinuousCalibration();
    } else if(!editing && c.state==CalibrationState::None) {
        const char* labels[]={L("Calibration","校准"),L("Settings","设置")};Icon icons[]={Icon::Target,Icon::Settings};nav(807,361,labels,icons,2,page);
    }
    if((live && page==2)||(!live && page==1 && !editing))Settings();
    else {
        Page(live?10+page:editing?3:1);
        if(live){if(page==0)StatusPage();else plots(2,96,656);}
        else if(editing)Editor();
        else {if(c.state==CalibrationState::None) Home();Progress();}
        EndPage();
    }
    if(inVR)text(917,765,L("Close VR panel to use mouse","关闭 VR 面板后可使用鼠标"),subdued,0,255);
    ImGui::End();
}
