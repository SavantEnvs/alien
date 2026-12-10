# Builds the CUDA-free alien libraries (Base, Data, Persister/Interface, Network, McpTools JsonPath)
# the fuzz harnesses and the upstream unit tests need. The upstream CMakeLists requires CUDA + vcpkg +
# Vulkan, so this compiles the same sources directly. Driven by mayhem/build.sh:
#   make -f mayhem/Makefile BUILD=<dir> FLAGS="<compile flags>" <dir>/libalien.a
SRC_ROOT := $(abspath $(dir $(lastword $(MAKEFILE_LIST)))/..)
BUILD    ?= $(SRC_ROOT)/build-mayhem/fuzz
FLAGS    ?=
CXX      ?= clang++
CXXSTD   := -std=c++23 -w -I$(SRC_ROOT)/source -I$(SRC_ROOT)/external -DCPPHTTPLIB_OPENSSL_SUPPORT

# GlobalSettings.cpp, ImageFileService.cpp and NetworkResourceRawTO.cpp need imgui / stb (GUI only)
# and nothing the harnesses or tests use links them.
LIB_SRCS := $(filter-out source/Base/GlobalSettings.cpp source/Base/ImageFileService.cpp, \
              $(patsubst $(SRC_ROOT)/%,%,$(wildcard $(SRC_ROOT)/source/Base/*.cpp))) \
            $(patsubst $(SRC_ROOT)/%,%,$(wildcard $(SRC_ROOT)/source/Data/*.cpp)) \
            $(patsubst $(SRC_ROOT)/%,%,$(wildcard $(SRC_ROOT)/source/Persister/Interface/*.cpp)) \
            $(filter-out source/Network/NetworkResourceRawTO.cpp, \
              $(patsubst $(SRC_ROOT)/%,%,$(wildcard $(SRC_ROOT)/source/Network/*.cpp))) \
            source/McpTools/Impl/JsonPath.cpp
LIB_OBJS := $(patsubst %.cpp,$(BUILD)/%.o,$(LIB_SRCS))

$(BUILD)/libalien.a: $(LIB_OBJS)
	rm -f $@
	ar rcs $@ $^

$(BUILD)/%.o: $(SRC_ROOT)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXSTD) $(FLAGS) -MMD -MP -c $< -o $@

$(BUILD)/mayhem/%.o: $(SRC_ROOT)/mayhem/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXSTD) $(FLAGS) -MMD -MP -c $< -o $@

-include $(LIB_OBJS:.o=.d)
