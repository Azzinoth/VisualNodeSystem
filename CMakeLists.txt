cmake_minimum_required(VERSION 3.10)

set(BUILD_TYPE "Debug and Release" CACHE STRING "Choose Build type")
if(NOT CMAKE_BUILD_TYPE)
	set(CMAKE_BUILD_TYPE Debug)
endif()
set(CMAKE_CONFIGURATION_TYPES Debug Release)

# set the project name
project(Visual_Node_System_Tests LANGUAGES CXX)
# C++17 is the minimum, use -DCMAKE_CXX_STANDARD=20 to run the tests with C++20.
if(NOT DEFINED CMAKE_CXX_STANDARD)
	set(CMAKE_CXX_STANDARD 17)
endif()
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# set different compiler flags depending on build type
if(MSVC)
	set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} /MP")
	set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} /MP")
endif()

# Turn on the ability to create folders to organize projects (.vcproj)
# It creates "CMakePredefinedTargets" folder by default and adds CMake
# defined projects like INSTALL.vcproj and ZERO_CHECK.vcproj
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

# Force your path to Dear ImGui
set(DEAR_IMGUI_INCLUDE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/imgui CACHE PATH "Path to Dear ImGui directory." FORCE)

# Force to build standard nodes.
set(VISUAL_NODE_SYSTEM_BUILD_EXECUTION_FLOW_NODES ON CACHE BOOL "Build the Visual Node System with execution flow nodes module" FORCE)
add_compile_definitions(VISUAL_NODE_SYSTEM_BUILD_EXECUTION_FLOW_NODES)

set(USE_STATIC_RUNTIME ON CACHE BOOL "Use static runtime (/MT) instead of dynamic (/MD)")

if(MSVC)
	if(USE_STATIC_RUNTIME)
		set(VISUAL_NODE_SYSTEM_USE_STATIC_RUNTIME ON CACHE BOOL "Use static runtime (/MT) instead of dynamic (/MD) for VisualNodeSystem" FORCE)
		set(VISUAL_NODE_SYSTEM_GLFW_LIBRARY ${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/GLFW/lib/x64/glfw3_mt.lib CACHE PATH "Path to GLFW library." FORCE)

		set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} /MTd")
		set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} /MT")
	else()
		set(VISUAL_NODE_SYSTEM_USE_STATIC_RUNTIME OFF CACHE BOOL "Use static runtime (/MT) instead of dynamic (/MD) for VisualNodeSystem" FORCE)
		set(VISUAL_NODE_SYSTEM_GLFW_LIBRARY ${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/GLFW/lib/x64/glfw3.lib CACHE PATH "Path to GLFW library." FORCE)

		set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} /MDd")
		set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} /MD")
	endif()
elseif(EMSCRIPTEN)
	# Emscripten provides GLFW through -sUSE_GLFW=3.
	set(VISUAL_NODE_SYSTEM_GLFW_LIBRARY "" CACHE PATH "Path to GLFW library." FORCE)
	# TestTools catches exceptions, without exception support a throw would abort all tests.
	add_compile_options(-fwasm-exceptions)
elseif(APPLE)
	set(VISUAL_NODE_SYSTEM_GLFW_LIBRARY ${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/GLFW/lib/macOS/libglfw3.a CACHE PATH "Path to GLFW library." FORCE)
elseif(UNIX)
	set(VISUAL_NODE_SYSTEM_GLFW_LIBRARY ${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/GLFW/lib/Linux/libglfw3.a CACHE PATH "Path to GLFW library." FORCE)
endif()

if(NOT TARGET VisualNodeSystem)
	add_subdirectory(MasterBranchCode)
endif()

# *************** THIRD_PARTY ***************

file(GLOB imgui_SRC
	"ThirdParty/imgui/misc/cpp/imgui_stdlib.cpp"
	"ThirdParty/imgui/imgui.cpp"
	"ThirdParty/imgui/imgui_demo.cpp"
	"ThirdParty/imgui/imgui_draw.cpp"
	"ThirdParty/imgui/imgui_impl_glfw.cpp"
	"ThirdParty/imgui/imgui_impl_opengl3.cpp"
	"ThirdParty/imgui/imgui_tables.cpp"
	"ThirdParty/imgui/imgui_widgets.cpp"
)

# *************** THIRD_PARTY END ***************

file(GLOB CustomNodes_SRC
	"CustomNodes/CustomNode.h"
	"CustomNodes/CustomNode.cpp"
	"CustomNodes/CustomNode2.h"
	"CustomNodes/CustomNode2.cpp"
	"CustomNodes/CustomNode3.h"
	"CustomNodes/CustomNode3.cpp"
	"CustomNodes/CustomNode4.h"
	"CustomNodes/CustomNode4.cpp"
	"CustomNodes/CustomNode5.h"
	"CustomNodes/CustomNode5.cpp"
	"CustomNodes/CustomNodeStyleDemonstration.h"
	"CustomNodes/CustomNodeStyleDemonstration.cpp"
	"CustomNodes/BeginNode.h"
	"CustomNodes/BeginNode.cpp"
	"CustomNodes/EventCountingNode.h"
	"CustomNodes/EventCountingNode.cpp"
	"CustomNodes/DivergentCopyNode.h"
	"CustomNodes/DivergentCopyNode.cpp"
)

file(GLOB Basic_SRC
	"BasicTests/Basic.cpp"
	"BasicTests/Basic.h"
)

file(GLOB NodeArea_General_SRC
	"NodeAreaTests/GeneralTests/NodeAreaGeneralTests.cpp"
	"NodeAreaTests/GeneralTests/NodeAreaGeneralTests.h"
)

file(GLOB NodeArea_Load_SRC
	"NodeAreaTests/LoadTests/NodeAreaLoadTests.cpp"
	"NodeAreaTests/LoadTests/NodeAreaLoadTests.h"
)

file(GLOB NodeArea_EventSystem_SRC
	"NodeAreaTests/EventSystemTests/NodeAreaEventSystemTests.cpp"
	"NodeAreaTests/EventSystemTests/NodeAreaEventSystemTests.h"
	"NodeAreaTests/EventSystemTests/ExecutionEntryPointTests.cpp"
	"NodeAreaTests/EventSystemTests/ExecutionEntryPointTests.h"
)

file(GLOB NodeFactory_SRC
	"NodeFactoryTests/NodeFactoryTests.cpp"
	"NodeFactoryTests/NodeFactoryTests.h"
)

file(GLOB GroupComment_SRC
	"GroupCommentTests/GroupCommentTests.cpp"
	"GroupCommentTests/GroupCommentTests.h"
)

file(GLOB BoundaryNodes_SRC
	"BoundaryNodesTests/LinkNodeTests.cpp"
	"BoundaryNodesTests/LinkNodeTests.h"
	"BoundaryNodesTests/SubAreaNodeTests.cpp"
	"BoundaryNodesTests/SubAreaNodeTests.h"
)

file(GLOB ExecutionFlowNodes_SRC
	"ExecutionFlowNodesTests/ExecutionFlowNodesTests.cpp"
	"ExecutionFlowNodesTests/ExecutionFlowNodesTests.h"
)

file(GLOB NodeSystem_SRC
	"NodeSystemTests/NodeSystemTests.cpp"
	"NodeSystemTests/NodeSystemTests.h"
)

file(GLOB NodeSystem_Load_SRC
	"NodeSystemTests/LoadTests/NodeSystemLoadTests.cpp"
	"NodeSystemTests/LoadTests/NodeSystemLoadTests.h"
)

file(GLOB GUI_SRC
	"GUITests/GUITests.cpp"
	"GUITests/GUITests.h"
)

file(GLOB source_SRC
	"Core.h"
	"TestTools.cpp"
	"TestTools.h"
	"main.cpp"
)

if(MSVC)
	link_directories(${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/GLFW/lib/$(PlatformTarget))
	if(USE_STATIC_RUNTIME)
		link_directories(${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/googletest/lib/$(Configuration)/Static)
	else()
		link_directories(${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/googletest/lib/$(Configuration)/Dynamic)
	endif()
elseif(EMSCRIPTEN)
	link_directories(${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/googletest/lib/Emscripten)
elseif(APPLE)
	link_directories(${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/googletest/lib/macOS)
elseif(UNIX)
	link_directories(${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/googletest/lib/Linux)
endif()

# add the executable
add_executable(Visual_Node_System_Tests
			   ${source_SRC}
			   ${CustomNodes_SRC}
			   ${Basic_SRC}
			   ${NodeSystem_SRC}
			   ${NodeSystem_Load_SRC}
			   ${NodeArea_General_SRC}
			   ${NodeArea_Load_SRC}
			   ${NodeArea_EventSystem_SRC}
			   ${NodeFactory_SRC}
			   ${GroupComment_SRC}
			   ${BoundaryNodes_SRC}
			   ${ExecutionFlowNodes_SRC}
			   ${GUI_SRC}
			   # *************** THIRD_PARTY ***************
			   ${imgui_SRC}
)

target_link_libraries(Visual_Node_System_Tests 
    PRIVATE
        VisualNodeSystem
		${VISUAL_NODE_SYSTEM_GLFW_LIBRARY}
		gtest
		gtest_main
)

if(EMSCRIPTEN)
	# The tests run in a web page made from Web_Shell.html, Resources are packaged into its virtual file system.
	file(GLOB TestResources "Resources/*")
	set_target_properties(Visual_Node_System_Tests PROPERTIES
		SUFFIX ".html"
		LINK_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/Web_Shell.html;${TestResources}"
	)
	target_link_options(Visual_Node_System_Tests PRIVATE
		-sUSE_GLFW=3
		-sALLOW_MEMORY_GROWTH=1
		-sEXIT_RUNTIME=1
		-fwasm-exceptions
		"--shell-file=${CMAKE_CURRENT_SOURCE_DIR}/Web_Shell.html"
		"SHELL:--preload-file ${CMAKE_CURRENT_SOURCE_DIR}/Resources@/Resources"
	)
elseif(UNIX)
	# The static GLFW and googletest libraries need these system libraries.
	find_package(Threads REQUIRED)
	target_link_libraries(Visual_Node_System_Tests PRIVATE Threads::Threads ${CMAKE_DL_LIBS})
	if(APPLE)
		# The static GLFW library needs these system frameworks.
		target_link_libraries(Visual_Node_System_Tests PRIVATE "-framework Cocoa" "-framework IOKit" "-framework OpenGL")
	endif()
endif()

source_group("Source Files" FILES ${source_SRC})
source_group("Source Files/CustomNodes" FILES ${CustomNodes_SRC})
source_group("Source Files/Basic" FILES ${Basic_SRC})
source_group("Source Files/NodeSystem" FILES ${NodeSystem_SRC})
source_group("Source Files/NodeSystem/Load" FILES ${NodeSystem_Load_SRC})
source_group("Source Files/NodeArea/General" FILES ${NodeArea_General_SRC})
source_group("Source Files/NodeArea/Load" FILES ${NodeArea_Load_SRC})
source_group("Source Files/NodeArea/EventSystem" FILES ${NodeArea_EventSystem_SRC})
source_group("Source Files/NodeFactory" FILES ${NodeFactory_SRC})
source_group("Source Files/GroupComment" FILES ${GroupComment_SRC})
source_group("Source Files/BoundaryNodes" FILES ${BoundaryNodes_SRC})
source_group("Source Files/ExecutionFlowNodes" FILES ${ExecutionFlowNodes_SRC})
source_group("Source Files/GUI" FILES ${GUI_SRC})
# *************** THIRD_PARTY ***************
source_group("Source Files/ThirdParty/imgui" FILES ${imgui_SRC})

# set the startup project
set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT Visual_Node_System_Tests)

include_directories(
	${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty
	${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/imgui
	${VISUAL_NODE_SYSTEM_DIR}
	${VISUAL_NODE_SYSTEM_THIRDPARTY_DIR}
	"ThirdParty/googletest/include"
)