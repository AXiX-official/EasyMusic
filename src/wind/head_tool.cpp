#include <windows.h>
#include <winuser.h>
#include "../main.h"
#include "win_proc.h"
#include "../myhead.h"
#include <commctrl.h>
#include "../bili_sdk/biliapi.h"
#include "../util/encoding.hpp"
#include "../util/String.hpp"

std::map<int,SearchItemInfo__struct> SearchItemInfo;

void ToSearchMusic(const String& keyword){
	#ifdef DEBUG
	#include <iostream>
		std::cout << "接收到:" << (std::string)keyword << std::endl;
	#endif
	int padding = DPI(28);
	int margin_top = DPI(4);
	
	
	if(!HWND_MAP[H_SearchResultPage]){
		RECT MainRect;
		GetWindowRect(HWND_MAP[H_MAIN_WIN], &MainRect);
		int width = MainRect.right - MainRect.left;
		int height = MainRect.bottom - MainRect.top;
		HWND_MAP[H_SearchResultPage] = CreateWindowW( L"SurfaceBackgroundClass",L"搜索结果页",WS_VISIBLE | WS_CHILD,
									    DPI(200),DPI(60),width-DPI(200),
									    height-DPI(60)-DPI(67),HWND_MAP[H_MAIN_WIN],NULL,
									    (HINSTANCE)GetWindowLongPtr(HWND_MAP[H_MAIN_WIN], GWLP_HINSTANCE),NULL);
	}
	SearchResultPage.keyword = keyword;
	
	RECT SearchResultPageRect;
	GetWindowRect(HWND_MAP[H_SearchResultPage], &SearchResultPageRect);
	int height = SearchResultPageRect.bottom - SearchResultPageRect.top;
	int width = SearchResultPageRect.right - SearchResultPageRect.left;
	auto[code, songresult] = biliapi::search::SearchVideo(keyword);

	for (auto i = 0; i < songresult->videos.size(); ++i)
	{
		auto& song = songresult->videos[i];
		SearchItemInfo[i].itemRect.left = padding;
		SearchItemInfo[i].itemRect.top = padding + DPI(124) + i * DPI(34);
		SearchItemInfo[i].itemRect.right = width - padding;
		SearchItemInfo[i].itemRect.bottom = padding + DPI(158) + i * DPI(34);

		SearchItemInfo[i].id = i + 1;
		SearchItemInfo[i].title = util::utf8_to_utf16le(song.title);
		SearchItemInfo[i].bvid = song.bvid;
		SearchItemInfo[i].artist = util::utf8_to_utf16le(song.author);
		SearchItemInfo[i].album = util::utf8_to_utf16le(std::string("Unkonw"));
		SearchItemInfo[i].length = song.duration;
		SearchItemInfo[i].heat = song.play;
	}
	SearchResultPage.itemNum = songresult->videos.size();

	for(int i = 0;i<SearchItemInfo.size();i++){
		if(i>30){
			//防止意外出现死循环，手动退出
			PostQuitMessage(20);
			break;
		}
		if(!SearchItemInfo[i].hwnd){
			SearchItemInfo[i].hwnd = CreateWindowW( L"STATIC",L"搜索结果项目",WS_VISIBLE | WS_CHILD,
										    SearchItemInfo[i].itemRect.left,SearchItemInfo[i].itemRect.top,SearchItemInfo[i].itemRect.right-SearchItemInfo[i].itemRect.left,
										    SearchItemInfo[i].itemRect.bottom-SearchItemInfo[i].itemRect.top,HWND_MAP[H_SearchResultPage],(HMENU)SearchItemInfo[i].id,
										    (HINSTANCE)GetWindowLongPtr(HWND_MAP[H_SearchResultPage], GWLP_HINSTANCE),NULL);
			SetWindowLongPtr(SearchItemInfo[i].hwnd, GWLP_WNDPROC, (LONG_PTR)SearchItemInfoProc);
		}
		
		
		//cout<<"test:"<<SearchItemInfo[i].id<<SearchItemInfo[i].title<<SearchItemInfo[i].aid<<SearchItemInfo[i].artist<<i<<endl;
	}
	InvalidateRect(HWND_MAP[H_SearchResultPage], NULL, TRUE);
	//cout<<1;
}

LONG_PTR OldEditProc;
//搜索框事件
LRESULT CALLBACK searchEditProc(HWND hwnd, UINT Message, WPARAM wParam, LPARAM lParam) {
	switch(Message) {
		case WM_CHAR:{
			if(wParam == VK_RETURN){
				int len = GetWindowTextLengthA(hwnd);
				if(len!=0){
					wchar_t Text[255];
					memset(Text,0,255);
					GetWindowTextW(hwnd,Text,len+1);
				#ifdef DEBUG
					#include <iostream>
					std::wcout << L"接收到:" << len << L"->" << Text << std::endl;
				#endif
					ToSearchMusic(Text);
	                return 0;
				}
			}
			return CallWindowProc((WNDPROC)OldEditProc, hwnd, Message, wParam, lParam);
		}
		case WM_KEYDOWN: {
            if ((wParam == 'A') && (GetKeyState(VK_CONTROL) & 0x8000)) {
                SendMessage(hwnd, EM_SETSEL, 0, -1);
                return 0;
            }
            break;
        }
		case WM_DESTROY: {
			PostQuitMessage(0);
			break;
		}
		default:
			return CallWindowProc((WNDPROC)OldEditProc, hwnd, Message, wParam, lParam);
	}
	return 0;
}

int Loadhead(HINSTANCE hInstance,HWND hwnd){
	
//	RECT MainRect;
//	GetWindowRect(HWND_MAP[H_MAIN_WIN], &MainRect);
//	int width = MainRect.right - MainRect.left;
//	int height = MainRect.bottom - MainRect.top;
//	HWND_MAP[H_SearchResultPage] = CreateWindowW( L"SurfaceBackgroundClass",L"搜索结果页",WS_VISIBLE | WS_CHILD,
//								    DPI(200),DPI(60),width-DPI(200),
//								    height-DPI(60)-DPI(67),HWND_MAP[H_MAIN_WIN],NULL,
//								    (HINSTANCE)GetWindowLongPtr(HWND_MAP[H_MAIN_WIN], GWLP_HINSTANCE),NULL);
	
	
	
	
	
	HWND MainTitle = CreateWindowW( L"myhead",L"head栏",WS_VISIBLE | WS_CHILD,
								    0,0,DPI(1022),
								    DPI(60),hwnd,NULL,
								    (HINSTANCE)GetWindowLongPtr(hwnd, GWLP_HINSTANCE),NULL);
	HWND_MAP[H_MYHEAD]=MainTitle;
	
	//输入框外边框
	HWND Edit_out_hwnm = CreateWindowExA(0, "Edit_out_class",NULL,
										WS_CHILD | WS_VISIBLE,DDPI(296.66), DDPI(12.33),
										DPI(200), DDPI(33.33),MainTitle,
										NULL,(HINSTANCE)GetWindowLongPtr(MainTitle, GWLP_HINSTANCE),NULL);
	
	HRGN hRgn = CreateRoundRectRgn(0, 0, DDPI(163.33), DDPI(33.33), DPI(30), DDPI(26.66));
	SetWindowRgn(Edit_out_hwnm, hRgn, TRUE);
	UpdateWindow(Edit_out_hwnm);
	
	HWND hwnd_search = CreateWindowExA(0, "STATIC", "clsoe_btn", WS_CHILD | WS_VISIBLE, DDPI(6.66), DDPI(4.5), DDPI(23.33), DDPI(23.33), Edit_out_hwnm, NULL, (HINSTANCE)GetWindowLongPtr(Edit_out_hwnm, GWLP_HINSTANCE), NULL);
	SetWindowLongPtr(hwnd_search, GWLP_WNDPROC, (LONG_PTR)searchProc);
	//输入框
	
	HWND Edit = CreateWindowExW(0, L"EDIT",NULL,
								WS_CHILD | WS_VISIBLE | ES_LEFT | ES_AUTOHSCROLL | ES_WANTRETURN,DDPI(30.66), DDPI(8),
								DPI(120), DDPI(23),Edit_out_hwnm,
								(HMENU)23,(HINSTANCE)GetWindowLongPtr(Edit_out_hwnm, GWLP_HINSTANCE),NULL);
	LOGFONT lf;
	memset(&lf, 0, sizeof(LOGFONT));
	lf.lfHeight = DDPI(17); 
	lf.lfWeight = 550;
	lstrcpy(lf.lfFaceName, TEXT("Microsoft YaHei"));
	HFONT hFont = CreateFontIndirect(&lf);

	SendMessage(Edit, WM_SETFONT, (WPARAM)hFont, TRUE);
	
	OldEditProc = SetWindowLongPtr(Edit, GWLP_WNDPROC, (LONG_PTR)searchEditProc);


	
	//logo
	HWND hWndLogo = CreateWindowExA(0, "STATIC", "myLogo", WS_CHILD | WS_VISIBLE, DPI(15), DPI(15), DDPI(133), DPI(33), MainTitle, NULL, (HINSTANCE)GetWindowLongPtr(MainTitle, GWLP_HINSTANCE), NULL);
	SetWindowLongPtr(hWndLogo, GWLP_WNDPROC, (LONG_PTR)logoProc);
	
	
	//按钮组
	HWND hwnd_myOP_Btn = CreateWindowW( L"myOP_Btn_Class",L"右上角操作按钮组",WS_VISIBLE | WS_CHILD,
									    DPI(1022-190),DPI(15),DPI(173),
									    DPI(37),MainTitle,NULL,
									    (HINSTANCE)GetWindowLongPtr(MainTitle, GWLP_HINSTANCE),NULL);
	HWND_MAP[H_OPBTN] = hwnd_myOP_Btn;
	
	
	//这种方法感觉非常不好，我觉得像是底部控制音乐按钮那种绘制方式更优美
	HWND hwnd_close = CreateWindowExA(0, "STATIC", "clsoe_btn", WS_CHILD | WS_VISIBLE, DPI(140), 0, DPI(37), DPI(37), hwnd_myOP_Btn, NULL, (HINSTANCE)GetWindowLongPtr(hwnd_myOP_Btn, GWLP_HINSTANCE), NULL);
	SetWindowLongPtr(hwnd_close, GWLP_WNDPROC, (LONG_PTR)closeProc);
	
	HWND hwnd_tofullS = CreateWindowExA(0, "STATIC", "clsoe_btn", WS_CHILD | WS_VISIBLE, DDPI(106.33), 0, DPI(37), DPI(37), hwnd_myOP_Btn, NULL, (HINSTANCE)GetWindowLongPtr(hwnd_myOP_Btn, GWLP_HINSTANCE), NULL);
	SetWindowLongPtr(hwnd_tofullS, GWLP_WNDPROC, (LONG_PTR)tofullSProc);
	
	HWND hwnd_tosmallS = CreateWindowExA(0, "STATIC", "clsoe_btn", WS_CHILD | WS_VISIBLE, DPI(70), 0, DPI(37), DPI(37), hwnd_myOP_Btn, NULL, (HINSTANCE)GetWindowLongPtr(hwnd_myOP_Btn, GWLP_HINSTANCE), NULL);
	SetWindowLongPtr(hwnd_tosmallS, GWLP_WNDPROC, (LONG_PTR)tosmallSProc);
	
	HWND hwnd_tomini = CreateWindowExA(0, "STATIC", "clsoe_btn", WS_CHILD | WS_VISIBLE, DDPI(35.33), 0, DPI(37), DPI(37), hwnd_myOP_Btn, NULL, (HINSTANCE)GetWindowLongPtr(hwnd_myOP_Btn, GWLP_HINSTANCE), NULL);
	SetWindowLongPtr(hwnd_tomini, GWLP_WNDPROC, (LONG_PTR)tominiProc);
	return 0;
}