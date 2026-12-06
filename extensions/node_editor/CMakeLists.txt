add_library(imgui_node_editor STATIC
    crude_json.cpp imgui_canvas.cpp imgui_node_editor.cpp imgui_node_editor_api.cpp)
add_library(NodeEditor::NodeEditor ALIAS imgui_node_editor)
target_include_directories(imgui_node_editor PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_features(imgui_node_editor PUBLIC cxx_std_17)
target_link_libraries(imgui_node_editor PUBLIC imgui)
