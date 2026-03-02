#include "../main.h"
#include "player.h"
//#include "cplayer.h"
#include "MMFPlayer.hpp"
#include "../myhead.h"
#include "../bili_sdk/biliapi.h"
#include "../util/encoding.hpp"
#include "../util/String.hpp"
#include <chrono>

//CPlayer* g_pPlayer;
MMFPlayer* g_pPlayer;
Player player;

void Player::SetMusic(std::string& bvid){
	this->bvid = bvid;
	this->playing = 0;

	auto basicInfo = biliapi::GetBasicVideoInfo(bvid);

	this->name = util::utf8_to_utf16le(basicInfo->title);
	this->artist = util::utf8_to_utf16le(basicInfo->owner.name);
	auto pic_url = std::format("{}@{}w_{}h_1c_!web-home-common-cover.jpg", basicInfo->pic, 75, 50);
	auto [code, cover] = biliapi::Get(pic_url);
	//auto [code, cover] = biliapi::Get(basicInfo->pic);
	if (code) {
		
	} else {
		this->albumPic = util::LoadJPGAsBitmap(cover);
	}
	
	/*auto cidList = biliapi::GetCidListFromBvid(bvid);
	auto videoInfo = biliapi::GetVideoInfo(bvid, cidList[0]);
	if (!videoInfo) {
        MessageBoxW(NULL, L"Failed to get dash info", L"Error", MB_OK);
        return;
    }*/
	#ifdef DEBUG
	//#include <iostream>
	//std::cout << "Video url: " << videoInfo->durlInfos[0].url << std::endl;
	#endif
	//String url = videoInfo->durlInfos[0].url;
	std::string murl = "http://127.0.0.1:8089/proxy/" + bvid;
	String url = murl;
    auto hr = g_pPlayer->OpenURL(((std::wstring)url).c_str(), true);
	this->playing = g_pPlayer->GetState() == MMFPlayerState::Started ? 1 : 0;

	this->UpdateTotalTime();
	this->UpdatePosition();
    player.newVolume = 1.0;
    //重绘底部左下角的歌曲信息
    InvalidateRect(HWND_MAP[H_PlayingInfo_m], NULL, TRUE);
    //重绘进度条相关信息
	InvalidateRect(HWND_MAP[H_PlayingControl], NULL, TRUE);
	//重绘右下角按钮
	InvalidateRect(HWND_MAP[H_PlayingSet_m], NULL, TRUE);
}

/*void Player::SetLive(uint64_t mid) {
	this->playing = 0;

	auto liveroomInfo = biliapi::GetLiveRoomInfo(mid);
	if (!liveroomInfo) {
		return;
	}
	if (liveroomInfo->live_status != 1) {
		return;
	}
	this->name = util::utf8_to_utf16le(liveroomInfo->title);

	auto masterInfo = biliapi::GetMasterInfo(mid);

	if (masterInfo) {
		this->artist = util::utf8_to_utf16le(masterInfo->uname);
	}

	auto [code, cover] = biliapi::Get(liveroomInfo->cover);
	if (code) {
		
	} else {
		this->albumPic = LoadJPGAsBitmap(cover);
	}

	auto liveStreamInfo = biliapi::GetLiveStreamInfo(liveroomInfo->room_id);
	if (!liveStreamInfo) {
		return;
	}
	auto url = s2ws(liveStreamInfo->url);
	auto hr = g_pPlayer->OpenURLHLS(url);
	this->playing = g_pPlayer->IsPlaying() ? 1 : 0;

	this->UpdateTotalTime();
	this->UpdatePosition();
    player.newVolume=player.getVolume();
    //重绘底部左下角的歌曲信息
    InvalidateRect(HWND_MAP[H_PlayingInfo_m], NULL, TRUE);
    //重绘进度条相关信息
	InvalidateRect(HWND_MAP[H_PlayingControl], NULL, TRUE);
	//重绘右下角按钮
	InvalidateRect(HWND_MAP[H_PlayingSet_m], NULL, TRUE);
}*/

void Player::UpdateTotalTime(){
	auto lLength = g_pPlayer->GetDuration() / 1000;
	this->totalTime = lLength;
	std::chrono::hh_mm_ss time{ std::chrono::seconds(lLength) };
	auto mm = time.minutes().count() + time.hours().count() * 60;
	auto ss = time.seconds().count();
	this->totalTime_str = std::format("{}{}:{}{}", (mm < 10 ? "0" : ""), mm, (ss < 10 ? "0" : ""), ss);
}
void Player::UpdatePosition(){
	auto lPosition = g_pPlayer->GetPosition() / 1000;
	this->position = lPosition;
	this->position_str = util::Second2WString(lPosition);
}

void Player::Play(){
	g_pPlayer->Play();
	g_pPlayer->SetVolume(newVolume);
	if(this->playing == 0){
		this->playing = 1;
		SetTimer(HWND_MAP[H_PlayingControl],163,1000,NULL);
	}
}

void Player::Pause(){
	g_pPlayer->Pause();
	this->playing = 0;
	KillTimer(HWND_MAP[H_PlayingControl],163);
}

void Player::ProgressLoop(){
	if(!this->playing){
		KillTimer(HWND_MAP[H_PlayingControl],163);
	}
	this->UpdatePosition();
	InvalidateRect(HWND_MAP[H_PlayingControl], NULL, TRUE);
}

void Player::PlayFromPosition(long position){
	/*auto ps = PlayerService::GetInstance();
	ps->PlayFromPosition(position);
	if(this->playing == 0){
		this->playing = 1;
		SetTimer(HWND_MAP[H_PlayingControl],163,1000,NULL);
	}*/
	g_pPlayer->SetPosition(position * 1000);
}

float Player::getVolume(){
	if (this->playing) {
		return g_pPlayer->GetVolume();
	}
	return newVolume;
}

void Player::setVolume(float Vnum){
	if (this->playing) {
		g_pPlayer->SetVolume(Vnum);
		newVolume = Vnum;
	}	
}
