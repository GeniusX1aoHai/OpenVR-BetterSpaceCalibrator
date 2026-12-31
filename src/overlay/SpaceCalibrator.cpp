#include "stdafx.h"
#include "Calibration.h"
#include "AutoChaperone.h"
#include "Localization.h"
#include <filesystem>
#include <string>
#include "Configuration.h"
#include "EmbeddedFiles.h"
#include "UserInterface.h"
#include "LightUI.h"

#include <imgui/imgui.h>
#include <imgui/imgui_internal.h>
#include <imgui/backends/imgui_impl_glfw.h>
#include <imgui/backends/imgui_impl_opengl3.h>
#include <implot/implot.h>
#include <GL/gl3w.h>
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3.h>
#include <GLFW/glfw3native.h>
#include <openvr.h>
#include <direct.h>
#include <chrono>
#include <thread>
#include <dwmapi.h>
#include <algorithm>

#include <stb_image.h>

#pragma comment(linker,"\"/manifestdependency:type='win32' \
name='Microsoft.Windows.Common-Controls' version='6.0.0.0' \
processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

#define OPENVR_APPLICATION_KEY "pushrax.SpaceCalibrator"

extern "C" __declspec(dllexport) DWORD NvOptimusEnablement = 0x00000001;
extern "C" __declspec(dllexport) DWORD AmdPowerXpressRequestHighPerformance = 0x00000001;

void CreateConsole()
{
	static bool created = false;
	if (!created)
	{
		AllocConsole();
		FILE *file = nullptr;
		freopen_s(&file, "CONIN$", "r", stdin);
		freopen_s(&file, "CONOUT$", "w", stdout);
		freopen_s(&file, "CONOUT$", "w", stderr);
		created = true;
	}
}

//#define DEBUG_LOGS

void GLFWErrorCallback(int error, const char* description)
{
	fprintf(stderr, "GLFW Error %d: %s\n", error, description);
}

void openGLDebugCallback(GLenum source, GLenum type, GLuint id, GLenum severity, GLsizei length, const GLchar *message, const void *userParam)
{
	fprintf(stderr, "OpenGL Debug %u: %.*s\n", id, length, message);
}

static void HandleCommandLine(LPWSTR lpCmdLine);

static GLFWwindow *glfwWindow = nullptr;
static vr::VROverlayHandle_t overlayMainHandle = 0, overlayThumbnailHandle = 0;
static GLuint fboHandle = 0, fboTextureHandle = 0, appIconTexture = 0;
static int fboTextureWidth = 0, fboTextureHeight = 0;

static std::string cwd;
static std::wstring wide(const std::string& text) {
    int count=MultiByteToWideChar(CP_UTF8,0,text.c_str(),-1,nullptr,0);
    std::wstring result(count,L'\0');
    if(count)MultiByteToWideChar(CP_UTF8,0,text.c_str(),-1,result.data(),count);
    return result;
}
static std::string utf8(const std::wstring& path) {
    int n=WideCharToMultiByte(CP_UTF8,0,path.data(),int(path.size()),nullptr,0,nullptr,nullptr);
    std::string result(n,'\0');
    if(n)WideCharToMultiByte(CP_UTF8,0,path.data(),int(path.size()),result.data(),n,nullptr,nullptr);
    return result;
}
const float MINIMIZED_MAX_FPS = 60.0f;

enum DWMA_USE_IMMSERSIVE_DARK_MODE_ENUM {
	DWMA_USE_IMMERSIVE_DARK_MODE = 20,
	DWMA_USE_IMMERSIVE_DARK_MODE_PRE_20H1 = 19,
};

const bool EnableDarkModeTopBar(const HWND windowHwmd) {
	const BOOL darkBorder = TRUE;
	const bool ok =
		SUCCEEDED(DwmSetWindowAttribute(windowHwmd, DWMA_USE_IMMERSIVE_DARK_MODE, &darkBorder, sizeof(darkBorder)))
		|| SUCCEEDED(DwmSetWindowAttribute(windowHwmd, DWMA_USE_IMMERSIVE_DARK_MODE_PRE_20H1, &darkBorder, sizeof(darkBorder)));
	return ok;
}

void CreateGLFWWindow()
{
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 2);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	glfwWindowHint(GLFW_RESIZABLE, false);

#ifdef DEBUG_LOGS
	glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, GL_TRUE);
#endif

	fboTextureWidth = 1200;
	fboTextureHeight = 800;

	glfwWindow = glfwCreateWindow(fboTextureWidth, fboTextureHeight, "Better Space Calibrator", nullptr, nullptr);
	if (!glfwWindow)
		throw std::runtime_error(L("Failed to create window", "无法创建窗口"));

	glfwMakeContextCurrent(glfwWindow);
	glfwSwapInterval(1);
	gl3wInit();

	// Minimise the window
	glfwIconifyWindow(glfwWindow);
	HWND windowHwmd = glfwGetWin32Window(glfwWindow);
	// Use the light Windows title bar to match the overlay.

	// Load icon and set it in the window
	GLFWimage images[1] = {};
	std::string iconPath = cwd;
	iconPath += "\\taskbar_icon.png";
	images[0].pixels = stbi_load(iconPath.c_str(), &images[0].width, &images[0].height, 0, 4);
	if (!images[0].pixels) throw std::runtime_error("Missing taskbar_icon.png. Reinstall Better Space Calibrator.");
    glfwSetWindowIcon(glfwWindow, 1, images);
    // Reuse the same transparent red/white mark in the desktop and dashboard headers.
    glGenTextures(1, &appIconTexture);
    glBindTexture(GL_TEXTURE_2D, appIconTexture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, images[0].width, images[0].height,
        0, GL_RGBA, GL_UNSIGNED_BYTE, images[0].pixels);
    glGenerateMipmap(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, 0);
	stbi_image_free(images[0].pixels);

#ifdef DEBUG_LOGS
	glDebugMessageCallback(openGLDebugCallback, nullptr);
	glEnable(GL_DEBUG_OUTPUT);
#endif

	ImGui::CreateContext();
	ImPlot::CreateContext();
	ImGuiIO &io = ImGui::GetIO();
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;
	io.IniFilename = nullptr;
	Light::Setup(cwd, static_cast<ImTextureID>(appIconTexture));

	ImGui_ImplGlfw_InitForOpenGL(glfwWindow, true);
	ImGui_ImplOpenGL3_Init("#version 330");



	glGenTextures(1, &fboTextureHandle);
	glBindTexture(GL_TEXTURE_2D, fboTextureHandle);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, fboTextureWidth, fboTextureHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, 0);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);

	glGenFramebuffers(1, &fboHandle);
	glBindFramebuffer(GL_FRAMEBUFFER, fboHandle);
	glFramebufferTexture(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, fboTextureHandle, 0);

	GLenum drawBuffers[1] = { GL_COLOR_ATTACHMENT0 };
	glDrawBuffers(1, drawBuffers);

	if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
	{
		throw std::runtime_error(L("OpenGL framebuffer incomplete", "OpenGL 帧缓冲区不完整"));
	}
}

void TryCreateVROverlay()
{
	if (overlayMainHandle || !vr::VROverlay())
		return;

	vr::VROverlayError error = vr::VROverlay()->CreateDashboardOverlay(
		OPENVR_APPLICATION_KEY, "Better Space Calibrator",
		&overlayMainHandle, &overlayThumbnailHandle
	);

	if (error == vr::VROverlayError_KeyInUse)
	{
		throw std::runtime_error(L("Another instance of Better Space Calibrator is already running", "已有一个 Better Space Calibrator 实例正在运行"));
	}
	else if (error != vr::VROverlayError_None)
	{
		throw std::runtime_error(L("Error creating VR overlay: ", "创建 VR 面板失败：") + std::string(vr::VROverlay()->GetOverlayErrorNameFromEnum(error)));
	}

	vr::VROverlay()->SetOverlayWidthInMeters(overlayMainHandle, 3.0f);
	vr::VROverlay()->SetOverlayInputMethod(overlayMainHandle, vr::VROverlayInputMethod_Mouse);
	vr::VROverlay()->SetOverlayFlag(overlayMainHandle, vr::VROverlayFlags_SendVRDiscreteScrollEvents, true);

	std::string iconPath = cwd;
	iconPath += "\\icon.png";
	vr::VROverlay()->SetOverlayFromFile(overlayThumbnailHandle, iconPath.c_str());
}

void ActivateMultipleDrivers()
{
	vr::EVRSettingsError vrSettingsError;
	bool enabled = vr::VRSettings()->GetBool(vr::k_pch_SteamVR_Section, vr::k_pch_SteamVR_ActivateMultipleDrivers_Bool, &vrSettingsError);

	if (vrSettingsError != vr::VRSettingsError_None)
	{
		std::string err = L("Could not read \"","无法读取设置：\"") + std::string(vr::k_pch_SteamVR_ActivateMultipleDrivers_Bool) + "\" setting: "
			+ vr::VRSettings()->GetSettingsErrorNameFromEnum(vrSettingsError);

		throw std::runtime_error(err);
	}

	if (!enabled)
	{
		vr::VRSettings()->SetBool(vr::k_pch_SteamVR_Section, vr::k_pch_SteamVR_ActivateMultipleDrivers_Bool, true, &vrSettingsError);
		if (vrSettingsError != vr::VRSettingsError_None)
		{
			std::string err = L("Could not set \"","无法更改设置：\"") + std::string(vr::k_pch_SteamVR_ActivateMultipleDrivers_Bool) + "\" setting: "
				+ vr::VRSettings()->GetSettingsErrorNameFromEnum(vrSettingsError);

			throw std::runtime_error(err);
		}

		std::cerr << "Enabled \"" << vr::k_pch_SteamVR_ActivateMultipleDrivers_Bool << "\" setting" << std::endl;
	}
	else
	{
		std::cerr << "\"" << vr::k_pch_SteamVR_ActivateMultipleDrivers_Bool << "\" setting previously enabled" << std::endl;
	}
}

void InitVR()
{
	auto initError = vr::VRInitError_None;
	vr::VR_Init(&initError, vr::VRApplication_Other);
	if (initError != vr::VRInitError_None)
	{
		auto error = vr::VR_GetVRInitErrorAsEnglishDescription(initError);
		throw std::runtime_error(L("OpenVR error:", "OpenVR 错误：") + std::string(error));
	}

	if (!vr::VR_IsInterfaceVersionValid(vr::IVRSystem_Version))
	{
		throw std::runtime_error(L("OpenVR error: Outdated IVRSystem_Version", "OpenVR 错误：系统接口版本过旧"));
	}
	else if (!vr::VR_IsInterfaceVersionValid(vr::IVRSettings_Version))
	{
		throw std::runtime_error(L("OpenVR error: Outdated IVRSettings_Version", "OpenVR 错误：设置接口版本过旧"));
	}
	else if (!vr::VR_IsInterfaceVersionValid(vr::IVROverlay_Version))
	{
		throw std::runtime_error(L("OpenVR error: Outdated IVROverlay_Version", "OpenVR 错误：面板接口版本过旧"));
	}

	ActivateMultipleDrivers();
}

static char textBuf[0x400];

static bool immediateRedraw;
void RequestImmediateRedraw() {
	immediateRedraw = true;
}

double lastFrameStartTime = glfwGetTime();
void RunLoop()
{
	while (!glfwWindowShouldClose(glfwWindow))
	{
		TryCreateVROverlay();

		double time = glfwGetTime();
		vr::VREvent_t systemEvent{};
        while(vr::VRSystem()->PollNextEvent(&systemEvent,sizeof(systemEvent))) {
            if(systemEvent.eventType==vr::VREvent_ChaperoneRoomSetupStarting) AutoChaperone::SetRoomSetup(true);
            if(systemEvent.eventType==vr::VREvent_ChaperoneRoomSetupFinished) AutoChaperone::SetRoomSetup(false);
            if(systemEvent.eventType==vr::VREvent_Quit) return;
        }
        CalibrationTick(time);
        AutoChaperone::Tick(glfwGetTime());

		bool dashboardVisible = false;
		int width, height;
		glfwGetFramebufferSize(glfwWindow, &width, &height);
		const bool windowVisible = (width > 0 && height > 0);

		if (overlayMainHandle && vr::VROverlay())
		{
			auto &io = ImGui::GetIO();
			dashboardVisible = vr::VROverlay()->IsActiveDashboardOverlay(overlayMainHandle);

			static bool keyboardOpen = false, keyboardJustClosed = false;

			// After closing the keyboard, this code waits one frame for ImGui to pick up the new text from SetActiveText
			// before clearing the active widget. Then it waits another frame before allowing the keyboard to open again,
			// otherwise it will do so instantly since WantTextInput is still true on the second frame.
			if (keyboardJustClosed && keyboardOpen)
			{
				ImGui::ClearActiveID();
				keyboardOpen = false;
			}
			else if (keyboardJustClosed)
			{
				keyboardJustClosed = false;
			}
			else if (!io.WantTextInput)
			{
				// User might close the keyboard without hitting Done, so we unset the flag to allow it to open again.
				keyboardOpen = false;
			}
			else if (io.WantTextInput && !keyboardOpen && !keyboardJustClosed)
			{
				int id = ImGui::GetActiveID();
				auto textInfo = ImGui::GetInputTextState(id);

				if (textInfo != nullptr) {
					textBuf[0] = 0;
					if(textInfo->TextA.Data) strncpy_s(textBuf,textInfo->TextA.Data,_TRUNCATE);
                    uint32_t unFlags = 0; // EKeyboardFlags

					vr::VROverlay()->ShowKeyboardForOverlay(
						overlayMainHandle, vr::k_EGamepadTextInputModeNormal, vr::k_EGamepadTextInputLineModeSingleLine,
						unFlags, L("Better Space Calibrator Overlay", "空间校准面板"), sizeof textBuf, textBuf, 0
					);
					keyboardOpen = true;
				}
			}

			vr::VREvent_t vrEvent;
			while (vr::VROverlay()->PollNextOverlayEvent(overlayMainHandle, &vrEvent, sizeof(vrEvent)))
			{
				switch (vrEvent.eventType) {
				case vr::VREvent_MouseMove:
					io.AddMousePosEvent(vrEvent.data.mouse.x, vrEvent.data.mouse.y);
					break;
				case vr::VREvent_MouseButtonDown:
					io.AddMouseButtonEvent((vrEvent.data.mouse.button & vr::VRMouseButton_Left) == vr::VRMouseButton_Left ? 0 : 1, true);
					break;
				case vr::VREvent_MouseButtonUp:
					io.AddMouseButtonEvent((vrEvent.data.mouse.button & vr::VRMouseButton_Left) == vr::VRMouseButton_Left ? 0 : 1, false);
					break;
				case vr::VREvent_ScrollDiscrete:
				{
					static double lastX=-1, lastY=-1;
                    float x=Light::wheel(vrEvent.data.scroll.xdelta,time,lastX);
                    float y=Light::wheel(vrEvent.data.scroll.ydelta,time,lastY);
                    if(x || y)io.AddMouseWheelEvent(x,y);
					break;
				}
				case vr::VREvent_KeyboardDone: {
					vr::VROverlay()->GetKeyboardText(textBuf, sizeof textBuf);

					// The overlay returns UTF-8. Replace the selection via ImGui events,
                    // never write UTF-16 into ImGui's byte-sized input buffer.
                    if(ImGui::GetActiveID()) {
                        io.AddKeyEvent(ImGuiMod_Ctrl,true);io.AddKeyEvent(ImGuiKey_A,true);
                        io.AddKeyEvent(ImGuiKey_A,false);io.AddKeyEvent(ImGuiMod_Ctrl,false);
                        io.AddInputCharactersUTF8(textBuf);
                    }
                    keyboardJustClosed = true;
					break;
				}
				case vr::VREvent_Quit:
					return;
				}
			}
		}
		
		if (windowVisible || dashboardVisible)
		{
			auto &io = ImGui::GetIO();
			
			// These change state now, so we must execute these before doing our own modifications to the io state for VR
			ImGui_ImplOpenGL3_NewFrame();
			ImGui_ImplGlfw_NewFrame();

			io.DisplaySize = ImVec2((float)fboTextureWidth, (float)fboTextureHeight);
			io.DisplayFramebufferScale = ImVec2(1.0f, 1.0f);

			io.ConfigFlags = io.ConfigFlags & ~ImGuiConfigFlags_NoMouseCursorChange;
			if (dashboardVisible) {
				io.ConfigFlags = io.ConfigFlags | ImGuiConfigFlags_NoMouseCursorChange;
			}

			ImGui::NewFrame();

			BuildMainWindow(dashboardVisible);

			ImGui::Render();

			glBindFramebuffer(GL_FRAMEBUFFER, fboHandle);
			glViewport(0, 0, fboTextureWidth, fboTextureHeight);
			glClearColor(1, 1, 1, 1);
			glClear(GL_COLOR_BUFFER_BIT);

			ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

			glBindFramebuffer(GL_FRAMEBUFFER, 0);

			if (width && height)
			{
				glBindFramebuffer(GL_READ_FRAMEBUFFER, fboHandle);
				glBlitFramebuffer(0, 0, width, height, 0, 0, width, height, GL_COLOR_BUFFER_BIT, GL_NEAREST);
				glfwSwapBuffers(glfwWindow);
			}

			if (dashboardVisible)
			{
				vr::Texture_t vrTex = {
					.handle = (void*)
#if defined _WIN64 || defined _LP64
				(uint64_t)
#endif
						fboTextureHandle,
					.eType = vr::TextureType_OpenGL,
					.eColorSpace = vr::ColorSpace_Auto,
				};

				vr::HmdVector2_t mouseScale = { (float) fboTextureWidth, (float) fboTextureHeight };

				vr::VROverlay()->SetOverlayTexture(overlayMainHandle, &vrTex);
				vr::VROverlay()->SetOverlayMouseScale(overlayMainHandle, &mouseScale);
			}
		}

		const double dashboardInterval = 1.0 / 90.0; // fps
		double waitEventsTimeout = std::max(CalCtx.wantedUpdateInterval, dashboardInterval);

		if (dashboardVisible && waitEventsTimeout > dashboardInterval)
			waitEventsTimeout = dashboardInterval;

		if (immediateRedraw) {
			waitEventsTimeout = 0;
			immediateRedraw = false;
		}

		glfwWaitEventsTimeout(waitEventsTimeout);

		// If we're minimized rendering won't limit our frame rate so we need to do it ourselves.
		if (glfwGetWindowAttrib(glfwWindow, GLFW_ICONIFIED))
		{
			double targetFrameTime = 1 / MINIMIZED_MAX_FPS;
			double waitTime = targetFrameTime - (glfwGetTime() - lastFrameStartTime);
			if (waitTime > 0)
			{
				std::this_thread::sleep_for(std::chrono::duration<double>(waitTime));
			}
		
			lastFrameStartTime += targetFrameTime;
		}
	}
}

int APIENTRY wWinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE hPrevInstance, _In_ LPWSTR lpCmdLine, _In_ int nCmdShow)
{
    wchar_t program[32768]{};
    if(!GetModuleFileNameW(nullptr,program,32768))return 2;
    const auto dir=std::filesystem::path(program).parent_path();
    cwd=utf8(dir.wstring());
    Loc::Init();
	HandleCommandLine(lpCmdLine);

#ifdef DEBUG_LOGS
	CreateConsole();
#endif

	if (!glfwInit())
	{
		MessageBoxW(nullptr,Loc::IsChinese()?L"无法初始化 GLFW":L"Failed to initialize GLFW", L"Better Space Calibrator", MB_ICONERROR);
		return 0;
	}

	glfwSetErrorCallback(GLFWErrorCallback);

	try {
		InitVR();
		CreateGLFWWindow();
		InitCalibrator();
		LoadProfile(CalCtx);
		AutoChaperone::Load();
		RunLoop();

		vr::VR_Shutdown();

		if (fboHandle)
			glDeleteFramebuffers(1, &fboHandle);

		if (fboTextureHandle)
			glDeleteTextures(1, &fboTextureHandle);

		ImGui_ImplOpenGL3_Shutdown();
		ImGui_ImplGlfw_Shutdown();
		ImPlot::DestroyContext();
		ImGui::DestroyContext();
	}
	catch (std::runtime_error &e)
	{
		std::cerr << "Runtime error: " << e.what() << std::endl;
        std::string display=e.what();
        if(Loc::IsChinese()) {
            if(display.starts_with("Space Calibrator driver unavailable"))display="未连接到空间校准驱动。请确认 SteamVR 正在运行，且已在启动项中启用 Space Calibrator。";
            else if(display.find("IPC")!=std::string::npos || display.find("pipe")!=std::string::npos || display.find("driver version")!=std::string::npos)
                display="与驱动通信失败，请核对驱动版本并重启 SteamVR。\n"+display;
        }
        MessageBoxW(nullptr,wide(display).c_str(),Loc::IsChinese()?L"运行错误":L"Runtime Error", MB_ICONERROR);

	}

	if (glfwWindow) {
        if (appIconTexture) glDeleteTextures(1, &appIconTexture);
        glfwDestroyWindow(glfwWindow);
    }

	glfwTerminate();
	return 0;
}

// Installer-only utilities. Never remove another edition's manifest.
static void HandleCommandLine(LPWSTR args) {
    const bool install=!wcscmp(args,L"-installmanifest"),remove=!wcscmp(args,L"-removemanifest");
    const bool path=!wcscmp(args,L"-openvrpath"),drivers=!wcscmp(args,L"-activatemultipledrivers");
    if(!(install||remove||path||drivers))return;
    vr::EVRInitError error=vr::VRInitError_None;
    vr::VR_Init(&error,vr::VRApplication_Utility);
    if(error!=vr::VRInitError_None)exit(2);
    int code=3;
    try {
        if(path) {
            char runtime[32768]{};uint32_t length=0;
            if(vr::VR_GetRuntimePath(runtime,sizeof(runtime),&length) && *runtime && length<sizeof(runtime)) {
                DWORD actual=0,n=DWORD(strlen(runtime));
                if(WriteFile(GetStdHandle(STD_OUTPUT_HANDLE),runtime,n,&actual,nullptr) && actual==n)code=0;
            }
        } else if(drivers) {
            if(vr::VRSettings()){ActivateMultipleDrivers();code=0;}
        } else if(auto apps=vr::VRApplications()) {
            const char* key=OPENVR_APPLICATION_KEY;
            const std::string manifest=cwd+"\\manifest.vrmanifest";
            const bool exists=apps->IsApplicationInstalled(key);
            bool ours=false,known=!exists;
            if(exists) {
                char executable[32768]{};vr::EVRApplicationError e=vr::VRApplicationError_None;
                apps->GetApplicationPropertyString(key,vr::VRApplicationProperty_BinaryPath_String,executable,sizeof(executable),&e);
                if(e==vr::VRApplicationError_None && *executable) {
                    auto current=std::filesystem::path(wide(executable).c_str()).lexically_normal();
                    auto own=std::filesystem::path(wide(cwd).c_str())/L"SpaceCalibrator.exe";
                    known=current.is_absolute();ours=known && !_wcsicmp(current.c_str(),own.c_str());
                }
            }
            if(remove) {
                if(known && !ours)code=0;
                else if(ours && apps->RemoveApplicationManifest(manifest.c_str())==vr::VRApplicationError_None)code=0;
            } else if(!exists || ours) {
                if(ours || apps->AddApplicationManifest(manifest.c_str())==vr::VRApplicationError_None) {
                    if(apps->SetApplicationAutoLaunch(key,true)==vr::VRApplicationError_None)code=0;
                    else if(!exists)apps->RemoveApplicationManifest(manifest.c_str());
                }
            } else code=4;
        }
    }catch(const std::exception&){code=5;}
    vr::VR_Shutdown();exit(code);
}
