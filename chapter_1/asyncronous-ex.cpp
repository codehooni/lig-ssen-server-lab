#include <chrono>
#include <condition_variable>
#include <functional>
#include <iostream>
#include <mutex>
#include <queue>
#include <thread>

using namespace std;

queue<function<void()>> q;
mutex m;
condition_variable cv;
bool running = true;

void post(function<void()> job) {
    { lock_guard<mutex> lk(m); q.push(move(job)); }
    cv.notify_one();
}

int main() {
    thread io;

    post([&] {
        cout << "1. 요청 시작\n";
        io = thread([] { // 느린 작업은 다른 스레드가
            this_thread::sleep_for(chrono::seconds(1));
            post([] {    // 끝나면 뒷부분을 push
                cout << "3. 결과 처리\n";
                running = false;
            });
        });
    });                  // 기다리지 않고 바로 return
    post([] { cout << "2. 다른 일\n"; });

    while (running) {    // 이벤트 루프
        function<void()> job;
        {
            unique_lock<mutex> lk(m);
            cv.wait(lk, [] { return !q.empty(); }); // 비었으면 잠
            job = move(q.front());
            q.pop();
        }
        job();
    }
    io.join();
}