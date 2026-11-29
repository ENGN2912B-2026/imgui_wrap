//  Copyright (c) 2026 Daniel Moreno. All rights reserved.
//
#pragma once

#include <gui2/Widget.hpp>
#include <gui2/Identifier.hpp>
#include <gui2/Actions.hpp>

#include <concepts>
#include <functional>
#include <optional>
#include <stdexcept>
#include <utility>

namespace gui2
{
  template<typename T>
  concept InputBoxValue =
    std::same_as<T, std::string> ||
    std::same_as<T, int> ||
    std::same_as<T, float> ||
    std::same_as<T, double>;

  //! \brief An InputBox is a GUI widget that allows the user to input and edit
  //!        a value.
  template<typename T>
  class InputBox
  {
    static_assert(InputBoxValue<T>,
      "InputBox supports std::string, int, float, and double values");

  public:
    virtual ~InputBox() = default;

    //! \brief Constructs an InputBox with the given identifier and value.
    //! \param[in] id The identifier of the InputBox. It must be unique within
    //!               the application.
    //! \param[in] value A pointer to the value edited by the InputBox. The
    //!                  InputBox does not take ownership of the value, and the
    //!                  caller must ensure it remains valid while the widget
    //!                  is used.
    //! \param[in] onEditFinished The callback to invoke when the user finishes
    //!                           editing the value. It is called only if the
    //!                           value has changed.
    //! \throw std::invalid_argument if value is nullptr.
    template<Identifier Id>
    InputBox(Id&& id,
             T* value,
             std::function<void()> onEditFinished = {});

    //! \brief Constructs an InputBox with an identifier generated from its
    //!        source location and a pointer to the value it edits.
    //! \param[in] value A pointer to the value edited by the InputBox. The
    //!                  InputBox does not take ownership of the value, and the
    //!                  caller must ensure it remains valid while the widget
    //!                  is used.
    //! \param[in] onEditFinished The callback to invoke when the user finishes
    //!                           editing the value. It is called only if the
    //!                           value has changed.
    //! \param[in] location The source location where the InputBox is
    //!                     constructed.
    //! \throw std::invalid_argument if value is nullptr.
    InputBox(T* value,
             std::function<void()> onEditFinished = {},
             std::source_location location = std::source_location::current());

    //! \brief Returns the identifier of the InputBox.
    const std::string& getId() const { return id_; }

    //! \brief Returns the name of the InputBox.
    //!
    //! If the identifier type used at construction time provides a name, this
    //! function returns that name. Otherwise, it returns an empty string.
    const std::string& getName() const { return name_; }

    //! \brief Returns a pointer to the value edited by the InputBox.
    T* getValuePtr() { return value_; }

    //! \brief Executes the edit-finished callback if it is set.
    void onEditFinished() const
    {
      if (onEditFinished_) { onEditFinished_(); }
    }

    //! \brief Adds an action to be executed during the next display cycle.
    //! \param[in] action The action to add.
    void addAction(Actions action) { actions_ |= action; }

    //! \brief Takes and clears all existing actions.
    //! \return The actions that were taken.
    Actions takeActions() { return std::exchange(actions_, Actions::None); }

  private:
    std::string id_;
    std::string name_;
    T* value_;
    std::function<void()> onEditFinished_;
    Actions actions_ = Actions::None;
  };

  //! \brief A NumericInputBox is a specialized InputBox that supports numeric
  //!        values (int, float, double) and provides additional features such
  //!        as step values for incrementing or decrementing the value.
  template<typename T>
  class NumericInputBox : public InputBox<T>
  {
    static_assert(std::same_as<T, int> ||
                  std::same_as<T, float> ||
                  std::same_as<T, double>,
      "NumericInputBox supports int, float, and double values");

  public:
    //! \brief Inherit constructors from InputBox.
    using InputBox<T>::InputBox;

    //! \brief Constructs a NumericInputBox with the given identifier and value.
    //! \param[in] id The identifier of the NumericInputBox. It must be unique
    //!               within the application.
    //! \param[in] value A pointer to the value edited by the NumericInputBox.
    //!                  The NumericInputBox does not take ownership of the
    //!                  value, and the caller must ensure it remains valid
    //!                  while the widget is used.
    //! \param[in] step The increment used when changing the value.
    //! \param[in] stepFast The increment used for fast value changes.
    //! \param[in] onEditFinished The callback to invoke when the user finishes
    //!                           editing the value. It is called only if the
    //!                           value has changed.
    //! \throw std::invalid_argument if value is nullptr.
    template<Identifier Id>
    NumericInputBox(Id&& id,
                    T* value, T step, T stepFast,
                    std::function<void()> onEditFinished = {});

    //! \brief Constructs a formatted NumericInputBox with the given identifier
    //!        and value.
    //! \param[in] id The identifier of the NumericInputBox. It must be unique
    //!               within the application.
    //! \param[in] value A pointer to the value edited by the NumericInputBox.
    //!                  The NumericInputBox does not take ownership of the
    //!                  value, and the caller must ensure it remains valid
    //!                  while the widget is used.
    //! \param[in] step The increment used when changing the value.
    //! \param[in] stepFast The increment used for fast value changes.
    //! \param[in] format The format string used to display the value.
    //! \param[in] onEditFinished The callback to invoke when the user finishes
    //!                           editing the value. It is called only if the
    //!                           value has changed.
    //! \throw std::invalid_argument if value is nullptr.
    template<Identifier Id>
    NumericInputBox(Id&& id,
                    T* value, T step, T stepFast, std::string format,
                    std::function<void()> onEditFinished = {});

    //! \brief Constructs a NumericInputBox with an identifier generated from
    //!        its source location and a pointer to the value it edits.
    //! \param[in] value A pointer to the value edited by the NumericInputBox.
    //!                  The NumericInputBox does not take ownership of the
    //!                  value, and the caller must ensure it remains valid
    //!                  while the widget is used.
    //! \param[in] step The increment used when changing the value.
    //! \param[in] stepFast The increment used for fast value changes.
    //! \param[in] onEditFinished The callback to invoke when the user finishes
    //!                           editing the value. It is called only if the
    //!                           value has changed.
    //! \param[in] location The source location where the NumericInputBox is
    //!                     constructed.
    //! \throw std::invalid_argument if value is nullptr.
    NumericInputBox(T* value, T step, T stepFast,
                    std::function<void()> onEditFinished = {},
                    std::source_location location = std::source_location::current());

    //! \brief Constructs a formatted NumericInputBox with an identifier
    //!        generated from its source location and a pointer to the value it
    //!        edits.
    //! \param[in] value A pointer to the value edited by the NumericInputBox.
    //!                  The NumericInputBox does not take ownership of the
    //!                  value, and the caller must ensure it remains valid
    //!                  while the widget is used.
    //! \param[in] step The increment used when changing the value.
    //! \param[in] stepFast The increment used for fast value changes.
    //! \param[in] format The format string used to display the value.
    //! \param[in] onEditFinished The callback to invoke when the user finishes
    //!                           editing the value. It is called only if the
    //!                           value has changed.
    //! \param[in] location The source location where the NumericInputBox is
    //!                     constructed.
    //! \throw std::invalid_argument if value is nullptr.
    NumericInputBox(T* value, T step, T stepFast, std::string format,
                    std::function<void()> onEditFinished = {},
                    std::source_location location = std::source_location::current());

    //! \brief Returns the normal step value, if configured.
    const std::optional<T>& getStep() const { return step_; }

    //! \brief Returns the fast step value, if configured.
    const std::optional<T>& getStepFast() const { return stepFast_; }

    //! \brief Returns the format string used for displaying the value.
    const std::string& getFormat() const { return format_; }

  private:
    std::optional<T> step_;
    std::optional<T> stepFast_;
    std::string format_;
  };

  // Type aliases for common InputBox configurations
  using TextBox = InputBox<std::string>;
  using IntBox = NumericInputBox<int>;
  using FloatBox = NumericInputBox<float>;
  using DoubleBox = NumericInputBox<double>;

} // namespace gui2

// Implementation ------------------------------------------------------------
namespace gui2
{
  template<typename T>
  template<Identifier Id>
  InputBox<T>::InputBox(Id&& id,
                        T* value,
                        std::function<void()> onEditFinished)
    : value_{value}
    , id_{id.getValueStr()}
    , onEditFinished_{std::move(onEditFinished)}
  {
    if (value == nullptr)
    {
      throw std::invalid_argument{"InputBox value pointer cannot be nullptr"};
    }

    if constexpr (IdentifierWithName<std::remove_cvref_t<Id>>)
    {
      name_ = id.getName();
    }
  }

  template<typename T>
  inline InputBox<T>::InputBox(
    T* value,
    std::function<void()> onEditFinished,
    std::source_location location)
    : value_{value}
    , onEditFinished_{std::move(onEditFinished)}
  {
    if (value == nullptr)
    {
      throw std::invalid_argument{"InputBox value pointer cannot be nullptr"};
    }

    LocationId id{std::move(location)};
    id_ = id.getValueStr();
  }

  template<typename T>
  template<Identifier Id>
  NumericInputBox<T>::NumericInputBox(
    Id&& id,
    T* value,
    T step,
    T stepFast,
    std::function<void()> onEditFinished)
    : NumericInputBox<T>{std::forward<Id>(id), value, step, stepFast,
                         std::string{}, std::move(onEditFinished)}
  {
  }

  template<typename T>
  template<Identifier Id>
  NumericInputBox<T>::NumericInputBox(
    Id&& id,
    T* value,
    T step,
    T stepFast,
    std::string format,
    std::function<void()> onEditFinished)
    : InputBox<T>{std::forward<Id>(id), value, std::move(onEditFinished)}
    , step_{step}
    , stepFast_{stepFast}
    , format_{std::move(format)}
  {
  }

  template<typename T>
  inline NumericInputBox<T>::NumericInputBox(
    T* value,
    T step,
    T stepFast,
    std::function<void()> onEditFinished,
    std::source_location location)
    : NumericInputBox<T>{value, step, stepFast, std::string{},
                         std::move(onEditFinished), std::move(location)}
  {
  }

  template<typename T>
  inline NumericInputBox<T>::NumericInputBox(
    T* value,
    T step,
    T stepFast,
    std::string format,
    std::function<void()> onEditFinished,
    std::source_location location)
    : InputBox<T>{value, std::move(onEditFinished), location}
    , step_{step}
    , stepFast_{stepFast}
    , format_{std::move(format)}
  {
  }
}
