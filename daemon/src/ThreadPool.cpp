#include <thread>

#include "ThreadPool.hpp"

ThreadPool::ThreadPool(size_t num_threads) : stop_(false) {
    for (size_t i = 0; i < num_threads; i++) {
        // emplace_back instancia um novo elemento e coloca o no fim.
        workers_.emplace_back([this] { // O [this] nao sao parametros da funçao lambda, é o que pode ser usado dentro da funçao, neste caso a instancia de ThreadPool, com todos os seus metodos e campos.
            worker_thread_loop();
        });
    }
}

ThreadPool::~ThreadPool() {
    {
        std::lock_guard<std::mutex> lock(queue_mutex_);
        stop_ = true;
    }

    condition_.notify_all();

    for (auto& worker : workers_)
    {
        worker.join(); // espera que a thread termine.
    }
}

void ThreadPool::worker_thread_loop() { // unique_lock
    while (true)
    {
        std::function<void()> task;
        {
            std::unique_lock<std::mutex> lock(queue_mutex_);
            condition_.wait(lock, [this] {
                return stop_ || !tasks_.empty();
            });
            if (stop_ && tasks_.empty())
            {
                return;
            }
            task = std::move(tasks_.front()); // nao precisa de ser move, mas como vou remover da fila, é melhor mover do que estar a criar uma copia só para apagar a que está na fila.
            tasks_.pop();
        }
        task();
    }
}