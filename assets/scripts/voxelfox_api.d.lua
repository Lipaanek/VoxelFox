---@meta

---Called once after the script is loaded.
function ready() end

---Called every frame.
---@param dt number
function update(dt) end

---@class Vector3
---@field x number
---@field y number
---@field z number
Vector3 = {}

---@constructor
---@param x number
---@param y number
---@param z number
---@return Vector3
function Vector3.new(x, y, z) end

---@class Node
Node = {}

---@param new_scene Scene
function Node.on_tree_enter(new_scene) end

---@param current_scene Scene
function Node.on_tree_exit(current_scene) end

---@param value boolean
function Node.set_visible(value) end

---@param child Node
function Node.add_child(child) end

---@param child Node
function Node.remove_child(child) end

---@return boolean
function Node.has_children() end

---@return boolean
function Node.is_visible() end

---@param child_name string
---@return Node|nil
function Node.get_child(child_name) end

---@return Scene
function Node.get_scene() end

---@return Node|nil
function Node.get_parent() end

---@return Node[]
function Node.get_children() end

---@return string
function Node.get_name() end

---@param value string
function Node.set_name(value) end

---@param value Scene
function Node.set_scene(value) end

---@return number
function Node.get_instance_id() end

---@class Node3D : Node
Node3D = {}

---@param value Vector3
function Node3D.set_position(value) end

---@param value Vector3
function Node3D.set_scale(value) end

---@param value Vector3
function Node3D.set_rotation(value) end

---@return Vector3
function Node3D.get_position() end

---@return Vector3
function Node3D.get_global_position() end

---@return Vector3
function Node3D.get_rotation() end

---@return Node3D|nil
function Node3D.get_parent() end

---@class MeshInstance3D : Node3D
MeshInstance3D = {}

---@param value Vector3
function MeshInstance3D.set_color(value) end

---@return Vector3
function MeshInstance3D.get_color() end

---@class Voxel : MeshInstance3D
Voxel = {}

---@param value number
function Voxel.set_size(value) end

---@return number
function Voxel.get_size() end

---@enum LightType
LightType = {
        Directional = 0,
        Point = 1,
}

---@class Light3D : Node3D
Light3D = {}

---@param value LightType
function Light3D.set_light_type(value) end

---@param value Vector3
function Light3D.set_light_direction(value) end

---@param value Vector3
function Light3D.set_color(value) end

---@param value number
function Light3D.set_energy(value) end

---@param value number
function Light3D.set_range(value) end

---@return LightType
function Light3D.get_light_type() end

---@return Vector3
function Light3D.get_light_direction() end

---@class Scene
Scene = {}

---@param id number
---@return Node|nil
function Scene.find_node(id) end

---@param value Node
function Scene.set_root(value) end

---@return Node|nil
function Scene.get_root() end

---@class Camera
Camera = {}

---@param pos Vector3
function Camera.set_position(pos) end

---@return Vector3
function Camera.get_position() end

---@param yaw number
function Camera.set_yaw(yaw) end

---@param pitch number
function Camera.set_pitch(pitch) end

---@return number
function Camera.get_yaw() end

---@return number
function Camera.get_pitch() end

---@class Input
Input = {}

---@param name string
---@return boolean
function Input.is_active(name) end

---@param name string
---@return boolean
function Input.is_pressed(name) end

---@param name string
---@return boolean
function Input.is_released(name) end

---@param name string
---@return number
function Input.axis(name) end

---@param captured boolean
function Input.capture_mouse(captured) end
