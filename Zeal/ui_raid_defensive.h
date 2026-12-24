#pragma once
#include "raid_defensive_tracker.h"
#include "game_ui.h"
#include "zeal_settings.h"
#include <array>

class ui_raid_defensive {
 public:
  ui_raid_defensive(class ZealService* zeal, class UIManager* manager);
 private:
  bool identify();
  void refresh_roster();
  void update();
  void render();
  void init();
  void clean();
  void hide();
  void save_position(bool force=false);
  void init_layout();
  bool apply_layout();
  RaidDefensive::ResizeLayout constrain_size(int w,int h) const;
  static int __fastcall OnResize(Zeal::GameUI::SidlWnd* wnd,int unused,int w,int h);
  void restore_position();
  bool packet(UINT opcode, char* buffer, UINT len);
  bool incoming(const char* msg, int color);
  void receive_report(std::string_view sender,std::string_view payload,bool rsay);
  bool send_payload(const std::string& payload);
  bool local_mode() const;
  bool rsay_connected() const;
  void reset_transport();

  void debug_log(const std::string& message) const;
  bool command(const std::vector<std::string>& args);
  void sync(bool legacy=false);
  bool send_sync_bundle(int64_t now);
  void schedule_sync_reply(int64_t now,bool legacy,bool self=false);
  bool send(RaidDefensive::Kind kind, int reuse = 0, int active = 0);
  void send_local_status(RaidDefensive::Kind kind);
  void send_taunt_status(RaidDefensive::Kind kind);
  int local_taunt_remaining() const;
  void observe_aa_timer(char* buffer,UINT len);
  void observe_emote(char* buffer,UINT len);
  void observe_combat_text(const char* msg,int color);
  int local_di_remaining() const;
  void toggle_tag(size_t i);
  void set_all_tanks(bool all);
  void drop_warrior(const std::string& source,const std::string& destination);
  void update_drag();
  void cancel_drag();
  void begin_drag(Zeal::GameUI::BasicWnd* button,int x,int y);
  void finish_drag(int x,int y);
  std::string row_at(int x,int y) const;
  Zeal::GameUI::BaseVTable* original_name_vtable(Zeal::GameUI::BasicWnd* button) const;
  static int __fastcall NameDown(Zeal::GameUI::BasicWnd*,int,Zeal::GameUI::CXPoint,unsigned int);
  static int __fastcall NameUp(Zeal::GameUI::BasicWnd*,int,Zeal::GameUI::CXPoint,unsigned int);
  static int __fastcall NameUpHeld(Zeal::GameUI::BasicWnd*,int,Zeal::GameUI::CXPoint,unsigned int);
  static void __fastcall NameDestructor(Zeal::GameUI::BasicWnd*,int,BYTE);
  void select_row(size_t index);
  void move_selected(int delta);
  void move_row(size_t index,int delta);
  void move_warrior(std::string id,int delta);
  bool officer(const std::string& id) const;
  bool permitted(const std::string& id, RaidDefensive::EditMode mode) const;
  bool can_edit() const;
  bool is_leader() const;
  bool can_set_mode() const;
  const std::vector<std::string>& displayed_rotation() const;
  bool send_order(const std::string& payload);
  void publish_order();
  std::vector<std::string> current_order_names() const;
  bool order_changed() const;
  void request_order_snapshot(int64_t now);
  void set_edit_mode(RaidDefensive::EditMode mode);
  void reset_order();
  bool incoming_order(const RaidDefensive::OrderMessage& msg);
  void save_order();
  std::string tag_channel_name() const;
  int channel_number() const;
  void target_pending();

  UIManager* ui;
  Zeal::GameUI::SidlWnd* wnd = nullptr;
  struct Row { Zeal::GameUI::BasicWnd *name=nullptr, *defensive=nullptr, *taunt=nullptr, *bg=nullptr, *up=nullptr, *down=nullptr, *defensive_bold=nullptr, *di=nullptr, *tag=nullptr, *tag_yellow=nullptr; Zeal::GameUI::BaseVTable* original=nullptr; };
  std::array<Row, RaidDefensive::max_page_size> rows{};
  Zeal::GameUI::BasicWnd *info=nullptr, *page_label=nullptr, *mode_button=nullptr,*all_button=nullptr,*name_header=nullptr;
  RaidDefensive::Roster roster;
  // Briefly bridge the death packet to the local entity/corpse update.
  std::map<std::string,std::pair<int,int64_t>> death_transitions;
  RaidDefensive::ReadyTransition defensive_ready,taunt_ready,defensive_down;
  int last_di=-1;
  int64_t last_di_send=-100,last_di_deadline=-1;
  std::string drag_source,drag_hover,pending_drop_source,pending_drop_target;
  int drag_x=0,drag_y=0;
  bool dragging=false,drag_allowed=false;
  std::vector<std::string> rotation, local_rotation;
  std::string selected, leader_key, pending_target, active_channel;
  RaidDefensive::EditMode edit_mode=RaidDefensive::EditMode::Everyone, local_edit_mode=RaidDefensive::EditMode::Everyone;
  RaidDefensive::OrderAssembly order_assembly;
  std::vector<std::string> outgoing_order;
  size_t outgoing_index=0;
  int order_revision=0, received_order_revision=0;
  bool published_order_valid=false;
  std::vector<std::string> published_names;
  RaidDefensive::EditMode published_mode=RaidDefensive::EditMode::Everyone;
  int64_t order_due=-1,last_order_send=-100,last_order_query=-100,last_order_reply=-100;
  bool order_known=false;
  std::map<std::string,int64_t> last_edit_request;
  std::array<std::string,RaidDefensive::max_page_size> shown_keys{};
  RaidDefensive::AATimer aa_snapshot;
  std::string aa_owner;
  int64_t aa_received=-1, taunt_pending_due=-1;
  RaidDefensive::Kind taunt_pending=RaidDefensive::Kind::Invalid;
  // Session-only and off by default. Debugging never changes transport policy.
  bool debug_mode=false;
  std::map<std::string,std::array<int,7>> debug_rows;
  int debug_edit=-1;
  // Fresh settings prefer raid chat; the tracker itself remains opt-in.
  // An existing user's saved master local-only setting is respected.
  ZealSetting<bool> local_only = {false, "Zeal", "RaidDefensiveLocalOnly", false};
  ZealSetting<bool> transport_zt = {false, "Zeal", "RaidDefensiveTransportZT", false};
  ZealSetting<bool> transport_rsay = {true, "Zeal", "RaidDefensiveTransportRsay", false};
  RaidDefensive::TransportDedup transport_dedup;
  ZealSetting<bool> enabled = {false, "Zeal", "RaidDefensiveEnabled", true};
  ZealSetting<bool> show_all_tanks={false,"Zeal","RaidDefensiveAllTanks",true};
  ZealSetting<bool> visible = {false, "Zeal", "RaidDefensiveVisible", true};
  std::string character, self_key;
  DWORD raid_id=0;
  size_t page=0;
  int64_t last_update=-1, last_request=-100, last_reply=-100, reply_due=-1, pending_due=-1;
  int64_t last_seen_sync=-100;
  bool reply_legacy=false;
  RaidDefensive::Kind pending=RaidDefensive::Kind::Invalid;
  int last_activation_id=0;
  int64_t last_activation=-100;
  bool suspended=false, restore_pending=true, have_position=false, channel_connected=false;
  int saved_x=0, saved_y=0;
  bool have_size=false;
  int saved_w=0,saved_h=0,base_w=0,base_h=0,row_height=0,layout_w=0,layout_h=0;
  size_t visible_rows=RaidDefensive::page_size,available_rows=RaidDefensive::page_size;
  enum class Anchor { Stretch,Right,Bottom,BottomStretch,BottomRight };
  struct LayoutControl {Zeal::GameUI::BasicWnd* control;Zeal::GameUI::CXRect rect;Anchor anchor;};
  std::vector<LayoutControl> layout_controls;
  int layout_dx=0, design_right=0;
};
