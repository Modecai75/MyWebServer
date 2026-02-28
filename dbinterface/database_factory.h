#ifndef DATABASE_FACTORY_H
#define DATABASE_FACTORY_H

#include <memory>
#include "database_interface.h"

enum class DatabaseType {
    POSTGRESQL,
    MYSQL
};

class DatabaseFactory {
public:
    static std::unique_ptr<DatabaseInterface> createDatabase(DatabaseType type);
};

#endif // DATABASE_FACTORY_H