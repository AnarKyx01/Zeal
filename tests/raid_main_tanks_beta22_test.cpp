#include "../Zeal/raid_defensive_tracker.h"
#include "../Zeal/zeal_chat_protocol.h"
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

  // Fresh install: tracker remains opt-in; rsay is the default transport.
  static_assert(!local_mode(false,false,true));
  static_assert(local_mode(true,true,true));
  static_assert(local_mode(false,false,false));
  static_assert(!local_mode(false,true,false));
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
  const auto recovered=parse_chat(protocol_legacy_line("Wilma",raid_payload(raid_message)));
  assert(recovered.sender=="wilma" && recovered.message.kind==Kind::Defensive);
  const auto order_payload=std::string(order_prefix)+"M wilma U";
  assert(parse_order(protocol_legacy_line("Caple",raid_payload(raid_wire(order_payload)))).kind==OrderKind::Move);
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
  assert(parse_chat(protocol_legacy_line("Wilma",bundle)).message.kind==Kind::Bundle);
  assert(!sync_recent(-100,100) && sync_recent(100,100) && sync_recent(100,129));
  assert(!sync_recent(100,130) && !sync_recent(100,99));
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
  TransportDedup dedup;
  assert(!dedup.duplicate("wilma",raid_report,true,100));
  assert(dedup.duplicate("wilma",raid_report,false,101));
  assert(!dedup.duplicate("caple",raid_report,false,101));
  assert(!dedup.duplicate("wilma",raid_report,true,102));
  assert(dedup.duplicate("wilma",raid_report,false,103));
  assert(!dedup.duplicate("wilma",raid_report,false,108));
  dedup.clear();
  assert(!dedup.duplicate("wilma",raid_report,true,108));
  // Reserved transport wraps legacy feature payloads without altering
  // authorization or parsing the sender from inside the payload.
  const auto payload=encode(Kind::Defensive,630,180);
  const auto wire=protocol_wire(payload);
  assert(wire=="ZT: ZEAL_RD1 Defensive 630 180");
  const std::string raw="Wilma tells ZtExample:1, '"+wire+"'";
  const auto message=Zeal::ChatProtocol::parse(raw);
  assert(message.reserved && message.sender=="Wilma" && message.payload==payload);
  const auto report=parse_chat(protocol_legacy_line(message.sender,message.payload));
  assert(report.sender=="wilma" && report.message.kind==Kind::Defensive && report.message.reuse==630);
  assert(protocol_legacy_line("You",payload).empty());
  assert(protocol_legacy_line("bad name",payload).empty());
  assert(protocol_legacy_line("Wilma","BETA 1 Sync").empty());
  assert(protocol_legacy_line("Wilma",std::string(161,'x')).empty());
  const auto orders=order_messages({"wilma","caple"},EditMode::RaidLeader,1);
  for(const auto& order:orders) {
    const std::string order_raw="Wilma tells ZtExample:1, '"+protocol_wire(order)+"'";
    const auto m=Zeal::ChatProtocol::parse(order_raw);
    const auto parsed=parse_order(protocol_legacy_line(m.sender,m.payload));
    assert(parsed.kind==OrderKind::Snapshot && parsed.sender=="wilma" && parsed.mode==EditMode::RaidLeader);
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
