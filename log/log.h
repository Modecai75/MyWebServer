#ifndef LOG_H
#define LOG_H

#include <stdio.h>
#include <filesystem>
#include <string>

#include "block_queue.h"

class Log {
public:
    // C++11以后,使用局部变量懒汉不用加锁
    static Log* get_instance() {
        static Log instance;
        return &instance;
    }

    static void* flush_log_thread(void* args) {
        Log::get_instance()->async_write_log();
        return nullptr;
    }
    // 可选择的参数有日志文件、日志缓冲区大小、最大行数以及最长日志条队列
    bool init(std::string file_name, int log_switcher,
              int log_buf_size = 8192, int split_lines = 5000000,
              int max_queue_size = 0);

    void write_log(int level, const std::string format, ...);
    void flush();
    Log();
    Log(const Log& log) = delete;
    Log& operator=(const Log& log) = delete;
    virtual ~Log();

private:
    void* async_write_log() {
        std::string single_log;
        // 从阻塞队列中取出一个日志string，写入文件
        while (m_log_queue->pop(single_log)) {
            m_mutex.lock();
            fputs(single_log.c_str(), m_fp);
            m_mutex.unlock();
        }
        return nullptr;
    }

private:
    std::filesystem::path dir_name;  // 路径名
    std::filesystem::path log_name;  // log文件名
    int m_split_lines;     // 日志最大行数
    int m_log_buf_size;    // 日志缓冲区大小
    long long m_count;     // 日志行数记录
    std::string m_today;           // 因为按天分类,记录当前时间是那一天
    FILE* m_fp;            // 打开log的文件指针
    std::ostringstream m_buf;
    block_queue<std::string>* m_log_queue;  // 阻塞队列
    bool m_is_async;                        // 是否同步标志位
    locker m_mutex;
    int m_log_switcher;  // 日志开关
};

#define LOG_DEBUG(format, ...)                                    \
    {                                                             \
        Log::get_instance()->write_log(0, format, ##__VA_ARGS__); \
        Log::get_instance()->flush();                             \
    }
#define LOG_INFO(format, ...)                                     \
    {                                                             \
        Log::get_instance()->write_log(1, format, ##__VA_ARGS__); \
        Log::get_instance()->flush();                             \
    }
#define LOG_WARN(format, ...)                                     \
    {                                                             \
        Log::get_instance()->write_log(2, format, ##__VA_ARGS__); \
        Log::get_instance()->flush();                             \
    }
#define LOG_ERROR(format, ...)                                    \
    {                                                             \
        Log::get_instance()->write_log(3, format, ##__VA_ARGS__); \
        Log::get_instance()->flush();                             \
    }

#endif
