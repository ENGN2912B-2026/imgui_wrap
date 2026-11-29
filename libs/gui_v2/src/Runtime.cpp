//  Copyright (c) 2026 Daniel Moreno. All rights reserved.
//

#include <gui2/Runtime.hpp>

#include <backend/Backend.hpp>
#include <gui2/Empty.hpp>
#include <gui2/Separator.hpp>
#include <gui2/Image.hpp>
#include <gui2/Button.hpp>
#include <gui2/UserCode.hpp>
#include <gui2/CheckBox.hpp>
#include <gui2/RadioButton.hpp>
#include <gui2/InputBox.hpp>
#include <gui2/Slider.hpp>
#include <gui2/Disabled.hpp>
#include <gui2/Panel.hpp>
#include <gui2/ModalDialog.hpp>
#include <gui2/Menu.hpp>

#include <imgui.h>
#include <misc/cpp/imgui_stdlib.h>
#include <imgui_zoomable_image.h>

#ifdef USE_IMPLOT
# include <implot.h>
#endif

#include <stdexcept>

namespace gui2
{
  namespace
  {
    constexpr char kMainFrameName[]{ "mainFrame" };

    constexpr int kDefaultImGuiWindowFlags{
      ImGuiWindowFlags_NoDecoration |
      ImGuiWindowFlags_NoResize |
      ImGuiWindowFlags_NoMove
    };

    constexpr int kDefaultImGuiChildWindowFlags{
      ImGuiChildFlags_None
    };

    inline Rect getItemRect_()
    {
      ImVec2 pos = ImGui::GetItemRectMin();
      ImVec2 size = ImGui::GetItemRectSize();
      return { math::make<Vec2i>(pos).cast<int>(),
               math::make<Vec2i>(size).cast<int>() };
    }

    inline Rect getCurrentContentRect_()
    {
      // `ImGui::GetCursorScreenPos()` takes into account the window padding,
      // if any, and the current scroll position to correctly return the inner
      // rectangle on a Panel, Dialog, and other nested contexts.
      const auto origin{ math::make<math::Vec2d>(ImGui::GetCursorScreenPos()) };
      const auto size{ math::make<math::Vec2d>(ImGui::GetContentRegionAvail()) };
      return { origin.cast<int>(), size.cast<int>() };
    }

    inline void updateSize_(std::vector<std::pair<std::string, Rect>>& sizingStack,
                            const Rect& rect)
    {
      for (auto& [id, r] : sizingStack)
      {
        r.unite(rect);
      }
    }

  } // anonymous namespace

  Runtime& Runtime::getInstance()
  {
    static Runtime instance;
    return instance;
  }

  void Runtime::initialize(const std::string& windowTitle,
                           const Vec2i& windowSize)
  {
    if (isInitialized())
    { // Already initialized
      return;
    }

    // Initialize the runtime
    // Setup Dear ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
#ifdef USE_IMPLOT
    ImPlot::CreateContext();
#endif

    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;     // Enable Keyboard Controls
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;      // Enable Gamepad Controls
#ifdef IMGUI_HAS_DOCK
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
#endif
#ifdef IMGUI_HAS_VIEWPORT
    io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;
#endif
#if IMGUI_VERSION_NUM >= 19004
    //io.ConfigDebugIsDebuggerPresent = ImOsIsDebuggerPresent();
#endif

    // Setup Dear ImGui style
    ImGui::StyleColorsLight();

    // Setup backend
    backend_ = backend::Backend::create();
    backend_->DpiAware = true;
    backend_->SrgbFramebuffer = false;
    backend_->Vsync = true;
    backend_->ClearColor = ImVec4(0.120f, 0.120f, 0.120f, 1.000f);
    backend_->InitCreateWindow(windowTitle.c_str(), windowSize.to<float>());
    backend_->InitBackends();
  }

  void Runtime::uninitialize()
  {
    if (!isInitialized())
    { // Not initialized
      return;
    }

    // Shutdown backend
    backend_->ShutdownBackends();
    backend_->ShutdownCloseWindow();
    backend_.reset();
    // Delete context
#ifdef USE_IMPLOT
    ImPlot::DestroyContext();
#endif
    ImGui::DestroyContext();
    activeModalId_.clear();
    activeModalStatus_ = ModalDialogStatus::Unknown;
  }

  void Runtime::setWindowTitle(const std::string& title)
  {
    if (backend_ == nullptr)
    { // Not initialized
      return;
    }

    backend_->SetWindowTitle(title.c_str());
  }

  Vec2i Runtime::getWindowSize() const
  {
    if (backend_ == nullptr)
    { // Not initialized
      return {0, 0};
    }

    ImVec2 size = ImGui::GetIO().DisplaySize;
    return {static_cast<int>(size.x), static_cast<int>(size.y)};
  }

  void Runtime::setWindowSize(const Vec2i& size)
  {
    if (backend_ == nullptr)
    { // Not initialized
      return;
    }

    backend_->SetWindowSize(size.to<float>());
  }

  bool Runtime::frameBegin(bool hasMenuBar)
  {
    if (!backend_->NewFrame())
    {
      return false;
    }

    activeModalStatus_ = ModalDialogStatus::Unknown;

    // Start a new Dear ImGui frame
    ImGui::NewFrame();

    // We create a single Dear ImGui window that covers the entire viewport.
    // In this way, the desktop window and the Dear ImGui window looks like a
    // single window.
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    const int flags = kDefaultImGuiWindowFlags |
      (hasMenuBar ? ImGuiWindowFlags_MenuBar : 0);
    return ImGui::Begin(kMainFrameName, nullptr, flags);
  }

  void Runtime::frameEnd()
  {
    // Check if a modal dialog is active
    if (!activeModalId_.empty())
    {
      const std::string name{ "###" + activeModalId_ };

      // Check if the modal dialog was present in the current frame, otherwise
      // we must close it.
      if (activeModalStatus_ == ModalDialogStatus::Unknown
        && ImGui::IsPopupOpen(name.c_str())
        && ImGui::BeginPopupModal(name.c_str(), nullptr))
      { // Close the modal dialog if it was not present in the current frame.
        // Note that only if `ImGui::BeginPopupModal()` returns true, we can
        // close the modal dialog. Otherwise, we must keep it open another
        // frame to stay in sync with ImGui's state.
        ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
      }

      // Check if the modal dialog is still open in ImGui's state, otherwise we
      // clear the active modal dialog Id.
      if (!ImGui::IsPopupOpen(name.c_str()))
      {
        activeModalId_.clear();
      }
    }

    // End the current Dear ImGui window and pop the style variable.
    ImGui::End();
    ImGui::PopStyleVar();

    // Render the Dear ImGui frame and the desktop window.
    ImGui::Render();
    backend_->Render();

    // Update the sized rectangles for all active session and clear sizing stack.
    for (const auto& [id, rect] : sizingStack_)
    {
      sizedRects_[id] = rect;
    }
    sizingStack_.clear();
  }

  Rect Runtime::display(const Empty& empty, const Rect& rect) const
  { // Display an empty rectangle.
    ImGui::SetCursorScreenPos(rect.origin.to<float>());
    Vec2i size{ rect.size };
    if (!rect.hasWidth()) { size.x = 0; }
    if (!rect.hasHeight()) { size.y = 0; }
    size = size.cwiseMax(empty.getMinSize());
    ImGui::Dummy(size.to<float>());
    return getItemRect_();
  }

  Rect Runtime::display(const std::string& text, const Rect& rect) const
  {
    ImGui::SetCursorScreenPos(rect.origin.to<float>());
    if (rect.hasWidth())
    {
      ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + rect.size.x);
    }
    ImGui::Text("%s", text.c_str());
    if (rect.hasWidth())
    {
      ImGui::PopTextWrapPos();
    }
    return getItemRect_();
  }

  Rect Runtime::display(const Separator& separator, const Rect& rect) const
  {
    ImGui::SetCursorScreenPos(rect.origin.to<float>());
    ImGui::Separator();
    return getItemRect_();
  }

  Rect Runtime::display(const Button& button, const Rect& rect) const
  {
    ImGui::SetCursorScreenPos(rect.origin.to<float>());
    const ImVec2 size{ rect.hasWidth() ? static_cast<float>(rect.getWidth()) : 0.0f, 0.0f };
    const auto& color = button.getColor();
    if (color)
    {
      ImGui::PushStyleColor(ImGuiCol_Button,
        ImVec4{ color->x, color->y, color->z, color->w });
    }
    const bool clicked = ImGui::Button(button.getLabel().c_str(), size);
    if (button.getDefaultFocus())
    {
      ImGui::SetItemDefaultFocus();
    }
    if (color)
    {
      ImGui::PopStyleColor();
    }
    if (clicked)
    {
      button.onClick();
    }
    return getItemRect_();
  }

  Rect Runtime::display(const Image& image, const Rect& rect) const
  {
    ImGui::SetCursorScreenPos(rect.origin.to<float>());
    if (const auto textureId = image.getTextureId(); textureId > 0)
    {
      ImGui::Image(
        (ImTextureID)(intptr_t)textureId,
        rect.getAvailableSize().to<float>()); // we need an actual size for the image
      return getItemRect_();
    }
    // If the image is not valid (textureId <= 0), we display an empty rectangle.
    return display(Empty{}, rect);
  }

  Rect Runtime::display(const UserCode& userCode, const Rect& rect) const
  {
    ImGui::SetCursorScreenPos(rect.origin.to<float>());
    ImGui::BeginGroup();
    userCode.run();
    ImGui::EndGroup();
    return getItemRect_();
  }

  Rect Runtime::display(CheckBox& checkBox, const Rect& rect) const
  {
    ImGui::SetCursorScreenPos(rect.origin.to<float>());
    bool checked = checkBox.isChecked();
    if (ImGui::Checkbox(checkBox.getLabel().c_str(), &checked))
    {
      checkBox.setChecked(checked);
    }
    return getItemRect_();
  }

  Rect Runtime::display(RadioButton& radioButton, const Rect& rect) const
  {
    ImGui::SetCursorScreenPos(rect.origin.to<float>());
    if (ImGui::RadioButton(radioButton.getLabel().c_str(),
                           radioButton.isSelected()))
    {
      radioButton.setSelected();
    }
    return getItemRect_();
  }

  namespace
  {
    template <typename T>
    constexpr ImGuiDataType getImgGuiDataType()
    {
      if constexpr (std::same_as<T, int>) { return ImGuiDataType_S32; }
      else if constexpr (std::same_as<T, float>) { return ImGuiDataType_Float; }
      else if constexpr (std::same_as<T, double>) { return ImGuiDataType_Double; }
      //else if constexpr (std::same_as<T, std::string>) { return ImGuiDataType_String; }
      else { static_assert(false, "Unsupported value type"); }
    }

    template<InputBoxValue T>
    Rect displayInputBox(InputBox<T>& inputBox, const Rect& rect)
    {
      ImGui::SetCursorScreenPos(rect.origin.to<float>());
      if (rect.hasWidth())
      {
        ImGui::SetNextItemWidth(rect.getWidth());
      }

      Actions actions = inputBox.takeActions();
      if (contains(actions, Actions::Focus))
      {
        ImGui::SetKeyboardFocusHere();
      }

      T* value = inputBox.getValuePtr();
      const std::string id = "##" + inputBox.getId();

      // Disable live edit for InputBox widgets to ensure that the edit-finished
      // callback is only called when the user finishes editing the value, rather
      // than on every keystroke.
      ImGui::PushItemFlag(ImGuiItemFlags_LiveEditOnInput, false);

      if constexpr (std::same_as<T, std::string>)
      { // Use ImGui::InputText for string input boxes since it needs to be
        // dynamically resized to match the entered  text.
        if (ImGui::InputText(id.c_str(), value))
        {
          inputBox.onEditFinished();
        }
      }
      else
      { // Use ImGui::InputScalar for numeric input boxes
        const T* step = nullptr;
        const T* stepFast = nullptr;
        if (auto* numericInputBox =
              dynamic_cast<NumericInputBox<T>*>(&inputBox))
        {
          if (const auto& stepValue = numericInputBox->getStep())
          {
            step = &stepValue.value();
          }
          if (const auto& stepFastValue = numericInputBox->getStepFast())
          {
            stepFast = &stepFastValue.value();
          }
        }
        //const std::string& format = inputBox.getFormat();
        const std::string format;
        const ImGuiDataType dataType = getImgGuiDataType<T>();
        if (ImGui::InputScalar(id.c_str(), dataType, value, step, stepFast,
                               format.empty() ? nullptr : format.c_str()))
        {
          inputBox.onEditFinished();
        }
      }

      ImGui::PopItemFlag();

      return getItemRect_();
    }

    template<SliderValue T>
    Rect displaySlider(Slider<T>& slider, const Rect& rect)
    {
      ImGui::SetCursorScreenPos(rect.origin.to<float>());
      if (rect.hasWidth())
      {
        ImGui::SetNextItemWidth(rect.getWidth());
      }

      T* value = slider.getValuePtr();
      const T min = slider.getMin();
      const T max = slider.getMax();
      const std::string id = "##" + slider.getId();
      const std::string& format = slider.getFormat();
      const ImGuiDataType dataType = getImgGuiDataType<T>();

      if (ImGui::SliderScalar(id.c_str(), dataType, value, &min, &max,
                              format.empty() ? nullptr : format.c_str()))
      {
        slider.onEditFinished();
      }

      return getItemRect_();
    }
  }

  Rect Runtime::display(
    InputBox<std::string>& inputBox, const Rect& rect) const
  {
    return displayInputBox(inputBox, rect);
  }

  Rect Runtime::display(InputBox<int>& inputBox, const Rect& rect) const
  {
    return displayInputBox(inputBox, rect);
  }

  Rect Runtime::display(InputBox<float>& inputBox, const Rect& rect) const
  {
    return displayInputBox(inputBox, rect);
  }

  Rect Runtime::display(InputBox<double>& inputBox, const Rect& rect) const
  {
    return displayInputBox(inputBox, rect);
  }

  Rect Runtime::display(Slider<int>& slider, const Rect& rect) const
  {
    return displaySlider(slider, rect);
  }

  Rect Runtime::display(Slider<float>& slider, const Rect& rect) const
  {
    return displaySlider(slider, rect);
  }

  Rect Runtime::display(Slider<double>& slider, const Rect& rect) const
  {
    return displaySlider(slider, rect);
  }

  Rect Runtime::display(ImageZoom& imageZoom, const Rect& rect) const
  {
    ImGui::SetCursorScreenPos(rect.origin.to<float>());
    static_assert(sizeof(ImGuiImage::State) == sizeof(ImageZoom::ZoomState),
                  "Size of ImGuiImage::State and ImageZoom::ZoomState must be equal");

    if (const auto textureId = imageZoom.getTextureId(); textureId > 0)
    {
      ImGuiImage::Zoomable(
        imageZoom.getTextureId(),
        rect.getAvailableSize().to<float>(),
        ImGuiImage::kDefaultUV0,
        ImGuiImage::kDefaultUV1,
        imageZoom.getBgColor().to<float>(),
        ImGuiImage::kDefaultTintColor,
        reinterpret_cast<ImGuiImage::State*>(&imageZoom.getZoomState()));

      return getItemRect_();
    }

    // If the image is not valid (textureId <= 0), we display an empty rectangle.
    return display(Empty{}, rect);
  }

  Rect Runtime::display(Disabled& disabled, const Rect& rect) const
  {
    ImGui::BeginDisabled(disabled.isDisabled());
    const Rect contentRect = display(disabled.getContent(), rect);
    ImGui::EndDisabled();
    return contentRect;
  }

  Rect Runtime::display(MenuBar& menuBar, const Rect& rect) const
  {
    // ImGui attaches the menu bar to the current window and determines its
    // position and width, so rect cannot be used to place it. Menu items also
    // follow ImGui's window layout rather than rect: ImGui determines their
    // spacing and size, and positions opened menus in separate popup windows.
    // Return the bar's bounds so the caller can reserve space for it.
    if (ImGui::BeginMenuBar())
    {
      const auto pos = math::make<Vec2i>(ImGui::GetWindowPos()).cast<int>();
      const int width = static_cast<int>(ImGui::GetWindowSize().x);
      const int height = static_cast<int>(ImGui::GetFrameHeight());
      const Rect actualRect{pos, {width, height}};
      for (auto& item : menuBar.getItems())
      {
        item.display(*this, getCurrentContentRect_());
      }
      ImGui::EndMenuBar();
      return actualRect;
    }
    return Rect::empty();
  }

  Rect Runtime::display(Menu& menu, const Rect& rect) const
  {
    // ImGui places the menu label using its current window layout and sizes
    // it automatically. Its popup has a separate ImGui-managed content area,
    // so this implementation does not use rect for either.
    const bool open = ImGui::BeginMenu(menu.getLabel().c_str());
    // Retrieve the actual rectangle of the menu label before displaying the
    // menu items, because getItemRect_() returns the rectangle of the last item
    // displayed, which could be different if the menu is open and its items are
    // displayed. We want to return the rectangle of the menu label, not the
    // items.
    const Rect actualRect = getItemRect_();
    if (open)
    {
      for (auto& item : menu.getItems())
      {
        item.display(*this, getCurrentContentRect_());
      }
      ImGui::EndMenu();
    }
    return actualRect;
  }

  Rect Runtime::display(const MenuItem& item, const Rect& rect) const
  {
    if (ImGui::MenuItem(item.getLabel().c_str(), nullptr, item.getChecked()))
    {
      item.onClick();
    }
    return getItemRect_();
  }

  Rect Runtime::display(Panel& panel, const Rect& rect) const
  {
    ImGui::SetNextWindowPos(rect.origin.to<float>());
    Actions actions = panel.takeActions();
    int flags = kDefaultImGuiChildWindowFlags;
    if (panel.getDrawBorder())
    {
      flags |= ImGuiChildFlags_Borders;
    }
    int windowFlags = ImGuiWindowFlags_None;
    if (panel.getNoScrollbar())
    {
      windowFlags |= ImGuiWindowFlags_NoScrollbar;
    }
    if (panel.getNoScrollWithMouse())
    {
      windowFlags |= ImGuiWindowFlags_NoScrollWithMouse;
    }
    if (panel.getNoInputs())
    {
      windowFlags |= ImGuiWindowFlags_NoInputs;
    }
    if (ImGui::BeginChild(panel.getId().c_str(),
                          rect.getAvailableSize().to<float>(),
                          flags,
                          windowFlags))
    {
      const Rect innerRect{ getCurrentContentRect_() };
      const Rect contentActualRect = panel.displayContent(*this, innerRect);

      if (!contentActualRect.isEmpty())
      {
        // Make ImGui aware of the complete content extent produced by our layout
        // system, so that the child window can be scrolled to show all content.
        ImGui::SetCursorScreenPos(contentActualRect.end().to<float>());
        ImGui::Dummy(ImVec2{0, 0});

        // Size the actual rectangle if requested
        const auto padding{ innerRect.origin - rect.origin };
        const Rect sizeRect{ rect.origin, contentActualRect.size + 2 * padding };
        updateSize_(sizingStack_, sizeRect);
      }

      if (contains(actions, Actions::ScrollToEnd))
      {
        ImGui::SetScrollHereY();
      }
    }

    // Read the actual rectangle of the child window, which may be different
    // from the requested rectangle.
    // Must do this before calling `ImGui::EndChild()`, because `GetWindowPos()`
    // and `GetWindowSize()` return the position and size of the current window,
    // which is the child window only between `BeginChild()` and `EndChild()`.
    const Rect actualRect{
        math::make<math::Vec2d>(ImGui::GetWindowPos()).cast<int>(),
        math::make<math::Vec2d>(ImGui::GetWindowSize()).cast<int>()
    };

    ImGui::EndChild(); // For child windows `EndChild()` must be called even
                       // if `BeginChild()` returns false.

    return actualRect;
  }

  Rect Runtime::display(ModalDialog& dialog, const Rect& rect) const
  {
    const std::string name{ dialog.getTitle() + "###" + dialog.getId() };

    // Append to the main frame so a modal has the same popup scope even when
    // its Overlay is inside a child panel. Push the main frame to the stack
    // so that we can add more content to it.
    ImGui::Begin(kMainFrameName);

    // Open the dialog if requested and allowed (only one modal is allowed)
    if (dialog.isOpen() && activeModalId_.empty())
    {
      ImGui::OpenPopup(name.c_str());
      activeModalId_ = dialog.getId();

      // If the dialog is to be open, then we must set its position
      if (dialog.getCentered())
      { // Center the dialog in the given rectangle
        const ImVec2 center{ rect.getCenter().to<float>() };
        ImGui::SetNextWindowPos(center, 0, ImVec2{0.5f, 0.5f});
      }
      else
      { // Place at the rectangle origin
        ImGui::SetNextWindowPos(rect.origin.to<float>());
      }

      // Set the dialog size
      ImGui::SetNextWindowSize(dialog.getSize().to<float>());
    }

    int flags = ImGuiWindowFlags_None;
    if (!dialog.getResizable()) { flags |= ImGuiWindowFlags_NoResize; }
    if (!dialog.getScrollbar()) { flags |= ImGuiWindowFlags_NoScrollbar; }

    Rect actualRect{ Rect::empty() };
    if (ImGui::BeginPopupModal(name.c_str(), nullptr, flags))
    {
      const Rect innerRect{ getCurrentContentRect_() };
      const Rect contentActualRect = dialog.displayContent(*this, innerRect);

      if (!dialog.isOpen())
      { // The dialog was closed by the user, so we must close the popup.
        ImGui::CloseCurrentPopup();
      }

      // Read the actual rectangle of the dialog window, which may be different
      // from the requested rectangle.
      // Must do this before calling `ImGui::EndPopup()`, because `GetWindowPos()`
      // and `GetWindowSize()` return the position and size of the current window,
      // which is not the popup window after `EndPopup()` is called.
      actualRect= Rect{
        math::make<math::Vec2d>(ImGui::GetWindowPos()).cast<int>(),
        math::make<math::Vec2d>(ImGui::GetWindowSize()).cast<int>() };

      ImGui::EndPopup();
    }

    // Check if this is the active modal dialog
    if (activeModalId_ == dialog.getId())
    { // Update the modal status based on whether the popup is open in ImGui
      if (ImGui::IsPopupOpen(name.c_str()))
      { // The modal dialog is open in ImGui.
        activeModalStatus_ = ModalDialogStatus::Open;
      }
      else
      { // The modal dialog was closed by the user, or by the application,
        // update its status if sync its state.
        activeModalStatus_ = ModalDialogStatus::Closed;
        if (dialog.isOpen())
        { // Set the dialog to closed to sync its state with the ImGui popup.
          dialog.setOpen(false);
        }
      }
    }

    // Remove this frame from the stack to continue regular rendering.
    ImGui::End();

    return actualRect;
  }

  void Runtime::sizeBegin(const std::string& id) const
  {
    sizingStack_.emplace_back(id, Rect::empty());
  }

  void Runtime::sizeEnd() const
  {
    if (sizingStack_.empty())
    {
      throw std::runtime_error("No sizing session is active");
    }
    const auto& [id, rect] = sizingStack_.back();
    if (!rect.isEmpty())
    {
      sizedRects_[id] = rect;
    }
    sizingStack_.pop_back();
  }

  Rect Runtime::getSizedRect(const std::string& id) const
  {
    auto it = sizedRects_.find(id);
    if (it != sizedRects_.end())
    {
      return it->second;
    }
    return Rect::empty();
  }

  Vec2i Runtime::getWindowPadding() const
  {
    return math::make<Vec2i>(ImGui::GetStyle().WindowPadding);
  }

  Vec2i Runtime::getFramePadding() const
  {
    return math::make<Vec2i>(ImGui::GetStyle().FramePadding);
  }

  Vec2i Runtime::getItemSpacing() const
  {
    return math::make<Vec2i>(ImGui::GetStyle().ItemSpacing);
  }

  size_t Runtime::getFontSize() const
  {
    return static_cast<size_t>(ImGui::GetFontSize());
  }

  //! \brief Gets a reference to the backend used by the runtime.
  //! \return A reference to the backend used by the runtime.
  backend::Backend& Runtime::getBackend() const
  {
    if (backend_ == nullptr)
    {
      throw std::runtime_error("Runtime is not initialized");
    }
    return *backend_;
  }

} // namespace gui
