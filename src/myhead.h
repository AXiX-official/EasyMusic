
#ifndef MYHEAD_H
#define MYHEAD_H
#include <iostream>
#include <string>
#include <assert.h>
#include <fstream>
#include <format>
#include <windows.h>
#include <windowsx.h>
#include <map>
#include <winuser.h>
#include <windef.h>
#include "res/resource.h"

//加载head栏
int Loadhead(HINSTANCE hInstance,HWND hwnd);
//加载foot栏
int Loadfoot(HINSTANCE hInstance,HWND hwnd);
//初始化窗口类
int init_wc_Class(HINSTANCE hInstance);
//检测窗口是否创建成功
int cheackWin(HWND hwnd);
//加载左边的菜单
int LoadLmenu(HINSTANCE hInstance,HWND hwnd);
//获取屏幕缩放比例
double GetScreenScale();
//dpi转换数值
int DPI(int num);
int DDPI(double num);
int DPIW(double num);
double DPIP(double num);

//tooltip工具
int tooltip_tooltip(HINSTANCE hInstance);
int tooltip_show(std::wstring str,int x, int y);
int tooltip_hide();


//初始化绘图设备
int init_gdiDevice();

//调音量面板的显示与隐藏
void VolumePanel_show();
void VolumePanel_hide();

//安全切换绘图设备
int safeSwitchColor(HDC hdc,int type,int w,int r,int g,int b);

struct MainIndexBTN{
	HWND hwnd;
	int id;
	int mouseHover = 0;
	int checked = 0;
	std::wstring text = L"";
	HENHMETAFILE emf;
};

struct MenuItem{
	HWND hwnd;
	int height;
	std::map<int,MainIndexBTN> childItem; 
};

struct image
{
	size_t width;
	size_t height;
	std::string data;
};


struct SearchResultPage_struct{
	std::wstring keyword;
	int PlayALL = 0;
	int DownloadALL = 0;
	size_t itemNum = 0;
};
struct SearchItemWidth_struct{
	int empty = DPI(40);
	int index = DPI(40);
	int love = DPI(40);
	int downlaod = DPI(40);
	int title;
	int artist;
	int album;
	int length = DPI(80);
	int heat = DPI(130);
};

struct SearchItemInfo__struct{
	HWND hwnd;
	long long id;
	//uint64_t aid;
	std::string bvid;
	int mouseHover = 0;
	int checked = 0;
	int isLove = 0;
	int isDownload = 0;
	std::u16string title;
	std::u16string artist;
	std::u16string album;
	std::string length;
	int heat;
	RECT itemRect;
};


//导出的全局变量
extern std::map<int,HWND> HWNDM;
extern std::map<int,HBITMAP> BITM;
extern double constDPI;
extern std::wstring appName;
extern std::map<int,MainIndexBTN> MainIndexList;
extern std::map<std::string,HPEN> myPEN;
extern std::map<std::string,HBRUSH> myBRUSH;
extern std::map<int,MenuItem> MenuItemList;
extern std::map<int,MainIndexBTN> MyMusicItemList;
extern SearchResultPage_struct SearchResultPage;
extern SearchItemWidth_struct SearchItemWidth;
extern std::map<int,SearchItemInfo__struct> SearchItemInfo;

//定义窗口管理常量
#define H_MAIN_WIN  	1
#define H_MYHEAD		2
#define H_OPBTN			3
#define H_MYFOOT		4
#define H_LMENU			5
#define H_tooltip		6
#define H_PlayingInfo_m	7
#define H_PlayingSet_m	8
#define H_PlayingControl 9
#define H_VolumePanel	10
#define H_SearchResultPage 11

//定义位图常量
#define BIT_CLOSE		1



#endif
