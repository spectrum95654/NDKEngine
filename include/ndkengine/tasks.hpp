#pragma once
#include <atomic>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <thread>
#include <deque>
#include <memory>
#include <exception>
namespace ndke {
// Single worker, started on first submission. Callbacks drained on owner thread.
class TaskManager {
public:using Cancel=std::shared_ptr<std::atomic_bool>;using Work=std::function<void(const std::atomic_bool&)>;using Done=std::function<void(std::exception_ptr,bool)>;
private:struct Job{Work work;Done done;Cancel stop;};std::mutex m_;std::condition_variable cv_;std::deque<Job> jobs_;std::deque<std::function<void()>> done_;std::thread worker_;bool closing_=false;Cancel current_;std::function<void()> wake_;
 void loop(){for(;;){Job j;{std::unique_lock<std::mutex> l(m_);cv_.wait(l,[&]{return closing_||!jobs_.empty();});if(closing_)return;j=std::move(jobs_.front());jobs_.pop_front();current_=j.stop;}std::exception_ptr err;try{if(!*j.stop)j.work(*j.stop);}catch(...){err=std::current_exception();}{std::lock_guard<std::mutex> l(m_);current_.reset();if(closing_)return;done_.push_back([j=std::move(j),err]{if(j.done)j.done(err,*j.stop);});}if(wake_)try{wake_();}catch(...){}}}
public:explicit TaskManager(std::function<void()> wake={}):wake_(std::move(wake)){}~TaskManager(){{std::lock_guard<std::mutex> l(m_);closing_=true;if(current_)*current_=true;for(auto& j:jobs_)*j.stop=true;}cv_.notify_all();if(worker_.joinable())worker_.join();}TaskManager(const TaskManager&)=delete;TaskManager& operator=(const TaskManager&)=delete;
 Cancel submit(Work work,Done done={}){auto stop=std::make_shared<std::atomic_bool>(false);{std::lock_guard<std::mutex> l(m_);if(closing_||!work||jobs_.size()>=64)return {};if(!worker_.joinable())worker_=std::thread([this]{loop();});jobs_.push_back({std::move(work),std::move(done),stop});}cv_.notify_one();return stop;}
 void drain(){std::deque<std::function<void()>> q;{std::lock_guard<std::mutex> l(m_);q.swap(done_);}for(auto& f:q)f();}
};
}
