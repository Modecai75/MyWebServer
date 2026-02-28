#include "log.h"

#include <pthread.h>
#include <cstdarg>
#include <chrono>
#include <filesystem>
#include <format>
#include <string>

Log::Log() {
    m_count = 0;
    m_is_async = false;
}

Log::~Log() {
    if (m_fp != nullptr) {
        fclose(m_fp);
    }
}

/*
 * 1.file_name 将日志文件名自动加上日期戳，到达单文件最大行数后，新增编号
 * 2.log_switcher 日志开关 0 - 关 1 - 开
 * 3.log_buf_size 日志缓冲区大小
 * 4.split_lines 日志单文件最大行数
 * 5.max_queue_size 日志阻塞队列最大长度,异步需要设置，同步不需要设置
 */
bool Log::init(std::string file_name, int log_switcher, int log_buf_size,
               int split_lines, int max_queue_size) {
    // 如果设置了max_queue_size,则设置为异步
    if (max_queue_size >= 1) {
        m_is_async = true;
        m_log_queue = new block_queue<std::string>(max_queue_size);
        pthread_t tid;
        // flush_log_thread为回调函数,这里表示创建线程异步写日志
        pthread_create(&tid, nullptr, flush_log_thread, nullptr);
    }

    m_log_switcher = log_switcher;
    m_log_buf_size = log_buf_size;
    m_buf.str().reserve(m_log_buf_size);
    m_buf.str("");
    m_split_lines = split_lines;

    auto now = std::chrono::system_clock::now();
    auto local_now = std::chrono::zoned_time{std::chrono::current_zone(), now};
    auto current_date = std::format("{0:%Y-%m-%d}", local_now);
    auto current_time = std::format("{0:%H:%M:%S}", local_now);

    dir_name = std::filesystem::path(file_name).parent_path();
    log_name = std::filesystem::path(file_name).filename();
    auto log_name_with_date = current_date + log_name.string();
    std::filesystem::path log_full_name{dir_name / log_name_with_date};

    m_today = current_date;

    m_fp = fopen(log_full_name.c_str(), "a");
    if (m_fp == nullptr) {
        return false;
    }

    return true;
}

void Log::write_log(int level, const std::string format, ...)
{
    auto now = std::chrono::system_clock::now();
    auto local_now = std::chrono::zoned_time{std::chrono::current_zone(), now};
    auto current_date = std::format("{0:%Y-%m-%d}", local_now);
    auto current_time = std::format("{0:%H:%M:%S}", local_now);
    std::string log_level[4] = {"debug", "info", "warn", "erro"};
    // 写入一个log，对m_count++, m_split_lines最大行数
    m_mutex.lock();
    m_count++;

    if (m_today != current_date ||
        m_count % m_split_lines == 0)  // 日期变更或者到了单文件最大行数，重新打开文件，写入
    {
        fflush(m_fp);
        fclose(m_fp);
        auto log_name_with_date = current_date + log_name.string();
        if (m_today != current_date) {
            m_today = current_date;
            m_count = 0;
        } else {
            log_name_with_date = std::format("%s.%lld", log_name_with_date, m_count / m_split_lines);
        }
        m_fp = fopen(log_name_with_date.c_str(), "a");
    }

    m_mutex.unlock();

    va_list valst;
    va_start(valst, format);

    std::string log_str;
    m_mutex.lock();

    // 写入的具体时间内容格式
    // 使用chrono 获取精确时间
    now = std::chrono::system_clock::now();
    local_now = std::chrono::zoned_time{std::chrono::current_zone(), now};
    m_buf << std::format("{:%Y-%m-%d %H:%M:%S.3} ", local_now) << log_level[level];
    m_buf << std::vformat(format, std::make_format_args(valst));
    log_str = m_buf.str();

    m_mutex.unlock();

    if (m_is_async && !m_log_queue->full()) {
        m_log_queue->push(log_str);
    } else {
        m_mutex.lock();
        fputs(log_str.c_str(), m_fp);
        m_mutex.unlock();
    }

    va_end(valst);
}

void Log::flush() {
    m_mutex.lock();
    // 强制刷新写入流缓冲区
    fflush(m_fp);
    m_mutex.unlock();
}
