local self = setmetatable({}, Node)

function enter_tree()
end

function set_position_from_args(x, y, z)
    self.set_position(Vector3.new(x, y, z))
end

function no_op()
end
