#ifndef DATABASE_INTERFACE_H
#define DATABASE_INTERFACE_H

#include <string>
#include <vector>

class DatabaseInterface {
public:
    virtual ~DatabaseInterface() = default;

    // 初始化数据库连接
    virtual bool init(const std::string& host, const std::string& user,
                      const std::string& password, const std::string& dbname,
                      int port, int max_connections) = 0;

    // 获取数据库连接
    virtual void* getConnection() = 0;

    // 释放数据库连接
    virtual void releaseConnection(void* conn) = 0;

    // 执行查询语句
    virtual bool executeQuery(const std::string& query, std::vector<std::vector<std::string>>& result) = 0;

    // 销毁连接池
    virtual void destroyPool() = 0;
};

#endif // DATABASE_INTERFACE_H