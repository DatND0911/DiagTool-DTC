# Additional clean files
cmake_minimum_required(VERSION 3.16)

if("${CONFIG}" STREQUAL "" OR "${CONFIG}" STREQUAL "Debug")
  file(REMOVE_RECURSE
  "CMakeFiles\\DiagTool_autogen.dir\\AutogenUsed.txt"
  "CMakeFiles\\DiagTool_autogen.dir\\ParseCache.txt"
  "DiagTool_autogen"
  )
endif()
