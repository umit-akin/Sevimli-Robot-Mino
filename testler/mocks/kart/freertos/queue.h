#pragma once
#include <deque>
#include <string>
#include <string.h>
struct QueueMock{std::deque<std::string> q;size_t n,size;};
typedef QueueMock* QueueHandle_t;
inline QueueHandle_t xQueueCreate(int n,size_t s){return new QueueMock{{},size_t(n),s};}
inline int xQueueSend(QueueHandle_t q,const void* d,int){if(q->q.size()>=q->n)return 0;q->q.emplace_back(static_cast<const char*>(d),q->size);return 1;}
inline int xQueueReceive(QueueHandle_t q,void* d,int){if(q->q.empty())return 0;memcpy(d,q->q.front().data(),q->size);q->q.pop_front();return 1;}