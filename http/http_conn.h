#ifndef HTTPCONNECTION_H
#define HTTPCONNECTION_H
#include <netinet/in.h>
#include <sys/stat.h>
#include <sys/uio.h>

#include <map>
#include <memory>

#include "../dbinterface/database_interface.h"

class http_conn
{
public:
    static constexpr int FILENAME_LEN = 200;
    static constexpr int READ_BUFFER_SIZE = 2048;
    static constexpr int WRITE_BUFFER_SIZE = 1024;
    enum METHOD
    {
        GET = 0,
        POST,
        HEAD,
        PUT,
        DELETE,
        TRACE,
        OPTIONS,
        CONNECT,
        PATH
    };
    enum CHECK_STATE
    {
        CHECK_STATE_REQUESTLINE = 0,
        CHECK_STATE_HEADER,
        CHECK_STATE_CONTENT
    };
    enum HTTP_CODE
    {
        NO_REQUEST,
        GET_REQUEST,
        BAD_REQUEST,
        NO_RESOURCE,
        FORBIDDEN_REQUEST,
        FILE_REQUEST,
        INTERNAL_ERROR,
        CLOSED_CONNECTION
    };
    enum LINE_STATUS
    {
        LINE_OK = 0,
        LINE_BAD,
        LINE_OPEN
    };

public:
    http_conn() = default;  // 使用默认构造函数
    ~http_conn() = default;

public:
    void init(int sockfd, const sockaddr_in &addr, char *, int, int, std::string user, std::string passwd, std::string sqlname);
    void close_conn(bool real_close = true);
    void process();
    bool read_once();
    bool write();
    sockaddr_in *get_address()
    {
        return &m_address;
    }
    void init_db_result(DatabaseInterface *connPool);  // 修改参数类型
    int timer_flag{0};      // 显式初始化
    int improv{0};          // 显式初始化

private:
    void init();
    HTTP_CODE process_read();
    bool process_write(HTTP_CODE ret);
    HTTP_CODE parse_request_line(char *text);
    HTTP_CODE parse_headers(char *text);
    HTTP_CODE parse_content(char *text);
    HTTP_CODE do_request();
    char *get_line() { return m_read_buf + m_start_line; };
    LINE_STATUS parse_line();
    void unmap();
    bool add_response(const char *format, ...);
    bool add_content(const char *content);
    bool add_status_line(int status, const char *title);
    bool add_headers(int content_length);
    bool add_content_type();
    bool add_content_length(int content_length);
    bool add_linger();
    bool add_blank_line();

public:
    static int m_epollfd;
    static int m_user_count;
    DatabaseInterface* m_connPool{nullptr};  // 修改类型并初始化
    int m_state{0};  // 显式初始化

private:
    // 显式初始化所有成员变量
    int m_sockfd{-1};
    sockaddr_in m_address{};
    char m_read_buf[READ_BUFFER_SIZE]{};
    long m_read_idx{0};
    long m_checked_idx{0};
    int m_start_line{0};
    char m_write_buf[WRITE_BUFFER_SIZE]{};
    int m_write_idx{0};
    CHECK_STATE m_check_state{CHECK_STATE_REQUESTLINE};
    METHOD m_method{GET};
    char m_real_file[FILENAME_LEN]{};
    char *m_url{nullptr};
    char *m_version{nullptr};
    char *m_host{nullptr};
    long m_content_length{0};
    bool m_linger{false};
    char *m_file_address{nullptr};
    struct stat m_file_stat{};
    struct iovec m_iv[2]{};
    int m_iv_count{0};
    int cgi{0};
    char *m_string{nullptr};
    int bytes_to_send{0};
    int bytes_have_send{0};
    char *doc_root{nullptr};

    std::map<std::string, std::string> m_users;
    int m_TRIGMode{0};
    int m_close_log{0};

    char sql_user[100]{};
    char sql_passwd[100]{};
    char sql_name[100]{};
};

#endif
