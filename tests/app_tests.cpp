#include "ndkengine/app_models.hpp"
#include "ndkengine/tasks.hpp"
#include <cassert>
#include <condition_variable>
#include <iostream>
using namespace ndke;
int main(){
 TextEditModel a;assert(a.reset(u"A\U0001f680B"));a.select(3,3);assert(a.backspace());assert(a.text()==u"AB");assert(a.undo());assert(a.text()==u"A\U0001f680B");assert(a.redo());assert(a.text()==u"AB");assert(!a.assign(u"line\nline"));assert(a.text()==u"AB");
 TextEditModel m(EditKind::Multiline,10);assert(m.assign(u"a\nb"));assert(!m.assign(u"12345678901"));assert(utf16(utf8(u"á\U0001f600"))==u"á\U0001f600");assert(!m.assign(std::u16string(1,0xd800)));
 TextEditModel n(EditKind::Numeric);assert(n.assign(u"-12.5"));assert(!n.assign(u"12a"));assert(!n.assign(u"1.2.3"));TextEditModel p(EditKind::Password);assert(p.assign(u"secret"));assert(p.display()!= "secret"&&p.selected().empty()&&!p.undo());TextEditModel r(EditKind::ReadOnly);assert(r.reset(u"path"));assert(!r.assign(u"new"));r.select(0,4);assert(r.selected()==u"path");
 DamageRegion d;d.add({-5,-5,12,12},{0,0,100,100});d.add({90,90,20,20},{0,0,100,100});assert(d.rect.x==0&&d.rect.w==100&&d.rect.h==100);d.clear();assert(d.empty());
 Insets ins{2,3,4,5,20};auto area=ins.work(100,100);assert(area.w==94&&area.h==77);LayoutManager l(area,4);auto cols=l.columns(l.next(30),3);assert(cols.back().x+cols.back().w==96&&cols[0].y==3);NavigationManager nav;nav.push(1);nav.push(2);assert(nav.back()&&nav.current()==1);assert(nav.back()&&!nav.back());
 GestureManager g;g.down(0,0,0);assert(g.up(0,0,550)==GestureManager::Event::LongPress);g.down(0,0,0);assert(g.up(10,0,5)==GestureManager::Event::Drag);ScrollView scroll;scroll.range(500,100);scroll.fling(500);assert(scroll.tick(.1)&&scroll.position()>0);scroll.drag(10000);assert(scroll.position()==400&&!scroll.active());
 LogModel log(2,10);log.add("abc");log.add("def");log.add("ghi");assert(log.size()==2&&log.line(0)=="def"&&log.search("hi").size()==1);DataTable t;t.rows={{"b"},{"a"}};t.reset();t.toggle(0);t.sort(0,true);assert(t.cell(0,0)=="a"&&t.marked(1));ExpandableList e;e.groups={{"A",{"B"},false}};assert(e.size()==1);e.toggle(0);assert(e.size()==2&&e.row(1)=="B");Notice notice;notice.show("ok",10,20);assert(notice.visible(29)&&!notice.visible(30));Animation an{10,20};assert(an.fraction(20)==.5&&!an.active(30));
 std::mutex mu;std::condition_variable cv;int wake=0;bool complete=false;TaskManager tm([&]{std::lock_guard<std::mutex> l(mu);++wake;cv.notify_one();});auto h=tm.submit([](const std::atomic_bool&){},[&](std::exception_ptr err,bool cancelled){assert(!err&&!cancelled);complete=true;});assert(h);{std::unique_lock<std::mutex> l(mu);assert(cv.wait_for(l,std::chrono::seconds(5),[&]{return wake>0;}));}tm.drain();assert(complete);std::cout<<"PASS: app models, Unicode, history, damage, layout, selection, gestures, tasks\n";
}
