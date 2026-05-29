#include "threadpool.h"
#include<iostream>
const int TASK_MAX_THRESHHOLD = 1024;
const int THREAD_MAX_THRESHHOLD = 100;
const int THREAD_MAX_IDLE_TIME = 60;

ThreadPool::ThreadPool()
	:initThreadSize_(0)
	, taskSize_(0)
	, taskQueMaxThreshHold_(TASK_MAX_THRESHHOLD)
	, poolMode_(PoolMode::MODE_FIXED)
	, isPoolRunning_(false)
	, idleThreadSize_(0)
	, threadSizeThreshHold_(200)
	, curThreadSize_(0)
{ }

ThreadPool::~ThreadPool(){
	isPoolRunning_ = false;
	notEmpty_.notify_all();
	std::unique_lock<std::mutex>lock(taskQueMtx_);
	exitCond_.wait(lock, [&]()->bool {return threads_.size() == 0; });

}

void ThreadPool::setMode(PoolMode mode) {
	if (checkRunningState()) {
		return;
	}
	poolMode_ = mode;
}

void ThreadPool::setTaskQueMaxThreshHold(int threshhold){
	taskQueMaxThreshHold_ = threshhold;
}

Result ThreadPool::submitTask(std::shared_ptr<Task>sp) {
	//��ȡ��
	std::unique_lock<std::mutex>lock(taskQueMtx_);
	if (!notFull_.wait_for(lock, std::chrono::seconds(1), [&]()->bool {return taskQue_.size() < (size_t)taskQueMaxThreshHold_; })) {
		std::cerr << "task queue is full,submit task error!" << std::endl;
		return Result(sp, false);
	}
	taskQue_.emplace(sp);
	taskSize_++;
	notEmpty_.notify_all();
	if (poolMode_ == PoolMode::MODE_CACHED && taskSize_>idleThreadSize_ && curThreadSize_<threadSizeThreshHold_) {
		auto ptr = std::make_unique<Thread>(std::bind(&ThreadPool::threadFunc, this, std::placeholders::_1));
		int threadId = ptr->getId();
		threads_.emplace(threadId, std::move(ptr));
		threads_[threadId]->start();
		curThreadSize_++;
		idleThreadSize_++;
		std::cout << "create new thread" << std::endl;
		//threads_.emplace_back(std::move(ptr));
	}
	return Result(sp, true);

}

void ThreadPool::start(int initThreadSize){
	initThreadSize_ = initThreadSize;
	curThreadSize_ = initThreadSize;
	for (int i = 0; i < initThreadSize_; i++) {
		auto ptr = std::make_unique<Thread>(std::bind(&ThreadPool::threadFunc,this,std::placeholders::_1));
		int threadId = ptr->getId();
		threads_.emplace(threadId, std::move(ptr));
	}
	for (int i = 0; i < initThreadSize_; i++) {
		threads_[i]->start();
		idleThreadSize_++;
	}
}

void ThreadPool::threadFunc(int threadid) {
	auto lastime = std::chrono::high_resolution_clock().now();
	for(;;) {
		std::shared_ptr<Task>task;
		{
		    std::unique_lock<std::mutex>lock(taskQueMtx_);
			while ( taskQue_.size() == 0) {
				if (!isPoolRunning_) {
					threads_.erase(threadid);
					std::cout << "threadid: " << std::this_thread::get_id() << "exit! " << std::endl;
					exitCond_.notify_all();
					return;
				}
				if (poolMode_ == PoolMode::MODE_CACHED) {
					if (std::cv_status::timeout == notEmpty_.wait_for(lock, std::chrono::seconds(1))) {
						auto now = std::chrono::high_resolution_clock().now();
						auto dur = std::chrono::duration_cast<std::chrono::seconds>(now - lastime);
						if (dur.count() >= THREAD_MAX_IDLE_TIME && curThreadSize_ > initThreadSize_) {
							threads_.erase(threadid);
							curThreadSize_--;
							idleThreadSize_--;
							std::cout << "threadid: " << std::this_thread::get_id() << "exit! " << std::endl;
							return;
						}
					}
				}
				else {
					notEmpty_.wait(lock);
				}
				
			}
			
			idleThreadSize_--;
			std::cout << "tid :" << std::this_thread::get_id() << "��ȡ����ɹ� " << std::endl;
		    task = taskQue_.front();
		    taskQue_.pop();
		    taskSize_--;
			if (taskSize_ > 0) {
				notEmpty_.notify_all();
			}
			notFull_.notify_all();
			idleThreadSize_--;
	    }

		if (task) {
			task->exec();
		}
		idleThreadSize_++;
		lastime = std::chrono::high_resolution_clock().now();

	}
	

}

bool ThreadPool::checkRunningState ()const {
	return isPoolRunning_;
}

void ThreadPool::threadSizeThreshHold(int threshhold) {
	if (checkRunningState())
		return;
	if (poolMode_ == PoolMode::MODE_CACHED) {
		threadSizeThreshHold_ = threshhold;
	}
}


void Thread::start() {
	std::thread t(func_,threadId_);
	t.detach();
}

Thread::Thread(ThreadFunc func) 
	:func_(func)
	,threadId_(generateId_++)
{ }
 

Thread::~Thread() = default;

int Thread::generateId_ = 0;

int Thread::getId()const {
	return threadId_;
}

Result::Result(std::shared_ptr<Task>task,bool isValid)
	:isValid_(isValid)
	,task_(task)
{ 
	task_->setResult(this);
}

Any Result::get() {
	if (!isValid_) {
		return "";
	}
	sem_.wait();
	return std::move(any_);
}

void Result::setVal(Any any) {
	this->any_ = std::move(any);
	sem_.post();
}


void Task::exec() {
	if (result_ != nullptr) {
		result_->setVal(run());
	}
}

void Task::setResult(Result* res) {
	result_ = res;
}

Task::Task()
	:result_(nullptr)
{ } 