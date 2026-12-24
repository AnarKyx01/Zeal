#include "../Zeal/raid_defensive_tracker.h"
#include "../Zeal/discipline_timers.h"
#include <cassert>
#include <iostream>

using namespace RaidDefensive;
int main() {
  for(int slot=-1;slot<=10;++slot) {
    assert(transport_slot(true,slot)==-1);
    assert(transport_slot(false,slot)==(slot>=0 && slot<10?slot:-1));
  }
  assert(key("Swinginblade") == "swinginblade");
  assert(key("Bad Name").empty());
  assert(key("name1").empty());
  assert(tag_channel("ZtExample")=="Ztexample");
  assert(tag_channel("zt123")=="Zt123");
  assert(tag_channel("ZTABC")=="Ztabc");
  assert(tag_channel("Zeal").empty() && tag_channel("Zt").empty());
  assert(tag_channel("OtherRaid").empty() && tag_channel("ZtExample; /quit").empty());
  assert(valid_channel("Zeal") && valid_channel("ExampleRaid1"));
  assert(!valid_channel("Zeal; /quit") && !valid_channel("Zeal password"));
  const auto def = DisciplineTimers::find(1, 65, 3);
  assert(def && def->duration == 180 && DisciplineTimers::reuse_seconds(*def,65) == 630);
  auto payload = encode(Kind::Defensive,630,180);
  assert(payload == "ZEAL_RD1 Defensive 630 180");
  auto m = parse(payload);
  assert(m.kind == Kind::Defensive && m.reuse == 630 && m.active == 180);
  assert(parse(encode(Kind::Sync)).kind == Kind::Sync);
  assert(parse(encode(Kind::Status,0,0)).kind == Kind::Status);
  assert(parse(encode(Kind::Lockout,468,0)).kind == Kind::Lockout);
  for (auto bad : {"ZEAL_RD1 Defensive -1 0", "ZEAL_RD1 Defensive 630 181",
       "ZEAL_RD1 Defensive 4321 0", "ZEAL_RD1 Defensive 0 0", "ZEAL_RD1 Status 0 1",
       "ZEAL_RD1 Lockout 630 180", "ZEAL_RD1 Sync 0", "ZEAL_RD1 Status 1 0 extra",
       "ZEAL_RD1 Status 1x 0", "ZEAL_RD1 Status 999999999999999999999 0",
       "ZEAL_RD1 Other 630 180", "ZEAL_RD2 Defensive 630 180", "ZEAL_RD1 Status 0 0 "})
    assert(parse(bad).kind == Kind::Invalid);
  auto event=parse_chat("Swinginblade tells Zeal:1, 'ZEAL_RD1 Defensive 630 180'");
  assert(event.sender=="swinginblade" && event.message.kind==Kind::Defensive);
  assert(parse_chat("You tell Zeal:1, 'ZEAL_RD1 Defensive 630 180'").message.kind==Kind::Invalid);
  assert(parse_chat("Mezzin tells Zeal:1, 'hello'").message.kind==Kind::Invalid);
  assert(parse_chat("Swinginblade tells Zeal:1, 'ZEAL_RD1 Defensive 630 180").message.kind==Kind::Invalid);
  auto echo=[](const std::string& payload){return "You tell Ztexample:1, '"+payload+"'";};
  for(auto kind : {Kind::Defensive, Kind::Lockout, Kind::Status, Kind::Sync,
                   Kind::Taunt, Kind::TauntStatus, Kind::TauntNA}) {
    const int reuse=kind==Kind::TauntNA || kind==Kind::Sync ? 0 : 630;
    assert(valid_echo(echo(encode(kind,reuse))));
  }
  assert(valid_echo(echo("ZEAL_RTO1 Q")));
  assert(valid_echo(echo("ZEAL_RTO1 M Swinginblade U")));
  assert(!valid_echo(echo("ZEAL_RD1 Defensive 630 181")));
  assert(!valid_echo(echo("ZEAL_RTO1 M Swinginblade X")));
  assert(!valid_echo(echo("ordinary chat ZEAL_RD1 Sync")));
  assert(!valid_echo("Warrior tells Ztexample:1, 'ZEAL_RD1 Sync'"));
  Roster r;
  r.update({{"Swinginblade",1,65},{"Anarky",12,65},{"Otherwar",1,65},{"Youngwar",1,54}});
  assert(r.warriors().size()==3);
  assert(r.states.empty()); // Never infer Ready from presence in raid.
  assert(r.report(event,1000));
  assert(r.states.at("swinginblade").remaining(1000)==630);
  assert(r.states.at("swinginblade").active(1000)==180);
  assert(r.report(event,1001)); // Ignore duplicate echo/retransmission.
  assert(r.states.at("swinginblade").remaining(1001)==629);
  assert(r.states.at("swinginblade").active(1180)==0);
  assert(r.states.at("swinginblade").remaining(1630)==0);
  assert(r.states.at("swinginblade").remaining(2531)==-1); // Stale Ready becomes Unknown.
  assert(!r.report({"anarky",m},1000));
  assert(!r.report({"stranger",m},1000));
  assert(!r.report({"youngwar",m},1000));
  assert(!r.report({"otherwar",{Kind::Sync}},1000));
  assert(r.report({"otherwar",{Kind::Status,0,0}},1000));
  assert(r.states.at("otherwar").remaining(1000)==0);
  assert(r.report({"otherwar",{Kind::Lockout,468,0}},1010));
  assert(r.states.at("otherwar").remaining(1011)==467 && r.states.at("otherwar").active(1011)==0);
  r.update({{"SWINGINBLADE",1,65},{"Anarky",12,65}});
  assert(r.states.size()==1 && r.states.contains("swinginblade"));
  r.update({{"Swinginblade",1,54}});
  assert(r.states.empty());
  r.clear(); assert(r.members.empty() && r.states.empty());
  assert(page_count(0)==1 && page_count(11)==1 && page_count(12)==2 && page_count(72)==7);
  // Mac AA timer packet and reuse based on Hastened Instigation.
  auto packet=[](uint32_t begin,uint32_t end,uint16_t id=110,uint16_t marker=2154) {
    std::string b(12,'\0');
    auto put=[&](size_t off,uint32_t value,size_t n){for(size_t i=0;i<n;++i)b[off+i]=static_cast<char>(value>>(8*i));};
    put(0,begin,4);put(4,id,2);put(6,marker,2);put(8,end,4);return b;
  };
  assert(taunt_reuse(0)==900 && taunt_reuse(1)==810 && taunt_reuse(2)==720 && taunt_reuse(3)==630);
  auto bytes=packet(1700000000,1700000000);
  auto aa=parse_aa_timer(bytes.data(),bytes.size());
  assert(aa.valid && taunt_remaining(aa,3)==630);
  bytes=packet(1700000000,1700000060);
  assert(taunt_remaining(parse_aa_timer(bytes.data(),bytes.size()),1)==750);
  bytes=packet(0,1700000060);
  assert(taunt_remaining(parse_aa_timer(bytes.data(),bytes.size()),3)==0);
  bytes=packet(100,99);
  assert(!parse_aa_timer(bytes.data(),bytes.size()).valid);
  bytes=packet(100,100,111);
  assert(!parse_aa_timer(bytes.data(),bytes.size()).valid);
  bytes=packet(100,100,110,0);
  assert(!parse_aa_timer(bytes.data(),bytes.size()).valid && !parse_aa_timer(bytes.data(),8).valid);
  assert(parse(encode(Kind::Taunt,630)).kind==Kind::Taunt);
  assert(parse(encode(Kind::TauntStatus,0)).kind==Kind::TauntStatus);
  assert(parse(encode(Kind::TauntNA)).kind==Kind::TauntNA);
  assert(parse(encode(Kind::Taunt,901)).kind==Kind::Invalid);
  assert(parse(encode(Kind::Taunt,0)).kind==Kind::Invalid);
  assert(parse(encode(Kind::TauntStatus,100,1)).kind==Kind::Invalid);
  auto emote=std::string(6,'\0');emote[2]=static_cast<char>(1050&255);emote[3]=static_cast<char>(1050>>8);
  emote+="Swinginblade";emote.push_back('\0');
  auto em=parse_disc_emote(emote.data(),emote.size());
  assert(em.id==3 && em.sender=="swinginblade");
  assert(parse_disc_emote(emote.data(),emote.size()-1).id==0);
  emote[2]=0;assert(parse_disc_emote(emote.data(),emote.size()).id==0);
  r.update({{"Swinginblade",1,65},{"Otherwar",1,59},{"Youngwar",1,58},{"Anarky",12,65}});
  assert(r.report({"swinginblade",{Kind::Taunt,630,0}},1000));
  assert(r.taunts.at("swinginblade").remaining(1010)==620 && r.states.empty());
  assert(!r.report({"youngwar",{Kind::Taunt,630,0}},1000));
  assert(r.report({"otherwar",{Kind::TauntNA}},1000));
  assert(r.taunts.at("otherwar").remaining(1010)==-2);
  r.states["swinginblade"].report(m,1000,true);
  assert(r.states.at("swinginblade").emote_only);
  r.states["swinginblade"].report({Kind::Defensive,629,179},1001);
  assert(!r.states.at("swinginblade").emote_only);
  r.states["swinginblade"].report(m,1002,true);
  assert(r.states.at("swinginblade").remaining(1002)==628);
  r.states["otherwar"].report(m,1001,true);r.disconnect();
  assert(r.taunts.empty() && !r.states.contains("swinginblade") && r.states.contains("otherwar"));
  std::vector<std::string> order={"absent","swinginblade"};
  assert(r.warriors(order).front().name=="Swinginblade");
  assert(r.move(order,"swinginblade",1));
  assert(r.warriors(order)[1].name=="Swinginblade" && order.back()=="absent");
  assert(r.move(order,"swinginblade",-1));
  assert(!r.move(order,"swinginblade",-1) && !r.move(order,"anarky",1));
  r.update({{"Swinginblade",1,65},{"Otherwar",1,65},{"Absent",1,65}});
  assert(r.warriors(order).front().name=="Swinginblade");
  // Permission modes and chunked leader snapshots.
  // Every role and combination, including the same permission checks in local mode.
  for(int mode=0;mode<4;++mode) {
    assert(valid_edit_mode(mode));
    auto m=static_cast<EditMode>(mode);
    assert(static_cast<int>(next_edit_mode(m))==(mode+1)%4);
    for(int roles=0;roles<8;++roles) {
      bool leader=roles&1, officer=roles&2, warrior=roles&4;
      bool expected=leader || mode==0 || (mode==1 && (officer || warrior)) || (mode==2 && officer);
      assert(may_edit(m,leader,officer,warrior)==expected);
    }
  }
  assert(!valid_edit_mode(-1) && !valid_edit_mode(4));
  assert(!may_edit(static_cast<EditMode>(4),true,true,true));
  for(bool local:{false,true})for(bool in_raid:{false,true})for(bool leader:{false,true})
    assert(may_set_edit_mode(local,in_raid,leader)==(in_raid && (local || leader)));
  assert(std::string(edit_mode_label(EditMode::RaidLeader))=="Edit: RL");
  assert(guild_officer(1) && guild_officer(2) && !guild_officer(0) && !guild_officer(255));
  // Officers must belong to the current raid leader's guild, regardless of guild identity.
  assert(same_guild_officer(10,10,1) && same_guild_officer(42,42,2));
  assert(!same_guild_officer(10,42,1) && !same_guild_officer(42,42,0));
  assert(!same_guild_officer(-1,-1,1) && !same_guild_officer(42,-1,2));
  assert(!same_guild_officer(-1,42,2) && !same_guild_officer(42,42,255));
  assert(may_edit(EditMode::Leaders,false,same_guild_officer(10,10,1),false));
  assert(!may_edit(EditMode::Leaders,false,same_guild_officer(10,42,1),true));
  assert(may_edit(EditMode::Tanks,false,same_guild_officer(10,42,1),true));

  auto wrap=[](const std::string& payload){return "Leader tells Zeal:1, '"+payload+"'";};
  auto order_request=parse_order(wrap("ZEAL_RTO1 M Swinginblade U"));
  assert(order_request.kind==OrderKind::Move && order_request.sender=="leader" && order_request.target=="swinginblade" && order_request.delta==-1);
  assert(parse_order(wrap("ZEAL_RTO1 Q")).kind==OrderKind::Query);
  assert(parse_order(wrap("ZEAL_RTO1 R")).kind==OrderKind::Reset);
  assert(parse_order(wrap("ZEAL_RTO1 M Swinginblade X")).kind==OrderKind::Invalid);
  assert(parse_order(wrap("ZEAL_RTO1 S 12 1 1 0 abc")).kind==OrderKind::Invalid);
  assert(parse_order(wrap("ZEAL_RTO1 S 12 0 1 3 abc")).mode==EditMode::RaidLeader);
  assert(parse_order(wrap("ZEAL_RTO1 S 12 0 1 4 abc")).kind==OrderKind::Invalid);
  assert(parse_order(wrap("ZEAL_RTO1 S 12 0 1 -1 abc")).kind==OrderKind::Invalid);
  assert(parse_order(wrap("ZEAL_RTO1 S 12 0 1 0 abc abc")).kind==OrderKind::Invalid);
  std::vector<std::string> shared;
  for(int i=0;i<72;++i)shared.push_back(std::string(45,'a')+char('a'+i/26)+char('a'+i%26));
  auto snapshots=order_messages(shared,EditMode::Tanks,123);
  assert(snapshots.size()>1 && snapshots.size()<=72);
  OrderAssembly assembly;
  std::vector<std::string> received;
  for(size_t i=0;i<snapshots.size();++i) {
    assert(snapshots[i].size()<=160);
    auto snap=parse_order(wrap(snapshots[i]));
    assert(snap.kind==OrderKind::Snapshot && snap.mode==EditMode::Tanks);
    assert(assembly.accept(snap,2000+i,received)==(i+1==snapshots.size()));
  }
  assert(received==shared);
  for(int mode=0;mode<4;++mode) {
    auto expected=static_cast<EditMode>(mode);
    auto packets=order_messages({"swinginblade","otherwar"},expected,200+mode);
    assert(packets.size()==1);
    auto snap=parse_order(wrap(packets.front()));
    assert(snap.kind==OrderKind::Snapshot && snap.mode==expected);
    assert(assembly.accept(snap,2050+mode,received));
    assert(received==std::vector<std::string>({"swinginblade","otherwar"}));
  }
  auto empty=order_messages({},EditMode::Leaders,124);
  assert(assembly.accept(parse_order(wrap(empty[0])),2100,received) && received.empty());
  assert(!assembly.accept(parse_order(wrap("ZEAL_RTO1 S 125 0 2 0 abc")),2101,received));
  assert(!assembly.accept(parse_order(wrap("ZEAL_RTO1 S 125 1 2 0 abc")),2102,received));
  DisciplineTimers::Tracker local;
  const auto evasive = DisciplineTimers::find(1,65,4);
  local.confirm(*evasive,65,1000,false);
  assert(local.remaining(*def,1000,false)==468);
  std::cout << "Raid Defensive tracker: all assertions passed\n";
}
