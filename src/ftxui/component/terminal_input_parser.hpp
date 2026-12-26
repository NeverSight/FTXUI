// Copyright 2020 Arthur Sonzogni. All rights reserved.
// Use of this source code is governed by the MIT license that can be found in
// the LICENSE file.
#ifndef FTXUI_COMPONENT_TERMINAL_INPUT_PARSER
#define FTXUI_COMPONENT_TERMINAL_INPUT_PARSER

#include <chrono>
#include <cstdint>
#include <functional>
#include <string>  // for string
#include <vector>  // for vector

#include "ftxui/component/mouse.hpp"  // for Mouse

namespace ftxui {
struct Event;

// ReadConsoleInputW can split a surrogate pair across two batches of records.
// Return only complete UTF-16 sequences to the terminal's UTF-8 converter.
class Utf16Input {
 public:
  std::wstring Add(wchar_t unit);

 private:
  wchar_t high_surrogate_ = 0;
};

// ReadConsoleInputW reports the current button mask, including on release.
// Keep the translation independent of the Windows headers for parser tests.
class ConsoleMouseInput {
 public:
  enum class Change { Buttons, Move, Wheel, HorizontalWheel };

  std::vector<Mouse> Add(Mouse position,
                         Change change,
                         std::uint32_t button_state,
                         bool report_hover);

 private:
  std::uint32_t held_ = 0;
};

// Parse a sequence of |char| across |time|. Produces |Event|.
class TerminalInputParser {
 public:
  explicit TerminalInputParser(std::function<void(Event)> out);
  void Timeout(std::chrono::steady_clock::duration time_since_last_byte);
  void Add(char c);

 private:
  unsigned char Current();
  bool Eat();

  enum Type {
    UNCOMPLETED,
    DROP,
    RESYNC,
    CHARACTER,
    MOUSE,
    CURSOR_POSITION,
    CURSOR_SHAPE,
    TERMINAL_NAME_VERSION,
    TERMINAL_EMULATOR,
    TERMINAL_CAPABILITIES,
    SPECIAL,
  };

  struct CursorPosition {
    int x;
    int y;
  };

  struct TerminalNameVersion {
    std::string name;
    int version;
  };

  struct TerminalEmulator {
    std::string name;
    std::string version;
  };

  struct TerminalCapabilities {
    std::vector<int> capabilities;
  };

  struct Output {
    Type type;
    union {
      Mouse mouse;
      CursorPosition cursor{};
      int cursor_shape;
      int terminal_version;
    };
    std::string terminal_name;
    std::string terminal_version_string;
    std::vector<int> terminal_capabilities;

    Output(Type t)  // NOLINT
        : type(t) {}
  };

  void Send(Output output);
  Output Parse();
  Output ParseUTF8();
  Output ParseESC();
  Output ParseDCS();
  Output ParseCSI();
  Output ParseOSC();
  Output ParseMouse(bool altered, bool pressed, std::vector<int> arguments);
  Output ParseCursorPosition(std::vector<int> arguments);
  Output ParseDeviceAttributes(bool altered_greater,
                               bool altered_question,
                               std::vector<int> arguments);

  std::function<void(Event)> out_;
  int position_ = -1;
  std::string pending_;
  bool bracketed_paste_ = false;
};

}  // namespace ftxui

#endif /* end of include guard: FTXUI_COMPONENT_TERMINAL_INPUT_PARSER */
