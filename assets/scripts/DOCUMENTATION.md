# Engine

`const` -> This method doesn't have any side effects. It doesn't modify any of the instance's member variables.

`virtual` -> This method should be typically overriden by the user to have any effect.

## Methods
| Type | Method |
| -----| ------ |
| void     | ready() `const` `virtual`       |
| void         | update(dt: number) `const` `virtual`                                |

# Node {#node}

Inherits: None

Inherited by: [Node3D](#voxel)

## Methods
| Type | Method |
| -----| ------ |
| void | on_tree_enter(new_scene: Scene) `virtual`    |
| void | on_tree_exit(current_scene: Scene) `virtual` |
| void     | set_visible(value: bool)                                 |
| void         | add_child(child: Node)                                                         |
| void              | remove_child(child: Node)                                                                               |
| bool                  | has_children() `const`                                                                                                        |
| bool                      | is_visible() `const`                                                                                                                              |
| Node                          | get_child(child_name: String) `const`                                                                                                                                                  |
| Scene                              | get_scene() `const`                                                                                                                                                                                     |
| Node                                   | get_parent() `const`                                                                                                                                                                                                        |
| { Node }                                       | get_children() `const`                                                                                                                                                                                                                            |
| String                                               | get_name() `const`                                                                                                                                                                                                                                                  |
| void                                                     | set_name(value: String)                                                                                                                                                                                                                                                                    |
| void                                                         | set_scene(value: Scene)                                                                                                                                                                                                                                                                                           |
| number                                                             | get_instance_id() `const`                                                                                                                                                                                                                                                                                                                  |
| Node                                                                   | get_child(name: String) `const`                                                                                                                                                                                                                                                                                                                                           |

# Node3D {#node3d}

Inherits: [Node](#node)

Inherited by: [MeshInstance3D](#mesh), [Light3D](#light)

## Methods
| Type | Method |
| -----| ------ |
| void     | set_position(value: Vector3)       |
| void         | set_scale(value: Vector3)                                   |
| void             | set_rotation(value: Vector3)                                                            |
| Vector3                 | get_position() `const`                                                                                        |
| Vector3                        | get_global_position() `const`                                                                                                              |
| Vector3                               | get_rotation() `const`                                                                                                                                           |
| Node3D                                      | get_parent() `const`                                                                                                                                                                 |

# MeshInstance3D {#mesh}

Inherits: [Node3D](#node3d) < [Node](#node)

Inherited by: [Voxel](#voxel)

## Methods
| Type | Method |
| -----| ------ |
| void     | set_color(value: Vector3)       |
| Vector3         | get_color() `const`                                |

# Voxel {#voxel}

Inherits: [MeshInstance3D](#mesh) < [Node3D](#node3d) < [Node](#node)

Inherited by: None

## Methods
| Type | Method |
| -----| ------ |
| void     | set_size(value: number)       |
| number         | get_size() `const`                              |

# Light3D {#light}

Inherits: [Node3D](#node3d) < [Node](#node)

Inherited by: None

## Methods
| Type | Method |
| -----| ------ |
| void     | set_light_type(value: LightType)       |
| void         | set_light_direction(value: Vector3)                                       |
| void             | set_color(value: Vector3)                                                                          |
| void                 | set_energy(value: number)                                                                                                   |
| void                     | set_range(value: number)                                                                                                                            |
| LightType                         | get_light_type() `const`                                                                                                                                                    |
| Vector3                                  | get_light_direction() `const`                                                                                                                                                                            |

# Vector3

## Fields
| Type | Field |
| -----| ------ |
| number     | x      |
| number           | y       |
| number                 | z        |

## Methods
| Type | Method |
| -----| ------ |
| Vector3 | new(x: number, y: number, z: number) |

# Camera

Inherits: None

Inherited by: None

## Methods
| Type | Method |
| -----| ------ |
| void    | set_position(value: Vector3) |
| Vector3 | get_position() `const`       |
| void    | set_yaw(value: number)       |
| void    | set_pitch(value: number)     |
| number  | get_yaw() `const`            |
| number  | get_pitch() `const`          |

# Input

Inherits: None

Inherited by: None

## Methods
| Type | Method |
| -----| ------ |
| bool   | is_active(name: String) `const`   |
| bool   | is_pressed(name: String) `const`  |
| bool   | is_released(name: String) `const` |
| number | axis(name: String) `const`        |
| void   | capture_mouse(value: bool)        |

# Scene

## Methods
| Type | Method |
| -----| ------ |
| Node     | find_node(id: number)       |
| void         | set_root(value: Node)                            |
| Node             | get_root() `const`                                                 |