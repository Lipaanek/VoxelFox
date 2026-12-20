local self = setmetatable({}, Node3D)

function ready()
    self.set_position(Vector3.new(4, 5, 6))
end

function update(dt)
    print("update() called")
end


