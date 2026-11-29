#pragma once

#include <memory>

#include "nodes/mesh_instance_3d.hpp"

class Scene;

std::unique_ptr<Scene> createDemoScene();
void attachDemoSceneScript(MeshInstance3D& mesh);
