#include "database_factory.h"
#include "postgresql_impl.h"

std::unique_ptr<DatabaseInterface> DatabaseFactory::createDatabase(DatabaseType type) {
    switch (type) {
        case DatabaseType::POSTGRESQL:
            return std::make_unique<PostgreSQLImpl>();
        case DatabaseType::MYSQL:
            // 返回 MySQL 实现实例
            return nullptr; // 示例未实现
        default:
            return nullptr;
    }
}