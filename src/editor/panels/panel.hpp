#pragma once

class Panel {
public:
    Panel() = default;
    virtual ~Panel() = default;

    virtual void render();
};