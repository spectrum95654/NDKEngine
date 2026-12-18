#pragma once
// Portable application-level models. No Android dependencies.
#include "display.hpp"
#include "renderer.hpp"
#include "models/GDIScrollModel.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <deque>
#include <functional>
#include <limits>
#include <string>
#include <vector>
namespace ndke {
enum class EditKind { Text, Multiline, Search, Password, Numeric, ReadOnly };
inline std::string utf8(std::u16string_view s) {
 std::string out; for(size_t i=0;i<s.size();++i){unsigned c=s[i]; if(c>=0xd800&&c<=0xdbff&&i+1<s.size()&&s[i+1]>=0xdc00&&s[i+1]<=0xdfff){c=0x10000+((c-0xd800)<<10)+(s[++i]-0xdc00);} else if(c>=0xd800&&c<=0xdfff)c=0xfffd;
 if(c<0x80)out+=char(c);else if(c<0x800){out+=char(0xc0|(c>>6));out+=char(0x80|(c&63));}else if(c<0x10000){out+=char(0xe0|(c>>12));out+=char(0x80|((c>>6)&63));out+=char(0x80|(c&63));}else{out+=char(0xf0|(c>>18));out+=char(0x80|((c>>12)&63));out+=char(0x80|((c>>6)&63));out+=char(0x80|(c&63));}}
 return out;
}
class TextEditModel {
 struct State {std::u16string value;size_t anchor=0,cursor=0;};
 State state_;std::deque<State> undo_,redo_;EditKind kind_;size_t limit_;std::function<bool(std::u16string_view)> validator_;
 static bool high(char16_t c){return c>=0xd800&&c<=0xdbff;} static bool low(char16_t c){return c>=0xdc00&&c<=0xdfff;}
 size_t boundary(size_t n)const {n=std::min(n,state_.value.size());if(n&&n<state_.value.size()&&high(state_.value[n-1])&&low(state_.value[n]))--n;return n;}
 bool valid(std::u16string_view v)const {if(v.size()>limit_)return false;for(size_t i=0;i<v.size();++i){if(high(v[i])){if(i+1==v.size()||!low(v[++i]))return false;}else if(low(v[i]))return false;if(kind_!=EditKind::Multiline&&(v[i]=='\n'||v[i]=='\r'))return false;}if(kind_==EditKind::Numeric){size_t i=0;bool dot=false;if(!v.empty()&&(v[0]=='-'||v[0]=='+'))++i;for(;i<v.size();++i){if(v[i]=='.'&&!dot){dot=true;continue;}if(v[i]<'0'||v[i]>'9')return false;}}return !validator_||validator_(v);}
 void remember(){if(kind_==EditKind::Password)return;undo_.push_back(state_);if(undo_.size()>32)undo_.pop_front();redo_.clear();}
public:
 explicit TextEditModel(EditKind k=EditKind::Text,size_t max=4096):kind_(k),limit_(std::min<size_t>(max,65536)){}
 EditKind kind()const{return kind_;} size_t limit()const{return limit_;} const std::u16string& text()const{return state_.value;} size_t cursor()const{return state_.cursor;} size_t anchor()const{return state_.anchor;}
 void validator(std::function<bool(std::u16string_view)> f){validator_=std::move(f);}
 bool reset(std::u16string v){if(!valid(v))return false;state_={std::move(v),0,0};state_.anchor=state_.cursor=state_.value.size();undo_.clear();redo_.clear();return true;}
 void select(size_t a,size_t b){state_.anchor=boundary(a);state_.cursor=boundary(b);}
 std::u16string selected()const {if(kind_==EditKind::Password)return {};return state_.value.substr(std::min(anchor(),cursor()),std::max(anchor(),cursor())-std::min(anchor(),cursor()));}
 bool replace(std::u16string_view v){if(kind_==EditKind::ReadOnly)return false;auto a=std::min(anchor(),cursor()),b=std::max(anchor(),cursor());auto next=state_.value;next.replace(a,b-a,v);if(!valid(next))return false;if(next!=state_.value){remember();state_={std::move(next),a+v.size(),a+v.size()};}return true;}
 bool assign(std::u16string_view v){auto a=anchor(),c=cursor();select(0,text().size());if(replace(v))return true;select(a,c);return false;}
 bool backspace(){if(kind_==EditKind::ReadOnly)return false;if(anchor()==cursor()){if(!cursor())return false;select(boundary(cursor()-1),cursor());}return replace(u"");}
 bool undo(){if(undo_.empty())return false;redo_.push_back(state_);state_=std::move(undo_.back());undo_.pop_back();return true;}
 bool redo(){if(redo_.empty())return false;undo_.push_back(state_);state_=std::move(redo_.back());redo_.pop_back();return true;}
 std::string display()const {if(kind_==EditKind::Password){std::u16string m;for(auto c:text())if(!low(c))m+=u'\u2022';return utf8(m);}return utf8(text());}
};
struct DamageRegion {
 Rect rect{};std::array<Rect,8> parts{};std::size_t count=0;
 void clear()noexcept{rect={};count=0;}
 bool empty()const noexcept{return rect.w<=0||rect.h<=0;}
 static Rect unite(Rect a,Rect b)noexcept{using I=std::int64_t;I x=std::min(a.x,b.x),y=std::min(a.y,b.y),z=std::max(I(a.x)+a.w,I(b.x)+b.w),d=std::max(I(a.y)+a.h,I(b.y)+b.h);return {int(x),int(y),int(std::min<I>(INT32_MAX,z-x)),int(std::min<I>(INT32_MAX,d-y))};}
 void add(Rect r,Rect bounds)noexcept{using I=std::int64_t;if(r.w<=0||r.h<=0||bounds.w<=0||bounds.h<=0)return;I x=std::max(r.x,bounds.x),y=std::max(r.y,bounds.y),z=std::min(I(r.x)+r.w,I(bounds.x)+bounds.w),d=std::min(I(r.y)+r.h,I(bounds.y)+bounds.h);if(z<=x||d<=y)return;Rect q{int(x),int(y),int(z-x),int(d-y)};rect=empty()?q:unite(rect,q);
  for(std::size_t i=0;i<count;){auto a=parts[i];if(I(q.x)<=I(a.x)+a.w&&I(a.x)<=I(q.x)+q.w&&I(q.y)<=I(a.y)+a.h&&I(a.y)<=I(q.y)+q.h){q=unite(q,a);parts[i]=parts[--count];i=0;}else ++i;}
  if(count==parts.size()){parts[0]=rect;count=1;}else parts[count++]=q;
 }
};
struct Insets {int left=0,top=0,right=0,bottom=0,ime=0; Rect work(int w,int h)const {int l=std::clamp(left,0,std::max(0,w)),t=std::clamp(top,0,std::max(0,h));return {l,t,std::max(0,w-l-std::clamp(right,0,w-l)),std::max(0,h-t-std::clamp(std::max(bottom,ime),0,h-t))};}};
class LayoutManager {Rect work_;int gap_,y_;public: LayoutManager(Rect r,int gap):work_(r),gap_(std::max(0,gap)),y_(r.y){} Rect next(int height){Rect r{work_.x,y_,work_.w,std::max(0,height)};y_=int(std::clamp<std::int64_t>(std::int64_t(y_)+r.h+gap_,INT32_MIN,INT32_MAX));return r;} std::vector<Rect> columns(Rect r,int n)const{n=std::clamp(n,1,128);int gap=std::min(gap_,std::max(0,r.w)/n),w=std::max(0,r.w-gap*(n-1));std::vector<Rect> v;for(int i=0;i<n;++i){int a=int(std::int64_t(w)*i/n),b=int(std::int64_t(w)*(i+1)/n);v.push_back({r.x+a+i*gap,r.y,b-a,r.h});}return v;}};
class NavigationManager {std::vector<int> stack_{0};public:int current()const{return stack_.back();}void push(int p){if(p!=current()){if(stack_.size()>=128)stack_.erase(stack_.begin()+1);stack_.push_back(p);}}bool can_back()const noexcept{return stack_.size()>1;}bool back(){if(!can_back())return false;stack_.pop_back();return true;}};
struct GestureManager {enum class Event{None,Tap,LongPress,Drag};int x=0,y=0,threshold=8;std::uint64_t start=0;bool active=false,drag=false;void down(int a,int b,std::uint64_t now){x=a;y=b;start=now;active=true;drag=false;}Event move(int a,int b){if(!active)return Event::None;if(std::abs(double(a)-x)>threshold||std::abs(double(b)-y)>threshold)drag=true;return drag?Event::Drag:Event::None;}Event up(int a,int b,std::uint64_t now){if(!active)return Event::None;move(a,b);active=false;return drag?Event::Drag:now>=start&&now-start>=500?Event::LongPress:Event::Tap;}void cancel(){active=false;}};
class ScrollView {gdi_engine::ScrollModel model_;double speed_=0,remainder_=0;public:void range(int content,int viewport){model_.range(content,viewport);}int position()const{return model_.position();}void drag(int delta){speed_=remainder_=0;model_.move(delta);}void fling(double pixels_per_second){speed_=std::isfinite(pixels_per_second)?std::clamp(pixels_per_second,-10000.,10000.):0.;remainder_=0;}bool active()const{return std::abs(speed_)>=10;}bool tick(double sec){if(!active()||!std::isfinite(sec)||sec<=0)return false;sec=std::min(sec,.1);double d=speed_*sec+remainder_;int whole=int(d);remainder_=d-whole;bool changed=model_.move(whole);speed_*=std::exp(-5*sec);if(whole&&!changed)speed_=0;return changed;}};
struct Animation {std::uint64_t start=0,duration=0;double fraction(std::uint64_t now)const{return !duration?1.:now<=start?0.:std::min(1.,double(now-start)/duration);}bool active(std::uint64_t now)const{return fraction(now)<1.;}};
struct LifecycleManager {bool resumed=false,focused=false,window=false;bool drawable()const{return resumed&&window;}bool interactive()const{return drawable()&&focused;}};
class LogModel {std::deque<std::string> lines_;size_t max_,bytes_=0,budget_;public:explicit LogModel(size_t max=10000,size_t budget=2*1024*1024):max_(std::max<size_t>(1,max)),budget_(std::max<size_t>(1,budget)){}void add(std::string s){if(s.size()>budget_)return;bytes_+=s.size();lines_.push_back(std::move(s));while(lines_.size()>max_||bytes_>budget_){bytes_-=lines_.front().size();lines_.pop_front();}}size_t size()const{return lines_.size();}std::string_view line(size_t i)const{return i<size()?std::string_view(lines_[i]):std::string_view();}std::vector<size_t> search(std::string_view needle)const{std::vector<size_t> v;for(size_t i=0;i<size();++i)if(line(i).find(needle)!=std::string_view::npos)v.push_back(i);return v;}};
struct ExpandableRow {std::string label;std::vector<std::string> children;bool expanded=false;};
class ExpandableList {public:std::vector<ExpandableRow> groups;void toggle(size_t i){if(i<groups.size())groups[i].expanded=!groups[i].expanded;}size_t size()const{size_t n=0;for(auto& g:groups)n+=1+(g.expanded?g.children.size():0);return n;}std::string_view row(size_t i)const{for(auto& g:groups){if(i==0)return g.label;--i;if(g.expanded){if(i<g.children.size())return g.children[i];i-=g.children.size();}}return {};}};
class DataTable {public:std::vector<std::vector<std::string>> rows;std::vector<size_t> order;std::vector<bool> selected;void reset(){order.resize(rows.size());selected.assign(rows.size(),false);for(size_t i=0;i<order.size();++i)order[i]=i;}std::string_view cell(size_t r,size_t c)const{if(r>=order.size()||order[r]>=rows.size()||c>=rows[order[r]].size())return {};return rows[order[r]][c];}void sort(size_t c,bool asc){std::stable_sort(order.begin(),order.end(),[&](size_t a,size_t b){auto key=[&](size_t i)->std::string_view{return i<rows.size()&&c<rows[i].size()?rows[i][c]:std::string_view{};};return asc?key(a)<key(b):key(a)>key(b);});}void toggle(size_t i){if(i<order.size()&&order[i]<selected.size())selected[order[i]]=!selected[order[i]];}bool marked(size_t i)const{return i<order.size()&&order[i]<selected.size()&&selected[order[i]];}};
struct Notice {std::string text;std::uint64_t until=0;int kind=0;void show(std::string s,std::uint64_t now,std::uint64_t duration=3000,int k=0){text=std::move(s);until=now+std::min(duration,UINT64_MAX-now);kind=k;}bool visible(std::uint64_t now)const{return !text.empty()&&now<until;}};
}
