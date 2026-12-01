#include <iostream>
#include <pthread.h>
#include <unistd.h>
#include <cstdlib>

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t cond = PTHREAD_COND_INITIALIZER;


bool ready = false;

struct EventData {
    int id;
    std::string message;
};
EventData* shared_event = nullptr;


void* producer(void* arg) {
    for (int i = 0; i < 5; ++i) {
        sleep(1); 

       
        pthread_mutex_lock(&mutex);

       
        shared_event = new EventData{i, "Событие " + std::to_string(i)};
        ready = true;
        std::cout << "[Поставщик] Отправил: " << shared_event->message << std::endl;

        
        pthread_cond_signal(&cond);

       
        pthread_mutex_unlock(&mutex);
    }
    return nullptr;
}


void* consumer(void* arg) {
    for (int i = 0; i < 5; ++i) {
        
        pthread_mutex_lock(&mutex);

        
        while (!ready) {
            pthread_cond_wait(&cond, &mutex);
        }

        
        std::cout << "[Потребитель] Обработал: " << shared_event->message << std::endl;
        delete shared_event;
        shared_event = nullptr;

        ready = false;

        pthread_mutex_unlock(&mutex);
    }
    return nullptr;
}

int main() {
    pthread_t prod_thread, cons_thread;

    pthread_create(&prod_thread, nullptr, producer, nullptr);
    pthread_create(&cons_thread, nullptr, consumer, nullptr);

    pthread_join(prod_thread, nullptr);
    pthread_join(cons_thread, nullptr);

    pthread_mutex_destroy(&mutex);
    pthread_cond_destroy(&cond);
    return 0;
}