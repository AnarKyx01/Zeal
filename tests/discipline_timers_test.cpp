#include "../Zeal/discipline_timers.h"
#include "../Zeal/ui_resize_layout.h"
#include <cassert>
#include <set>
using namespace DisciplineTimers;
int main(){
  // Skin border and actual screen origin can differ from the outer size.
  using Zeal::ResizeLayout::right_anchor_delta;
  static_assert(right_anchor_delta(400,25,5,311)==64);
  static_assert(right_anchor_delta(380,25,5,311)==44);
  static_assert(right_anchor_delta(295,25,5,311)==-41);
  // A moved window gives the same delta; wide/normal XML supported.
  static_assert(right_anchor_delta(480,105,5,311)==64);
  static_assert(right_anchor_delta(531,25,5,411)==95);

  // Normal and big XML: minimum height keeps every available row visible.
  auto layout=resize_layout(0,0,316,318,22,11);
  assert(layout.width==286 && layout.height==318);
  layout=resize_layout(450,0,316,318,22,4);
  assert(layout.width==450 && layout.height==164);
  layout=resize_layout(400,400,316,318,22,4);
  assert(layout.width==400 && layout.height==400);
  layout=resize_layout(9999,9999,316,318,22,11);
  assert(layout.width==676 && layout.height==516);
  layout=resize_layout(0,0,416,450,32,4);
  assert(layout.width==376 && layout.height==226);
  layout=resize_layout(500,600,416,450,32,11);
  assert(layout.width==500 && layout.height==600);

  assert(available(1,65).size()==11);
  assert(available(7,65).size()==10);
  assert(available(9,65).size()==8);
  for(int c:{3,4,5,8,15}) assert(available(c,65).size()==4);
  for(int c:{2,6,10,11,12,13,14}) assert(available(c,65).empty());
  assert(available(1,29).empty());
  assert(available(1,30).size()==1);
  assert(available(3,53).size()==1);
  for(int c:{1,3,4,5,7,8,9,15}){
    std::set<int> ids;
    for(auto d:available(c,65)){assert(ids.insert(d->id).second);assert(d->group>=0 && d->group<3);assert(reuse_seconds(*d,65)>=234);}
  }
  auto def=find(1,65,3), evas=find(1,65,4), fur=find(1,65,6);
  assert(reuse_seconds(*def,65)==630);
  assert(reuse_seconds(*evas,65)==468);
  assert(reuse_seconds(*fur,65)==3114);
  Tracker t; t.unknown_until=5320;
  assert(t.remaining(*def,1000,false)==-1);
  assert(t.remaining(*def,5320,false)==0);
  t.confirm(*def,65,1000,false);
  assert(t.remaining(*fur,1000,false)==630);
  assert(t.active(*def,1001)==179);
  assert(t.active(*def,1180)==0);
  assert(t.remaining(*def,1630,false)==0);
  t.zone(); assert(t.active(*def,1001)==0);
  assert(t.remaining(*def,1001,false)==629);
  t={}; t.unknown_until=5320; t.confirm(*fur,65,1000,true);
  assert(t.remaining(*def,1000,true)==-1);
  assert(t.remaining(*fur,1000,true)==3114);
  auto ash=find(7,65,5); t.confirm(*ash,65,1000,true); assert(t.active(*ash,1001)==-1);
  t.zone(); assert(t.active(*ash,1001)==0);
  assert(parse_status("You are ready to use a new discipline now.")==0);
  assert(parse_status("You can use a new discipline in 10 minutes 19 seconds.")==619);
  assert(parse_status("You can use a new discipline in 1 minute 1 second.")==61);
  assert(parse_status("You can use a new discipline in 19 seconds.")==19);
  assert(parse_status("You can use a new discipline in 72 minutes.")==4320);
  for(auto bad:{"You can use a new discipline in 72 minutes 1 second.","You can use a new discipline in 1 minute 60 seconds.","You can use a new discipline in -2 seconds.","You can use a new discipline in 99999999999999 seconds.","Bob says 'You are ready to use a new discipline now.'","You are ready to use a new discipline now. extra","You can use a new discipline in 10 minutes 19 seconds"})assert(parse_status(bad)==-1);
  StatusCheck q;assert(q.request(100));assert(q.pending(102));assert(!q.pending(103));assert(!q.request(129));assert(q.request(130));q.resolved();assert(!q.pending(130));assert(!q.request(131));
  t={};t.unknown_until=5320;assert(t.correct_shared(619,1000,false));
  assert(t.remaining(*def,1000,false)==619 && t.remaining(*fur,1000,false)==619);
  assert(t.active(*def,1000)==0); // cooldown does not prove Defensive active
  t.confirm(*def,65,1000,false);assert(t.correct_shared(619,1002,false));
  assert(t.active(*def,1002)==178);assert(t.remaining(*def,1002,false)==619);
  assert(!t.correct_shared(618,1003,false));assert(t.remaining(*def,1003,false)==618);
  assert(!t.correct_shared(0,1003,true));assert(t.remaining(*def,1003,false)==618);
  assert(t.correct_shared(0,1004,false));assert(t.remaining(*def,1004,false)==0 && t.active(*def,1004)==0);
  assert(!t.correct_shared(-1,1005,false));assert(!t.correct_shared(4321,1005,false));
  assert(clock(630)=="10:30"); assert(clock(3)=="0:03");
}
