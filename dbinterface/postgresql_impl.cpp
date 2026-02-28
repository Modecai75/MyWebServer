#include "../log/log.h"
#include "postgresql_impl.h"
#include <sstream>  // 添加sstream头文件


PostgreSQLImpl::PostgreSQLImpl() : m_FreeConn(0), m_CurConn(0) {}

PostgreSQLImpl::~PostgreSQLImpl() { PostgreSQLImpl::destroyPool(); }

bool PostgreSQLImpl::init(const std::string& host, const std::string& user,
                          const std::string& password,
                          const std::string& dbname, int port,
                          int max_connections) {
    for (int i = 0; i < max_connections; ++i) {
        // 使用 stringstream 构建连接字符串
        std::stringstream conninfo_ss;
        conninfo_ss << "host=" << host
                    << " user=" << user
                    << " password=" << password
                    << " dbname=" << dbname;
        std::string conninfo = conninfo_ss.str();

        PGconn* conn = PQconnectdb(conninfo.c_str());
        if (PQstatus(conn) != CONNECTION_OK) {
            LOG_ERROR("PostgreSQL connection failed: %s", PQerrorMessage(conn));
            PQfinish(conn);
            return false;
        }
        connList.push_back(conn);
        ++m_FreeConn;
    }
    reserve = sem(m_FreeConn); //空闲连接数量用信号灯同步。
    return true;
}

void* PostgreSQLImpl::getConnection() {
    if (connList.empty()) return nullptr;

    // 从连接池里取一个可用连接
    reserve.wait();
    lock.lock();
    PGconn* conn = connList.front();
    connList.pop_front();
    --m_FreeConn;
    ++m_CurConn;
    lock.unlock();
    return conn;
}

void PostgreSQLImpl::releaseConnection(void* conn) {
    if (!conn) return;

    lock.lock();
    connList.push_back(static_cast<PGconn*>(conn));
    ++m_FreeConn;
    --m_CurConn;
    lock.unlock();
    reserve.post();
}

bool PostgreSQLImpl::executeQuery(
    const std::string& query, std::vector<std::vector<std::string>>& result) {
    auto conn = static_cast<PGconn*>(getConnection());
    if (!conn) return false;

    PGresult* res = PQexec(conn, query.c_str());
    if (PQresultStatus(res) != PGRES_TUPLES_OK) {
        LOG_ERROR("PostgreSQL query failed: %s", PQerrorMessage(conn));
        PQclear(res);
        releaseConnection(conn);
        return false;
    }

    int rows = PQntuples(res);
    int cols = PQnfields(res);
    for (int i = 0; i < rows; ++i) {
        std::vector<std::string> row;
        for (int j = 0; j < cols; ++j) {
            row.emplace_back(PQgetvalue(res, i, j));
        }
        result.push_back(row);
    }

    PQclear(res);
    releaseConnection(conn);
    return true;
}

void PostgreSQLImpl::destroyPool() {
    lock.lock();
    for (auto conn : connList) {
        PQfinish(conn);
    }
    connList.clear();
    m_FreeConn = 0;
    m_CurConn = 0;
    lock.unlock();
}