# Additional clean files
cmake_minimum_required(VERSION 3.16)

if("${CONFIG}" STREQUAL "" OR "${CONFIG}" STREQUAL "Release")
  file(REMOVE_RECURSE
  "CMakeFiles\\SmartCampusLostAndFound_autogen.dir\\AutogenUsed.txt"
  "CMakeFiles\\SmartCampusLostAndFound_autogen.dir\\ParseCache.txt"
  "CMakeFiles\\SmartCampusTests_autogen.dir\\AutogenUsed.txt"
  "CMakeFiles\\SmartCampusTests_autogen.dir\\ParseCache.txt"
  "SmartCampusLostAndFound_autogen"
  "SmartCampusTests_autogen"
  )
endif()
