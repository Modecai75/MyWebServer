cmake_minimum_required(VERSION 3.23)
project(tinywebserver)

set(CMAKE_CXX_STANDARD 20)

# 添加所有必要的源文件
add_executable(tinywebserver
    main.cpp
    webserver.cpp
    config.cpp
    http/http_conn.cpp
    log/log.cpp
    dbinterface/database_factory.cpp
    dbinterface/postgresql_impl.cpp
    timer/lst_timer.cpp
)

# 链接必要的库
target_link_libraries(tinywebserver pthread pq)
