add_executable(test_csv_loader test_csv_loader.cpp)
target_link_libraries(test_csv_loader PRIVATE dp_core)
add_test(NAME test_csv_loader COMMAND test_csv_loader)

add_executable(test_query_parser test_query_parser.cpp)
target_link_libraries(test_query_parser PRIVATE dp_core)
add_test(NAME test_query_parser COMMAND test_query_parser)

add_executable(test_mechanisms test_mechanisms.cpp)
target_link_libraries(test_mechanisms PRIVATE dp_core)
add_test(NAME test_mechanisms COMMAND test_mechanisms)

add_executable(test_budget_accountant test_budget_accountant.cpp)
target_link_libraries(test_budget_accountant PRIVATE dp_core)
add_test(NAME test_budget_accountant COMMAND test_budget_accountant)

add_executable(test_integration_pipeline test_integration_pipeline.cpp)
target_link_libraries(test_integration_pipeline PRIVATE dp_core)
add_test(NAME test_integration_pipeline COMMAND test_integration_pipeline)
