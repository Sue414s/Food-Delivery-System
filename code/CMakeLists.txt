cmake_minimum_required(VERSION 3.21)
project(FoodDelivery LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Sql Widgets Test)

add_library(fooddelivery_core STATIC
    core/DatabaseManager.cpp
    core/DatabaseManager.h
    core/Entities.h
    core/Security.h
    services/AuthService.cpp
    services/AuthService.h
    services/StoreService.cpp
    services/StoreService.h
    services/MenuService.cpp
    services/MenuService.h
    services/CartService.cpp
    services/CartService.h
    services/OrderService.cpp
    services/OrderService.h
    services/DeliveryService.cpp
    services/DeliveryService.h
    services/RefundService.cpp
    services/RefundService.h
    services/StatsService.cpp
    services/StatsService.h
    services/LogService.cpp
    services/LogService.h
)

target_include_directories(fooddelivery_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(fooddelivery_core PUBLIC Qt6::Core Qt6::Sql)

if(WIN32)
    target_compile_options(fooddelivery_core PRIVATE -Wall -Wextra)
endif()

add_executable(FoodDelivery
    main.cpp
    ui/LoginDialog.cpp
    ui/LoginDialog.h
    ui/CustomerWindow.cpp
    ui/CustomerWindow.h
    ui/MerchantWindow.cpp
    ui/MerchantWindow.h
    ui/RiderWindow.cpp
    ui/RiderWindow.h
    ui/AdminWindow.cpp
    ui/AdminWindow.h
    ui/UiHelpers.h
    ui/Style.h
)
target_link_libraries(FoodDelivery PRIVATE fooddelivery_core Qt6::Widgets)

add_executable(CoreTests tests/test_core.cpp)
target_link_libraries(CoreTests PRIVATE fooddelivery_core Qt6::Test)

add_executable(ServiceTests tests/test_services.cpp)
target_link_libraries(ServiceTests PRIVATE fooddelivery_core Qt6::Test)

add_executable(UiTests
    tests/test_ui.cpp
    ui/CustomerWindow.cpp
    ui/MerchantWindow.cpp
    ui/RiderWindow.cpp
    ui/AdminWindow.cpp
)
target_link_libraries(UiTests PRIVATE fooddelivery_core Qt6::Widgets Qt6::Test)
target_include_directories(UiTests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

enable_testing()
add_test(NAME core_tests COMMAND CoreTests)
add_test(NAME service_tests COMMAND ServiceTests)
add_test(NAME ui_tests COMMAND UiTests)
