function(blp_add_test NAME)
  add_executable(${NAME} ${NAME}.cc)
  target_link_libraries(${NAME} PRIVATE blp)
  add_test(NAME ${NAME} COMMAND ${NAME})
endfunction()

blp_add_test(test_layout_unit)
blp_add_test(test_layout_unit_oracle)
