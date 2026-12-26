#pragma once

#include <algorithm>
#include <array>
#include <charconv>
#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace RaidDefensive {
inline constexpr std::string_view prefix = "ZEAL_RD1 ";
inline constexpr int max_reuse = 4320;
inline constexpr int max_active = 180;
inline constexpr int max_taunt_reuse = 900;
inline constexpr int area_taunt_mac_id = 110, hastened_instigation_mac_id = 163;
inline constexpr uint32_t aa_timer_opcode = 0x4214, formatted_message_opcode = 0x4236;
inline constexpr int taunt_reuse(int rank) {
  return max_taunt_reuse * (100 - 10 * (std::clamp)(rank,0,3)) / 100;
}
// Mac protocol OP_AAAction: begin (u32), ability (u16), marker (u16), end (u32).
// Use explicit little-endian decoding to avoid unaligned casts or packet-size guesses.
inline uint16_t le16(const char* p) {
  return static_cast<uint16_t>(static_cast<unsigned char>(p[0]) |
                               (static_cast<unsigned char>(p[1]) << 8));
}
inline uint32_t le32(const char* p) {
  return static_cast<uint32_t>(le16(p)) | (static_cast<uint32_t>(le16(p+2)) << 16);
}
struct AATimer { bool valid=false; uint32_t begin=0, end=0; };
inline AATimer parse_aa_timer(const char* p, size_t size) {
  if (!p || size != 12 || le16(p+4)!=area_taunt_mac_id || le16(p+6)!=2154) return {};
  auto begin=le32(p),end=le32(p+8);
  if (!end || begin>end) return {};
  return {true,begin,end};
}
inline int taunt_remaining(AATimer packet,int rank) {
  if(!packet.valid)return -1;
  if(!packet.begin)return 0;
  const auto elapsed=packet.end-packet.begin;
  return elapsed>=static_cast<uint32_t>(taunt_reuse(rank))?0:taunt_reuse(rank)-static_cast<int>(elapsed);
}

inline constexpr size_t page_size = 11, max_page_size=20;
inline constexpr int di_spell=1546, di_base_seconds=600, di_max_seconds=1800;
inline constexpr int di_proc_string_id=1029;
inline bool tank_class(int cls) {return cls==1 || cls==3 || cls==5;}
inline bool displayed_class(int cls,bool all) {return cls==1 || (all && tank_class(cls));}
// Name color is independent of timer status. Unavailable tanks retain the
// existing grey state; selection and drag highlights are applied by the UI.
inline constexpr uint32_t tank_name_color(int cls) {
  return cls==3?0xffff9bccu:cls==5?0xffb84040u:0xffffffffu;
}
// Yellow nameplate tags are independent of raid-order edit permissions.
inline bool may_tag_tank(bool in_raid,bool available,int cls) {
  return in_raid && available && tank_class(cls);
}

struct ResizeLayout {int width,height;size_t rows;};
inline ResizeLayout resize_layout(int w,int h,int bw,int bh,int rh,size_t available=max_page_size) {
  rh=(std::max)(rh,1);available=(std::clamp)(available,size_t{1},max_page_size);
  const int minimum=bh-static_cast<int>(page_size-1)*rh;
  h=(std::clamp)(h,minimum,minimum+static_cast<int>(available-1)*rh);
  // Allow the name/title and footer columns to contract modestly.
  // Timer labels retain their full original widths.
  const int min_width=(std::max)(1,bw-(std::min)(40,rh+8));
  return {(std::clamp)(w,min_width,bw+360),h,static_cast<size_t>(1+(h-minimum)/rh)};
}

inline std::string key(std::string_view name) {
  std::string out;
  if (name.empty() || name.size() > 63) return out;
  for (char c : name) {
    if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 'a' - 'A');
    if (c < 'a' || c > 'z') return {};
    out += c;
  }
  return out;
}
enum class Kind { Invalid, Defensive, DefensiveDown, Lockout, Status, Sync, Taunt, TauntStatus, TauntNA, DIStatus, Sync2, Bundle };
inline bool is_taunt(Kind k) { return k==Kind::Taunt || k==Kind::TauntStatus || k==Kind::TauntNA; }
struct Message {
  Kind kind = Kind::Invalid;
  int reuse = 0, active = 0;
  int taunt = -1, di = -1; // Bundle only: -1 unknown; taunt -2 not purchased.
};
inline bool number(std::string_view text, int &value) {
  if (text.empty()) return false;
  auto parsed = std::from_chars(text.data(), text.data() + text.size(), value);
  return parsed.ec == std::errc{} && parsed.ptr == text.data() + text.size() && value >= 0;
}
inline Message parse(std::string_view text) {
  if (text.size() > 80 || !text.starts_with(prefix)) return {};
  text.remove_prefix(prefix.size());
  if (text == "Sync") return {Kind::Sync};
  const auto split = text.find(' ');
  if (split == std::string_view::npos) return {};
  auto type = text.substr(0, split);
  text.remove_prefix(split + 1);
  Message m;
  if(type=="Sync2") {
    if(!number(text,m.reuse))return {};
    m.kind=Kind::Sync2;return m; // requested order revision; zero means unknown/full
  }
  if(type=="Bundle") {
    int values[4]={};
    for(int i=0;i<4;++i) {
      const auto end=text.find(' ');
      if((i==3)!=(end==std::string_view::npos))return {};
      const auto word=text.substr(0,end);
      if(word=="-1")values[i]=-1;
      else if(word=="-2" && i==2)values[i]=-2;
      else if(!number(word,values[i]))return {};
      if(end!=std::string_view::npos)text.remove_prefix(end+1);
    }
    if(values[0]>max_reuse || values[1]>max_active ||
       (values[0]<0 ? values[1]!=-1 : (values[1]<0 || values[1]>values[0])) ||
       values[2]>max_taunt_reuse || values[3]>di_max_seconds ||
       (values[0]<0 && values[2]==-1 && values[3]<0))return {};
    return {Kind::Bundle,values[0],values[1],values[2],values[3]};
  }
  if (type == "Defensive") m.kind = Kind::Defensive;
  else if (type == "DefensiveDown") m.kind=Kind::DefensiveDown;
  else if (type == "DIStatus") m.kind=Kind::DIStatus;
  else if (type == "Lockout") m.kind = Kind::Lockout;
  else if (type == "Status") m.kind = Kind::Status;
  else if (type == "AETaunt") m.kind = Kind::Taunt;
  else if (type == "TauntStatus") m.kind = Kind::TauntStatus;
  else if (type == "TauntNA") m.kind = Kind::TauntNA;
  else return {};
  const auto next = text.find(' ');
  if (next == std::string_view::npos || !number(text.substr(0, next), m.reuse) ||
      !number(text.substr(next + 1), m.active)) return {};
  if(m.kind==Kind::DIStatus) return m.active==0 && m.reuse<=di_max_seconds ? m : Message{};
  if (is_taunt(m.kind)) {
    if (m.active!=0 || m.reuse>max_taunt_reuse || (m.kind==Kind::Taunt && m.reuse==0) ||
        (m.kind==Kind::TauntNA && m.reuse!=0)) return {};
    return m;
  }
  if (m.reuse > max_reuse || m.active > max_active || m.active > m.reuse ||
      (m.kind != Kind::Status && m.reuse == 0) ||
      ((m.kind == Kind::Lockout || m.kind==Kind::DefensiveDown) && m.active != 0)) return {};
  return m;
}
inline std::string encode(Kind kind, int reuse = 0, int active = 0) {
  if (kind == Kind::Sync) return std::string(prefix) + "Sync";
  if (kind == Kind::Sync2) return std::string(prefix) + "Sync2 " + std::to_string(reuse);
  const char *word = kind == Kind::Defensive ? "Defensive" : kind==Kind::DefensiveDown?"DefensiveDown":kind==Kind::DIStatus?"DIStatus": kind == Kind::Lockout ? "Lockout" :
                     kind == Kind::Taunt ? "AETaunt" : kind == Kind::TauntStatus ? "TauntStatus" :
                     kind == Kind::TauntNA ? "TauntNA" : "Status";
  return std::string(prefix) + word + " " + std::to_string(reuse) + " " + std::to_string(active);
}
inline std::string encode_bundle(int reuse,int active,int taunt,int di) {
  auto result=std::string(prefix)+"Bundle "+std::to_string(reuse)+" "+std::to_string(active)+" "+
              std::to_string(taunt)+" "+std::to_string(di);
  return parse(result).kind==Kind::Bundle?result:std::string{};
}
inline constexpr int sync_interval=30;
inline bool sync_recent(int64_t last,int64_t now) {
  return last>=0 && now>=last && now-last<sync_interval;
}
inline unsigned sync_jitter(std::string_view id) {
  unsigned hash=0;
  for(auto c:id)hash=hash*31+static_cast<unsigned char>(c);
  return hash%5;
}
// Coalesce connection/zone recovery and any Sync heard after recovery starts.
// Do not discard a recovery request because of a recent raid-wide Sync.
struct AutoSync {
  int64_t due=-1;
  void clear(){due=-1;}
  bool pending() const {return due>=0;}
  void arm(int64_t now,std::string_view id) {
    if(!pending())due=now+2+sync_jitter(id);
  }
  bool ready(int64_t now,int64_t last_request,int64_t last_seen) const {
    return pending() && now>=due && !sync_recent((std::max)(last_request,last_seen),now);
  }
};
// A new joiner may have missed the previous reply. Keep one deferred reply
// instead of silently discarding its request within the 30-second cooldown.
inline int64_t sync_reply_due(int64_t now,int64_t last_reply,std::string_view id,bool self) {
  const auto earliest=sync_recent(last_reply,now)?last_reply+sync_interval:now;
  return earliest+1+(self?0:sync_jitter(id));
}
// Actual sender comes from the channel's server-provided display prefix, not the payload.
struct Envelope { std::string sender; Message message; };
inline Envelope parse_chat(std::string_view text) {
  if (text.size() > 256 || !text.ends_with("'")) return {};
  auto space = text.find(' ');
  auto quote = text.find('\'');
  if (space == std::string_view::npos || quote == std::string_view::npos || space >= quote ||
      quote + 1 >= text.size()) return {};
  auto sender = key(text.substr(0, space));
  if (sender.empty() || sender == "you") return {};
  auto msg = parse(text.substr(quote + 1, text.size() - quote - 2));
  if (msg.kind == Kind::Invalid) return {};
  return {sender, msg};
}
// Separate, bounded rotation protocol. Only the raid leader publishes snapshots.
// Keep existing wire/INI values stable; the fourth mode is appended.
enum class EditMode { Everyone=0, Tanks=1, Leaders=2, RaidLeader=3 };
inline constexpr bool valid_edit_mode(int mode) {return mode>=0 && mode<=static_cast<int>(EditMode::RaidLeader);}
inline constexpr EditMode next_edit_mode(EditMode mode) {
  return static_cast<EditMode>((static_cast<int>(mode)+1)%4);
}
inline constexpr const char* edit_mode_label(EditMode mode) {
  switch(mode) {
    case EditMode::Everyone:return "Edit: All";
    case EditMode::Tanks:return "Edit: RL+O+W";
    case EditMode::Leaders:return "Edit: RL+O";
    case EditMode::RaidLeader:return "Edit: RL";
  }
  return "Edit: ?";
}
inline constexpr bool may_edit(EditMode mode,bool leader,bool officer,bool warrior) {
  if(!valid_edit_mode(static_cast<int>(mode)))return false;
  return leader || mode==EditMode::Everyone ||
      (mode==EditMode::Leaders && officer) ||
      (mode==EditMode::Tanks && (officer || warrior));
}
// Local mode settings are private and may be changed by any raid member.
// Shared settings can only be changed by the actual raid leader.
inline constexpr bool may_set_edit_mode(bool local_only,bool in_raid,bool leader) {
  return in_raid && (local_only || leader);
}
inline bool guild_officer(int rank) {return rank==1 || rank==2;}
// The raid leader's guild is the authority; no guild name or ID is fixed.
inline bool same_guild_officer(int member_guild,int leader_guild,int rank) {
  return member_guild>=0 && leader_guild>=0 && member_guild==leader_guild && guild_officer(rank);
}
inline constexpr std::string_view order_prefix="ZEAL_RTO1 ";
// Legacy tag filter accepts a valid envelope even when the referenced spawn
// is absent. A sentinel name (not a player or NPC name) prevents applying
// the ^- prefix to any actual nameplate, even if spawn id 0 ever exists.
inline constexpr std::string_view raid_header="ZEALTAG | ^-";
inline constexpr std::string_view raid_footer="^ | 0 | 0";
inline std::string raid_wire(std::string_view payload) {
  if(payload.size()>160 || (!payload.starts_with(prefix) && !payload.starts_with(order_prefix)) ||
     payload.find_first_of("^|'\r\n")!=std::string_view::npos)return {};
  return std::string(raid_header)+std::string(payload)+std::string(raid_footer);
}
inline std::string_view raid_payload(std::string_view wire) {
  if(!wire.starts_with(raid_header) || !wire.ends_with(raid_footer) ||
     wire.size()<=raid_header.size()+raid_footer.size())return {};
  wire.remove_prefix(raid_header.size());wire.remove_suffix(raid_footer.size());
  if(wire.size()>160 || (!wire.starts_with(prefix) && !wire.starts_with(order_prefix)) ||
     wire.find_first_of("^|'\r\n")!=std::string_view::npos)return {};
  return wire;
}
inline constexpr bool raid_sharing_allowed(bool enabled,bool local_only,bool in_raid,bool roster_member) {
  return enabled && !local_only && in_raid && roster_member;
}
// Only a validated raid-chat envelope is converted to the existing internal
// sender/payload parser shape. Numbered channel messages never enter here.
inline std::string raid_report_line(std::string_view sender,std::string_view wire) {
  const auto id=key(sender);
  const auto payload=raid_payload(wire);
  if(id.empty() || id=="you" || payload.empty())return {};
  return id+" tells raid, '"+std::string(payload)+"'";
}

enum class OrderKind { Invalid, Query, Move, Drop, Reset, Snapshot };
struct OrderMessage {
  OrderKind kind=OrderKind::Invalid;
  std::string sender, target, destination;
  bool all=false;
  int delta=0, revision=0, part=0, count=0;
  EditMode mode=EditMode::Everyone;
  std::vector<std::string> names;
};
inline OrderMessage parse_order(std::string_view text) {
  if(text.size()>256 || !text.ends_with("'"))return {};
  const auto space=text.find(' '), quote=text.find('\'');
  if(space==std::string_view::npos || quote==std::string_view::npos || space>=quote)return {};
  OrderMessage out;
  out.sender=key(text.substr(0,space));
  if(out.sender.empty() || out.sender=="you")return {};
  text=text.substr(quote+1,text.size()-quote-2);
  if(!text.starts_with(order_prefix) || text.size()>160)return {};
  text.remove_prefix(order_prefix.size());
  std::vector<std::string_view> words;
  while(!text.empty()) {
    auto n=text.find(' ');auto word=text.substr(0,n);
    if(word.empty())return {};
    words.push_back(word);
    if(n==std::string_view::npos)break;
    text.remove_prefix(n+1);
    if(text.empty())return {};
  }
  if(words.size()==1 && words[0]=="Q")out.kind=OrderKind::Query;
  else if(words.size()==1 && words[0]=="R")out.kind=OrderKind::Reset;
  else if((words.size()==3 || words.size()==4) && words[0]=="M") {
    if(words.size()==4 && words[3]!="A")return {};
    out.all=words.size()==4;
    out.target=key(words[1]);out.delta=words[2]=="U"?-1:words[2]=="D"?1:0;
    if(out.target.empty() || !out.delta)return {};
    out.kind=OrderKind::Move;
  } else if((words.size()==3 || words.size()==4) && words[0]=="D") {
    out.target=key(words[1]);out.destination=key(words[2]);out.all=words.size()==4;
    if(out.target.empty() || out.destination.empty() || out.target==out.destination || (out.all && words[3]!="A"))return {};
    out.kind=OrderKind::Drop;
  } else if(words.size()>=6 && words[0]=="S") {
    int mode=0;
    if(!number(words[1],out.revision) || !out.revision ||
       !number(words[2],out.part) || !number(words[3],out.count) ||
       !number(words[4],mode) || !valid_edit_mode(mode) || out.count<1 || out.count>72 || out.part>=out.count)return {};
    out.mode=static_cast<EditMode>(mode);
    if(words[5]=="-") {if(words.size()!=6 || out.count!=1)return {};}
    else for(size_t i=5;i<words.size();++i) {
      auto name=key(words[i]);
      if(name.empty() || std::find(out.names.begin(),out.names.end(),name)!=out.names.end())return {};
      out.names.push_back(name);
    }
    out.kind=OrderKind::Snapshot;
  }
  return out;
}
inline std::vector<std::string> order_messages(const std::vector<std::string>& names,EditMode mode,int revision) {
  std::vector<std::string> parts;
  std::string part;
  for(const auto& n:names) {
    if(key(n)!=n)continue;
    if(!part.empty() && part.size()+1+n.size()>100) {parts.push_back(part);part.clear();}
    if(!part.empty())part+=' ';
    part+=n;
  }
  if(!part.empty())parts.push_back(part);
  if(parts.empty())parts.push_back("-");
  std::vector<std::string> messages;
  for(size_t i=0;i<parts.size();++i)
    messages.push_back(std::string(order_prefix)+"S "+std::to_string(revision)+" "+std::to_string(i)+" "+
                       std::to_string(parts.size())+" "+std::to_string(static_cast<int>(mode))+" "+parts[i]);
  return messages;
}
struct OrderAssembly {
  int revision=0,count=0;
  EditMode mode=EditMode::Everyone;
  int64_t last_at=-1;
  std::map<int,std::vector<std::string>> chunks;
  void clear(){revision=0;count=0;last_at=-1;chunks.clear();}
  bool accept(const OrderMessage& m,int64_t now,std::vector<std::string>& result) {
    if(m.kind!=OrderKind::Snapshot)return false;
    if(revision!=m.revision || now-last_at>90) {clear();revision=m.revision;count=m.count;mode=m.mode;}
    if(count!=m.count || mode!=m.mode)return false;
    last_at=now;
    chunks[m.part]=m.names;
    if(chunks.size()!=static_cast<size_t>(count))return false;
    std::vector<std::string> next;
    for(const auto& [index,names]:chunks)for(const auto& n:names) {
      if(next.size()>=72 || std::find(next.begin(),next.end(),n)!=next.end()){clear();return false;}
      next.push_back(n);
    }
    result=std::move(next);clear();return true;
  }
};
// The server's formatted discipline emote has a string ID and name argument.
// The client packet (OP_FormattedMessage) has a six-byte header and a
// null-terminated argument; ordinary player emotes cannot spoof its string ID.
struct DisciplineEmote { int id=0; std::string sender; };
inline DisciplineEmote parse_disc_emote(const char* data,size_t len) {
  if (!data || len<8 || len>128) return {};
  int id=0;
  switch(le16(data+2)) {
    case 1048:id=1;break; case 1049:id=2;break; case 1050:id=3;break;
    case 1051:id=4;break; case 1055:id=6;break; case 1058:id=13;break;
    case 1059:id=14;break; case 1061:id=16;break; case 1062:id=17;break;
    case 1075:id=30;break; case 1076:id=31;break;
    default:return {};
  }
  size_t end=6; while(end<len && data[end])++end;
  if(end==len || end==6)return {};
  auto sender=key(std::string_view(data+6,end-6));
  if(sender.empty())return {};
  return {id,sender};
}
inline std::string named_text(std::string_view text,std::string_view tail) {
  if(text.size()>128 || !text.ends_with(tail) || text.size()<=tail.size())return {};
  return key(text.substr(0,text.size()-tail.size()));
}
inline std::string parse_di_landing(std::string_view text) {
  return named_text(text," feels the watchful eyes of the gods upon them.");
}
inline std::string parse_disc_end_text(std::string_view text) {
  for(auto tail:{" returns to a normal fighting style."," returns to normal fighting style.",
                 " returns to a normal fighting stance."," returns to normal fighting stance."}) {
    auto id=named_text(text,tail);if(!id.empty())return id;
  }
  return {};
}
inline std::string parse_di_proc(const char* data,size_t len) {
  if(!data || len<8 || len>128 || le16(data+2)!=di_proc_string_id)return {};
  size_t end=6;while(end<len && data[end])++end;
  return end==len?std::string{}:key(std::string_view(data+6,end-6));
}
struct DIState {
  int64_t deadline=-1,last_report=-1;
  bool confirmed=false,missing=false,shared=false;
  void report(int seconds,int64_t now,bool authoritative,bool from_channel=false) {
    // Do not override a matching recent direct report with a passive landing.
    if(!authoritative && seconds>0 && confirmed && !missing && now-last_report<=5)return;
    deadline=now+seconds;last_report=now;confirmed=authoritative;missing=seconds==0;shared=from_channel;
  }
  int remaining(int64_t now) const {
    if(last_report<0 || now-last_report>1800)return -1;
    if(missing)return 0;
    // Expiry of an estimated deadline is not a confirmed lack of DI.
    return deadline>now?static_cast<int>(deadline-now):-1;
  }
};
struct ReadyTransition {
  int previous=-1;
  void reset(){previous=-1;}
  bool observe(int value){bool result=previous>0 && value==0;previous=value;return result;}
};
struct State {
  int64_t ready_at = -1, active_until = -1;
  // Duplicate identical reports received within a short interval must not restart a timer.
  int64_t last_report = -1;
  Message last{};
  bool emote_only=false;
  int64_t passive_end_at=-1;
  void report(Message m, int64_t now, bool emote=false) {
    if (m.kind == Kind::Invalid || m.kind == Kind::Sync) return;
    // An emote and chat announcement may arrive a few seconds apart.
    // Prefer channel confirmation, but never let a matching later emote
    // restart the already-known timer.
    if (last_report>=0 && now-last_report<=5 && m.kind==last.kind &&
        m.kind!=Kind::TauntNA && ready_at>=0) {
      const auto delta=ready_at-(now+m.reuse);
      if (delta>=-5 && delta<=5 && (!emote_only || emote) &&
          (m.kind!=Kind::Status || ((last.reuse==0)==(m.reuse==0) && (last.active==0)==(m.active==0)))) return;
    }
    if(m.kind==Kind::TauntNA) {ready_at=-2;active_until=-1;last=m;last_report=now;emote_only=false;return;}
    const auto delta=ready_at-(now+m.reuse);
    const bool ended=passive_end_at>=0 && m.reuse>0 && delta>=-5 && delta<=5;
    if(!ended)passive_end_at=-1;
    emote_only=emote;
    ready_at = now + m.reuse;
    active_until = ended?passive_end_at:now+m.active;
    last_report = now;
    last = m;
  }
  bool end_active(int64_t now) {
    if(active(now)<=0)return false;
    active_until=passive_end_at=now;return true;
  }
  bool confirmed_ready(int64_t now) const {
    return !emote_only && (last.kind==Kind::Status || last.kind==Kind::TauntStatus) && last.reuse==0 && remaining(now)==0;
  }
  int remaining(int64_t now) const {
    if (ready_at==-2) return -2;
    // Keep the last known readiness until a new report or a roster/transport reset.
    // Elapsed cooldowns remain estimated Ready until an explicit Ready report arrives.
    if (ready_at < 0) return -1;
    return static_cast<int>((std::clamp)(ready_at - now, int64_t{0}, int64_t{max_reuse}));
  }
  int active(int64_t now) const {
    if (remaining(now) < 0) return -1;
    return static_cast<int>((std::clamp)(active_until - now, int64_t{0}, int64_t{max_active}));
  }
};
struct Member { std::string name; int cls = 0, level = 0; };
struct Roster {
  std::map<std::string, Member> members;
  std::map<std::string, State> states, taunts;
  std::map<std::string,DIState> di;
  void clear() { members.clear(); states.clear(); taunts.clear(); di.clear(); }
  void disconnect() {
    for(auto it=states.begin();it!=states.end();) {
      if(!it->second.emote_only)it=states.erase(it);else ++it;
    }
    taunts.clear();
    for(auto it=di.begin();it!=di.end();) {
      if(it->second.shared)it=di.erase(it);else ++it;
    }
  }
  void update(const std::vector<Member>& current) {
    members.clear();
    for (const auto& m : current) {
      auto id = key(m.name);
      if (!id.empty()) members.emplace(id, m);
    }
    for (auto it = states.begin(); it != states.end();) {
      auto member = members.find(it->first);
      if (member == members.end() || member->second.cls != 1 ||
          (member->second.level > 0 && member->second.level < 55))
        it = states.erase(it);
      else ++it;
    }
    for(auto it=di.begin();it!=di.end();) {
      if(!tank(it->first))it=di.erase(it);else ++it;
    }
    for(auto it=taunts.begin();it!=taunts.end();) {
      if(!warrior(it->first,59))it=taunts.erase(it);else ++it;
    }
  }
  bool contains(const std::string& id) const { return members.find(id) != members.end(); }
  bool tank(const std::string& id) const {
    auto it=members.find(id);return it!=members.end() && tank_class(it->second.cls);
  }
  bool observe_di(const std::string& id,int seconds,int64_t now,bool authoritative=false,bool from_channel=false) {
    if(!tank(id) || seconds<0 || seconds>di_max_seconds)return false;
    di[id].report(seconds,now,authoritative,from_channel);return true;
  }
  bool observe_defensive_end(const std::string& id,int64_t now) {
    auto it=states.find(id);return warrior(id) && it!=states.end() && it->second.end_active(now);
  }
  bool warrior(const std::string& id,int minimum=55) const {
    auto it = members.find(id);
    return it != members.end() && it->second.cls == 1 && (it->second.level == 0 || it->second.level >= minimum);
  }
  bool report(const Envelope& event, int64_t now) {
    if (event.message.kind == Kind::Sync || event.message.kind == Kind::Sync2 || event.message.kind == Kind::Invalid) return false;
    if(event.message.kind==Kind::Bundle) {
      const auto& m=event.message;
      if(!tank(event.sender) || (m.reuse>=0 && !warrior(event.sender)) ||
         (m.taunt!=-1 && !warrior(event.sender,59)))return false;
      bool accepted=false;
      if(m.reuse>=0)accepted=report({event.sender,{Kind::Status,m.reuse,m.active}},now)||accepted;
      if(m.taunt!=-1)accepted=report({event.sender,{m.taunt==-2?Kind::TauntNA:Kind::TauntStatus,
                                                   m.taunt==-2?0:m.taunt,0}},now)||accepted;
      if(m.di>=0)accepted=report({event.sender,{Kind::DIStatus,m.di,0}},now)||accepted;
      return accepted;
    }
    if(event.message.kind==Kind::DIStatus)return observe_di(event.sender,event.message.reuse,now,true,true);
    if(is_taunt(event.message.kind)) {
      if(!warrior(event.sender,59))return false;
      taunts[event.sender].report(event.message,now);
      return true;
    }
    if (!warrior(event.sender)) return false;
    states[event.sender].report(event.message, now);
    return true;
  }
  std::vector<Member> tanks(const std::vector<std::string>& order,bool all) const {
    std::vector<Member> result;std::vector<std::string> seen;
    for(const auto& id:order) {
      auto it=members.find(id);
      if(it!=members.end() && displayed_class(it->second.cls,all) && std::find(seen.begin(),seen.end(),id)==seen.end()) {
        result.push_back(it->second);seen.push_back(id);
      }
    }
    for(const auto& [id,member]:members)if(displayed_class(member.cls,all) && std::find(seen.begin(),seen.end(),id)==seen.end())result.push_back(member);
    return result;
  }
  std::vector<Member> warriors(const std::vector<std::string>& order={}) const {return tanks(order,false);}
  bool relocate(std::vector<std::string>& order,const std::string& source,const std::string& destination,bool all=false,bool swap=false) const {
    if(source==destination)return false;
    std::vector<std::string> ids;
    for(const auto& m:tanks(order,all))ids.push_back(key(m.name));
    auto f=std::find(ids.begin(),ids.end(),source),t=std::find(ids.begin(),ids.end(),destination);
    if(f==ids.end() || t==ids.end())return false;
    if(swap)std::iter_swap(f,t);
    else {auto index=t-ids.begin();ids.erase(f);ids.insert(ids.begin()+index,source);}
    std::vector<std::string> next;size_t i=0;
    for(const auto& m:tanks(order,true))next.push_back(displayed_class(m.cls,all)?ids[i++]:key(m.name));
    for(const auto& id:order)if(!id.empty() && next.size()<72 && std::find(next.begin(),next.end(),id)==next.end())next.push_back(id);
    order=std::move(next);return true;
  }
  bool move(std::vector<std::string>& order,const std::string& id,int delta,bool all=false) const {
    if(delta!=1 && delta!=-1)return false;
    auto list=tanks(order,all);
    for(size_t i=0;i<list.size();++i)if(key(list[i].name)==id) {
      int destination=static_cast<int>(i)+delta;
      return destination>=0 && destination<static_cast<int>(list.size()) && relocate(order,id,key(list[destination].name),all,true);
    }
    return false;
  }

};
// Keep diagnostics independent of the raid roster: a solo tracker still
// has one local row even though the shared roster is intentionally empty.
struct DebugRows {
  using Signature=std::array<int,7>;
  std::map<std::string,Signature> rows;
  void clear(){rows.clear();}
  void retain(const Roster& roster,const std::string& solo_key={}) {
    for(auto it=rows.begin();it!=rows.end();)
      if(it->first!=solo_key && !roster.contains(it->first))it=rows.erase(it);else ++it;
  }
  bool observe(const std::string& id,bool available,bool low_def,bool low_taunt,
               int reuse,int active,int taunt,int di,bool def_ready,bool taunt_ready,bool di_confirmed) {
    const auto state=[](int seconds){return seconds<0?seconds:seconds>0?1:0;};
    const Signature current={available,low_def?-2:active>0?2:state(reuse),
        def_ready,low_taunt?-2:state(taunt),taunt_ready,state(di),di_confirmed};
    auto previous=rows.find(id);
    if(previous!=rows.end() && previous->second==current)return false;
    rows[id]=current;
    return true;
  }
};
// Solo rows are presentation-only; never add the local character to the raid roster.
inline std::vector<Member> display_tanks(const Roster& roster,const std::vector<std::string>& order,
                                         bool all,bool in_raid,const Member& self) {
  if(in_raid)return roster.tanks(order,all);
  if(tank_class(self.cls) && !key(self.name).empty())return {self};
  return {};
}
inline size_t page_count(size_t count,size_t capacity=page_size) {
  capacity=(std::max)(size_t{1},capacity);
  return (std::max)(size_t{1},count/capacity+(count%capacity!=0));
}
}  // namespace RaidDefensive
