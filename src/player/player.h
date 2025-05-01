#pragma once

#include <string>

//#include "cplayer.h"
#include "MMFPlayer.hpp"
class Player {
  public:
  // int id;
  std::string bvid;
  std::u16string name;
  std::u16string artist;
  std::string album;
  // std::string albumPic;
  HBITMAP albumPic;
  std::string url;
  std::string cover;
  std::string lrc;
  std::string totalTime_str;
  std::string position_str;

  long totalTime;
  long position;
  int time;
  int playing;

  float newVolume;
  float theVolumeBeforeMute;
  void SetMusic(std::string &bvid);
  // void SetLive(uint64_t cid);
  void ProgressLoop();

  void Play();
  void Pause();
  void PlayFromPosition(long position);
  void setVolume(float Vnum);

  float getVolume();
  void UpdateTotalTime();
  void UpdatePosition();
};

extern Player player;
//extern CPlayer *g_pPlayer;
extern MMFPlayer *g_pPlayer;