#pragma once

class Widget {
public:
        virtual ~Widget() = default;
        virtual void render() = 0;
};
