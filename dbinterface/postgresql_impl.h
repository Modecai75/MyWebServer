#ifndef POSTGRESQL_IMPL_H
#define POSTGRESQL_IMPL_H

#include <libpq-fe.h>

#include <list>

#include "../lock/locker.h"
#include "database_interface.h"

class PostgreSQLImpl : public DatabaseInterface {
public:
    PostgreSQLImpl();
    ~PostgreSQLImpl();

    bool init(const std::string& host, const std::string& user,
              const std::string& password, const std::string& dbname, int port,
              int max_connections) override;

    void* getConnection() override;
    void releaseConnection(void* conn) override;
    bool executeQuery(const std::string& query,
                      std::vector<std::vector<std::string>>& result) override;
    void destroyPool() override;

private:
    std::list<PGconn*> connList;
    locker lock;
    sem reserve;
    int m_FreeConn;
    int m_CurConn;
};

#endif  // POSTGRESQL_IMPL_H