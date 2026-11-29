//  Copyright (c) 2026 Daniel Moreno. All rights reserved.
//

#pragma once

#include <gl/gl.hpp>

namespace gl
{
  //! \brief Creates an orthographic projection matrix.
  //! \param[in] left   The left clipping plane.
  //! \param[in] right  The right clipping plane.
  //! \param[in] bottom The bottom clipping plane.
  //! \param[in] top    The top clipping plane.
  //! \param[in] near   The near clipping plane.
  //! \param[in] far    The far clipping plane.
  //! \return A 4x4 orthographic projection matrix.
  constexpr Mat4f orthographic(float left, float right,
                               float bottom, float top,
                               float near, float far)
  {
    return std::array<float, 16>{
      2.0f / (right - left), 0.0f, 0.0f, -(right + left) / (right - left),
      0.0f, 2.0f / (top - bottom), 0.0f, -(top + bottom) / (top - bottom),
      0.0f, 0.0f, -2.0f / (far - near), -(far + near) / (far - near),
      0.0f, 0.0f, 0.0f, 1.0f
    };
  }
}