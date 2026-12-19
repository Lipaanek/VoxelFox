local self = setmetatable({}, Node)

function on_tree_enter(scene)
end

function set_position_from_args(x, y, z)
    self.set_position(Vector3.new(x, y, z))
end

function no_op()
end
