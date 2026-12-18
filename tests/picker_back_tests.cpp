#include "ndkengine/file_picker_view.hpp"
#include "ndkengine/app_models.hpp"
#include <cassert>
#include <iostream>
using namespace ndke;
int main(){
 FilePicker p;assert(picker_back_action(p,PickerMenu::None,true)==PickerBack::ClosePicker);
 p.root="/storage";p.current="/storage/Download/sub";
 for(auto menu:{PickerMenu::Locations,PickerMenu::Sort,PickerMenu::Search,PickerMenu::Filter,PickerMenu::NewFolder}){
  assert(picker_back_action(p,menu,false)==PickerBack::CloseMenu);
  assert(picker_back_action(p,menu,true)==PickerBack::CloseMenu);
 }
 assert(picker_back_action(p,PickerMenu::None,true)==PickerBack::CancelScan);
 assert(picker_back_action(p,PickerMenu::None,false)==PickerBack::Parent);
 p.current=p.current.parent_path();assert(picker_back_action(p,PickerMenu::None,false)==PickerBack::Parent);
 p.current=p.current.parent_path();assert(picker_back_action(p,PickerMenu::None,false)==PickerBack::ClosePicker);
 p.current="/other";assert(picker_back_action(p,PickerMenu::None,false)==PickerBack::ClosePicker);
 NavigationManager n;assert(!n.can_back());n.push(7);assert(n.can_back());n.push(0);assert(n.can_back());assert(n.back()&&n.current()==7);assert(n.back()&&!n.can_back());
 std::cout<<"PASS: picker Back policy and page navigation\n";
}
