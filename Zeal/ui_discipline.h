#pragma once
#include "discipline_timers.h"
#include "game_ui.h"
#include "zeal_settings.h"
#include <array>

class ui_discipline {
 public:
  ui_discipline(class ZealService* zeal,class UIManager* manager);
  bool defensive_status(int& reuse, int& active);
  bool affects_defensive(int id) const;
  bool correct_shared_status(int seconds);
  bool groups_enabled() const { return groups.get(); }
 private:
  void init();
  void clean();
  void update();
  bool identify();
  void persist();
  void persist_position(bool force=false);
  void init_layout();
  void apply_layout();
  DisciplineTimers::WindowSize constrain_size(int w,int h) const;
  static int __fastcall OnResize(Zeal::GameUI::SidlWnd* window,int unused,int w,int h);
  void restore_position();
  bool packet(UINT opcode,char* buffer,UINT len);
  bool command(const std::vector<std::string>& args);
  UIManager* ui;
  Zeal::GameUI::SidlWnd* wnd=nullptr;
  struct Row { Zeal::GameUI::BasicWnd *name=nullptr,*active=nullptr,*reuse=nullptr,*bg=nullptr; };
  std::array<Row,11> rows{};
  DisciplineTimers::Tracker tracker;
  ZealSetting<bool> groups={false,"Zeal","DisciplineTimerGroups",true};
  ZealSetting<bool> visible={false,"Zeal","DisciplineTimerWindow",true};
  std::string character;
  int cls=0, level=0;
  int64_t last_update=-1;
  enum class Anchor { Stretch, Right };
  struct LayoutControl { Zeal::GameUI::BasicWnd* control; Zeal::GameUI::CXRect rect; Anchor anchor; };
  std::vector<LayoutControl> layout_controls;
  int layout_dx=0, design_right=0;
  int base_w=0, base_h=0, row_height=0, layout_w=0, last_count=-1;
  bool suspended=false, restore_pending=true, have_position=false, have_size=false;
  int saved_x=0, saved_y=0, saved_w=0, saved_h=0;
};
