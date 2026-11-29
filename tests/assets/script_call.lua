local self = setmetatable({}, Node)

function set_position_from_args(x, y, z)
    self.set_position(Vector3.new(x, y, z))
end

function no_op()
end
