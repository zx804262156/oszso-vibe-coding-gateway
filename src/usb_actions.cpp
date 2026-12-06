#include "usb_actions.h"
#include <USB.h>
#include <USBHIDKeyboard.h>
#include <USBHIDConsumerControl.h>
#include "app_log.h"

static USBHIDKeyboard keyboard;
static USBHIDConsumerControl consumer;
static bool usbStarted=false;

void usbActionsBegin(){ keyboard.begin(); consumer.begin(); USB.productName("OSZSO Vibe Coding Gateway"); USB.manufacturerName("OSZSO"); usbStarted=USB.begin(); }
bool usbDeviceStarted(){return usbStarted;}
bool usbDeviceMounted(){return usbStarted && (bool)USB;}
static void tap(uint8_t k){keyboard.press(k);delay(8);keyboard.releaseAll();}
static void media(uint16_t k){consumer.press(k);delay(8);consumer.release();}
static uint8_t customKey(const String &k){
  if(k.length()==1&&((k[0]>='A'&&k[0]<='Z')||(k[0]>='0'&&k[0]<='9')))return k[0];
  if(k=="ENTER")return KEY_RETURN;if(k=="ESC")return KEY_ESC;if(k=="TAB")return KEY_TAB;if(k=="SPACE")return ' ';if(k=="BACKSPACE")return KEY_BACKSPACE;
  if(k=="UP")return KEY_UP_ARROW;if(k=="DOWN")return KEY_DOWN_ARROW;if(k=="LEFT")return KEY_LEFT_ARROW;if(k=="RIGHT")return KEY_RIGHT_ARROW;
  if(k=="HOME")return KEY_HOME;if(k=="END")return KEY_END;if(k=="PAGEUP")return KEY_PAGE_UP;if(k=="PAGEDOWN")return KEY_PAGE_DOWN;
  if(k=="INSERT")return KEY_INSERT;if(k=="DELETE")return KEY_DELETE;if(k=="CAPSLOCK")return KEY_CAPS_LOCK;if(k=="NUMLOCK")return KEY_NUM_LOCK;
  if(k=="MENU")return KEY_MENU;
  if(k=="PRINTSCREEN")return KEY_PRINT_SCREEN;if(k=="SCROLLLOCK")return KEY_SCROLL_LOCK;if(k=="PAUSE")return KEY_PAUSE;
  if(k=="KP_SLASH")return KEY_KP_SLASH;if(k=="KP_ASTERISK")return KEY_KP_ASTERISK;if(k=="KP_MINUS")return KEY_KP_MINUS;if(k=="KP_PLUS")return KEY_KP_PLUS;if(k=="KP_ENTER")return KEY_KP_ENTER;
  if(k=="KP_0")return KEY_KP_0;if(k=="KP_1")return KEY_KP_1;if(k=="KP_2")return KEY_KP_2;if(k=="KP_3")return KEY_KP_3;if(k=="KP_4")return KEY_KP_4;
  if(k=="KP_5")return KEY_KP_5;if(k=="KP_6")return KEY_KP_6;if(k=="KP_7")return KEY_KP_7;if(k=="KP_8")return KEY_KP_8;if(k=="KP_9")return KEY_KP_9;if(k=="KP_DOT")return KEY_KP_DOT;
  if(k=="MINUS")return '-';if(k=="EQUAL")return '=';if(k=="LBRACKET")return '[';if(k=="RBRACKET")return ']';if(k=="BACKSLASH")return '\\';
  if(k=="SEMICOLON")return ';';if(k=="QUOTE")return '\'';if(k=="GRAVE")return '`';if(k=="COMMA")return ',';if(k=="DOT")return '.';if(k=="SLASH")return '/';
  if(k=="F1")return KEY_F1;if(k=="F2")return KEY_F2;if(k=="F3")return KEY_F3;if(k=="F4")return KEY_F4;if(k=="F5")return KEY_F5;if(k=="F6")return KEY_F6;
  if(k=="F7")return KEY_F7;if(k=="F8")return KEY_F8;if(k=="F9")return KEY_F9;if(k=="F10")return KEY_F10;if(k=="F11")return KEY_F11;if(k=="F12")return KEY_F12;
  if(k=="F13")return KEY_F13;if(k=="F14")return KEY_F14;if(k=="F15")return KEY_F15;if(k=="F16")return KEY_F16;if(k=="F17")return KEY_F17;if(k=="F18")return KEY_F18;
  if(k=="F19")return KEY_F19;if(k=="F20")return KEY_F20;if(k=="F21")return KEY_F21;if(k=="F22")return KEY_F22;if(k=="F23")return KEY_F23;if(k=="F24")return KEY_F24;
  return 0;
}
static bool customShortcut(String action,bool releaseAfter){
  String body=action.substring(7);body.toUpperCase();int cut=body.lastIndexOf('+');String mainKey=cut>=0?body.substring(cut+1):body;
  bool modifiersOnly=mainKey=="NONE";
  uint8_t key=customKey(mainKey);if(!key&&!modifiersOnly)return false;
  appLog(String("USB HID 发送：")+body);
  if(body.indexOf("CTRL+")>=0)keyboard.press(KEY_LEFT_CTRL);if(body.indexOf("ALT+")>=0)keyboard.press(KEY_LEFT_ALT);
  if(body.indexOf("SHIFT+")>=0)keyboard.press(KEY_LEFT_SHIFT);
  if(body.indexOf("WIN_R+")>=0)keyboard.press(KEY_RIGHT_GUI);else if(body.indexOf("WIN_L+")>=0||body.indexOf("WIN+")>=0)keyboard.press(KEY_LEFT_GUI);
  if(key)keyboard.press(key);
  if(releaseAfter){delay(12);keyboard.releaseAll();}
  return true;
}
bool pressUsbAction(const String &a){if(a.startsWith("CUSTOM:")){if(customShortcut(a,false)){appLog("USB HID 保持按下");return true;}}else runUsbAction(a);return false;}
void releaseUsbAction(){keyboard.releaseAll();appLog("USB HID 已释放");}
void runUsbAction(const String &a){
  if(a=="NONE"||!a.length())return;
  if(a.startsWith("CUSTOM:")){customShortcut(a,true);return;}
  if(a=="KEY_UP")tap(KEY_UP_ARROW); else if(a=="KEY_DOWN")tap(KEY_DOWN_ARROW);
  else if(a=="KEY_LEFT")tap(KEY_LEFT_ARROW); else if(a=="KEY_RIGHT")tap(KEY_RIGHT_ARROW);
  else if(a=="KEY_ENTER")tap(KEY_RETURN); else if(a=="KEY_ESC")tap(KEY_ESC);
  else if(a=="KEY_HOME")tap(KEY_HOME); else if(a=="KEY_MENU"){keyboard.press(KEY_LEFT_SHIFT);keyboard.press(KEY_F10);delay(8);keyboard.releaseAll();}
  else if(a=="KEY_SPACE")tap(' '); else if(a=="KEY_TAB")tap(KEY_TAB);
  else if(a=="KEY_BACKSPACE")tap(KEY_BACKSPACE);
  else if(a=="MEDIA_VOL_UP")media(CONSUMER_CONTROL_VOLUME_INCREMENT);
  else if(a=="MEDIA_VOL_DOWN")media(CONSUMER_CONTROL_VOLUME_DECREMENT);
  else if(a=="MEDIA_MUTE")media(CONSUMER_CONTROL_MUTE);
  else if(a=="MEDIA_PLAY_PAUSE")media(CONSUMER_CONTROL_PLAY_PAUSE);
  else if(a=="MEDIA_NEXT")media(CONSUMER_CONTROL_SCAN_NEXT);
  else if(a=="MEDIA_PREV")media(CONSUMER_CONTROL_SCAN_PREVIOUS);
  else if(a=="MEDIA_STOP")media(CONSUMER_CONTROL_STOP);
  else if(a=="CHORD_CTRL_C"){keyboard.press(KEY_LEFT_CTRL);keyboard.press('c');delay(8);keyboard.releaseAll();}
  else if(a=="CHORD_CTRL_V"){keyboard.press(KEY_LEFT_CTRL);keyboard.press('v');delay(8);keyboard.releaseAll();}
  else if(a=="CHORD_ALT_TAB"){keyboard.press(KEY_LEFT_ALT);keyboard.press(KEY_TAB);delay(8);keyboard.releaseAll();}
  else if(a=="CHORD_GUI_D"){keyboard.press(KEY_LEFT_GUI);keyboard.press('d');delay(8);keyboard.releaseAll();}
  else if(a=="CHORD_GUI_P"){keyboard.press(KEY_LEFT_GUI);keyboard.press('p');delay(8);keyboard.releaseAll();}
}
