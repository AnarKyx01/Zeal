#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace DisciplineTimers {
struct WindowSize { int width, height; };
// Keep all available disciplines visible (no pagination). Allow the same
// modest width contraction and expansion as the raid tanks window.
inline WindowSize resize_layout(int w,int h,int bw,int bh,int rh,int count) {
  rh=(std::max)(rh,1);
  count=(std::clamp)(count,1,11);
  const int min_width=(std::max)(1,bw-(std::min)(40,rh+8));
  const int min_height=bh-(11-count)*rh;
  return {(std::clamp)(w,min_width,bw+360),
          (std::clamp)(h,min_height,bh+9*rh)};
}
struct Discipline {
  int cls, id, level, reuse, duration, group;
  const char* name;
  const char* command;
};
// Protocol IDs and base timing: EQMacEmu common/spdat.h, zone/effects.cpp.
// Class aliases share wire IDs, not names.
inline constexpr Discipline catalog[] = {
 {1,30,30,3600,300,0,"Resistant","resistant"},{1,31,40,3600,11,0,"Fearless","fearless"},
 {1,4,52,900,180,0,"Evasive","evasive"},{1,16,53,1800,14,2,"Charge","charge"},{1,17,54,3600,10,2,"Mighty Strike","mightystrike"},
 {1,3,55,900,180,0,"Defensive","defensive"},{1,6,56,3600,9,1,"Furious","furious"},{1,2,57,1800,180,2,"Precision","precision"},
 {1,14,58,1800,12,2,"Fellstrike","fellstrike"},{1,13,59,3600,8,1,"Fortitude","fortitude"},{1,1,60,1620,180,2,"Aggressive","aggressive"},
 {7,30,30,3600,300,0,"Resistant","resistant"},{7,31,40,3600,11,0,"Fearless","fearless"},{7,11,51,720,12,0,"Stone Stance","stonestance"},
 {7,12,52,540,0,2,"Thunderkick","thunderkick"},{7,6,53,3600,9,0,"Whirlwind","whirlwind"},{7,13,54,3600,8,0,"Void Dance","voiddance"},
 {7,14,56,1800,12,1,"Inner Flame","innerflame"},{7,15,57,1800,15,1,"Hundred Fists","hundredfist"},{7,20,59,594,0,2,"Silent Fist","silentfist"},
 {7,5,60,4320,0,2,"Ashenhand","ashenhand"},
 {9,30,30,3600,300,0,"Resistant","resistant"},{9,31,40,3600,11,0,"Fearless","fearless"},{9,6,53,3600,9,0,"Counterattack","counterattack"},
 {9,16,54,1800,14,2,"Deadeye","deadeye"},{9,19,55,1800,12,0,"Nimble","nimble"},{9,21,57,1800,18,1,"Kinesthetics","kinesthetics"},
 {9,15,58,1800,15,2,"Blinding Speed","blindingspeed"},{9,14,59,1800,12,1,"Duelist","duelist"},
 {3,30,51,3600,300,0,"Resistant","resistant"},{3,31,54,3600,11,0,"Fearless","fearless"},{3,22,55,4320,300,0,"Holyforge","holyforge"},{3,23,60,4320,15,0,"Sanctification","sanctification"},
 {4,30,51,3600,300,0,"Resistant","resistant"},{4,31,54,3600,11,0,"Fearless","fearless"},{4,24,55,4320,120,0,"Trueshot","trueshot"},{4,25,60,4320,20,0,"Weaponshield","weaponshield"},
 {5,30,51,3600,300,0,"Resistant","resistant"},{5,31,54,3600,11,0,"Fearless","fearless"},{5,26,55,4320,0,0,"Unholy Aura","unholyaura"},{5,27,60,4320,20,0,"Leechcurse","leechcurse"},
 {8,30,51,3600,300,0,"Resistant","resistant"},{8,31,54,3600,11,0,"Fearless","fearless"},{8,28,55,4320,15,0,"Deftdance","deftdance"},{8,29,60,4320,240,0,"Puretone","puretone"},
 {15,30,51,3600,300,0,"Resistant","resistant"},{15,31,54,3600,11,0,"Fearless","fearless"},{15,11,55,720,12,0,"Protective Spirit","protectivespirit"},{15,14,60,1800,12,0,"Bestial Rage","bestialrage"}
};
inline std::vector<const Discipline*> available(int cls,int level) {
  std::vector<const Discipline*> result;
  for (const auto& d : catalog) if (d.cls==cls && d.level<=level) result.push_back(&d);
  return result;
}
inline const Discipline* find(int cls,int level,int id) {
  for (const auto& d : catalog) if (d.cls==cls && d.level<=level && d.id==id) return &d;
  return nullptr;
}
inline int reuse_seconds(const Discipline& d,int level) {
  if (d.reuse<1620) level=(std::min)(level,60);
  return (std::clamp)(d.reuse-54*(level-d.level),234,4320);
}
inline std::string clock(int seconds) {
  seconds=(std::max)(0,seconds);
  return std::to_string(seconds/60)+":"+(seconds%60<10?"0":"")+std::to_string(seconds%60);
}
// Parse only the native local discipline status messages, not player chat.
// -1 means no valid status. The caller additionally verifies the chat color.
inline int parse_status(std::string_view text) {
  if(text=="You are ready to use a new discipline now.")return 0;
  constexpr std::string_view prefix="You can use a new discipline in ";
  if(!text.starts_with(prefix) || !text.ends_with('.'))return -1;
  text.remove_prefix(prefix.size());text.remove_suffix(1);
  auto number=[&](int& n){
    n=0;size_t i=0;
    while(i<text.size() && text[i]>='0' && text[i]<='9') {
      n=n*10+(text[i]-'0');if(n>4320)return false;++i;
    }
    if(!i)return false;
    text.remove_prefix(i);return true;
  };
  int first=0,seconds=0;
  if(!number(first))return -1;
  if(text==" second" || text==" seconds")return first;
  if(text.starts_with(" minutes"))text.remove_prefix(8);
  else if(text.starts_with(" minute"))text.remove_prefix(7);
  else return -1;
  if(first>72)return -1;
  if(!text.empty()) {
    if(!text.starts_with(' '))return -1;
    text.remove_prefix(1);
    if(!number(seconds) || seconds>=60 || (text!=" second" && text!=" seconds"))return -1;
  }
  return first*60+seconds<=4320?first*60+seconds:-1;
}
// One bounded wait, no retries or polling; throttle independently of raid sync.
struct StatusCheck {
  int64_t last=-1, until=-1;
  bool request(int64_t now) {
    if(last>=0 && now-last<30)return false;
    last=now;until=now+3;return true;
  }
  bool pending(int64_t now) const {return until>=0 && now<until;}
  void resolved(){until=-1;}
};
struct Tracker {
  // Deadline 0 is unknown (not Ready); a past nonzero deadline is ready.
  std::array<int64_t,3> reuse{};
  int64_t unknown_until=0;
  int active_id=0;
  int64_t active_until=0;
  void zone() { active_id=0; active_until=0; }
  void confirm(const Discipline& d,int level,int64_t now,bool groups) {
    reuse[groups?d.group:0]=now+reuse_seconds(d,level);
    active_id=d.id;
    active_until=d.duration?now+d.duration:0;
  }
  // Quarm's ungrouped cooldown is shared across all disciplines. Never
  // infer an activation from this response; preserve known active time only.
  bool correct_shared(int seconds,int64_t now,bool groups) {
    if(groups || seconds<0 || seconds>4320 || now<=0)return false;
    const int previous=reuse[0]?static_cast<int>((std::clamp)(reuse[0]-now,int64_t{0},int64_t{4320})):now>=unknown_until?0:-1;
    reuse[0]=now+seconds;
    if(seconds==0)zone();
    else if(active_until>reuse[0])active_until=reuse[0];
    return previous<0 || (previous==0)!=(seconds==0) || previous-seconds>2 || seconds-previous>2;
  }
  int remaining(const Discipline& d,int64_t now,bool groups) const {
    const auto deadline=reuse[groups?d.group:0];
    if (!deadline) return now>=unknown_until?0:-1;
    return static_cast<int>((std::clamp)(deadline-now,int64_t{0},int64_t{4320}));
  }
  int active(const Discipline& d,int64_t now) const {
    if (d.id!=active_id) return 0;
    if (!d.duration) return -1; // next-hit duration can't be observed reliably
    return static_cast<int>((std::clamp)(active_until-now,int64_t{0},int64_t{300}));
  }
};
}
