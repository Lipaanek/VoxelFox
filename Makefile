CXX        = x86_64-w64-mingw32-g++
CC         = x86_64-w64-mingw32-gcc
CXXFLAGS   = -std=c++20 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Wformat=2 -MMD -MP
CFLAGS     = -std=c11 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Wformat=2 -MMD -MP
THIRDPARTY_CFLAGS = -std=c11 -MMD -MP
THIRDPARTY_CXXFLAGS = -std=c++20 -MMD -MP
INCLUDES   = -Isrc -isystem thirdparty -isystem thirdparty/glad -isystem thirdparty/GLFW -isystem thirdparty/glm -isystem thirdparty/tinyfiledialogs -isystem thirdparty/lua -isystem thirdparty/imgui -isystem thirdparty/stbi -isystem thirdparty/magic_enum
LDFLAGS    = -Lthirdparty
LDLIBS     = -lglfw3dll -lopengl32 -lgdi32 -lole32 -lcomdlg32
STATIC_RUNTIME_FLAGS = -static-libgcc -static-libstdc++

# debug
CXXFLAGS += -g -O0
CFLAGS   += -g -O0

BUILDDIR   = build
OBJDIR     = $(BUILDDIR)/obj
TARGET     = $(BUILDDIR)/voxelfox.exe
TESTTARGET = $(BUILDDIR)/voxelfox_tests.exe
TINYFD_SRC = thirdparty/tinyfiledialogs/tinyfiledialogs.c
TINYFD_OBJ = $(OBJDIR)/tinyfiledialogs.o
GLAD_SRC  = thirdparty/glad/glad.c
GLAD_OBJ  = $(OBJDIR)/glad.o
LUA_SRCS = $(wildcard thirdparty/lua/*.c)
LUA_OBJS = $(LUA_SRCS:thirdparty/lua/%.c=$(OBJDIR)/lua/%.o)
IMGUI_SRCS = \
	thirdparty/imgui/imgui.cpp \
	thirdparty/imgui/imgui_draw.cpp \
	thirdparty/imgui/imgui_tables.cpp \
	thirdparty/imgui/imgui_widgets.cpp \
	thirdparty/imgui/imgui_impl_glfw.cpp \
	thirdparty/imgui/imgui_impl_opengl3.cpp
IMGUI_OBJS = $(IMGUI_SRCS:thirdparty/imgui/%.cpp=$(OBJDIR)/imgui/%.o)
CATCH2_INCLUDES = -isystem thirdparty/catch2
CATCH2_OBJ = $(OBJDIR)/catch_amalgamated.o

RUNNER     ?=

# Default goal must be set before the first rule; -include of .d files
# above would otherwise make an up-to-date .o file the default target.
.DEFAULT_GOAL := all

# --- Add new source files to SRCS below ---
SRCS = \
	src/main.cpp \
	src/core/project_settings.cpp \
	src/core/engine_settings.cpp \
	src/platform/windows/playtest_launcher.cpp \
	src/platform/windows/editor_launcher.cpp \
	src/core/scene/scene_manager.cpp \
	src/core/scene/scene.cpp \
	src/core/scene/environment.cpp \
	src/core/window/window.cpp \
	src/core/renderer/shader.cpp \
	src/core/renderer/shader_program.cpp \
	src/core/renderer/buffer.cpp \
	src/core/renderer/vertex_array.cpp \
	src/core/resources/resource_manager.cpp \
	src/core/resources/resource_directories.cpp \
	src/core/resources/resource_saver.cpp \
	src/core/resources/resource_types/mesh_resource.cpp \
	src/core/resources/resource_types/texture_resource.cpp \
	src/core/renderer/mesh/mesh_renderer.cpp \
    src/core/renderer/frame_data_collector.cpp \
    src/core/renderer/renderer.cpp \
	src/core/camera/camera.cpp \
	src/core/input/action_map.cpp \
	src/core/input/input_system.cpp \
	src/core/scripting/lua_engine.cpp \
	src/core/scripting/nodes/lua_node_bindings.cpp \
	src/core/scripting/lua_api_registry.cpp \
	src/core/scripting/lua_flags.cpp \
	src/core/scripting/lua_script.cpp \
	src/core/scripting/inputs/lua_input_bindings.cpp \
	src/core/scripting/camera/lua_camera.cpp \
	src/core/scripting/vector/lua_vector3.cpp \
	src/core/util/file_system.cpp \
	src/core/util/util.cpp \
	src/core/util/event_bus.cpp \
	src/core/lighting/light.cpp \
	src/core/lighting/lighting.cpp \
	src/core/model_loading/obj_loader.cpp \
	src/core/model_loading/voxelizer.cpp \
	src/nodes/voxel.cpp \
	src/nodes/voxel_model.cpp \
	src/nodes/mesh_instance_3d.cpp \
	src/nodes/node3d.cpp \
	src/nodes/node.cpp \
	src/nodes/light_3d.cpp \
	src/core/gui/ui_builder.cpp \
	src/core/gui/ui_layout.cpp \
	src/core/gui/ui_renderer.cpp \
	src/core/gui/file_picker.cpp \
	src/core/file_system/project_file_handler.cpp \
	src/core/file_system/voxelfox_file_handler.cpp \
	src/core/file_system/scene_file_handler.cpp \
	src/core/file_system/file_system_filtering.cpp \
	src/editor/editor_application.cpp \
	src/editor/windows/import_manager_window.cpp \
	src/editor/bars/menu_bar.cpp \
	src/editor/panels/editor_dock_layout.cpp \
	src/editor/panels/scene_panel.cpp \
	src/editor/panels/properties_panel.cpp \
	src/editor/panels/files_panel.cpp \
	src/editor/resources/editor_icons.cpp \
	src/editor/node_type.cpp \
	src/editor/commands/editor_command_dispatcher.cpp \
	src/editor/services/import_manager_service.cpp \
	src/editor/services/resource_picker_service.cpp \
	src/editor/services/scene_saver_service.cpp \
	src/editor/widgets/drop_file_widget.cpp \
	src/editor/popups/node_rename_popup.cpp \
	src/editor/popups/file_rename_popup.cpp \
	src/editor/popups/add_node_popup.cpp \
	src/editor/services/key_shortcuts.cpp \
	src/project_hub/project_hub_service.cpp \
	src/project_hub/project_hub_application.cpp \


OBJS = $(SRCS:src/%.cpp=$(OBJDIR)/%.o)

TEST_SRCS = \
	tests/test_util.cpp \
	tests/test_camera.cpp \
	tests/test_frame_lighting_data.cpp \
	tests/test_lua_api_registry.cpp \
	tests/test_mesh_render_instance.cpp \
	tests/test_voxel_normals.cpp \
	tests/test_obj_loader.cpp \
	tests/test_action_map.cpp \
	tests/test_event_bus.cpp \
	tests/test_lua_node_scripts.cpp \
	tests/test_ui_layout.cpp \
	tests/test_project_file_handler.cpp \
	tests/test_project_settings.cpp \
	tests/test_voxelfox_file_handler.cpp \
	tests/test_resource_manager.cpp \
	tests/test_resource_directories.cpp \
	tests/test_node_properties.cpp \
	tests/test_scene_file_handler.cpp \
	tests/test_scene_saver_service.cpp \
	tests/test_fs_filtering.cpp \
	tests/test_windows_command_line.cpp \
	tests/test_startup_options.cpp \
	tests/test_project_hub.cpp \


TEST_OBJS = $(TEST_SRCS:tests/%.cpp=$(OBJDIR)/%.o)

ifeq ($(OS),Windows_NT)
  MKDIR = mkdir $(subst /,\,$(1)) 2>nul
  RMDIR = rmdir /s /q $(subst /,\,$(1)) 2>nul
  COPY = copy /Y
  WINPATH = $(subst /,\,$(1))
else
  MKDIR = mkdir -p $(1)
  RMDIR = rm -rf $(1)
  COPY = cp
  WINPATH = $(1)
endif

DIRS = $(sort $(dir $(OBJS) $(TINYFD_OBJ) $(LUA_OBJS) $(IMGUI_OBJS)))
$(shell $(call MKDIR,$(DIRS)))

-include $(OBJS:.o=.d)
-include $(TEST_OBJS:.o=.d)
-include $(TINYFD_OBJ:.o=.d)
-include $(GLAD_OBJ:.o=.d)
-include $(LUA_OBJS:.o=.d)
-include $(IMGUI_OBJS:.o=.d)
-include $(CATCH2_OBJ:.o=.d)

GLFW_COPIES = $(BUILDDIR)/glfw3.dll

$(BUILDDIR)/glfw3.dll: thirdparty/glfw3.dll
	-$(call MKDIR,$(BUILDDIR))
	$(COPY) $(call WINPATH,$<) $(call WINPATH,$@)

.PHONY: all clean help run test

all: $(TARGET) $(GLFW_COPIES)

$(TARGET): $(OBJS) $(TINYFD_OBJ) $(GLAD_OBJ) $(LUA_OBJS) $(IMGUI_OBJS)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(STATIC_RUNTIME_FLAGS) $(LDFLAGS) $(LDLIBS)

$(OBJDIR)/%.o: src/%.cpp
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

$(TINYFD_OBJ): $(TINYFD_SRC)
	$(CC) $(THIRDPARTY_CFLAGS) $(INCLUDES) -c $< -o $@

$(GLAD_OBJ): $(GLAD_SRC)
	$(CC) $(THIRDPARTY_CFLAGS) $(INCLUDES) -c $< -o $@

$(OBJDIR)/lua/%.o: thirdparty/lua/%.c
	$(CC) $(THIRDPARTY_CFLAGS) $(INCLUDES) -c $< -o $@

$(OBJDIR)/imgui/%.o: thirdparty/imgui/%.cpp
	$(CXX) $(THIRDPARTY_CXXFLAGS) $(INCLUDES) -c $< -o $@

$(OBJDIR)/imgui/imgui_impl_opengl3.o: thirdparty/imgui/imgui_impl_opengl3.cpp
	$(CXX) $(THIRDPARTY_CXXFLAGS) $(INCLUDES) -DIMGUI_IMPL_OPENGL_LOADER_CUSTOM -include glad/glad.h -c $< -o $@

$(CATCH2_OBJ): thirdparty/catch2/catch_amalgamated.cpp
	$(CXX) -std=c++20 $(CATCH2_INCLUDES) -c $< -o $@

test: $(TESTTARGET) $(GLFW_COPIES)
	@echo "=== Running tests ==="
	$(RUNNER) $(TESTTARGET)

$(TESTTARGET): $(TEST_OBJS) $(CATCH2_OBJ) $(filter-out %/main.o,$(OBJS)) $(TINYFD_OBJ) $(GLAD_OBJ) $(LUA_OBJS) $(IMGUI_OBJS)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDFLAGS) $(LDLIBS)

$(OBJDIR)/%.o: tests/%.cpp
	$(CXX) $(CXXFLAGS) $(INCLUDES) $(CATCH2_INCLUDES) -Isrc -c $< -o $@

run: $(TARGET) $(GLFW_COPIES)
	$(RUNNER) $(TARGET)

clean:
	$(call RMDIR,$(BUILDDIR))

help:
	@echo "Targets: all test run clean help"
	@echo ""
	@echo "Adding a new source file:"
	@echo "  1. Add 'src/subdir/file.cpp \' to SRCS (backslash to continue)"
	@echo "  2. Subdirectories under $(OBJDIR) are created automatically"
	@echo ""
	@echo "For tests, add 'tests/test_foo.cpp' to TEST_SRCS."
