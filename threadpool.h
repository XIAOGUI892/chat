#ifndef THREADPOOL_H
#define	THREADPOOL_H
#include<atomic>
#include<vector>
#include<queue>
#include<memory>
#include<mutex>
#include<condition_variable>
#include<functional>
#include<thread>
#include <chrono>


class Any {
public:
	Any() = default;
	Any(const Any&) = delete;
	Any& operator=(const Any&) = delete;
	Any(Any&&) = default;
	Any& operator=(Any&&) = default;
	~Any() = default;
	template<typename T>
	Any(T data):base_(std::make_unique<Derived<T>>(data))
	{ }
	template<typename T>
	T cast_() {
		Derived<T>* pd = dynamic_cast<Derived<T>*>(base_.get());
		if (pd == nullptr) {
			throw "type is unmatch!";
		}
		return pd->getData();
	}
private:
	class Base {
	public:
		virtual ~Base() = default;
	};
	
	template<typename T>
	class Derived :public Base {
	public:
		Derived(T data):data_(data)
		{ }
		T getData() { return data_; };
	private:
		T data_;
	};
private:
	std::unique_ptr<Base>base_;
};

class Semaphore {
public:
	Semaphore(int limit = 0):resLimit_(limit)
	{ }
	~Semaphore() = default;
	void wait() {
		std::unique_lock<std::mutex>lock(mtx_);
		cond_.wait(lock, [&]()->bool {return resLimit_ > 0; });
		resLimit_--;
	}
	void post() {
		std::unique_lock<std::mutex>lock(mtx_);
		resLimit_++;
		cond_.notify_all();
	}
private:
	int resLimit_;
	std::mutex mtx_;
	std::condition_variable cond_;
};


class Task;

class Result {
public:
	Result(std::shared_ptr<Task>task, bool isValid = true);
	Any get();
	void setVal(Any any);
private:
	Any any_;
	Semaphore sem_;
	std::shared_ptr<Task>task_;
	std::atomic_bool isValid_;
};


class Task {
public:
	Task();
	virtual ~Task() = default;
	void exec();
	void setResult(Result* res);
	virtual Any run() = 0;
private:
	Result* result_;
};

enum class PoolMode {
	MODE_FIXED,
	MODE_CACHED
};


class Thread {
public:
	using ThreadFunc = std::function<void(int)>;
	Thread(ThreadFunc func);
	~Thread();
	void start();
	int getId() const;
private:
	ThreadFunc func_;
	int threadId_;
	static int generateId_;
};
class ThreadPool {
public:
	ThreadPool(const ThreadPool&) = delete;
	ThreadPool& operator=(const ThreadPool&) = delete;  
	ThreadPool();
	~ThreadPool();
	void setMode(PoolMode mode = PoolMode::MODE_FIXED);
	void setTaskQueMaxThreshHold(int thresdHold);
	void threadSizeThreshHold(int threshhold);
	void start(int initThreadSize = std::thread::hardware_concurrency());
	Result submitTask(std::shared_ptr<Task>sp);
private:
	
	void threadFunc(int threadid);
	
	bool checkRunningState()const;
private:
	
	std::unordered_map<int, std::unique_ptr<Thread>>threads_;
	int initThreadSize_;
	
	std::atomic_int curThreadSize_;
	std::atomic_int idleThreadSize_;
	
	int threadSizeThreshHold_;

	std::queue<std::shared_ptr<Task>>taskQue_;
	std::atomic_int taskSize_;
	PoolMode poolMode_;
	int taskQueMaxThreshHold_;
	std::mutex taskQueMtx_;

	std::condition_variable notFull_;
	std::condition_variable notEmpty_;
	std::condition_variable exitCond_;

	std::atomic_bool isPoolRunning_;
	
};
#endif
