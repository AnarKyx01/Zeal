#include "../Zeal/raid_defensive_tracker.h"
#include <cassert>
#include <iostream>
using namespace RaidDefensive;
int main(){
  static_assert(tank_name_color(1)==0xffffffffu);
  static_assert(tank_name_color(3)==0xffff9bccu);
  static_assert(tank_name_color(5)==0xffb84040u);
  for(int cls:{1,3,5}) {
    assert(may_tag_tank(true,true,cls));
    assert(!may_tag_tank(false,true,cls));
    assert(!may_tag_tank(true,false,cls));
  }
  assert(!may_tag_tank(true,true,12));
  // Tags must not depend on order-known state or the rotation edit policy.
  assert(!may_edit(EditMode::RaidLeader,false,false,true) && may_tag_tank(true,true,1));

  // Beta 28: raid chat is the sole shared route and local mode is the opt-out.
  for(bool enabled:{false,true})for(bool local:{false,true})
    for(bool in_raid:{false,true})for(bool member:{false,true})
      assert(raid_sharing_allowed(enabled,local,in_raid,member)==(enabled && !local && in_raid && member));
  // Solo view does not create a raid member or change the sharing/rotation state.
  Roster solo_roster;
  const Member self_war{"Alice",1,65},self_sk{"Bob",5,65},self_pal{"Carol",3,65};
  for(bool all:{false,true}) {
    for(const auto& self:{self_war,self_sk,self_pal}) {
      const auto visible=display_tanks(solo_roster,{},all,false,self);
      assert(visible.size()==1 && visible[0].name==self.name);
      assert(!solo_roster.contains(key(self.name)));
    }
    assert(display_tanks(solo_roster,{},all,false,{"Cleric",2,65}).empty());
    assert(display_tanks(solo_roster,{},all,false,{"",1,65}).empty());
  }
  solo_roster.update({self_war,self_sk,self_pal});
  assert(display_tanks(solo_roster,{},false,true,self_war).size()==1);
  assert(display_tanks(solo_roster,{},true,true,self_war).size()==3);
  assert(display_tanks(solo_roster,{},true,false,self_war).size()==1);
  assert(display_tanks(solo_roster,{},true,false,self_war)[0].name==self_war.name);
  // Beta 29: solo roster refresh must retain the local debug signature.
  DebugRows debug;
  Roster debug_roster;
  auto tick=[&](int reuse,int active,int taunt,int di,bool available=true) {
    debug_roster.clear();debug.retain(debug_roster,"alice");
    return debug.observe("alice",available,false,false,reuse,active,taunt,di,reuse==0,taunt==0,di>=0);
  };
  assert(tick(516,66,792,0)); // initial snapshot
  for(int n=1;n<66;++n)assert(!tick(516-n,66-n,792-n,0));
  assert(tick(450,0,726,0)); // Defensive fades
  assert(!tick(449,0,725,0));
  assert(tick(448,0,724,600)); // DI arrives
  assert(!tick(447,0,723,594));
  assert(tick(446,0,722,0)); // DI consumed
  assert(tick(0,0,722,0)); // Defensive ready
  assert(tick(0,0,0,0)); // AE Taunt ready
  assert(tick(0,0,0,0,false)); // availability transition
  assert(!tick(0,0,0,0,false));
  debug_roster.update({self_war,self_sk});debug.retain(debug_roster);
  assert(debug.observe("bob",true,true,true,-1,-1,-2,0,false,false,true));
  assert(!debug.observe("bob",true,true,true,-1,-1,-2,0,false,false,true));
  debug_roster.clear();debug.retain(debug_roster,"alice");
  assert(debug.rows.size()==1 && debug.rows.contains("alice")); // no stale remote debug rows
  assert(debug.observe("bob",true,true,true,-1,-1,-2,0,false,false,true)); // fresh rejoin
  debug.clear();assert(tick(0,0,0,0)); // explicit reset logs initial state
  const auto raid_report=encode(Kind::Defensive,630,180);
  const auto raid_message=raid_wire(raid_report);
  assert(raid_message=="ZEALTAG | ^-ZEAL_RD1 Defensive 630 180^ | 0 | 0");
  assert(raid_payload(raid_message)==raid_report);
  assert(raid_payload("ZEALTAG | ^-ZEAL_RD1 Sync^ | Wilma | 123").empty());
  assert(raid_payload("ZEALTAG | ^-ZEAL_RD1 Sync^ | 0 | 1").empty());
  assert(raid_payload("ZEALTAG | ^-ZEAL_RD1 Sync^ | 0 | 0 more").empty());
  assert(raid_payload("ZEALTAG | ^Y^ | 0 | 0").empty());
  assert(raid_wire("ZEAL_RD1 Sync^").empty());
  assert(raid_wire("ZEAL_RD1 Sync | 0").empty());
  assert(raid_wire("ZEAL_RD1 Sync'").empty());
  const auto recovered=parse_chat(raid_report_line("Wilma",raid_message));
  assert(recovered.sender=="wilma" && recovered.message.kind==Kind::Defensive);
  const auto order_payload=std::string(order_prefix)+"M wilma U";
  assert(parse_order(raid_report_line("Caple",raid_wire(order_payload))).kind==OrderKind::Move);
  // Beta 26: one combined report; strict field validation; compatibility.
  const auto bundle=encode_bundle(630,180,420,480);
  assert(bundle=="ZEAL_RD1 Bundle 630 180 420 480");
  auto b=parse(bundle);
  assert(b.kind==Kind::Bundle && b.reuse==630 && b.active==180 && b.taunt==420 && b.di==480);
  assert(parse(encode_bundle(-1,-1,-2,0)).taunt==-2);
  assert(parse(encode_bundle(-1,-1,-1,600)).di==600);
  assert(encode_bundle(-1,-1,-1,-1).empty());
  for(const auto* bad:{"ZEAL_RD1 Bundle -1 0 0 0","ZEAL_RD1 Bundle 0 1 0 0",
       "ZEAL_RD1 Bundle 630 181 0 0","ZEAL_RD1 Bundle 630 180 901 0",
       "ZEAL_RD1 Bundle 630 180 0 1801","ZEAL_RD1 Bundle -2 -1 0 0",
       "ZEAL_RD1 Bundle 630 180 0 0 extra","ZEAL_RD1 Bundle 630  180 0 0",
       "ZEAL_RD1 Bundle -1 -1 -1 -1","ZEAL_RD1 Sync2 -1","ZEAL_RD1 Sync2 1 extra"})
    assert(parse(bad).kind==Kind::Invalid);
  assert(parse(encode(Kind::Sync2,123)).reuse==123);
  assert(parse(encode(Kind::Sync)).kind==Kind::Sync);
  assert(raid_payload(raid_wire(bundle))==bundle);
  assert(parse_chat(raid_report_line("Wilma",raid_wire(bundle))).message.kind==Kind::Bundle);
  assert(!sync_recent(-100,100) && sync_recent(100,100) && sync_recent(100,129));
  assert(!sync_recent(100,130) && !sync_recent(100,99));
  // Beta 28: a connection or zone recovery arms one jittered request.
  AutoSync alice,bob;
  alice.arm(100,"alice");bob.arm(100,"bob");
  assert(alice.due>=102 && alice.due<=106 && bob.due>=102 && bob.due<=106);
  const auto first=alice.due;
  alice.arm(101,"alice");assert(alice.due==first); // overlapping recovery events
  assert(!alice.ready(first-1,-100,-100) && alice.ready(first,-100,-100));
  // A request actually sent/received satisfies the local queued request, so
  // both clients don't issue another request on the next update.
  alice.clear();bob.clear();
  assert(!alice.ready(110,-100,-100) && !bob.ready(110,-100,-100));
  // A zoning client remembers a recent request but must recover after cooldown.
  bob.arm(112,"bob");
  assert(!bob.ready(129,100,100) && bob.ready(130,100,100));
  bob.clear();assert(!bob.pending()); // disconnect / local-only / raid leave
  bob.arm(200,"bob");
  assert(bob.ready(bob.due,-100,-100)); // fresh raid or restored transport
  // Responses are staggered; a fast subsequent join is deferred, not ignored.
  assert(sync_reply_due(100,-100,"alice",true)==101);
  auto reply=sync_reply_due(100,-100,"bob",false);
  assert(reply>=101 && reply<=105);
  auto late=sync_reply_due(110,105,"bob",false);
  assert(late>=136 && late<=140);
  assert(sync_reply_due(135,105,"bob",true)==136);
  // Ready/active timers still use existing validated combined protocol.
  Roster bundled;
  bundled.update({{"Wilma",1,65},{"Paladin",3,65},{"Wizard",12,65},{"Young",1,54}});
  assert(bundled.report({"wilma",b},100));
  assert(bundled.states["wilma"].remaining(100)==630 && bundled.states["wilma"].active(100)==180);
  assert(bundled.taunts["wilma"].remaining(100)==420 && bundled.di["wilma"].remaining(100)==480);
  assert(bundled.report({"wilma",parse(encode_bundle(0,0,-2,0))},800));
  assert(bundled.states["wilma"].confirmed_ready(800));
  assert(bundled.taunts["wilma"].remaining(800)==-2 && bundled.di["wilma"].remaining(800)==0);
  assert(bundled.report({"paladin",parse(encode_bundle(-1,-1,-1,600))},100));
  assert(!bundled.report({"paladin",b},100) && !bundled.report({"wizard",b},100));
  assert(!bundled.report({"young",b},100));
  assert(!bundled.report({"wilma",parse(encode(Kind::Sync2,0))},100));
  assert(bundled.report({"wilma",parse(encode(Kind::Status,0,0))},900));
  // Never consume a bare payload, ZT envelope, legacy numbered-channel
  // line, ordinary chat, or real nameplate tag as a raid status/order.
  for(const auto& invalid:{raid_report,"ZT: "+raid_report,
       "Wilma tells ZtExample:1, '"+raid_report+"'",
       std::string("ZEALTAG | ^Y^ | Wilma | 123"),std::string("ordinary chat")})
    assert(raid_report_line("Wilma",invalid).empty());
  assert(raid_report_line("You",raid_message).empty());
  assert(raid_report_line("bad name",raid_message).empty());
  const auto orders=order_messages({"wilma","caple"},EditMode::RaidLeader,1);
  for(const auto& order:orders) {
    const auto parsed=parse_order(raid_report_line("Wilma",raid_wire(order)));
    assert(parsed.kind==OrderKind::Snapshot && parsed.sender=="wilma" && parsed.mode==EditMode::RaidLeader);
    assert(raid_report_line("Wilma","ZT: "+order).empty());
  }

  assert(parse_di_landing("Wilma feels the watchful eyes of the gods upon them.")=="wilma");
  assert(parse_di_landing("someone else says, 'Wilma feels the watchful eyes of the gods upon them.'").empty());
  assert(parse_disc_end_text("Wilma returns to a normal fighting style.")=="wilma");
  char proc[]={0,0,5,4,0,0,'W','i','l','m','a',0};
  assert(parse_di_proc(proc,sizeof(proc))=="wilma");
  assert(parse_di_proc(proc,sizeof(proc)-1).empty());
  proc[2]=0;assert(parse_di_proc(proc,sizeof(proc)).empty());
  for(int n:{0,600,1800})assert(parse(encode(Kind::DIStatus,n,0)).kind==Kind::DIStatus);
  assert(parse(encode(Kind::DIStatus,1801,0)).kind==Kind::Invalid);
  assert(parse(encode(Kind::DIStatus,600,1)).kind==Kind::Invalid);
  assert(parse(encode(Kind::DefensiveDown,450,0)).kind==Kind::DefensiveDown);
  Roster r;r.update({{"Caple",1,65},{"Wilma",1,65},{"Paladin",3,65},{"Shadow",5,65},{"Wizard",12,65}});
  assert(r.tanks({},false).size()==2 && r.tanks({},true).size()==4);
  assert(!r.observe_di("wizard",600,100));
  assert(r.observe_di("wilma",600,100));
  assert(r.di["wilma"].remaining(100)==600 && !r.di["wilma"].confirmed);
  assert(r.di["wilma"].remaining(700)==-1);
  assert(r.observe_di("wilma",0,710,true));assert(r.di["wilma"].remaining(710)==0);
  r.disconnect();assert(r.di["wilma"].remaining(711)==0);
  assert(r.report({"paladin",{Kind::DIStatus,780,0}},720));assert(r.di["paladin"].confirmed);
  assert(r.observe_di("paladin",600,721));assert(r.di["paladin"].remaining(721)==779);
  r.disconnect();assert(!r.di.count("paladin"));
  auto &d=r.states["wilma"];d.report({Kind::Defensive,630,180},100,true);
  assert(r.observe_defensive_end("wilma",120));assert(d.active(120)==0 && d.remaining(120)==610);
  assert(!d.confirmed_ready(730));d.report({Kind::Status,0,0},730);assert(d.confirmed_ready(730));
  ReadyTransition tr;assert(!tr.observe(15));assert(tr.observe(0));assert(!tr.observe(0));
  std::vector<std::string> order={"caple","paladin","wilma","shadow"};
  assert(r.relocate(order,"wilma","caple"));assert(order==std::vector<std::string>({"wilma","paladin","caple","shadow"}));
  assert(resize_layout(418,349,418,349,22).rows==11);
  assert(resize_layout(100,349,418,349,22).width==388);
  assert(resize_layout(400,349,418,349,22).width==400);
  assert(resize_layout(500,349,418,349,22).width==500);
  assert(resize_layout(100,495,534,495,32).width==494);
  assert(resize_layout(470,440,418,349,22).width==470);
  assert(resize_layout(470,440,418,349,22).height==440);
  assert(resize_layout(100,100,418,349,22).rows==1);
  assert(resize_layout(900,900,418,349,22).rows==20);
  std::cout<<"Beta 22 DI/tank layout tests passed\n";
}
