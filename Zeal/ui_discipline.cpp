#include "ui_discipline.h"
#include "callbacks.h"
#include "commands.h"
#include "game_addresses.h"
#include "game_functions.h"
#include "io_ini.h"
#include "ui_manager.h"
#include "ui_resize_layout.h"
#include "ui_skin.h"
#include "zeal.h"
#include <ctime>
#include <algorithm>
#include <sstream>

void ForwardCommand(std::string cmd);
namespace {
int64_t now_seconds() { return static_cast<int64_t>(std::time(nullptr)); }
constexpr DWORD white=0xffe8edf5, gray=0xffa1a9b5, blue=0xff64c5ff, green=0xff71de83, orange=0xffffb566;
void set_cell(Zeal::GameUI::BasicWnd* control,const std::string& text,DWORD color) {
  if (!control) return;
  if (std::string(control->Text)!=text) control->Text.Set(text);
  control->TextColor.ARGB=color;
}
}
bool ui_discipline::identify() {
  if (!Zeal::Game::is_in_game()) return false;
  const auto* c=Zeal::Game::get_char_info();
  if (!c || !c->Name[0] || !c->Level) return false;
  if (character!=c->Name || cls!=c->Class) {
    character=c->Name; cls=c->Class;
    restore_pending=true; have_position=false; have_size=false; last_update=-1; last_count=-1;
    tracker={};
    tracker.unknown_until=now_seconds()+4320;
    IO_ini ini(IO_ini::kZealIniFilename);
    const std::string section="DisciplineTimers_"+character;
    if (ini.exists(section,"WindowPosition")) {
      std::istringstream pos(ini.getValue<std::string>(section,"WindowPosition"));
      have_position=static_cast<bool>(pos>>saved_x>>saved_y);
    }
    if (ini.exists(section,"WindowSize")) {
      std::istringstream size(ini.getValue<std::string>(section,"WindowSize"));
      have_size=static_cast<bool>(size>>saved_w>>saved_h) && saved_w>0 && saved_h>0;
    }
    if (ini.exists(section,"Deadlines")) {
      std::istringstream in(ini.getValue<std::string>(section,"Deadlines"));
      int saved_class=0, saved_group=0;
      DisciplineTimers::Tracker saved;
      if (in>>saved_class>>saved_group>>saved.unknown_until>>saved.reuse[0]>>saved.reuse[1]>>saved.reuse[2] &&
          saved_class==cls && saved_group==static_cast<int>(groups.get())) {
        const auto now=now_seconds();
        // Don't trust future deadlines beyond the maximum legitimate reuse.
        if (saved.unknown_until>=0 && saved.unknown_until<=now+4320 &&
            std::all_of(saved.reuse.begin(),saved.reuse.end(),[now](int64_t v){return v>=0 && v<=now+4320;})) tracker=saved;
      }
    }
    persist();
  }
  level=c->Level;
  return true;
}
void ui_discipline::persist() {
  if (character.empty()) return;
  std::ostringstream out;
  out<<cls<<' '<<groups.get()<<' '<<tracker.unknown_until;
  for (auto d:tracker.reuse) out<<' '<<d;
  IO_ini ini(IO_ini::kZealIniFilename);
  ini.setValue<std::string>("DisciplineTimers_"+character,"Deadlines",out.str());
}
void ui_discipline::persist_position(bool force) {
  if (!wnd || character.empty() || restore_pending || !wnd->IsVisible ||
      (!force && *Zeal::Game::is_left_mouse_down)) return;
  const auto& r=wnd->Location;
  const int w=r.Right-r.Left, h=r.Bottom-r.Top;
  const bool pos=!have_position || r.Left!=saved_x || r.Top!=saved_y;
  const bool size=!have_size || w!=saved_w || h!=saved_h;
  if (!pos && !size) return;
  IO_ini ini(IO_ini::kZealIniFilename);
  const std::string section="DisciplineTimers_"+character;
  if (pos) {
    saved_x=r.Left; saved_y=r.Top; have_position=true;
    ini.setValue<std::string>(section,"WindowPosition",std::to_string(saved_x)+" "+std::to_string(saved_y));
  }
  if (size) {
    saved_w=w; saved_h=h; have_size=true;
    ini.setValue<std::string>(section,"WindowSize",std::to_string(w)+" "+std::to_string(h));
  }
}
DisciplineTimers::WindowSize ui_discipline::constrain_size(int w,int h) const {
  if (base_w<=0 || base_h<=0 || row_height<=0) return {w,h};
  return DisciplineTimers::resize_layout(w,h,base_w,base_h,row_height,last_count);
}
void ui_discipline::restore_position() {
  if (!wnd) return;
  const auto r=wnd->Location;
  const auto size=constrain_size(have_size?saved_w:base_w,have_size?saved_h:0);
  const int max_x=(std::max)(0,Zeal::Game::get_screen_resolution_x()-size.width);
  const int max_y=(std::max)(0,Zeal::Game::get_screen_resolution_y()-size.height);
  const int x=(std::clamp)(have_position?saved_x:r.Left,0,max_x);
  const int y=(std::clamp)(have_position?saved_y:r.Top,0,max_y);
  Zeal::Game::GameInternal::CXWndMoveAndInvalidate(wnd,0,x,y,x+size.width,y+size.height);
  apply_layout();
}
int __fastcall ui_discipline::OnResize(Zeal::GameUI::SidlWnd* window,int unused,int w,int h) {
  auto* zeal=ZealService::get_instance();
  auto* self=zeal && zeal->ui?zeal->ui->disciplines.get():nullptr;
  if (self && self->wnd==window) {
    const auto size=self->constrain_size(w,h); w=size.width; h=size.height;
  }
  return Zeal::Game::GameInternal::CXWndOnResize(window,unused,w,h);
}
void ui_discipline::init_layout() {
  base_w=wnd->Location.Right-wnd->Location.Left;
  base_h=wnd->Location.Bottom-wnd->Location.Top;
  row_height=rows[0].bg && rows[1].bg?rows[1].bg->Location.Top-rows[0].bg->Location.Top:22;
  layout_w=0;
  layout_controls.clear();
  design_right=0;layout_dx=0;
  auto capture=[this](Zeal::GameUI::BasicWnd* c,Anchor anchor) {
    if (c) {layout_controls.push_back({c,c->Location,anchor});design_right=(std::max)(design_right,c->Location.Right);}
  };
  for (auto id:{"ZD_Info","ZD_Header_Discipline"})
    capture(wnd->GetChildItem(id,false),Anchor::Stretch);
  for (auto id:{"ZD_Hide","ZD_Header_Active","ZD_Header_Reuse"})
    capture(wnd->GetChildItem(id,false),Anchor::Right);
  for (auto& r:rows) {
    capture(r.bg,Anchor::Stretch); capture(r.name,Anchor::Stretch);
    capture(r.active,Anchor::Right); capture(r.reuse,Anchor::Right);
  }
  wnd->vtbl->OnResize=OnResize;
}
void ui_discipline::apply_layout() {
  if (!wnd || base_w<=0 || base_h<=0 || row_height<=0) return;
  const auto r=wnd->Location;
  const auto size=constrain_size(r.Right-r.Left,r.Bottom-r.Top);
  if (size.width!=r.Right-r.Left || size.height!=r.Bottom-r.Top)
    Zeal::Game::GameInternal::CXWndMoveAndInvalidate(wnd,0,r.Left,r.Top,r.Left+size.width,r.Top+size.height);
  int dx=size.width-base_w;
  Zeal::GameUI::CXRect client;
  Zeal::Game::GameInternal::CXWndGetClientRect(wnd,0,&client);
  if (client.Right>client.Left && !layout_controls.empty() && design_right>0) {
    auto* reference=layout_controls.front().control;
    const auto screen=reference->GetScreenRect();
    dx=Zeal::ResizeLayout::right_anchor_delta(client.Right,screen.Left,reference->Location.Left,design_right);
  }
  if (layout_w==size.width && layout_dx==dx) return;
  layout_w=size.width;layout_dx=dx;
  for (const auto& e:layout_controls) {
    auto rect=e.rect;
    if (e.anchor==Anchor::Right) rect.Left+=dx;
    rect.Right+=dx;
    Zeal::Game::GameInternal::CXWndMoveAndInvalidate(reinterpret_cast<Zeal::GameUI::SidlWnd*>(e.control),0,
        rect.Left,rect.Top,rect.Right,rect.Bottom);
  }
}
bool ui_discipline::packet(UINT opcode,char* buffer,UINT len) {
  if (opcode==Zeal::Packets::DeathDamage && buffer && len>=sizeof(Zeal::Packets::Death_Struct)) {
    const auto* self=Zeal::Game::is_in_game()?Zeal::Game::get_self():nullptr;
    if (self && reinterpret_cast<const Zeal::Packets::Death_Struct*>(buffer)->spawn_id==self->SpawnId) {
      tracker.zone(); last_update=-1;
    }
    return false;
  }
  if (opcode!=0x41f2 || len!=4 || !buffer || !identify()) return false;
  const auto id=static_cast<unsigned char>(buffer[0]);
  if (!id) tracker.zone();
  else if (const auto* d=DisciplineTimers::find(cls,level,id)) {
    tracker.confirm(*d,level,now_seconds(),groups.get());
    persist();
  }
  last_update=-1;
  return false; // Observe, never consume server packets.
}
bool ui_discipline::defensive_status(int& reuse, int& active) {
  if (!identify() || cls != 1) return false;
  const auto* def = DisciplineTimers::find(cls, level, 3);
  if (!def) return false;
  const auto now = now_seconds();
  reuse = tracker.remaining(*def, now, groups.get());
  active = tracker.active(*def, now);
  return true;
}
bool ui_discipline::correct_shared_status(int seconds) {
  if(!identify() || cls!=1 || groups.get() || !DisciplineTimers::find(cls,level,3) || seconds<0 || seconds>4320)return false;
  const bool changed=tracker.correct_shared(seconds,now_seconds(),false);
  persist();last_update=-1;
  return changed;
}
bool ui_discipline::affects_defensive(int id) const {
  if (cls != 1) return false;
  const auto* d = DisciplineTimers::find(cls, level, id);
  const auto* def = DisciplineTimers::find(cls, level, 3);
  return d && def && (!groups.get() || d->group == def->group);
}
void ui_discipline::init() {
  suspended=false; restore_pending=true; last_update=-1;
  if (wnd) return;
  const auto xml=UISkin::get_zeal_xml_path()/"EQUI_ZealDisciplines.xml";
  if (!std::filesystem::exists(xml)) return;
  wnd=ui->CreateSidlScreenWnd("ZealDisciplines");
  if (!wnd) return;
  wnd->Text.Set("Disciplines");
  last_count=-1;
  for (size_t i=0;i<rows.size();++i) {
    auto key="ZD_"+std::to_string(i);
    auto& r=rows[i];
    r.name=ui->AddButtonCallback(wnd,key+"_Name",[this,i](Zeal::GameUI::BasicWnd*) {
      if (!identify()) return;
      auto ds=DisciplineTimers::available(cls,level);
      if (i<ds.size() && Zeal::Game::get_game() && Zeal::Game::get_self())
        ForwardCommand(std::string("/disc ")+ds[i]->command);
    },false);
    r.active=wnd->GetChildItem(key+"_Active",false);
    r.reuse=wnd->GetChildItem(key+"_Reuse",false);
    r.bg=wnd->GetChildItem(key+"_BG",false);
  }
  ui->AddButtonCallback(wnd,"ZD_Hide",[this](Zeal::GameUI::BasicWnd*){persist_position(true); visible.set(false); wnd->show(0,false);},false);
  init_layout();
  wnd->show(0,false);
  last_update=-1;
  update();
}
void ui_discipline::clean() {
  persist_position(true); restore_pending=true; suspended=true;
  if (wnd) { ui->DestroySidlScreenWnd(wnd); wnd=nullptr; }
  rows={};
  layout_controls.clear(); base_w=base_h=row_height=layout_w=0;
  last_count=-1;
}
void ui_discipline::update() {
  if (!wnd || suspended || !identify()) return;
  if (!restore_pending && wnd->IsVisible) apply_layout();
  const auto now=now_seconds();
  if (now==last_update) return;
  last_update=now;
  const auto ds=DisciplineTimers::available(cls,level);
  if (ds.empty()) { if(wnd->IsVisible) wnd->show(0,false); return; }
  last_count=static_cast<int>(ds.size());
  if (restore_pending) {
    restore_position();
    restore_pending=false;
    wnd->show(visible.get(),visible.get());
  }
  apply_layout();
  persist_position();
  for (size_t i=0;i<rows.size();++i) {
    auto& r=rows[i];
    const bool show=i<ds.size();
    for (auto* c:{r.name,r.active,r.reuse,r.bg}) if(c) c->IsVisible=show;
    if (!show) continue;
    const auto& d=*ds[i];
    const int active=tracker.active(d,now), reuse=tracker.remaining(d,now,groups.get());
    set_cell(r.name,d.name,white);
    set_cell(r.active,active<0?"Next hit?":active?DisciplineTimers::clock(active):"-",active?blue:gray);
    set_cell(r.reuse,reuse<0?"Unknown":reuse?DisciplineTimers::clock(reuse):"Ready est.",reuse<0?gray:reuse?orange:green);
  }
}
bool ui_discipline::command(const std::vector<std::string>& args) {
  if (!identify()) { Zeal::Game::print_chat("Discipline timers require an active character."); return true; }
  if (args.size()==3 && args[1]=="groups" && (args[2]=="on" || args[2]=="off")) {
    const bool value=args[2]=="on";
    if (value!=groups.get()) {
      groups.set(value); tracker={}; tracker.unknown_until=now_seconds()+4320; persist(); last_update=-1;
    }
    Zeal::Game::print_chat("Discipline timer groups: %s (estimates).",groups.get()?"ON":"OFF");
    return true;
  }
  if (args.size()>2 || (args.size()==2 && args[1]!="on" && args[1]!="off")) {
    Zeal::Game::print_chat("Usage: /disctimers [on|off|groups on|groups off]");
    return true;
  }
  if (DisciplineTimers::available(cls,level).empty()) { Zeal::Game::print_chat("No disciplines available at your class and level."); return true; }
  if (!wnd) { Zeal::Game::print_chat("Discipline window XML not loaded. Install EQUI_ZealDisciplines.xml and reload UI."); return true; }
  bool show=args.size()==2?args[1]=="on":!wnd->IsVisible;
  if (!show) persist_position(true);
  visible.set(show); last_update=-1; update(); wnd->show(show,show);
  return true;
}
ui_discipline::ui_discipline(ZealService* zeal,UIManager* manager):ui(manager) {
  zeal->callbacks->AddGeneric([this](){init();},callback_type::InitUI);
  zeal->callbacks->AddGeneric([this](){persist_position(true); suspended=true; restore_pending=true; if(wnd) wnd->show(0,false);},callback_type::DeactivateUI);
  zeal->callbacks->AddGeneric([this](){clean();},callback_type::CleanUI);
  zeal->callbacks->AddGeneric([this](){tracker.zone(); suspended=false; restore_pending=true; last_update=-1;},callback_type::EnterZone);
  zeal->callbacks->AddGeneric([this](){persist_position(true); tracker.zone(); character.clear(); cls=0; suspended=true; restore_pending=true; last_update=-1;},callback_type::CharacterSelect);
  zeal->callbacks->AddGeneric([this](){update();},callback_type::MainLoop);
  zeal->callbacks->AddPacket([this](UINT op,char* b,UINT n){return packet(op,b,n);},callback_type::WorldMessage);
  zeal->commands_hook->Add("/disctimers",{},"Show discipline timers (estimated); groups on/off.",[this](const auto& args){return command(args);});
}
