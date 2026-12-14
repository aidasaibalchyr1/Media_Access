cmake_minimum_required(VERSION 3.16)
project(MediaAccess LANGUAGES CXX)

find_package(PostgreSQL REQUIRED)
find_package(OpenSSL 3 REQUIRED COMPONENTS Crypto)
find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(MediaAccess WIN32
    src/gui/main.cpp
    src/gui/mainwindow.cpp
    src/gui/mainwindow.h
    src/access/access.h
    src/access/account.h
    src/catalog/catalogqueries.h
    src/common/errors.h
    src/record/mediacard.h
    src/storage/catalogdb.h
    src/storage/crypto.h
    src/storage/database.h
    src/storage/selectionfile.h
    src/storage/reportfile.h
    src/record/mediacard.cpp
    src/access/access.cpp
    src/access/account.cpp
    src/catalog/catalogqueries.cpp
    src/storage/database.cpp
    src/storage/catalogdb.cpp
    src/storage/crypto.cpp
    src/storage/selectionfile.cpp
    src/storage/reportfile.cpp
)
target_compile_features(MediaAccess PRIVATE cxx_std_17)
target_include_directories(MediaAccess PRIVATE
    src/access src/catalog src/common src/record src/storage
)
target_link_libraries(MediaAccess PRIVATE Qt6::Widgets PostgreSQL::PostgreSQL OpenSSL::Crypto)

file(GLOB query_files CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/db/queries/*.sql")
qt6_add_resources(MediaAccess "sql_queries"
    PREFIX "/sql"
    BASE "${CMAKE_CURRENT_SOURCE_DIR}/db/queries"
    FILES ${query_files}
)

if(MSVC)
    target_compile_options(MediaAccess PRIVATE /utf-8)
endif()
