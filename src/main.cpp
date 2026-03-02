#include "main.h"

#include "myhead.h"
#include "wind/win_class.hpp"
#include "bili_sdk/biliapi.h"
#include "player/player.h"
#include "bili_proxy.h"

#include <thread>

#ifdef DEBUG
#include "debug.hpp"
#endif

#include <dwmapi.h>

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {

	// DPI适配
	SetProcessDPIAware();
	HDC hdc = GetDC(NULL);
	int dpiX = GetDeviceCaps(hdc, LOGPIXELSX);
	ReleaseDC(NULL, hdc);
	DEVICE_DPI = dpiX / 96.0;
	
	Main_hInstance = hInstance;

#ifdef DEBUG
	AllocConsole();
	FILE* stream;
	freopen_s(&stream, "CON", "r", stdin);
	freopen_s(&stream, "CON", "w", stdout);
	freopen_s(&stream, "CON", "w", stderr);
	std::cout << "Debug mode" << std::endl;
	//theme::theme = theme::Theme::Dark;
#endif

	registerAllWinClass(hInstance);
	init_gdiDevice();
	HWND hwnd = CreateWindowExW(WS_EX_OVERLAPPEDWINDOW,TEXT(L"Mainwin"),appName.c_str(),
								WS_VISIBLE | WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,CW_USEDEFAULT,
								CW_USEDEFAULT,DPI(1022),DPI(670),
								NULL,NULL,hInstance,NULL);
	cheackWin(hwnd);
	hMainWin = hwnd;
	//通过dwm的小技巧 保留无边框窗口的阴影，不知道什么原理，官方文档也没说
	const MARGINS shadow_on = { 0, 0, 0, 1 };
	DwmExtendFrameIntoClientArea(hwnd, &shadow_on);

	HWND_MAP[H_MAIN_WIN]=hwnd;
	//加载head栏
	Loadhead(hInstance,hwnd);
	//加载foot栏
	Loadfoot(hInstance,hwnd);
	//加载左边的菜单
	LoadLmenu(hInstance,hwnd);
	
	UpdateWindow(hwnd);

	biliapi::Init();
	//HRESULT hr = CPlayer::CreateInstance(hwnd, hwnd, &g_pPlayer); 
	HRESULT hr = MMFPlayer::CreateInstance(false, &g_pPlayer); 
	//player.SetMusic("BV1iQ4y1u7u2");

	ProxyServer proxy(8089);
    proxy.start();

	//消息循环
	MSG msg;
	while(GetMessage(&msg, NULL, 0, 0) > 0) {
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}
	return msg.wParam;
}
