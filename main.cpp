#include "myhead.h"
#include "running_info/running_info.h"
#include "bili_sdk/biliapi.h"
#include "player/player.h"

std::wstring appName = L"MoMo";
std::map<int,HWND> HWNDM;
std::map<int,HBITMAP> BITM;
double constDPI = 1;
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
	SetProcessDPIAware();
	constDPI = GetScreenScale();
	running_info.hInstance = hInstance;
    running_info.hPrevInstance = hPrevInstance;
    running_info.lpCmdLine = lpCmdLine;
    running_info.nCmdShow = nCmdShow;

	if(0){
		AllocConsole();
		FILE* stream;
		freopen_s(&stream, "CON", "r", stdin);
		freopen_s(&stream, "CON", "w", stdout);
	}
	init_wc_Class(hInstance);
	init_gdiDevice();
	HWND hwnd = CreateWindowExW(WS_EX_OVERLAPPEDWINDOW,TEXT(L"Mainwin"),appName.c_str(),
								WS_VISIBLE | WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,CW_USEDEFAULT,
								CW_USEDEFAULT,DPI(1022),DPI(670),
								NULL,NULL,hInstance,NULL);
	cheackWin(hwnd);
	running_info.hMainWin = hwnd;
	//通过dwm的小技巧 保留无边框窗口的阴影，不知道什么原理，官方文档也没说
	const MARGINS shadow_on = { 0, 0, 0, 1 };
	DwmExtendFrameIntoClientArea(hwnd, &shadow_on);

	HWNDM[H_MAIN_WIN]=hwnd;
	//加载head栏
	Loadhead(hInstance,hwnd);
	//加载foot栏
	Loadfoot(hInstance,hwnd);
	//加载左边的菜单
	LoadLmenu(hInstance,hwnd);
	
	UpdateWindow(hwnd);

	biliapi::Init();
	HRESULT hr = CPlayer::CreateInstance(hwnd, hwnd, &g_pPlayer); 
	
	//player.SetMusic("BV1iQ4y1u7u2");

	//消息循环
	MSG msg;
	while(GetMessage(&msg, NULL, 0, 0) > 0) {
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}
	return msg.wParam;
}
