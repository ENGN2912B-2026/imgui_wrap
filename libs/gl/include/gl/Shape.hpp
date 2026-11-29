//  Copyright (c) 2024-2026 Daniel Moreno. All rights reserved.
//

#pragma once

#include <gl/gl.hpp>

namespace gl
{
  class Shape
  {
  public:
    virtual ~Shape() = 0;

    virtual void initGL() {};

    virtual void deinitGL() {};

    virtual void drawGL() const {};

    void setModelView(const Mat4f& modelView) { modelView_ = modelView; }

    const Mat4f& getModelView() const { return modelView_; }

  private:
    Mat4f modelView_{ Mat4f::identity() };
  };

  inline Shape::~Shape() = default;

} // namespace gl
