#include "ui_raid_defensive.h"

#include "callbacks.h"
#include "chat.h"
#include "commands.h"
#include "game_functions.h"
#include "game_addresses.h"
#include "game_packets.h"
#include "entity_manager.h"
#include "io_ini.h"
#include "nameplate.h"
#include "ui_manager.h"
#include "ui_resize_layout.h"
#include "ui_skin.h"
#include "zeal.h"
#include <sstream>
#include <cstring>
#include <cstdlib>

namespace {
int64_t now_seconds() { return static_cast<int64_t>(GetTickCount64() / 1000); }
constexpr DWORD white=0xffe8edf5, gray=0xffa1a9b5, blue=0xff64c5ff, green=0xff71de83, orange=0xffffb566;
constexpr DWORD unavailable_gray=0xff77818c, red=0xfff27c79, yellow=0xffffe12b;
void cell(Zeal::GameUI::BasicWnd* control,const std::string& text,DWORD color) {
  if (!control) return;
  if (std::string(control->Text)!=text) control->Text.Set(text);
  control->TextColor.ARGB=color;
}
template<size_t N> std::string bounded(const char (&name)[N]) {
  size_t count=0;
  while (count<N && name[count]) ++count;
  return count<N ? std::string(name,count) : std::string();
}
}

void ui_raid_defensive::debug_log(const std::string& message) const {
  if(debug_mode) Zeal::Game::print_chat("[RaidDef debug] %s",message.c_str());
}

bool ui_raid_defensive::identify() {
  if (!Zeal::Game::is_in_game()) return false;
  auto* c=Zeal::Game::get_char_info();
  if (!c || !c->Name[0] || !c->Level) return false;
  const auto name=bounded(c->Name);
  if (name.empty()) return false;
  if (character != name) {
    cancel_drag();defensive_ready.reset();taunt_ready.reset();defensive_down.reset();last_di=-1;last_di_deadline=-1;
    character=name; self_key=RaidDefensive::key(name);
    debug_rows.clear();debug_edit=-1;
    if(debug_mode)debug_log("Character: "+name);
    last_di=-1;defensive_ready.reset();taunt_ready.reset();defensive_down.reset();cancel_drag();
    transport_dedup.clear();last_seen_sync=-100;last_request=last_reply=-100;reply_legacy=false;received_order_revision=0;published_order_valid=false;roster.clear(); death_transitions.clear(); debug_rows.clear(); raid_id=0; page=0; selected.clear(); pending_target.clear(); active_channel.clear(); rotation.clear(); shown_keys={};
    leader_key.clear();order_known=false;edit_mode=RaidDefensive::EditMode::Everyone;order_assembly.clear();outgoing_order.clear();last_edit_request.clear();last_order_query=last_order_reply=-100;order_due=-1;
    last_update=-1; last_request=last_reply=-100; reply_due=pending_due=taunt_pending_due=-1;
    last_activation=-100; last_activation_id=0;
    restore_pending=true; have_position=false;have_size=false; channel_connected=false;
    IO_ini ini(IO_ini::kZealIniFilename);
    const auto section="RaidDefensive_"+character;
    if (ini.exists(section,"Rotation")) {
      std::istringstream in(ini.getValue<std::string>(section,"Rotation"));
      std::string name;
      while(rotation.size()<72 && in>>name) {
        auto id=RaidDefensive::key(name);
        if(!id.empty() && std::find(rotation.begin(),rotation.end(),id)==rotation.end())rotation.push_back(id);
      }
    }
    if (ini.exists(section,"EditMode")) {
      int mode=ini.getValue<int>(section,"EditMode");
      if(RaidDefensive::valid_edit_mode(mode))edit_mode=static_cast<RaidDefensive::EditMode>(mode);
    }
    local_rotation=rotation;local_edit_mode=edit_mode;
    if (ini.exists(section,"WindowPosition")) {
      std::istringstream in(ini.getValue<std::string>(section,"WindowPosition"));
      have_position=static_cast<bool>(in>>saved_x>>saved_y);
    }
    if(ini.exists(section,"WindowSize")) {
      std::istringstream in(ini.getValue<std::string>(section,"WindowSize"));
      have_size=static_cast<bool>(in>>saved_w>>saved_h) && saved_w>0 && saved_h>0;
    }
  }
  return !self_key.empty();
}

void ui_raid_defensive::refresh_roster() {
  auto* raid=Zeal::Game::RaidInfo;
  if (!raid || !raid->is_in_raid() || raid->MemberCount>Zeal::GameStructures::RaidInfo::kRaidMaxMembers) {
    last_di=-1;defensive_ready.reset();taunt_ready.reset();defensive_down.reset();cancel_drag();
    transport_dedup.clear();last_seen_sync=-100;last_request=last_reply=-100;reply_legacy=false;received_order_revision=0;published_order_valid=false;roster.clear(); death_transitions.clear(); debug_rows.clear(); raid_id=0; page=0; selected.clear(); pending_target.clear(); leader_key.clear();order_known=false;order_assembly.clear();outgoing_order.clear();last_edit_request.clear();order_due=-1;last_order_query=-100; reply_due=pending_due=taunt_pending_due=-1;
    return;
  }
  if (raid_id && raid->Id && raid_id!=raid->Id) {
    last_di=-1;defensive_ready.reset();taunt_ready.reset();defensive_down.reset();cancel_drag();
    transport_dedup.clear();last_seen_sync=-100;last_request=last_reply=-100;reply_legacy=false;received_order_revision=0;published_order_valid=false;roster.clear(); death_transitions.clear(); debug_rows.clear(); page=0; pending_target.clear(); leader_key.clear();order_known=false;order_assembly.clear();outgoing_order.clear();last_edit_request.clear();order_due=-1;last_order_query=-100; reply_due=pending_due=taunt_pending_due=-1;
  }
  raid_id=raid->Id;
  auto leader=RaidDefensive::key(bounded(raid->LeaderName));
  if(leader!=leader_key) {
    leader_key=std::move(leader);received_order_revision=0;published_order_valid=false;order_known=false;order_assembly.clear();outgoing_order.clear();
    last_edit_request.clear();last_order_query=last_order_reply=-100;order_due=-1;
    if(is_leader()) {order_known=true;order_due=now_seconds();}
  }
  std::vector<RaidDefensive::Member> members;
  for (const auto& m: raid->MemberList) {
    auto name=bounded(m.Name);
    if (name.empty()) continue;
    int level=0;
    if (!RaidDefensive::number(bounded(m.PlayerLevel),level) || level>65) level=0;
    members.push_back({std::move(name),m.ClassValue,level});
  }
  roster.update(members);
  if(debug_mode) {
    for(auto it=debug_rows.begin();it!=debug_rows.end();)
      if(!roster.contains(it->first))it=debug_rows.erase(it);else ++it;
  }
  if (!roster.contains(selected)) selected.clear();
}

bool ui_raid_defensive::local_mode() const {
  return RaidDefensive::local_mode(local_only.get(),transport_zt.get(),transport_rsay.get());
}
bool ui_raid_defensive::rsay_connected() const {
  auto* raid=Zeal::Game::RaidInfo;
  return !local_mode() && transport_rsay.get() && enabled.get() && raid &&
         raid->is_in_raid() && roster.contains(self_key);
}
std::string ui_raid_defensive::tag_channel_name() const {
  if(local_mode() || !transport_zt.get())return {};
  const auto* tags=ZealService::get_instance()->nameplate.get();
  auto* raid=Zeal::Game::RaidInfo;
  if(!tags || !raid || !raid->is_in_raid())return {};
  return RaidDefensive::tag_channel(tags->setting_tag_channel.get());
}
int ui_raid_defensive::channel_number() const {
  if(local_mode() || !transport_zt.get())return -1;
  // Never use a stale channel after a /tag channel change or raid departure.
  const auto name=tag_channel_name();
  if(name.empty() || name!=active_channel)return -1;
  const int slot=Zeal::Game::get_channel_number(name.c_str());
  return RaidDefensive::transport_slot(local_mode(),slot);
}

bool ui_raid_defensive::send_payload(const std::string& payload) {
  if(local_mode() || !enabled.get() || !identify() || !roster.contains(self_key)) {
    if(debug_mode && local_mode())debug_log("Local only; not sent: "+payload);
    return false;
  }
  bool sent=false;
  if(rsay_connected()) {
    const auto wire=RaidDefensive::raid_wire(payload);
    if(!wire.empty()) {
      if(debug_mode)debug_log("TX rsay: "+wire);
      Zeal::Game::send_raid_chat(wire);sent=true;
    }
  }
  const int slot=channel_number();
  if(slot>=0) {
    const auto wire=RaidDefensive::protocol_wire(payload);
    if(debug_mode)debug_log("TX "+active_channel+": "+wire);
    Zeal::Game::send_to_channel(slot,wire.c_str());sent=true;
  }
  if(debug_mode && !sent)debug_log("No enabled connected transport; not sent: "+payload);
  return sent;
}
bool ui_raid_defensive::send(RaidDefensive::Kind kind,int reuse,int active) {
  return send_payload(RaidDefensive::encode(kind,reuse,active));
}

void ui_raid_defensive::send_local_status(RaidDefensive::Kind kind) {
  if (!roster.warrior(self_key) || !ui->disciplines) return;
  int reuse=-1, active=0;
  if (!ui->disciplines->defensive_status(reuse,active) || reuse<0) return;
  active=(std::clamp)(active,0,(std::min)(reuse,RaidDefensive::max_active));
  if (kind==RaidDefensive::Kind::Lockout) active=0;
  if (kind!=RaidDefensive::Kind::Status && reuse==0) return;
  send(kind,reuse,active);
}

// Server AA timers are observed even while the panel is disabled so enabling
// mid-session can show a known local timer. No messages are sent while off.
void ui_raid_defensive::observe_aa_timer(char* buffer,UINT len) {
  auto timer=RaidDefensive::parse_aa_timer(buffer,len);
  if (!timer.valid) return;
  const int state=Zeal::Game::get_gamestate();
  if (state!=GAMESTATE_INGAME && state!=GAMESTATE_GETZONEINFO && state!=GAMESTATE_LOGGINGIN) return;
  auto* c=Zeal::Game::get_char_info();
  if (!c || c->Class!=1 || !c->Name[0]) return;
  auto owner=RaidDefensive::key(bounded(c->Name));
  if(owner.empty())return;
  const bool changed=aa_owner!=owner || !aa_snapshot.valid || aa_snapshot.begin!=timer.begin;
  const bool reset=aa_owner==owner && aa_snapshot.valid && aa_snapshot.begin>0 && timer.begin==0;
  aa_owner=owner;aa_snapshot=timer;aa_received=now_seconds();
  if(debug_mode && (changed || reset))debug_log("Server AA timer changed: Area Taunt begin="+
      std::to_string(timer.begin)+" end="+std::to_string(timer.end));
  if (!enabled.get() || suspended || state!=GAMESTATE_INGAME || !identify())return;
  if (changed && timer.begin && timer.begin==timer.end) {
    refresh_roster();
    if(roster.warrior(self_key,59)) {
      taunt_pending=RaidDefensive::Kind::Taunt;
      taunt_pending_due=now_seconds();
    }
  } else if (reset) {
    refresh_roster();
    if(roster.warrior(self_key,59)) {
      taunt_pending=RaidDefensive::Kind::TauntStatus;
      taunt_pending_due=now_seconds();
    }
  }
  last_update=-1;
}
int ui_raid_defensive::local_taunt_remaining() const {
  auto* c=Zeal::Game::get_char_info();
  if(!c || c->Class!=1)return -1;
  if(c->Level<59 || c->GetAbility(RaidDefensive::area_taunt_mac_id)<=0)return -2;
  if(aa_owner!=self_key || !aa_snapshot.valid || aa_received<0)return -1;
  const int reuse=RaidDefensive::taunt_remaining(aa_snapshot,c->GetAbility(RaidDefensive::hastened_instigation_mac_id));
  if(reuse<0)return -1;
  return static_cast<int>((std::max)(int64_t{0},static_cast<int64_t>(reuse)-(now_seconds()-aa_received)));
}
void ui_raid_defensive::send_taunt_status(RaidDefensive::Kind kind) {
  if(!roster.warrior(self_key,59))return;
  const int remaining=local_taunt_remaining();
  if(remaining==-2 && kind==RaidDefensive::Kind::TauntStatus)send(RaidDefensive::Kind::TauntNA);
  else if(remaining>=0 && (kind!=RaidDefensive::Kind::Taunt || remaining>0))send(kind,remaining,0);
}
// Local fallback: only the real server formatted discipline string ID, not
// arbitrary chat text or player emotes. Never relay another player's event.
void ui_raid_defensive::observe_emote(char* buffer,UINT len) {
  if(!enabled.get() || suspended || !ui->disciplines)return;
  auto event=RaidDefensive::parse_disc_emote(buffer,len);
  if(!event.id || !identify() || event.sender==self_key)return;
  refresh_roster();
  if(!roster.contains(self_key) || !roster.warrior(event.sender))return;
  const auto it=roster.members.find(event.sender);
  if(it==roster.members.end() || it->second.level<=0)return;
  auto d=DisciplineTimers::find(1,it->second.level,event.id);
  if(!d || (ui->disciplines->groups_enabled() && d->group!=0))return;
  auto kind=d->id==3?RaidDefensive::Kind::Defensive:RaidDefensive::Kind::Lockout;
  if(debug_mode)debug_log("Passive discipline: "+event.sender+" "+d->name);
  roster.states[event.sender].report({kind,DisciplineTimers::reuse_seconds(*d,it->second.level),
                                    d->id==3?d->duration:0},now_seconds(),true);
  last_update=-1;
}
int ui_raid_defensive::local_di_remaining() const {
  auto* c=Zeal::Game::get_char_info();
  if(!c || !Zeal::Game::is_in_game())return -1;
  const int count=(std::min)(30,c->GetMaxBuffs());
  if(count<=0)return -1;
  for(int i=0;i<count;++i) {
    auto* buff=c->GetBuff(static_cast<WORD>(i));
    if(buff && buff->BuffType && buff->SpellId==RaidDefensive::di_spell)
      return (std::clamp)(static_cast<int>(buff->Ticks)*6,1,RaidDefensive::di_max_seconds);
  }
  return 0;
}
void ui_raid_defensive::observe_combat_text(const char* msg,int color) {
  if(!msg || !enabled.get() || suspended ||
     (color!=USERCOLOR_DISCIPLINES && color!=USERCOLOR_SPELL_WORN_OFF &&
      color!=USERCOLOR_OTHERS_SPELLS && color!=USERCOLOR_SPELLS))return;
  auto id=RaidDefensive::parse_di_landing(msg);
  const bool di=!id.empty();
  if(!di)id=RaidDefensive::parse_disc_end_text(msg);
  if(id.empty() || !identify() || id==self_key)return;
  refresh_roster();
  if(!roster.contains(self_key))return;
  if(di?roster.observe_di(id,RaidDefensive::di_base_seconds,now_seconds()):roster.observe_defensive_end(id,now_seconds())) {
    if(debug_mode)debug_log(std::string(di?"Passive DI landing: ":"Passive Defensive down: ")+id);
    last_update=-1;
  }
}
bool ui_raid_defensive::packet(UINT opcode,char* buffer,UINT len) {
  if(opcode==Zeal::Packets::DeathDamage && buffer && len>=sizeof(Zeal::Packets::Death_Struct) &&
     enabled.get() && !suspended && identify()) {
    const auto spawn=RaidDefensive::le16(buffer);
    const auto* entity=Zeal::Game::get_entity_by_id(static_cast<short>(spawn));
    if(entity && entity->Type==Zeal::GameEnums::EntityTypes::Player) {
      auto id=RaidDefensive::key(bounded(entity->Name));refresh_roster();
      if(roster.contains(self_key) && roster.tank(id)) {
        if(debug_mode)debug_log("Death packet: "+id+"; DI cleared");
        death_transitions[id]={spawn,now_seconds()+10};
        roster.observe_di(id,0,now_seconds(),true);
        last_update=-1;
      }
    }
    return false;
  }
  if (opcode==RaidDefensive::aa_timer_opcode) {observe_aa_timer(buffer,len);return false;}
  if (opcode==RaidDefensive::formatted_message_opcode) {
    if(enabled.get() && !suspended) {
      const auto id=RaidDefensive::parse_di_proc(buffer,len);
      if(!id.empty() && identify() && id!=self_key) {
        refresh_roster();
        if(roster.contains(self_key) && roster.observe_di(id,0,now_seconds(),true)) {
          if(debug_mode)debug_log("DI proc: "+id);
          last_update=-1;
        }
      }
    }
    observe_emote(buffer,len);return false;
  }
  if (!enabled.get() || opcode!=0x41f2 || len!=4 || !buffer || !identify() || !ui->disciplines) return false;
  const int id=static_cast<unsigned char>(buffer[0]);
  if (!id || !ui->disciplines->affects_defensive(id)) return false;
  const auto now=now_seconds();
  if (id==last_activation_id && now-last_activation<=2) return false;
  refresh_roster();
  if (!roster.warrior(self_key)) return false;
  if(debug_mode)debug_log("Local discipline packet: id="+std::to_string(id));
  last_activation_id=id; last_activation=now;
  pending=id==3 ? RaidDefensive::Kind::Defensive : RaidDefensive::Kind::Lockout;
  pending_due=now;
  last_update=-1;
  return false;
}

bool ui_raid_defensive::incoming(const char* msg,int color) {
  if (!msg || (!strstr(msg,"ZEAL_RD1 ") && !strstr(msg,"ZEAL_RTO1 ")) || !Zeal::Game::is_in_game()) return false;
  const auto* tags=ZealService::get_instance()->nameplate.get();
  if(!tags)return false;
  const auto name=RaidDefensive::tag_channel(tags->setting_tag_channel.get());
  if(name.empty())return false;
  const int slot=Zeal::Game::get_channel_number(name.c_str());
  if(slot<0 || slot>=10)return false;
  const bool suppress=tags->setting_tag_suppress.get();
  if(color==USERCOLOR_ECHO_CHAT_1+slot) {
    // Echoes are only for display; never apply our own reports a second time.
    return suppress && RaidDefensive::valid_echo(msg);
  }
  if(color!=USERCOLOR_CHAT_1+slot)return false;
  // Validate the legacy display line before extracting the server-attributed sender.
  const auto order=RaidDefensive::parse_order(msg);
  const auto event=RaidDefensive::parse_chat(msg);
  if(order.kind==RaidDefensive::OrderKind::Invalid && event.message.kind==RaidDefensive::Kind::Invalid)return false;
  const std::string_view line(msg);
  const auto quote=line.find('\'');
  const auto sender=order.kind!=RaidDefensive::OrderKind::Invalid?order.sender:event.sender;
  if(channel_number()==slot)
    receive_report(sender,line.substr(quote+1,line.size()-quote-2),false);
  return suppress;
}

void ui_raid_defensive::receive_report(std::string_view sender,std::string_view payload,bool rsay) {
  const auto line=RaidDefensive::protocol_legacy_line(sender,payload);
  if(line.empty())return;
  const auto order=RaidDefensive::parse_order(line);
  const auto event=RaidDefensive::parse_chat(line);
  if(order.kind==RaidDefensive::OrderKind::Invalid && event.message.kind==RaidDefensive::Kind::Invalid)return;
  if(debug_mode)debug_log(std::string(rsay?"RX rsay ":"RX Zt ")+line);
  if(local_mode() || !enabled.get() || suspended || !identify() ||
     (rsay?!transport_rsay.get():channel_number()<0))return;
  const auto id=RaidDefensive::key(sender);
  if(id==self_key)return;
  refresh_roster();
  if(!roster.contains(self_key) || !roster.contains(id)) {
    if(debug_mode)debug_log("RX ignored: sender or receiver outside raid");
    return;
  }
  const auto now=now_seconds();
  if(transport_dedup.duplicate(id,payload,rsay,now))return;
  if(order.kind!=RaidDefensive::OrderKind::Invalid) {
    const bool accepted=incoming_order(order);
    if(debug_mode)debug_log(accepted?"Order message handled":"Order message rejected");
    return;
  }
  if(event.message.kind==RaidDefensive::Kind::Sync || event.message.kind==RaidDefensive::Kind::Sync2) {
    const bool legacy=event.message.kind==RaidDefensive::Kind::Sync;
    last_seen_sync=now;
    if(is_leader() && (legacy || event.message.reuse!=order_revision || order_changed()))
      request_order_snapshot(now);
    schedule_sync_reply(now,legacy);
  } else if(roster.report(event,now)) {
    if(debug_mode)debug_log("Accepted report from "+event.sender);
    last_update=-1;
  }
}

void ui_raid_defensive::schedule_sync_reply(int64_t now,bool legacy,bool self) {
  if(!roster.tank(self_key) || RaidDefensive::sync_recent(last_reply,now))return;
  // Overlapping requests get one response; a pending Beta 25 request needs
  // the legacy individual messages so older clients can consume them.
  if(reply_due>=0) {reply_legacy=reply_legacy||legacy;return;}
  unsigned hash=0;
  for(auto c:self_key)hash=hash*31+static_cast<unsigned char>(c);
  reply_due=now+1+(self?0:hash%5);
  reply_legacy=legacy;
}
bool ui_raid_defensive::send_sync_bundle(int64_t now) {
  int reuse=-1,active=-1,taunt=-1;
  if(roster.warrior(self_key) && ui->disciplines) {
    int r=-1,a=0;
    if(ui->disciplines->defensive_status(r,a) && r>=0) {
      reuse=r;active=(std::clamp)(a,0,(std::min)(r,RaidDefensive::max_active));
    }
  }
  if(roster.warrior(self_key,59))taunt=local_taunt_remaining();
  const int di=local_di_remaining();
  const auto payload=RaidDefensive::encode_bundle(reuse,active,taunt,di);
  if(payload.empty() || !send_payload(payload))return false;
  if(di>=0){last_di=di;last_di_deadline=now+di;last_di_send=now;}
  return true;
}
void ui_raid_defensive::sync(bool legacy) {
  if (!enabled.get() || !identify()) return;
  refresh_roster();
  if(local_mode()) {
    last_update=-1;
    render();
    Zeal::Game::print_chat("Raid Defensive: local roster refreshed; no messages sent.");
    return;
  }
  const auto now=now_seconds();
  // All participants see the same request, so another button press within
  // the response window is unnecessary. Keep the original per-client limit.
  const auto last=(std::max)(last_request,last_seen_sync);
  if (RaidDefensive::sync_recent(last,now)) {
    Zeal::Game::print_chat("Raid Defensive: sync available again in %d seconds.",static_cast<int>(30-(now-last)));
    return;
  }
  const int known=order_known?(is_leader()?(published_order_valid?order_revision:0):received_order_revision):0;
  if (send(legacy?RaidDefensive::Kind::Sync:RaidDefensive::Kind::Sync2,known)) {
    last_request=last_seen_sync=now;
    if(is_leader() && (legacy || order_changed()))request_order_snapshot(now);
    Zeal::Game::print_chat("Raid Defensive: requesting tank statuses%s.",legacy?" (legacy)":"");
    schedule_sync_reply(now,legacy,true);
  } else Zeal::Game::print_chat("Raid Defensive: join a raid and enable a connected transport (/raiddef rsay on or /raiddef channel on).");
}

void ui_raid_defensive::save_position(bool force) {
  if(!wnd || character.empty() || restore_pending || !wnd->IsVisible || (!force && *Zeal::Game::is_left_mouse_down))return;
  const auto& r=wnd->Location;
  const int w=r.Right-r.Left,h=r.Bottom-r.Top;
  const bool pos=!have_position || saved_x!=r.Left || saved_y!=r.Top;
  const bool size=!have_size || saved_w!=w || saved_h!=h;
  if(!pos && !size)return;
  IO_ini ini(IO_ini::kZealIniFilename);const auto section="RaidDefensive_"+character;
  if(pos){have_position=true;saved_x=r.Left;saved_y=r.Top;ini.setValue<std::string>(section,"WindowPosition",std::to_string(saved_x)+" "+std::to_string(saved_y));}
  if(size){have_size=true;saved_w=w;saved_h=h;ini.setValue<std::string>(section,"WindowSize",std::to_string(w)+" "+std::to_string(h));}
}
RaidDefensive::ResizeLayout ui_raid_defensive::constrain_size(int w,int h) const {
  if(base_w<=0 || base_h<=0 || row_height<=0)return {w,h,visible_rows};
  return RaidDefensive::resize_layout(w,h,base_w,base_h,row_height,available_rows);
}
void ui_raid_defensive::restore_position() {
  if(!wnd)return;
  const auto r=wnd->Location;const auto size=constrain_size(have_size?saved_w:base_w,have_size?saved_h:base_h);
  const int x=(std::clamp)(have_position?saved_x:r.Left,0,(std::max)(0,Zeal::Game::get_screen_resolution_x()-size.width));
  const int y=(std::clamp)(have_position?saved_y:r.Top,0,(std::max)(0,Zeal::Game::get_screen_resolution_y()-size.height));
  Zeal::Game::GameInternal::CXWndMoveAndInvalidate(wnd,0,x,y,x+size.width,y+size.height);
  apply_layout();
}
void ui_raid_defensive::init_layout() {
  base_w=wnd->Location.Right-wnd->Location.Left;base_h=wnd->Location.Bottom-wnd->Location.Top;layout_w=layout_h=0;
  row_height=rows[0].bg && rows[1].bg?rows[1].bg->Location.Top-rows[0].bg->Location.Top:22;
  available_rows=0;
  for(auto& row:rows){if(!row.name || !row.bg || !row.defensive || !row.taunt)break;++available_rows;}
  available_rows=(std::max)(size_t{1},available_rows);visible_rows=(std::min)(RaidDefensive::page_size,available_rows);
  layout_controls.clear();
  design_right=0;layout_dx=0;
  auto capture=[this](Zeal::GameUI::BasicWnd* c,Anchor anchor){if(c){layout_controls.push_back({c,c->Location,anchor});design_right=(std::max)(design_right,c->Location.Right);}};
  auto by_id=[this,&capture](const char* id,Anchor anchor){capture(wnd->GetChildItem(id,false),anchor);};
  capture(info,Anchor::Stretch);capture(name_header,Anchor::Stretch);capture(all_button,Anchor::Right);
  for(auto id:{"ZRD_Sync","ZRD_Hide","ZRD_Header_Defensive","ZRD_Header_Taunt","ZRD_Header_DI"})by_id(id,Anchor::Right);
  for(auto& row:rows) {
    capture(row.bg,Anchor::Stretch);capture(row.name,Anchor::Stretch);
    for(auto* c:{row.defensive,row.defensive_bold,row.taunt,row.di})capture(c,Anchor::Right);
    for(auto* c:{row.name,row.bg,row.defensive,row.defensive_bold,row.taunt,row.di,row.up,row.down,row.tag,row.tag_yellow})
      if(c)c->IsVisible=0;
  }
  capture(page_label,Anchor::BottomStretch);capture(mode_button,Anchor::Bottom);
  by_id("ZRD_Prev",Anchor::Bottom);by_id("ZRD_Next",Anchor::BottomRight);
  wnd->vtbl->OnResize=OnResize;apply_layout();
}
bool ui_raid_defensive::apply_layout() {
  if(!wnd || base_w<=0 || base_h<=0 || row_height<=0)return false;
  const auto r=wnd->Location;const auto size=constrain_size(r.Right-r.Left,r.Bottom-r.Top);
  if(size.width!=r.Right-r.Left || size.height!=r.Bottom-r.Top)
    Zeal::Game::GameInternal::CXWndMoveAndInvalidate(wnd,0,r.Left,r.Top,r.Left+size.width,r.Top+size.height);
  int dx=size.width-base_w;
  Zeal::GameUI::CXRect client;
  Zeal::Game::GameInternal::CXWndGetClientRect(wnd,0,&client);
  if(client.Right>client.Left && !layout_controls.empty() && design_right>0) {
    auto* reference=layout_controls.front().control;
    const auto screen=reference->GetScreenRect();
    dx=Zeal::ResizeLayout::right_anchor_delta(client.Right,screen.Left,reference->Location.Left,design_right);
  }
  if(layout_w==size.width && layout_h==size.height && layout_dx==dx)return false;
  if(visible_rows!=size.rows){page=page*visible_rows/size.rows;visible_rows=size.rows;}
  cancel_drag();layout_w=size.width;layout_h=size.height;layout_dx=dx;
  int dy=layout_h-base_h;
  for(const auto& e:layout_controls){
    auto rect=e.rect;
    switch(e.anchor){
      case Anchor::Stretch:rect.Right+=dx;break;
      case Anchor::Right:rect.Left+=dx;rect.Right+=dx;break;
      case Anchor::Bottom:rect.Top+=dy;rect.Bottom+=dy;break;
      case Anchor::BottomStretch:rect.Right+=dx;rect.Top+=dy;rect.Bottom+=dy;break;
      case Anchor::BottomRight:rect.Left+=dx;rect.Right+=dx;rect.Top+=dy;rect.Bottom+=dy;break;
    }
    Zeal::Game::GameInternal::CXWndMoveAndInvalidate(reinterpret_cast<Zeal::GameUI::SidlWnd*>(e.control),0,rect.Left,rect.Top,rect.Right,rect.Bottom);
  }
  return true;
}
void ui_raid_defensive::save_order() {
  if(character.empty())return;
  std::string out;
  for(const auto& id:rotation) {if(!out.empty())out+=' ';out+=id;}
  IO_ini ini(IO_ini::kZealIniFilename);
  ini.setValue<std::string>("RaidDefensive_"+character,"Rotation",out);
}
void ui_raid_defensive::select_row(size_t index) {
  if(!enabled.get() || !visible.get() || !identify() || index>=shown_keys.size())return;
  const auto id=shown_keys[index];
  refresh_roster();
  auto member=roster.members.find(id);
  if(member==roster.members.end() || !RaidDefensive::displayed_class(member->second.cls,show_all_tanks.get()))return;
  selected=id;
  // Defer targeting/redrawing until after the native button click unwinds.
  pending_target=id;
  last_update=-1;
}
void ui_raid_defensive::target_pending() {
  if(pending_target.empty())return;
  auto id=std::move(pending_target);
  pending_target.clear();
  if(!visible.get() || !wnd)return;
  auto member=roster.members.find(id);
  if(member==roster.members.end() || !RaidDefensive::displayed_class(member->second.cls,show_all_tanks.get()))return;
  auto* manager=ZealService::get_instance()->entity_manager.get();
  auto* entity=id==self_key?Zeal::Game::get_self():manager?manager->Get(member->second.name):nullptr;
  if(entity && entity->Type==Zeal::GameEnums::EntityTypes::Player)
    Zeal::Game::set_target(entity);
  else Zeal::Game::print_chat("Raid Defensive: %s is not targetable in this zone.",member->second.name.c_str());
}
bool ui_raid_defensive::is_leader() const {return !self_key.empty() && self_key==leader_key;}
bool ui_raid_defensive::officer(const std::string& id) const {
  auto it=roster.members.find(id);
  if(it==roster.members.end())return false;
  auto* manager=ZealService::get_instance()->entity_manager.get();
  auto* entity=id==self_key?Zeal::Game::get_self():manager?manager->Get(it->second.name):nullptr;
  auto leader=roster.members.find(leader_key);
  if(leader==roster.members.end())return false;
  auto* leader_entity=is_leader()?Zeal::Game::get_self():manager?manager->Get(leader->second.name):nullptr;
  if(!entity || !leader_entity || entity->Type!=Zeal::GameEnums::EntityTypes::Player ||
     leader_entity->Type!=Zeal::GameEnums::EntityTypes::Player)return false;
  return RaidDefensive::same_guild_officer(entity->GuildId,leader_entity->GuildId,entity->GuildStatus);
}
bool ui_raid_defensive::permitted(const std::string& id, RaidDefensive::EditMode mode) const {
  auto it=roster.members.find(id);
  if(it==roster.members.end())return false;
  const bool check_officer=mode==RaidDefensive::EditMode::Tanks || mode==RaidDefensive::EditMode::Leaders;
  return RaidDefensive::may_edit(mode,id==leader_key,check_officer && officer(id),it->second.cls==1);
}
bool ui_raid_defensive::can_set_mode() const {
  return enabled.get() && RaidDefensive::may_set_edit_mode(local_mode(),roster.contains(self_key),is_leader());
}
const std::vector<std::string>& ui_raid_defensive::displayed_rotation() const {
  return local_mode()?local_rotation:rotation;
}
bool ui_raid_defensive::can_edit() const {
  if(local_mode())return enabled.get() && permitted(self_key,local_edit_mode);
  if(!enabled.get() || !channel_connected || !order_known || leader_key.empty() || !permitted(self_key,edit_mode))return false;
  if(is_leader())return true;
  // A guild officer who is not a warrior must be visible to the leader for
  // guild rank verification. Do not display an edit control when out of zone.
  auto self=roster.members.find(self_key);
  if(edit_mode==RaidDefensive::EditMode::Everyone ||
     (edit_mode==RaidDefensive::EditMode::Tanks && self!=roster.members.end() && self->second.cls==1))return true;
  auto leader=roster.members.find(leader_key);
  auto* manager=ZealService::get_instance()->entity_manager.get();
  auto* entity=leader!=roster.members.end() && manager?manager->Get(leader->second.name):nullptr;
  return entity && entity->Type==Zeal::GameEnums::EntityTypes::Player;
}
bool ui_raid_defensive::send_order(const std::string& payload) {
  return send_payload(payload);
}
std::vector<std::string> ui_raid_defensive::current_order_names() const {
  std::vector<std::string> names;
  // Always serialize the full tank rotation, regardless of the leader's
  // War/ALL display filter, so all clients can reconstruct either view.
  for(const auto& m:roster.tanks(rotation,true))names.push_back(RaidDefensive::key(m.name));
  return names;
}
bool ui_raid_defensive::order_changed() const {
  return !published_order_valid || published_mode!=edit_mode || published_names!=current_order_names();
}
void ui_raid_defensive::request_order_snapshot(int64_t now) {
  if(order_due<0){order_due=(std::max)(now+1,last_order_reply+5);last_order_reply=now;}
}
void ui_raid_defensive::publish_order() {
  if(!is_leader())return;
  auto names=current_order_names();
  // A resend of identical data uses its existing revision. Bump only on
  // changed content or a new authority/connection.
  if(!published_order_valid || published_mode!=edit_mode || published_names!=names) {
    order_revision=(std::max)(order_revision+1,static_cast<int>(now_seconds()%1000000000)+1);
    published_names=names;published_mode=edit_mode;published_order_valid=true;
  }
  outgoing_order=RaidDefensive::order_messages(names,edit_mode,order_revision);
  outgoing_index=0;order_due=-1;order_known=true;
}
void ui_raid_defensive::set_edit_mode(RaidDefensive::EditMode mode) {
  refresh_roster();
  if(!can_set_mode() || !RaidDefensive::valid_edit_mode(static_cast<int>(mode)))return;
  if(debug_mode)debug_log(std::string("Edit policy: ")+RaidDefensive::edit_mode_label(mode));
  cancel_drag();
  if(local_mode()) {
    local_edit_mode=mode;render();
    return;
  }
  edit_mode=mode;order_known=true;order_due=now_seconds();
  IO_ini ini(IO_ini::kZealIniFilename);
  ini.setValue<int>("RaidDefensive_"+character,"EditMode",static_cast<int>(mode));
  render();
}
bool ui_raid_defensive::incoming_order(const RaidDefensive::OrderMessage& msg) {
  if(msg.sender==self_key)return true;
  refresh_roster();
  if(!roster.contains(self_key) || !roster.contains(msg.sender))return false;
  const auto now=now_seconds();
  using K=RaidDefensive::OrderKind;
  if(msg.kind==K::Snapshot) {
    if(msg.sender!=leader_key || is_leader())return false;
    std::vector<std::string> names;
    if(order_assembly.accept(msg,now,names)) {
      rotation=std::move(names);edit_mode=msg.mode;received_order_revision=msg.revision;order_known=true;last_update=-1;
      if(debug_mode)debug_log("Leader order snapshot applied: "+std::to_string(rotation.size())+" names");
      render();
    }
    return true;
  }
  if(!is_leader())return true;
  if(msg.kind==K::Query) {
    request_order_snapshot(now);
    return true;
  }
  if(!permitted(msg.sender,edit_mode)) {
    if(debug_mode)debug_log("Edit denied for "+msg.sender);
    return true;
  }
  auto last=last_edit_request.find(msg.sender);
  if(last!=last_edit_request.end() && now-last->second<1)return true;
  last_edit_request[msg.sender]=now;
  if(msg.kind==K::Reset)rotation.clear();
  else if(msg.kind==K::Move) {if(!roster.move(rotation,msg.target,msg.delta,msg.all))return true;}
  else if(msg.kind==K::Drop) {if(!roster.relocate(rotation,msg.target,msg.destination,msg.all))return true;}
  else return false;
  save_order();order_due=now+1;render();return true;
}
void ui_raid_defensive::move_selected(int delta) {move_warrior(selected,delta);}
void ui_raid_defensive::move_row(size_t index,int delta) {
  if(index>=shown_keys.size() || !visible.get())return;
  move_warrior(shown_keys[index],delta);
}
void ui_raid_defensive::move_warrior(std::string id,int delta) {
  if(!enabled.get() || !identify() || id.empty() || (delta!=-1 && delta!=1))return;
  refresh_roster();
  if(!can_edit()) {if(debug_mode)debug_log("Move denied by edit policy");return;}
  if(debug_mode)debug_log("Order move request: "+id+(delta<0?" up":" down"));
  if(local_mode()) {
    if(!roster.move(local_rotation,id,delta,show_all_tanks.get()))return;
    const auto warriors=roster.tanks(local_rotation,show_all_tanks.get());
    for(size_t i=0;i<warriors.size();++i)
      if(RaidDefensive::key(warriors[i].name)==id) {page=i/visible_rows;break;}
    render();
    return;
  }
  if(!is_leader()) {
    if(now_seconds()-last_order_send<1)return;
    if(send_order(std::string(RaidDefensive::order_prefix)+"M "+id+(delta<0?" U":" D")+(show_all_tanks.get()?" A":"")))last_order_send=now_seconds();
    return; // Wait for leader's authoritative snapshot.
  }
  if(!roster.move(rotation,id,delta,show_all_tanks.get()))return;
  const auto warriors=roster.tanks(rotation,show_all_tanks.get());
  for(size_t i=0;i<warriors.size();++i)
    if(RaidDefensive::key(warriors[i].name)==id) {page=i/visible_rows;break;}
  save_order();order_due=now_seconds()+1;render();
}
void ui_raid_defensive::reset_order() {
  cancel_drag();
  refresh_roster();
  if(!can_edit())return;
  if(local_mode()) {local_rotation.clear();page=0;render();return;}
  if(is_leader()) {rotation.clear();page=0;save_order();order_due=now_seconds();render();}
  else if(now_seconds()-last_order_send>=1 && send_order(std::string(RaidDefensive::order_prefix)+"R"))last_order_send=now_seconds();
}
namespace {
using NameMouse=int(__fastcall*)(Zeal::GameUI::BasicWnd*,int,Zeal::GameUI::CXPoint,unsigned int);
ui_raid_defensive* raid_tank_ui() {
  auto* zeal=ZealService::get_instance();return zeal && zeal->ui?zeal->ui->raid_defensive.get():nullptr;
}
Zeal::GameUI::BaseVTable* default_button_vtable(){return reinterpret_cast<Zeal::GameUI::BaseVTable*>(0x005eaf00);}
}
int __fastcall ui_raid_defensive::OnResize(Zeal::GameUI::SidlWnd* window,int unused,int w,int h) {
  auto* tracker=raid_tank_ui();
  if(tracker && tracker->wnd==window){auto size=tracker->constrain_size(w,h);w=size.width;h=size.height;}
  return Zeal::Game::GameInternal::CXWndOnResize(window,unused,w,h);
}
Zeal::GameUI::BaseVTable* ui_raid_defensive::original_name_vtable(Zeal::GameUI::BasicWnd* button) const {
  for(const auto& row:rows)if(row.name==button && row.original)return row.original;
  return default_button_vtable();
}
int __fastcall ui_raid_defensive::NameDown(Zeal::GameUI::BasicWnd* b,int u,Zeal::GameUI::CXPoint p,unsigned int f) {
  auto* t=raid_tank_ui();auto* v=t?t->original_name_vtable(b):default_button_vtable();
  if(t)t->begin_drag(b,p.x,p.y);return reinterpret_cast<NameMouse>(v->HandleLButtonDown)(b,u,p,f);
}
int __fastcall ui_raid_defensive::NameUp(Zeal::GameUI::BasicWnd* b,int u,Zeal::GameUI::CXPoint p,unsigned int f) {
  auto* t=raid_tank_ui();auto* v=t?t->original_name_vtable(b):default_button_vtable();
  const int result=reinterpret_cast<NameMouse>(v->HandleLButtonUp)(b,u,p,f);
  if(t)t->finish_drag(p.x,p.y);return result;
}
int __fastcall ui_raid_defensive::NameUpHeld(Zeal::GameUI::BasicWnd* b,int u,Zeal::GameUI::CXPoint p,unsigned int f) {
  auto* t=raid_tank_ui();auto* v=t?t->original_name_vtable(b):default_button_vtable();
  const int result=reinterpret_cast<NameMouse>(v->HandleLButtonUpAfterHeld)(b,u,p,f);
  if(t)t->finish_drag(p.x,p.y);return result;
}
void __fastcall ui_raid_defensive::NameDestructor(Zeal::GameUI::BasicWnd* b,int u,BYTE d) {
  auto* t=raid_tank_ui();auto* v=t?t->original_name_vtable(b):default_button_vtable();
  if(t)for(auto& row:t->rows)if(row.name==b){t->cancel_drag();row.name=nullptr;row.original=nullptr;break;}
  b->DeleteCustomVTable(v);b->Deconstruct(d);
}
std::string ui_raid_defensive::row_at(int x,int y) const {
  if(!wnd || !wnd->IsVisible || wnd->IsMinimized)return {};
  for(size_t i=0;i<visible_rows;++i)if(rows[i].name && rows[i].name->IsVisible && !shown_keys[i].empty()) {
    auto r=rows[i].name->GetScreenRect();
    if(x>=r.Left && x<r.Right && y>=r.Top && y<r.Bottom)return shown_keys[i];
  }
  return {};
}
void ui_raid_defensive::cancel_drag() {
  drag_source.clear();drag_hover.clear();pending_drop_source.clear();pending_drop_target.clear();dragging=drag_allowed=false;
}
void ui_raid_defensive::begin_drag(Zeal::GameUI::BasicWnd* b,int x,int y) {
  cancel_drag();if(!enabled.get() || !visible.get() || suspended || !identify())return;
  for(size_t i=0;i<visible_rows;++i)if(rows[i].name==b && b->IsVisible && !shown_keys[i].empty()){
    drag_source=shown_keys[i];drag_x=x;drag_y=y;drag_allowed=can_edit();return;
  }
}
void ui_raid_defensive::finish_drag(int x,int y) {
  if(drag_source.empty())return;
  bool moved=dragging || std::abs(x-drag_x)>=5 || std::abs(y-drag_y)>=5;
  auto source=drag_source,target=row_at(x,y);bool allowed=drag_allowed;
  cancel_drag();last_update=-1;
  if(!enabled.get() || !visible.get() || suspended || target.empty())return;
  if(moved && allowed && can_edit() && source!=target){pending_drop_source=source;pending_drop_target=target;}
  else if(!moved && source==target){selected=source;pending_target=source;}
}
void ui_raid_defensive::update_drag() {
  if(drag_source.empty())return;
  if(!wnd || !wnd->IsVisible || wnd->IsMinimized || suspended){cancel_drag();return;}
  int x=*Zeal::Game::mouse_client_x,y=*Zeal::Game::mouse_client_y;
  if(!*Zeal::Game::is_left_mouse_down){finish_drag(x,y);return;}
  dragging=dragging || std::abs(x-drag_x)>=5 || std::abs(y-drag_y)>=5;
  if(dragging && drag_allowed){auto target=row_at(x,y);if(target!=drag_hover){drag_hover=target;last_update=-1;}}
}
void ui_raid_defensive::toggle_tag(size_t index) {
  if(index>=shown_keys.size() || !enabled.get() || !visible.get() || !identify())return;
  const auto id=shown_keys[index];refresh_roster();
  auto it=roster.members.find(id);
  if(it==roster.members.end())return;
  auto* manager=ZealService::get_instance()->entity_manager.get();
  auto* entity=id==self_key?Zeal::Game::get_self():manager?manager->Get(it->second.name):nullptr;
  bool available=entity && entity->Type==Zeal::GameEnums::EntityTypes::Player;
  const auto death=death_transitions.find(id);
  if(available && death!=death_transitions.end() && entity->SpawnId==death->second.first &&
     now_seconds()<death->second.second)available=false;
  if(!RaidDefensive::may_tag_tank(roster.contains(self_key),available,it->second.cls))return;
  auto* tags=ZealService::get_instance()->nameplate.get();
  if(tags && tags->toggle_yellow_arrow(entity,local_mode(),!transport_rsay.get()))last_update=-1;
}
void ui_raid_defensive::set_all_tanks(bool value) {
  cancel_drag();show_all_tanks.set(value);page=0;selected.clear();pending_target.clear();last_update=-1;render();
}
void ui_raid_defensive::drop_warrior(const std::string& source,const std::string& destination) {
  if(!can_edit() || source==destination)return;
  if(debug_mode)debug_log("Order drag request: "+source+" -> "+destination);
  if(local_mode()) {roster.relocate(local_rotation,source,destination,show_all_tanks.get());render();return;}
  if(is_leader()) {
    if(roster.relocate(rotation,source,destination,show_all_tanks.get())){save_order();order_due=now_seconds()+1;render();}
  } else if(now_seconds()-last_order_send>=1 && send_order(std::string(RaidDefensive::order_prefix)+"D "+source+" "+destination+(show_all_tanks.get()?" A":"")))last_order_send=now_seconds();
}
void ui_raid_defensive::init() {
  suspended=false; restore_pending=true; last_update=-1;
  if (!enabled.get() || wnd || !std::filesystem::exists(UISkin::get_zeal_xml_path()/"EQUI_ZealRaidDefensive.xml")) return;
  wnd=ui->CreateSidlScreenWnd("ZealRaidDefensive");
  if (!wnd) return;
  for (size_t i=0;i<rows.size();++i) {
    const auto prefix="ZRD_"+std::to_string(i);
    auto& row=rows[i];
    row.up=ui->AddButtonCallback(wnd,prefix+"_Up",[this,i](auto*){move_row(i,-1);},false);
    row.down=ui->AddButtonCallback(wnd,prefix+"_Down",[this,i](auto*){move_row(i,1);},false);
    row.name=wnd->GetChildItem(prefix+"_Name",false);
    if(row.name) {
      row.original=row.name->vtbl;
      row.name->SetupCustomVTable(sizeof(Zeal::GameUI::ButtonWndVTable));
      row.name->vtbl->HandleLButtonDown=NameDown;row.name->vtbl->HandleLButtonUp=NameUp;
      row.name->vtbl->HandleLButtonUpAfterHeld=NameUpHeld;row.name->vtbl->Deconstructor=NameDestructor;
    }
    row.tag=ui->AddButtonCallback(wnd,prefix+"_Tag",[this,i](auto*){toggle_tag(i);},false);
    row.tag_yellow=ui->AddButtonCallback(wnd,prefix+"_TagYellow",[this,i](auto*){toggle_tag(i);},false);
    row.di=wnd->GetChildItem(prefix+"_DI",false);
    row.defensive_bold=wnd->GetChildItem(prefix+"_DefensiveBold",false);
    row.defensive=wnd->GetChildItem(prefix+"_Defensive",false);
    row.taunt=wnd->GetChildItem(prefix+"_Taunt",false);
    row.bg=wnd->GetChildItem(prefix+"_BG",false);
    // Background uses a Button draw template solely for its row texture.
    // Never let it take focus/raise itself above the name and timer controls.
    if(row.bg)row.bg->IsEnabled=0;
  }
  info=wnd->GetChildItem("ZRD_Info",false);
  name_header=wnd->GetChildItem("ZRD_Header_Discipline",false);
  all_button=ui->AddButtonCallback(wnd,"ZRD_All",[this](auto*){set_all_tanks(!show_all_tanks.get());},false);
  page_label=wnd->GetChildItem("ZRD_Page",false);
  ui->AddButtonCallback(wnd,"ZRD_Hide",[this](auto*){hide();},false);
  ui->AddButtonCallback(wnd,"ZRD_Sync",[this](auto*){sync();},false);
  ui->AddButtonCallback(wnd,"ZRD_Prev",[this](auto*){cancel_drag();if(page>0)--page; render();},false);
  ui->AddButtonCallback(wnd,"ZRD_Next",[this](auto*){cancel_drag();if(page+1<RaidDefensive::page_count(roster.tanks(displayed_rotation(),show_all_tanks.get()).size(),visible_rows))++page; render();},false);
  mode_button=ui->AddButtonCallback(wnd,"ZRD_Mode",[this](auto*){
    if(can_set_mode())set_edit_mode(RaidDefensive::next_edit_mode(local_mode()?local_edit_mode:edit_mode));},false);
  init_layout();
  wnd->show(0,false);
}
void ui_raid_defensive::hide() {
  cancel_drag();save_position(true); visible.set(false);
  if (wnd) wnd->show(0,false);
}
void ui_raid_defensive::clean() {
  death_transitions.clear();cancel_drag();save_position(true); restore_pending=true; suspended=true;
  if (wnd) {ui->DestroySidlScreenWnd(wnd);wnd=nullptr;}
  rows={}; shown_keys={}; info=page_label=mode_button=all_button=name_header=nullptr;layout_controls.clear();base_w=base_h=row_height=0;
}
void ui_raid_defensive::render() {
  if (!wnd || suspended || !enabled.get() || !visible.get()) return;
  const auto warriors=roster.tanks(displayed_rotation(),show_all_tanks.get());
  const auto pages=RaidDefensive::page_count(warriors.size(),visible_rows);
  page=(std::min)(page,pages-1);
  auto now=now_seconds();
  const bool editable=can_edit();
  if(debug_mode && debug_edit!=static_cast<int>(editable)) {
    debug_edit=static_cast<int>(editable);
    debug_log(editable?"Order editing allowed":"Order editing restricted");
  }
  cell(info,roster.members.empty()?"No raid":local_mode()?"Local only":!channel_connected?"No transport":!order_known?"Waiting for order":rsay_connected()?(channel_number()>=0?"Raid + Zt":"Raid chat"):active_channel,gray);
  cell(name_header,show_all_tanks.get()?"Tank":"Warrior",white);
  cell(all_button,show_all_tanks.get()?"War":"ALL",show_all_tanks.get()?blue:white);
  if(mode_button) {
    const auto displayed_mode=local_mode()?local_edit_mode:edit_mode;
    const char* mode=RaidDefensive::edit_mode_label(displayed_mode);
    const bool mode_editable=can_set_mode();
    cell(mode_button,(local_mode()?mode_editable:order_known)?mode:"Edit: ?",mode_editable?white:gray);
    mode_button->IsEnabled=mode_editable;
  }
  cell(page_label,std::to_string(page+1)+"/"+std::to_string(pages)+" ("+std::to_string(warriors.size())+")",white);
  // Reuse the entity manager (as Raid Bars does). Missing/non-player
  // entities are unavailable locally, not proof of death. Do not alter
  // order, cooldown state or edit permissions based on zone presence.
  const auto* manager=ZealService::get_instance()->entity_manager.get();
  for (size_t i=0;i<rows.size();++i) {
    auto& r=rows[i];
    const auto index=page*visible_rows+i;
    const bool show=i<visible_rows && index<warriors.size();
    for(auto* c:{r.name,r.defensive,r.taunt,r.bg,r.di})if(c)c->IsVisible=show;
    if(r.bg)r.bg->IsEnabled=0;
    if(r.defensive_bold)r.defensive_bold->IsVisible=0;
    if(r.tag)r.tag->IsVisible=0;
    if(r.tag_yellow)r.tag_yellow->IsVisible=0;
    if(r.up){r.up->IsVisible=show && editable;r.up->IsEnabled=index>0;}
    if(r.down){r.down->IsVisible=show && editable;r.down->IsEnabled=index+1<warriors.size();}
    shown_keys[i].clear();
    if(!show)continue;
    const auto& member=warriors[index];
    auto id=RaidDefensive::key(member.name);
    shown_keys[i]=id;
    const auto* entity=id==self_key?Zeal::Game::get_self():manager?manager->Get(member.name):nullptr;
    bool available=entity && entity->Type==Zeal::GameEnums::EntityTypes::Player;
    auto death=death_transitions.find(id);
    if(death!=death_transitions.end()) {
      if(!available || entity->SpawnId!=death->second.first || now>=death->second.second)
        death_transitions.erase(death);
      else available=false;
    }
    int reuse=-1,active=-1,taunt=-1,di=-1;
    bool def_ready=false,taunt_is_ready=false,di_confirmed=false;
    if(id==self_key) {
      if(ui->disciplines)ui->disciplines->defensive_status(reuse,active);
      taunt=local_taunt_remaining();di=local_di_remaining();
      def_ready=reuse==0;taunt_is_ready=taunt==0;di_confirmed=di>=0;
    } else {
      auto it=roster.states.find(id);
      if(it!=roster.states.end()) {reuse=it->second.remaining(now);active=it->second.active(now);def_ready=it->second.confirmed_ready(now);}
      auto aa=roster.taunts.find(id);
      if(aa!=roster.taunts.end()){taunt=aa->second.remaining(now);taunt_is_ready=aa->second.confirmed_ready(now);}
      auto d=roster.di.find(id);
      if(d!=roster.di.end()){di=d->second.remaining(now);di_confirmed=d->second.confirmed;}
    }
    const bool low_def=member.cls!=1 || (member.level>0 && member.level<55);
    const bool low_taunt=member.cls!=1 || (member.level>0 && member.level<59);
    if(debug_mode) {
      // Log state transitions, not every decrement of a countdown.
      const auto state=[](int t){return t<0?t:t>0?1:0;};
      const std::array<int,7> current={available,low_def?-2:active>0?2:state(reuse),
          def_ready,low_taunt?-2:state(taunt),taunt_is_ready,state(di),di_confirmed};
      const auto previous=debug_rows.find(id);
      if(previous==debug_rows.end() || previous->second!=current) {
        debug_rows[id]=current;
        debug_log(member.name+" "+(available?"available":"unavailable")+
            " Defensive reuse="+std::to_string(reuse)+" active="+std::to_string(active)+
            (def_ready?" confirmed-ready":"")+
            " AE Taunt="+std::to_string(taunt)+(taunt_is_ready?" confirmed-ready":"")+
            " DI="+std::to_string(di)+(di_confirmed?" confirmed":" estimated/unknown"));
      }
    }
    cell(r.name,std::to_string(index+1)+". "+member.name,available?(id==drag_hover?blue:id==selected?0xffffd166:RaidDefensive::tank_name_color(member.cls)):unavailable_gray);
    std::string def=low_def?"N/A":reuse<0?"Unknown":reuse?DisciplineTimers::clock(reuse):"Ready";
    if(!low_def && active>0 && reuse>0)def=DisciplineTimers::clock(active);
    cell(r.defensive,def,available?(low_def||reuse<0?gray:active>0?blue:reuse||!def_ready?orange:green):unavailable_gray);
    cell(r.taunt,low_taunt||taunt==-2?"N/A":taunt<0?"Unknown":taunt?DisciplineTimers::clock(taunt):"Ready",
         available?(low_taunt||taunt<0?gray:taunt||!taunt_is_ready?orange:green):unavailable_gray);
    if(r.defensive_bold && available && !low_def && active>0 && reuse>0) {
      cell(r.defensive_bold,def,blue);r.defensive_bold->IsVisible=1;
    }
    cell(r.di,di<0?"Unknown":di==0?"Missing":DisciplineTimers::clock(di),
         available?(di<0?gray:di==0?red:di_confirmed?green:orange):unavailable_gray);
    auto* tags=ZealService::get_instance()->nameplate.get();
    const bool marked=available && tags && tags->has_yellow_arrow(const_cast<Zeal::GameStructures::Entity*>(entity));
    const bool taggable=tags && RaidDefensive::may_tag_tank(roster.contains(self_key),available,member.cls);
    if(r.tag){r.tag->IsVisible=!marked;r.tag->IsEnabled=taggable;}
    if(r.tag_yellow){r.tag_yellow->IsVisible=marked;r.tag_yellow->IsEnabled=taggable;}

  }
}
void ui_raid_defensive::update() {
  // No per-frame roster scan or chat API calls. Disabled by default.
  if (!enabled.get() || suspended || !identify()) {cancel_drag();return;}
  if(wnd && !restore_pending && wnd->IsVisible && apply_layout())render();
  update_drag();
  const auto now=now_seconds();
  if (last_update==now) return;
  last_update=now;
  refresh_roster();
  if(!pending_drop_source.empty()) {
    auto source=std::move(pending_drop_source),target=std::move(pending_drop_target);
    pending_drop_source.clear();pending_drop_target.clear();drop_warrior(source,target);
  }
  target_pending();
  const auto desired_channel=tag_channel_name();
  if(active_channel!=desired_channel) {
    if(debug_mode)debug_log("Tag channel changed: "+desired_channel);
    last_di=-1;defensive_ready.reset();taunt_ready.reset();defensive_down.reset();
    roster.disconnect();order_assembly.clear();outgoing_order.clear();
    channel_connected=false;active_channel=desired_channel;
    reply_due=pending_due=taunt_pending_due=-1;
    last_order_query=-100;
    if(!is_leader()){order_known=false;received_order_revision=0;}
  }
  const bool connected=rsay_connected() || channel_number()>=0;
  if(debug_mode && connected!=channel_connected)debug_log(connected?"Shared transport connected":"Shared transport disconnected");
  if (channel_connected && !connected) {
    last_seen_sync=-100;reply_due=-1;reply_legacy=false;
    last_di=-1;defensive_ready.reset();taunt_ready.reset();defensive_down.reset();
    roster.disconnect();order_assembly.clear();outgoing_order.clear();
    if(!is_leader()){order_known=false;received_order_revision=0;}
  }
  if(connected && !channel_connected) {
    if(is_leader()){published_order_valid=false;order_due=now;}
    else {order_known=false;received_order_revision=0;last_order_query=-100;}
  }
  channel_connected=connected;
  if(connected && !is_leader() && !leader_key.empty() && !order_known && last_order_query<0) {
    if(send_order(std::string(RaidDefensive::order_prefix)+"Q"))last_order_query=now;
  }
  // Send at most one snapshot chunk per second; finish a snapshot before
  // publishing a newer edit so the receiver sees complete atomic orders.
  if(connected && is_leader()) {
    if(outgoing_index>=outgoing_order.size() && order_due>=0 && now>=order_due)publish_order();
    if(outgoing_index<outgoing_order.size() && now-last_order_send>=1) {
      if(send_order(outgoing_order[outgoing_index])){++outgoing_index;last_order_send=now;}
    }
  }
  if (pending_due>=0) {
    if (now-pending_due<=3) send_local_status(pending);
    pending_due=-1;
  }
  if(taunt_pending_due>=0) {
    if(now-taunt_pending_due<=3)send_taunt_status(taunt_pending);
    taunt_pending_due=-1;
  }
  const bool sync_reply=connected && reply_due>=0 && now>=reply_due;
  bool combined_reply=false,legacy_reply=false;
  if (sync_reply) {
    reply_due=-1;last_reply=now;
    legacy_reply=reply_legacy;reply_legacy=false;
    if(legacy_reply) {
      send_local_status(RaidDefensive::Kind::Status);
      send_taunt_status(RaidDefensive::Kind::TauntStatus);
    } else combined_reply=send_sync_bundle(now);
  }
  if(connected && roster.tank(self_key)) {
    const int di=local_di_remaining();
    const auto deadline=now+di;
    // A report on initial shared connection, buff presence change, recast,
    // explicit Sync or expiration. No per-tick or local-only messages.
    if(di>=0 && !combined_reply && (legacy_reply || last_di<0 || (di==0)!=(last_di==0) ||
                 (di>0 && deadline>last_di_deadline+8)) && now-last_di_send>=1) {
      if(send(RaidDefensive::Kind::DIStatus,di,0)){last_di=di;last_di_deadline=deadline;last_di_send=now;}
    }
    if(roster.warrior(self_key)) {
      int reuse=-1,active=0;
      if(ui->disciplines)ui->disciplines->defensive_status(reuse,active);
      if(defensive_down.observe(reuse>=0?active:-1) && reuse>0)send(RaidDefensive::Kind::DefensiveDown,reuse,0);
      if(defensive_ready.observe(reuse) && !legacy_reply)send(RaidDefensive::Kind::Status,0,0);
      if(taunt_ready.observe(local_taunt_remaining()) && !legacy_reply)send(RaidDefensive::Kind::TauntStatus,0,0);
    }
  } else {last_di=-1;defensive_ready.reset();taunt_ready.reset();defensive_down.reset();}
  if (wnd && restore_pending) {
    restore_position();restore_pending=false;
    wnd->show(visible.get(),visible.get());
  }
  save_position();
  render();
}
void ui_raid_defensive::reset_transport() {
  local_rotation=rotation;local_edit_mode=edit_mode;page=0;
  last_di=-1;defensive_ready.reset();taunt_ready.reset();defensive_down.reset();
  roster.disconnect();order_assembly.clear();outgoing_order.clear();outgoing_index=0;
  transport_dedup.clear();last_seen_sync=-100;last_request=last_reply=-100;reply_legacy=false;received_order_revision=0;published_order_valid=false;active_channel.clear();channel_connected=false;order_known=false;
  order_due=reply_due=pending_due=taunt_pending_due=-1;
  last_order_query=last_order_reply=last_request=last_reply=-100;
  last_update=-1;render();
}
bool ui_raid_defensive::command(const std::vector<std::string>& args) {
  if (!identify()) { Zeal::Game::print_chat("Raid Defensive requires an active character.");return true; }
  if(args.size()>=2 && args[1]=="debug") {
    if(args.size()==3 && (args[2]=="on" || args[2]=="off")) {
      debug_mode=args[2]=="on"; debug_rows.clear(); debug_edit=-1;
      last_update=-1;
    } else if(args.size()!=2) {
      Zeal::Game::print_chat("Usage: /raiddef debug [on|off]");return true;
    }
    Zeal::Game::print_chat("Raid Defensive debug: %s (local chat only; broadcasts unchanged).",debug_mode?"ON":"OFF");
    return true;
  } else if(args.size()>=2 && args[1]=="local") {
    if(args.size()==3 && (args[2]=="on" || args[2]=="off")) {
      const bool next=args[2]=="on";
      if(next!=local_only.get()) {
        local_only.set(next);
        reset_transport();
      }
    } else if(args.size()!=2) {
      Zeal::Game::print_chat("Usage: /raiddef local [on|off]");
      return true;
    }
    Zeal::Game::print_chat(local_mode()?"Raid Defensive: local only; all tracker broadcasts disabled.":"Raid Defensive: shared mode; tracker broadcasts allowed.");
  } else if(args.size()>=2 && args[1]=="all") {
    if(args.size()==2)set_all_tanks(!show_all_tanks.get());
    else if(args.size()==3 && (args[2]=="on" || args[2]=="off"))set_all_tanks(args[2]=="on");
    else Zeal::Game::print_chat("Usage: /raiddef all [on|off]");
  } else if(args.size()>=2 && (args[1]=="channel" || args[1]=="rsay")) {
    const bool raid=args[1]=="rsay";
    auto& option=raid?transport_rsay:transport_zt;
    if(args.size()==3 && (args[2]=="on" || args[2]=="off")) {
      const bool next=args[2]=="on";
      if(next!=option.get()) {option.set(next);reset_transport();}
    } else if(args.size()!=2) {
      Zeal::Game::print_chat("Usage: /raiddef %s [on|off]",args[1].c_str());return true;
    }
    Zeal::Game::print_chat("Raid Defensive: Zt channel %s; raid chat %s; master local %s.",
        transport_zt.get()?"ON":"OFF",transport_rsay.get()?"ON":"OFF",local_only.get()?"ON":"OFF");
    if(channel_number()>=0)Zeal::Game::print_chat("Raid Defensive: joined tag channel %s.",active_channel.c_str());
    if(local_mode())Zeal::Game::print_chat("Raid Defensive: local only; all tracker broadcasts disabled.");
  } else if (args.size()==2 && args[1]=="off") {
    hide(); enabled.set(false); transport_dedup.clear();last_seen_sync=-100;last_request=last_reply=-100;reply_legacy=false;received_order_revision=0;published_order_valid=false;roster.clear(); death_transitions.clear();pending_target.clear();active_channel.clear();channel_connected=false;leader_key.clear();order_known=false;order_assembly.clear();outgoing_order.clear();order_due=-1;last_order_query=-100; reply_due=pending_due=taunt_pending_due=-1;
    Zeal::Game::print_chat("Raid Defensive disabled; announcements off.");
  } else if (args.size()==2 && args[1]=="hide") hide();
  else if (args.size()==2 && args[1]=="sync") sync();
  else if (args.size()==3 && args[1]=="sync" && args[2]=="legacy") sync(true);
  else if(args.size()==2 && args[1]=="up")move_selected(-1);
  else if(args.size()==2 && args[1]=="down")move_selected(1);
  else if(args.size()==2 && args[1]=="resetorder")reset_order();
  else if(args.size()==3 && args[1]=="permissions") {
    refresh_roster();
    if(!can_set_mode())Zeal::Game::print_chat("Enable Raid Defensive and join a raid; only the raid leader can set shared edit permissions.");
    else if(args[2]=="everyone")set_edit_mode(RaidDefensive::EditMode::Everyone);
    else if(args[2]=="tanks")set_edit_mode(RaidDefensive::EditMode::Tanks);
    else if(args[2]=="leaders")set_edit_mode(RaidDefensive::EditMode::Leaders);
    else if(args[2]=="raidleader")set_edit_mode(RaidDefensive::EditMode::RaidLeader);
    else Zeal::Game::print_chat("Usage: /raiddef permissions everyone|tanks|leaders|raidleader");
  }
  else if (args.size()==1 || (args.size()==2 && (args[1]=="on" || args[1]=="show"))) {
    if (args.size()==1 && enabled.get() && visible.get()) {hide();return true;}
    enabled.set(true); visible.set(true);
    if (!wnd && !suspended) init();
    last_update=-1; restore_pending=true; update();
    if (!wnd) Zeal::Game::print_chat("Raid Defensive XML missing; merge the Beta UI files and reload UI.");
    if (local_mode()) Zeal::Game::print_chat("Raid Defensive: local only; all tracker broadcasts disabled.");
    else if (!rsay_connected() && channel_number()<0) Zeal::Game::print_chat("Raid Defensive: waiting for an enabled raid transport.");
    else Zeal::Game::print_chat("Raid Defensive enabled. Use Sync to request known timers.");
  } else Zeal::Game::print_chat("Usage: /raiddef [on|off|show|hide|sync [legacy]|up|down|resetorder|permissions <everyone|tanks|leaders|raidleader>|channel [on|off]|rsay [on|off]|local [on|off]|debug [on|off]]");
  return true;
}
ui_raid_defensive::ui_raid_defensive(ZealService* zeal,UIManager* manager):ui(manager) {
  zeal->callbacks->AddGeneric([this](){init();},callback_type::InitUI);
  zeal->callbacks->AddGeneric([this](){cancel_drag();save_position(true); pending_target.clear(); suspended=true; restore_pending=true; if(wnd)wnd->show(0,false);},callback_type::DeactivateUI);
  zeal->callbacks->AddGeneric([this](){clean();},callback_type::CleanUI);
  zeal->callbacks->AddGeneric([this](){cancel_drag();suspended=false;restore_pending=true;last_update=-1;pending_due=reply_due=taunt_pending_due=-1;debug_rows.clear();if(debug_mode)debug_log("Entered zone");},callback_type::EnterZone);
  zeal->callbacks->AddGeneric([this](){cancel_drag();save_position(true);character.clear();self_key.clear();aa_owner.clear();aa_snapshot={};aa_received=-1;transport_dedup.clear();last_seen_sync=-100;last_request=last_reply=-100;reply_legacy=false;received_order_revision=0;published_order_valid=false;roster.clear(); death_transitions.clear();suspended=true;restore_pending=true;},callback_type::CharacterSelect);
  zeal->callbacks->AddGeneric([this](){update();},callback_type::MainLoop);
  zeal->callbacks->AddPacket([this](UINT op,char* b,UINT n){return packet(op,b,n);},callback_type::WorldMessage);
  zeal->chat_hook->add_incoming_chat_callback([this](const char* msg,int color){return incoming(msg,color);});
  zeal->chat_hook->add_zeal_message_callback([this](const Zeal::ChatProtocol::Message& msg) {
    // The generic dispatcher has already checked the numbered channel and excluded echoes.
    if(channel_number()>=0)receive_report(msg.sender,msg.payload,false);
  });
  zeal->chat_hook->add_incoming_rsay_sender_callback([this](std::string_view sender,std::string_view wire) {
    const auto payload=RaidDefensive::raid_payload(wire);
    if(!payload.empty())receive_report(sender,payload,true);
  });
  zeal->chat_hook->add_print_chat_callback([this](const char* msg,int color){observe_combat_text(msg,color);});
  zeal->commands_hook->Add("/raiddef",{}, "Track raid Warrior Defensive and Area Taunt; select and reorder tanks (opt-in).",[this](const auto& args){return command(args);});
}
