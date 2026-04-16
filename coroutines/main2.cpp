#include <coroutine>
#include <chrono>
#include <condition_variable>
#include <exception>
#include <functional>
#include <iostream>
#include <memory>
#include <mutex>
#include <optional>
#include <queue>
#include <string>
#include <thread>
#include <utility>
#include <vector>

using namespace std::chrono_literals;

// ============================================================
// 1. Simple event loop
// ============================================================

class EventLoop {
public:
    using Clock = std::chrono::steady_clock;

    void post(std::function<void()> fn) {
        {
            std::lock_guard lock(mtx_);
            ready_.push(std::move(fn));
        }
        cv_.notify_one();
    }

    void schedule_at(Clock::time_point tp, std::function<void()> fn) {
        {
            std::lock_guard lock(mtx_);
            timers_.push(TimerItem{tp, next_id_++, std::move(fn)});
        }
        cv_.notify_one();
    }

    void run() {
        std::unique_lock lock(mtx_);
        while (!stop_requested_) {
            move_expired_timers_to_ready_locked();

            if (!ready_.empty()) {
                auto fn = std::move(ready_.front());
                ready_.pop();
                lock.unlock();
                fn();
                lock.lock();
                continue;
            }

            if (!timers_.empty()) {
                auto next_tp = timers_.top().when;
                cv_.wait_until(lock, next_tp, [this, next_tp] {
                    return stop_requested_ || !ready_.empty() ||
                           (!timers_.empty() && timers_.top().when < next_tp);
                });
            } else {
                cv_.wait(lock, [this] {
                    return stop_requested_ || !ready_.empty() || !timers_.empty();
                });
            }
        }
    }

    void stop() {
        {
            std::lock_guard lock(mtx_);
            stop_requested_ = true;
        }
        cv_.notify_all();
    }

private:
    struct TimerItem {
        Clock::time_point when;
        std::size_t id;
        std::function<void()> fn;
    };

    struct TimerCompare {
        bool operator()(const TimerItem& a, const TimerItem& b) const {
            if (a.when != b.when) return a.when > b.when;
            return a.id > b.id;
        }
    };

    void move_expired_timers_to_ready_locked() {
        auto now = Clock::now();
        while (!timers_.empty() && timers_.top().when <= now) {
            ready_.push(std::move(timers_.top().fn));
            timers_.pop();
        }
    }

    std::mutex mtx_;
    std::condition_variable cv_;
    std::queue<std::function<void()>> ready_;
    std::priority_queue<TimerItem, std::vector<TimerItem>, TimerCompare> timers_;
    std::size_t next_id_ = 0;
    bool stop_requested_ = false;
};

// ============================================================
// 2. Very small thread pool
// ============================================================

class ThreadPool {
public:
    explicit ThreadPool(std::size_t nthreads) {
        for (std::size_t i = 0; i < nthreads; ++i) {
            workers_.emplace_back([this] {
                worker_loop();
            });
        }
    }

    ~ThreadPool() {
        {
            std::lock_guard lock(mtx_);
            stop_ = true;
        }
        cv_.notify_all();
        for (auto& t : workers_) {
            if (t.joinable()) t.join();
        }
    }

    void enqueue(std::function<void()> fn) {
        {
            std::lock_guard lock(mtx_);
            jobs_.push(std::move(fn));
        }
        cv_.notify_one();
    }

private:
    void worker_loop() {
        std::unique_lock lock(mtx_);
        while (true) {
            cv_.wait(lock, [this] {
                return stop_ || !jobs_.empty();
            });

            if (stop_ && jobs_.empty()) {
                return;
            }

            auto job = std::move(jobs_.front());
            jobs_.pop();
            lock.unlock();
            job();
            lock.lock();
        }
    }

    std::mutex mtx_;
    std::condition_variable cv_;
    std::queue<std::function<void()>> jobs_;
    std::vector<std::thread> workers_;
    bool stop_ = false;
};

// ============================================================
// 3. task<T> coroutine type
// ============================================================

template<typename T = void>
class task;

template<typename T>
class task {
public:
    struct promise_type;
    using handle_type = std::coroutine_handle<promise_type>;

    task() noexcept = default;
    explicit task(handle_type h) : coro_(h) {}
    task(task&& other) noexcept : coro_(std::exchange(other.coro_, {})) {}
    task(const task&) = delete;

    ~task() {
        if (coro_) coro_.destroy();
    }

    task& operator=(task&& other) noexcept {
        if (this != &other) {
            if (coro_) coro_.destroy();
            coro_ = std::exchange(other.coro_, {});
        }
        return *this;
    }

    bool valid() const noexcept { return static_cast<bool>(coro_); }
    bool done() const noexcept { return !coro_ || coro_.done(); }

    void start() {
        if (coro_) coro_.resume();
    }

    struct awaiter {
        handle_type coro_;

        bool await_ready() const noexcept {
            return !coro_ || coro_.done();
        }

        std::coroutine_handle<> await_suspend(std::coroutine_handle<> awaiting) noexcept {
            coro_.promise().continuation = awaiting;
            return coro_;
        }

        T await_resume() {
            auto& promise = coro_.promise();
            if (promise.exception) {
                std::rethrow_exception(promise.exception);
            }
            return std::move(*promise.value);
        }
    };

    auto operator co_await() noexcept {
        return awaiter{coro_};
    }

    struct promise_type {
        std::optional<T> value;
        std::exception_ptr exception;
        std::coroutine_handle<> continuation = std::noop_coroutine();

        task get_return_object() noexcept {
            return task{handle_type::from_promise(*this)};
        }

        std::suspend_always initial_suspend() noexcept {
            return {};
        }

        auto final_suspend() noexcept {
            struct final_awaiter {
                bool await_ready() const noexcept { return false; }

                std::coroutine_handle<> await_suspend(handle_type h) noexcept {
                    return h.promise().continuation;
                }

                void await_resume() const noexcept {}
            };
            return final_awaiter{};
        }

        void unhandled_exception() noexcept {
            exception = std::current_exception();
        }

        template<typename U>
        void return_value(U&& v) noexcept(std::is_nothrow_constructible_v<T, U&&>) {
            value.emplace(std::forward<U>(v));
        }
    };

private:
    handle_type coro_;
};

template<>
class task<void> {
public:
    struct promise_type;
    using handle_type = std::coroutine_handle<promise_type>;

    task() noexcept = default;
    explicit task(handle_type h) : coro_(h) {}
    task(task&& other) noexcept : coro_(std::exchange(other.coro_, {})) {}
    task(const task&) = delete;

    ~task() {
        if (coro_) coro_.destroy();
    }

    task& operator=(task&& other) noexcept {
        if (this != &other) {
            if (coro_) coro_.destroy();
            coro_ = std::exchange(other.coro_, {});
        }
        return *this;
    }

    bool valid() const noexcept { return static_cast<bool>(coro_); }
    bool done() const noexcept { return !coro_ || coro_.done(); }

    void start() {
        if (coro_) coro_.resume();
    }

    struct awaiter {
        handle_type coro_;

        bool await_ready() const noexcept {
            return !coro_ || coro_.done();
        }

        std::coroutine_handle<> await_suspend(std::coroutine_handle<> awaiting) noexcept {
            coro_.promise().continuation = awaiting;
            return coro_;
        }

        void await_resume() {
            auto& promise = coro_.promise();
            if (promise.exception) {
                std::rethrow_exception(promise.exception);
            }
        }
    };

    auto operator co_await() noexcept {
        return awaiter{coro_};
    }

    struct promise_type {
        std::exception_ptr exception;
        std::coroutine_handle<> continuation = std::noop_coroutine();

        task get_return_object() noexcept {
            return task{handle_type::from_promise(*this)};
        }

        std::suspend_always initial_suspend() noexcept {
            return {};
        }

        auto final_suspend() noexcept {
            struct final_awaiter {
                bool await_ready() const noexcept { return false; }

                std::coroutine_handle<> await_suspend(handle_type h) noexcept {
                    return h.promise().continuation;
                }

                void await_resume() const noexcept {}
            };
            return final_awaiter{};
        }

        void return_void() noexcept {}

        void unhandled_exception() noexcept {
            exception = std::current_exception();
        }
    };

private:
    handle_type coro_;
};

// ============================================================
// 4. Fire-and-forget helper
// ============================================================

class detached_task {
public:
    struct promise_type {
        detached_task get_return_object() noexcept { return {}; }
        std::suspend_never initial_suspend() noexcept { return {}; }

        struct final_awaiter {
            bool await_ready() const noexcept { return false; }
            void await_suspend(std::coroutine_handle<promise_type> h) noexcept {
                h.destroy();
            }
            void await_resume() const noexcept {}
        };

        auto final_suspend() noexcept { return final_awaiter{}; }
        void return_void() noexcept {}

        void unhandled_exception() noexcept {
            try {
                throw;
            } catch (const std::exception& e) {
                std::cerr << "Unhandled exception in detached_task: " << e.what() << "\n";
            } catch (...) {
                std::cerr << "Unhandled unknown exception in detached_task\n";
            }
        }
    };
};

// ============================================================
// 5. Awaitables
// ============================================================

struct sleep_awaitable {
    EventLoop& loop;
    std::chrono::steady_clock::duration dur;

    bool await_ready() const noexcept {
        return dur.count() <= 0;
    }

    void await_suspend(std::coroutine_handle<> h) const {
        loop.schedule_at(EventLoop::Clock::now() + dur, [h]() mutable {
            h.resume();
        });
    }

    void await_resume() const noexcept {}
};

inline sleep_awaitable sleep_for(EventLoop& loop, std::chrono::steady_clock::duration dur) {
    return sleep_awaitable{loop, dur};
}

struct resume_on_thread_pool_awaitable {
    ThreadPool& pool;

    bool await_ready() const noexcept { return false; }

    void await_suspend(std::coroutine_handle<> h) const {
        pool.enqueue([h]() mutable {
            h.resume();
        });
    }

    void await_resume() const noexcept {}
};

inline resume_on_thread_pool_awaitable resume_on(ThreadPool& pool) {
    return resume_on_thread_pool_awaitable{pool};
}

struct resume_on_event_loop_awaitable {
    EventLoop& loop;

    bool await_ready() const noexcept { return false; }

    void await_suspend(std::coroutine_handle<> h) const {
        loop.post([h]() mutable {
            h.resume();
        });
    }

    void await_resume() const noexcept {}
};

inline resume_on_event_loop_awaitable resume_on(EventLoop& loop) {
    return resume_on_event_loop_awaitable{loop};
}

// ============================================================
// 6. async_value<T>: a tiny one-shot async result source
// ============================================================

template<typename T>
class async_value {
public:
    async_value() = default;

    void set(T value) {
        std::coroutine_handle<> waiter;
        {
            std::lock_guard lock(mtx_);
            if (ready_) {
                throw std::logic_error("async_value already set");
            }
            value_ = std::move(value);
            ready_ = true;
            waiter = waiter_;
        }
        if (waiter) {
            waiter.resume();
        }
    }

    struct awaiter {
        async_value& owner;

        bool await_ready() const noexcept {
            std::lock_guard lock(owner.mtx_);
            return owner.ready_;
        }

        bool await_suspend(std::coroutine_handle<> h) {
            std::lock_guard lock(owner.mtx_);
            if (owner.ready_) {
                return false;
            }
            owner.waiter_ = h;
            return true;
        }

        T await_resume() {
            std::lock_guard lock(owner.mtx_);
            return std::move(*owner.value_);
        }
    };

    auto operator co_await() {
        return awaiter{*this};
    }

private:
    std::mutex mtx_;
    bool ready_ = false;
    std::optional<T> value_;
    std::coroutine_handle<> waiter_ = {};
};

// ============================================================
// 7. Mock session - simulates async network I/O
// ============================================================

class Session {
public:
    explicit Session(std::vector<std::string> incoming)
        : incoming_(std::move(incoming)) {}

    task<std::optional<std::string>> async_read_request(EventLoop& loop) {
        if (read_index_ >= incoming_.size()) {
            co_await sleep_for(loop, 100ms);
            co_return std::nullopt;
        }

        auto result_slot = std::make_shared<async_value<std::optional<std::string>>>();
        auto delay = 150ms;

        auto msg = incoming_[read_index_++];
        loop.schedule_at(EventLoop::Clock::now() + delay, [result_slot, msg]() mutable {
            std::cout << "[event-loop] read completed: " << msg << "\n";
            result_slot->set(std::make_optional(msg));
        });

        co_return co_await *result_slot;
    }

    task<void> async_write_response(EventLoop& loop, const std::string& response) {
        auto done_slot = std::make_shared<async_value<int>>();
        loop.schedule_at(EventLoop::Clock::now() + 120ms, [done_slot, response]() mutable {
            std::cout << "[event-loop] write completed: " << response << "\n";
            done_slot->set(0);
        });

        (void)co_await *done_slot;
    }

private:
    std::vector<std::string> incoming_;
    std::size_t read_index_ = 0;
};

// ============================================================
// 8. "Heavy" processing
// ============================================================

std::string process_request(const std::string& req) {
    std::cout << "[worker] processing request: " << req << "\n";
    std::this_thread::sleep_for(300ms);
    return "response(" + req + ")";
}

// ============================================================
// 9. Real coroutine workflow
// ============================================================

task<void> handle_session(Session& s, EventLoop& loop, ThreadPool& pool) {
    while (true) {
        auto req = co_await s.async_read_request(loop);
        if (!req) {
            std::cout << "[session] client disconnected\n";
            co_return;
        }

        std::cout << "[session] got request: " << *req << "\n";

        // artificial delay / timeout-like wait
        co_await sleep_for(loop, 200ms);

        // move heavy work off the event loop thread
        co_await resume_on(pool);
        auto resp = process_request(*req);

        // switch back to event loop thread for "I/O"
        co_await resume_on(loop);
        co_await s.async_write_response(loop, resp);
    }
}

// ============================================================
// 10. Root coroutine to stop loop when done
// ============================================================

detached_task run_demo(EventLoop& loop, ThreadPool& pool) {
    try {
        Session s({ "alpha", "beta", "gamma" });
        co_await handle_session(s, loop, pool);
    } catch (const std::exception& e) {
        std::cerr << "run_demo exception: " << e.what() << "\n";
    }

    loop.stop();
    co_return;
}

// ============================================================
// 11. main
// ============================================================

int main() {
    EventLoop loop;
    ThreadPool pool(2);

    run_demo(loop, pool);
    loop.run();

    std::cout << "event loop stopped\n";
    return 0;
}