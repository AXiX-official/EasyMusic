#include "myhead.h"

#include <chrono>

void Player::SetMusic(std::string& bvid){
	this->bvid = bvid;
	this->playing = 0;
	
	auto cidList = biliapi::GetCidListFromBvid(bvid);
	//MessageBoxW(NULL, std::format(L"cidList.size() = {}", cidList.size()).c_str(), L"Error", MB_OK);
	auto videoInfo = biliapi::GetVideoInfo(bvid, cidList[0]);
	if (!videoInfo) {
        MessageBoxW(NULL, L"Failed to get dash info", L"Error", MB_OK);
        return;
    }
	auto url = videoInfo->durlInfos[0].url;
	//MessageBoxW(NULL, std::format(L"url = {}", url).c_str(), L"Error", MB_OK);
	//auto path = std::format(LR"(http://music.163.com/song/media/outer/url?id={}.mp3)", this->id);
	//auto path = std::format(LR"(http://music.163.com/song/media/outer/url?id={}.mp3)", 458250398);
	//auto path = LR"(http://cn-sh-ct-01-37.bilivideo.com/upgcxcode/91/04/762890491/762890491_nb3-1-16.mp4?e=ig8euxZM2rNcNbRVhwdVhwdlhWdVhwdVhoNvNC8BqJIzNbfq9rVEuxTEnE8L5F6VnEsSTx0vkX8fqJeYTj_lta53NCM=&uipk=5&nbs=1&deadline=1728752531&gen=playurlv2&os=bcache&oi=3658880278&trid=000060e08962e72b496b9fb77184f191712bh&mid=0&platform=html5&og=hw&upsig=dd854f1c42221755bdec67d2d5019f5b&uparams=e,uipk,nbs,deadline,gen,os,oi,trid,mid,platform,og&cdnid=88237&bvc=vod&nettype=0&f=h_0_0&bw=47804&logo=80000000)";
	//ps->OpenUrl(path);
    auto hr = g_pPlayer->OpenURL(url);
	this->playing = g_pPlayer->IsPlaying() ? 1 : 0;
	/*if (FAILED(hr)) {
		MessageBoxW(NULL, std::format(L"Could not open this URL: {}", url).c_str(), L"Error", MB_OK);
	}*/
	//g_pPlayer->Play();
	this->UpdateTotalTime();
	this->UpdatePosition();
    player.newVolume=player.getVolume();
    //重绘底部左下角的歌曲信息
    //InvalidateRect(HWNDM[H_PlayingInfo_m], NULL, TRUE);
    //重绘进度条相关信息
	InvalidateRect(HWNDM[H_PlayingControl], NULL, TRUE);
	//重绘右下角按钮
	//InvalidateRect(HWNDM[H_PlayingSet_m], NULL, TRUE);
}
void Player::UpdateTotalTime(){
	auto lLength = g_pPlayer->GetTotalTime();
	std::chrono::hh_mm_ss time{ std::chrono::seconds(lLength) };
	auto mm = time.minutes().count() + time.hours().count() * 60;
	auto ss = time.seconds().count();
	this->totalTime_str = std::format("{}{}:{}{}", (mm < 10 ? "0" : ""), mm, (ss < 10 ? "0" : ""), ss);
}
void Player::UpdatePosition(){
	auto lPosition = g_pPlayer->GetCurrentPosition();
	/*auto ps = PlayerService::GetInstance();
	long lPosition = ps->getPosition();
	this->position = lPosition;*/
	std::chrono::hh_mm_ss time{ std::chrono::seconds(lPosition) };
	auto mm = time.minutes().count() + time.hours().count() * 60;
	auto ss = time.seconds().count();
	this->position_str = std::format("{}{}:{}{}", (mm < 10 ? "0" : ""), mm, (ss < 10 ? "0" : ""), ss);
}

void Player::Play(){
	g_pPlayer->Play();
	if(this->playing == 0){
		this->playing = 1;
		SetTimer(HWNDM[H_PlayingControl],163,1000,NULL);
	}
}
void Player::Pause(){
	g_pPlayer->Pause();
	this->playing = 0;
	KillTimer(HWNDM[H_PlayingControl],163);
}

void Player::ProgressLoop(){
	/*if(!this->playing){
		KillTimer(HWNDM[H_PlayingControl],163);
	}
	this->UpdatePosition();
	InvalidateRect(HWNDM[H_PlayingControl], NULL, TRUE);
	//cout<<"1"<<endl;*/
}
void Player::PlayFromPosition(long position){
	/*auto ps = PlayerService::GetInstance();
	ps->PlayFromPosition(position);
	if(this->playing == 0){
		this->playing = 1;
		SetTimer(HWNDM[H_PlayingControl],163,1000,NULL);
	}*/
}
int Player::getVolume(){
	/*auto ps = PlayerService::GetInstance();
	return ps->GetVolume();*/
	return 0;
}
void Player::setVolume(int Vnum){
	/*auto ps = PlayerService::GetInstance();
	ps->SetVolume(Vnum);*/
}
