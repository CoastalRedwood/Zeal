#pragma once

#include <functional>
#include <string>
#include <vector>

#include "game_ui.h"
#include "zeal_chat_protocol.h"
#include "zeal_settings.h"

class Chat {
 public:
  ZealSetting<bool> UseClassChatColors = {false, "Zeal", "ClassChatColors", false, [this](bool val) { set_classes(); }};
  ZealSetting<bool> UseClassicClassNames = {false, "Zeal", "ClassicClasses", false,
                                            [this](bool val) { set_classes(); }};
  ZealSetting<bool> UseBlueCon = {true, "Zeal", "Bluecon", false};
  ZealSetting<bool> UseZealInput = {true, "Zeal", "ZealInput", false};
  ZealSetting<bool> UseUniqueNames = {false, "Zeal", "UniqueNames", false};
  ZealSetting<bool> EnableAutoConsent = {false, "Zeal", "AutoConsent", false};
  ZealSetting<int> UseAbbreviatedChat = {0, "Zeal", "AbbreviatedChat", false};
  ZealSetting<int> TimeStampsStyle = {0, "Zeal", "ChatTimestamps", false};

  std::function<unsigned int(int)> get_color_callback;

  void set_classes();

  void AddOutputText(Zeal::GameUI::ChatWnd *wnd, std::string &msg, short &channel);

  void add_get_color_callback(std::function<unsigned int(int index)> callback) { get_color_callback = callback; };

  void add_key_press_callback(std::function<bool(int key, bool down, int modifier)> callback) {
    key_press_callback = callback;
  }

  // These callbacks receive the data going to the chat window right before the final optional
  // updates of timestamping and abbreviated chat.
  void add_print_chat_callback(std::function<void(const char *data, int color_index)> callback) {
    print_chat_callbacks.push_back(callback);
  }

  // These callbacks receive the "raw" incoming /gsay message data from the server.
  void add_incoming_gsay_callback(std::function<void(const char *data)> callback) {
    gsay_callbacks.push_back(callback);
  }

  // These callbacks receive the "raw" incoming /rsay message data from the server.
  void add_incoming_rsay_callback(std::function<void(const char *data)> callback) {
    rsay_callbacks.push_back(callback);
  }

  // These callbacks receive the "raw" incoming chat message data from the server.
  void add_incoming_chat_callback(std::function<bool(const char *data, int color_index)> callback) {
    chat_callbacks.push_back(callback);
  }

  // Dedicated machine-message callbacks for the reserved ZT: raid/tag-channel envelope.
  // Message::transport identifies the source; payload/sender views must not be retained. Each feature validates its own
  // protocol/version and sender authority; no callback is invoked for local echoes.
  void add_zeal_message_callback(std::function<void(const Zeal::ChatProtocol::Message &)> callback) {
    zeal_message_callbacks.push_back(callback);
  }

  void handle_print_chat(const char *data, int color_index);

  bool handle_key_press(int key, bool down, int modifier);

  void handle_incoming_gsay(const char *msg);

  bool handle_incoming_rsay(const char *msg, const char *sender);

  bool handle_incoming_chat(const char *msg, int color_index);

  void handle_opt_chat(std::vector<std::string> &args);

  void DoPercentReplacements(std::string &str_data);

  bool SendWhoQueryForConsentCheck(const std::string &name);

  bool IsConsentWhoPending();

  Chat(class ZealService *pHookWrapper);
  ~Chat();

 private:
  void InitPercentReplacements();
  std::vector<std::function<void(std::string &str_data)>> percent_replacements;
  std::vector<std::function<void(const char *data, int color_index)>> print_chat_callbacks;
  std::vector<std::function<void(const char *data)>> gsay_callbacks;
  std::vector<std::function<void(const char *data)>> rsay_callbacks;
  std::vector<std::function<bool(const char *data, int color_index)>> chat_callbacks;
  std::vector<std::function<void(const Zeal::ChatProtocol::Message &)>> zeal_message_callbacks;
  std::function<bool(int key, bool down, int modifier)> key_press_callback;
  DWORD pending_consent_timeout_ms = 0;
  std::string pending_consent_name;
  std::string consented_name;  // Name of last player auto-consented (used to handle one retry on a denial)
};
