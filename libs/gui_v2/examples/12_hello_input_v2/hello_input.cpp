//  Copyright (c) 2026 Daniel Moreno. All rights reserved.
//

#include <gui2/Application.hpp>
#include <gui2/VStack.hpp>
#include <gui2/IntSlider.hpp>
#include <gui2/FloatSlider.hpp>
#include <gui2/DoubleSlider.hpp>
#include <gui2/TextBox.hpp>
#include <gui2/IntBox.hpp>
#include <gui2/FloatBox.hpp>
#include <gui2/DoubleBox.hpp>

#include <print>

int main(int argc, char** argv)
{
  gui2::Application app{"Hello input v2"};
  gui2::Window& window = app.getWindow();

  int intValue = 50;
  float floatValue = 0.5f;
  double doubleValue = 2.5;
  std::string textValue = "Hello";
  int intBoxValue = 10;
  float floatBoxValue = 1.25f;
  double doubleBoxValue = 3.5;

  window.setContent(gui2::VStack{
    "Sliders",
    gui2::IntSlider{
      &intValue, 0, 100,
      [&] { std::println("IntSlider: {}", intValue); },
      "%d"
    },
    gui2::FloatSlider{
      &floatValue, 0.0f, 1.0f,
      [&] { std::println("FloatSlider: {:.3f}", floatValue); },
      "%.3f"
    },
    gui2::DoubleSlider{
      &doubleValue, 0.0, 10.0,
      [&] { std::println("DoubleSlider: {:.6f}", doubleValue); },
      "%.6f"
    },
    "",
    "Input boxes",
    gui2::TextBox{
      &textValue,
      [&] { std::println("TextBox: {}", textValue); }
    },
    gui2::IntBox{
      &intBoxValue, 1, 10,
      [&] { std::println("IntBox: {}", intBoxValue); }
    },
    gui2::FloatBox{
      &floatBoxValue, 0.1f, 1.0f,
      "%.1f", [&] { std::println("FloatBox: {:.1f}", floatBoxValue); }
    },
    gui2::DoubleBox{
      &doubleBoxValue, 0.25, 1.0,
      "%.3f", [&] { std::println("DoubleBox: {:.3f}", doubleBoxValue); }
    },
  });

  app.run();
  return 0;
}
