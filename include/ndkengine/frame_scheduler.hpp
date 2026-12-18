#pragma once
namespace ndke {
// One outstanding frame request; no periodic work when idle.
class FrameScheduler {
 bool pending_=false,ready_=false;
public:
 bool request(bool damaged) noexcept {if(!damaged||pending_||ready_)return false;pending_=true;return true;}
 void signal() noexcept {pending_=false;ready_=true;}
 bool consume() noexcept {if(!ready_)return false;ready_=false;return true;}
 bool pending() const noexcept{return pending_;}
};
}
