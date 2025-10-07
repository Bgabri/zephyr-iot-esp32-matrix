
function(embed_web_resources RESOURCE_DIR)
  foreach(web_resource IN LISTS ARGN)
    generate_inc_file_for_target(
      app
      ${RESOURCE_DIR}/${web_resource}
      ${ZEPHYR_BINARY_DIR}/include/generated/${web_resource}.gz.inc
      --gzip
    )
  endforeach()
endfunction()
