////////////////////////////////////////////////////////
//
// GEM - Graphics Environment for Multimedia
//
// Implementation file
//
// SPDX-FileCopyrightText: © 2012, IOhannes m zmölnig and the GEM contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
////////////////////////////////////////////////////////
#include "Gem/GemConfig.h"

#include "gemsdl3window.h"
#include "Gem/GemGL.h"

#include "RTE/MessageCallbacks.h"
#include "Gem/Exception.h"

#define DEBUG ::startpost("%s:%d [%s]:: ", __FILE__, __LINE__, __FUNCTION__), ::post

#include <map>

CPPEXTERN_NEW(gemsdl3window);

namespace
{
static unsigned int sdl_count = 0;
static std::map<Uint32, gemsdl3window*>s_windowmap;
static SDL_GLContext s_context = 0;
};

#ifdef __APPLE__
#include <dlfcn.h>
//This must be called before playing with SDL, else it won't work on osx.

namespace
{
static void pre_init()
{
  void* cocoa_lib;

  cocoa_lib = dlopen( "/System/Library/Frameworks/Cocoa.framework/Cocoa",
                      RTLD_LAZY );
  if(!cocoa_lib) {
    return;
  }
  void (*nsappload)(void);
  nsappload = (void(*)()) dlsym( cocoa_lib, "NSApplicationLoad");
  if(!nsappload) {
    return;
  }
  nsappload();
}
};
#else /* __APPLE__ */
namespace
{
void pre_init() {;}
};
#endif /* __APPLE__ */


namespace
{
template <class T>
struct autoidmap {
  std::map<T, unsigned int> m_map;
  unsigned int operator[] (T x)
  {
    unsigned int result = m_map[x];
    if(!result) {
      /* wrap it so that single precision float can represent the value */
      result = m_map.size() % 16777216;
      m_map[x] = result;
    }
    return result;
  }
};

static autoidmap<SDL_TouchID> s_touchID;
static autoidmap<SDL_FingerID> s_fingerID;
};

/////////////////////////////////////////////////////////
//
// gemsdl3window
//
/////////////////////////////////////////////////////////
// Constructor
//
/////////////////////////////////////////////////////////
gemsdl3window :: gemsdl3window(void)
  : m_window(0)
  , m_context(0)
  , m_videoFlags(0)
  , m_grabmouse(false)
  , m_relativemouse(false)
  , m_opacity(1.)
{
  if(!sdl_count) {
    pre_init();
    if ( SDL_Init( SDL_INIT_VIDEO ) < 0 ) {
      throw(GemException("could not initialize SDL window infrastructure"));
    }
  }
  sdl_count++;
}

/////////////////////////////////////////////////////////
// Destructor
//
/////////////////////////////////////////////////////////
gemsdl3window :: ~gemsdl3window()
{
  destroyMess();

  sdl_count--;
  if(!sdl_count) {
    SDL_Quit(); // ????
  }
}


bool gemsdl3window :: makeCurrent(void)
{
  if(!m_window || !m_context) {
    return false;
  }
  return (SDL_GL_MakeCurrent(m_window, m_context));
}

void gemsdl3window :: swapBuffers(void)
{
  if(makeCurrent()) { // FIXME: is this needed?
    SDL_GL_SwapWindow(m_window);
  }
}


static std::map<SDL_Keycode, std::string>s_key2symbol;
static std::map<SDL_Keycode, std::string>s_worldkey2symbol;
static std::string key2symbol(SDL_Keycode k)
{
  if(0==s_key2symbol.size()) {
    s_key2symbol[SDLK_BACKSPACE]="BackSpace";
    s_key2symbol[SDLK_TAB]="Tab";
    s_key2symbol[SDLK_CLEAR]="Clear";
    s_key2symbol[SDLK_RETURN]="Return";
    s_key2symbol[SDLK_PAUSE]="Pause";
    s_key2symbol[SDLK_ESCAPE]="Escape";
    s_key2symbol[SDLK_SPACE]="Space";
    s_key2symbol[SDLK_EXCLAIM]="!";
    s_key2symbol[SDLK_DBLAPOSTROPHE]="\"";
    s_key2symbol[SDLK_HASH]="#";
    s_key2symbol[SDLK_DOLLAR]="$";
    s_key2symbol[SDLK_AMPERSAND]="&";
    s_key2symbol[SDLK_APOSTROPHE]="'";
    s_key2symbol[SDLK_LEFTPAREN]="(";
    s_key2symbol[SDLK_RIGHTPAREN]=")";
    s_key2symbol[SDLK_ASTERISK]="*";
    s_key2symbol[SDLK_PLUS]="+";
    s_key2symbol[SDLK_COMMA]=",";
    s_key2symbol[SDLK_MINUS]="-";
    s_key2symbol[SDLK_PERIOD]=".";
    s_key2symbol[SDLK_SLASH]="/";
    s_key2symbol[SDLK_0]="0";
    s_key2symbol[SDLK_1]="1";
    s_key2symbol[SDLK_2]="2";
    s_key2symbol[SDLK_3]="3";
    s_key2symbol[SDLK_4]="4";
    s_key2symbol[SDLK_5]="5";
    s_key2symbol[SDLK_6]="6";
    s_key2symbol[SDLK_7]="7";
    s_key2symbol[SDLK_8]="8";
    s_key2symbol[SDLK_9]="9";
    s_key2symbol[SDLK_COLON]=":";
    s_key2symbol[SDLK_SEMICOLON]=";";
    s_key2symbol[SDLK_LESS]="<";
    s_key2symbol[SDLK_EQUALS]="=";
    s_key2symbol[SDLK_GREATER]=">";
    s_key2symbol[SDLK_QUESTION]="?";
    s_key2symbol[SDLK_AT]="@";
    s_key2symbol[SDLK_LEFTBRACKET]="]";
    s_key2symbol[SDLK_BACKSLASH]="\\";
    s_key2symbol[SDLK_RIGHTBRACKET]="]";
    s_key2symbol[SDLK_CARET]="^";
    s_key2symbol[SDLK_UNDERSCORE]="_";
    s_key2symbol[SDLK_GRAVE]="`";
    s_key2symbol[SDLK_A]="a";
    s_key2symbol[SDLK_B]="b";
    s_key2symbol[SDLK_C]="c";
    s_key2symbol[SDLK_D]="d";
    s_key2symbol[SDLK_E]="e";
    s_key2symbol[SDLK_F]="f";
    s_key2symbol[SDLK_G]="g";
    s_key2symbol[SDLK_H]="h";
    s_key2symbol[SDLK_I]="i";
    s_key2symbol[SDLK_J]="j";
    s_key2symbol[SDLK_K]="k";
    s_key2symbol[SDLK_L]="l";
    s_key2symbol[SDLK_M]="m";
    s_key2symbol[SDLK_N]="n";
    s_key2symbol[SDLK_O]="o";
    s_key2symbol[SDLK_P]="p";
    s_key2symbol[SDLK_Q]="q";
    s_key2symbol[SDLK_R]="r";
    s_key2symbol[SDLK_S]="s";
    s_key2symbol[SDLK_T]="t";
    s_key2symbol[SDLK_U]="u";
    s_key2symbol[SDLK_V]="v";
    s_key2symbol[SDLK_W]="w";
    s_key2symbol[SDLK_X]="x";
    s_key2symbol[SDLK_Y]="y";
    s_key2symbol[SDLK_Z]="z";
    s_key2symbol[SDLK_DELETE]="Delete";


    s_key2symbol[SDLK_KP_0]="KeyPad_0";
    s_key2symbol[SDLK_KP_1]="KeyPad_1";
    s_key2symbol[SDLK_KP_2]="KeyPad_2";
    s_key2symbol[SDLK_KP_3]="KeyPad_3";
    s_key2symbol[SDLK_KP_4]="KeyPad_4";
    s_key2symbol[SDLK_KP_5]="KeyPad_5";
    s_key2symbol[SDLK_KP_6]="KeyPad_6";
    s_key2symbol[SDLK_KP_7]="KeyPad_7";
    s_key2symbol[SDLK_KP_8]="KeyPad_8";
    s_key2symbol[SDLK_KP_9]="KeyPad_9";
    s_key2symbol[SDLK_KP_PERIOD]="KeyPad_.";
    s_key2symbol[SDLK_KP_DIVIDE]="KeyPad_/";
    s_key2symbol[SDLK_KP_MULTIPLY]="KeyPad_*";
    s_key2symbol[SDLK_KP_MINUS]="KeyPad_-";
    s_key2symbol[SDLK_KP_PLUS]="KeyPad_+";
    s_key2symbol[SDLK_KP_ENTER]="KeyPad_Enter";
    s_key2symbol[SDLK_KP_EQUALS]="KeyPad_=";
    s_key2symbol[SDLK_UP]="Up";
    s_key2symbol[SDLK_DOWN]="Down";
    s_key2symbol[SDLK_RIGHT]="Right";
    s_key2symbol[SDLK_LEFT]="Left";
    s_key2symbol[SDLK_INSERT]="Insert";
    s_key2symbol[SDLK_HOME]="Home";
    s_key2symbol[SDLK_END]="End";
    s_key2symbol[SDLK_PAGEUP]="Prior";
    s_key2symbol[SDLK_PAGEDOWN]="Next";
    s_key2symbol[SDLK_F1]="F1";
    s_key2symbol[SDLK_F2]="F2";
    s_key2symbol[SDLK_F3]="F3";
    s_key2symbol[SDLK_F4]="F4";
    s_key2symbol[SDLK_F5]="F5";
    s_key2symbol[SDLK_F6]="F6";
    s_key2symbol[SDLK_F7]="F7";
    s_key2symbol[SDLK_F8]="F8";
    s_key2symbol[SDLK_F9]="F9";
    s_key2symbol[SDLK_F10]="F10";
    s_key2symbol[SDLK_F11]="F11";
    s_key2symbol[SDLK_F12]="F12";
    s_key2symbol[SDLK_F13]="F13";
    s_key2symbol[SDLK_F14]="F14";
    s_key2symbol[SDLK_F15]="F15";
    s_key2symbol[SDLK_NUMLOCKCLEAR]="Num_Lock";
    s_key2symbol[SDLK_CAPSLOCK]="Caps_Lock";
    s_key2symbol[SDLK_SCROLLLOCK]="Scroll_Lock";
    s_key2symbol[SDLK_RSHIFT]="Shift_R";
    s_key2symbol[SDLK_LSHIFT]="Shift_L";
    s_key2symbol[SDLK_RCTRL]="Control_R";
    s_key2symbol[SDLK_LCTRL]="Control_L";
    s_key2symbol[SDLK_RALT]="AltGr";
    s_key2symbol[SDLK_LALT]="Alt_L";
    s_key2symbol[SDLK_RGUI]="Meta_R";
    s_key2symbol[SDLK_LGUI]="Meta_L";
    s_key2symbol[SDLK_MODE]="Mode";
    s_key2symbol[SDLK_APPLICATION]="Compose";
    s_key2symbol[SDLK_HELP]="Help";
    s_key2symbol[SDLK_PRINTSCREEN]="Print";
    s_key2symbol[SDLK_SYSREQ]="SysRq";
    s_key2symbol[SDLK_PAUSE]="Break";
    s_key2symbol[SDLK_MENU]="Menu";
    s_key2symbol[SDLK_POWER]="Power";
#if 0
    s_key2symbol[SDLK_LSUPER]="Super_L";
    s_key2symbol[SDLK_RSUPER]="Super_R";
    s_key2symbol[SDLK_EURO]="€";
#endif
    s_key2symbol[SDLK_UNDO]="Undo";
  }
  std::string s = s_key2symbol[k];
  if(s.empty()) {
    const char*keyname = SDL_GetKeyName(k);
    s = keyname?keyname:"";
  }
  if(s.empty()) {
    s="<unknown>";
  }

  return s;
}

void gemsdl3window :: dispatch()
{
  if(!m_window) {
    return;
  }

  SDL_Event event;
  while (SDL_PollEvent(&event)) {
    Uint32 winid = 0;
    switch(event.type) {
    default:
      if (event.type >= SDL_EVENT_WINDOW_FIRST && event.type <= SDL_EVENT_WINDOW_LAST)
        winid = event.window.windowID;
      break;
    case SDL_EVENT_KEY_UP:
    case SDL_EVENT_KEY_DOWN:
      winid = event.key.windowID;
      break;
    case SDL_EVENT_TEXT_EDITING:
      winid = event.edit.windowID;
      break;
    case SDL_EVENT_TEXT_INPUT:
      winid = event.text.windowID;
      break;
    case SDL_EVENT_MOUSE_MOTION:
      winid = event.motion.windowID;
      break;
    case SDL_EVENT_MOUSE_BUTTON_UP:
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
      winid = event.button.windowID;
      break;
    case SDL_EVENT_MOUSE_WHEEL:
      winid = event.wheel.windowID;
      break;
    case SDL_EVENT_USER:
      winid = event.user.windowID;
      break;
    case SDL_EVENT_DROP_FILE:
    case SDL_EVENT_DROP_TEXT:
    case SDL_EVENT_DROP_BEGIN:
    case SDL_EVENT_DROP_COMPLETE:
      winid = event.drop.windowID;
    }
    if(winid) {
      auto it = s_windowmap.find(winid);
      if (it != s_windowmap.end()) {
        gemsdl3window*that = it->second;
        if(that) {
          that->dispatch(event);
        }
      }
    } else {
      /* dispatch to all windows(?) */
      for (auto it = s_windowmap.begin(); it != s_windowmap.end(); ++it) {
        gemsdl3window*that = it->second;
        if(that) {
          that->dispatch(event);
        }
      }
    }
  }
}

void gemsdl3window :: dispatch(SDL_Event&event)
{
#define PUSHATOM_F(atomlist, tmpatom, value) {        \
    SETFLOAT(&tmpatom, value);                        \
    atomlist.push_back(tmpatom);                      \
  }
#define PUSHATOM_S(atomlist, tmpatom, value) {        \
    SETSYMBOL(&tmpatom, gensym(value));               \
    atomlist.push_back(tmpatom);                      \
  }

  unsigned long devID=0;
  switch(event.type) {
  default: {
    std::vector<t_atom>alist;
    t_atom a;
    PUSHATOM_S(alist, a, "unknown");
    PUSHATOM_S(alist, a, "event");
    PUSHATOM_F(alist, a, event.type);
    info(alist);
  }
  break;
  case SDL_EVENT_WINDOW_SHOWN:
    info("visible", 1);
    break;
  case SDL_EVENT_WINDOW_HIDDEN:
    info("visible", 0);
    break;
  case SDL_EVENT_WINDOW_EXPOSED:
    info("window", "exposed");
    break;
  case SDL_EVENT_WINDOW_MOVED:
    position(event.window.data1, event.window.data2);
    break;
  case SDL_EVENT_WINDOW_RESIZED:
    /* nop: this event always follows the SIZE_CHANGED event */
    break;
  case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
    dimension(event.window.data1, event.window.data2);
    framebuffersize(event.window.data1, event.window.data2);
    break;
  case SDL_EVENT_WINDOW_MINIMIZED:
    info("window", "minimized");
    break;
  case SDL_EVENT_WINDOW_MAXIMIZED:
    info("window", "maximized");
    break;
  case SDL_EVENT_WINDOW_RESTORED:
    info("window", "restored");
    break;
  case SDL_EVENT_WINDOW_MOUSE_ENTER:
    entry(devID, 1); // "mouse" <devID> "entry" 1
    break;
  case SDL_EVENT_WINDOW_MOUSE_LEAVE:
    entry(devID, 0); // "mouse" <devID> "entry" 0
    break;
  case SDL_EVENT_WINDOW_FOCUS_GAINED:
    info("inputentry", 1);
    break;
  case SDL_EVENT_WINDOW_FOCUS_LOST:
    info("inputentry", 0);
    break;
  case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
    info("window", "close");
    break;
  case SDL_EVENT_WINDOW_HIT_TEST:
    //SDL_Log("Window %d has a special hit test", event.window.windowID);
    break;
  case SDL_EVENT_KEY_UP:
  case SDL_EVENT_KEY_DOWN:
    /* FIXME: event.key.repeat */
    key
    (
      /* SDL3 dropped event.key.which */
      devID
      , key2symbol(event.key.key)
      , event.key.scancode
      , event.key.down
    );
    break;
  case SDL_EVENT_MOUSE_MOTION:
    motion(event.motion.which, event.motion.x, event.motion.y);
    break;
  case SDL_EVENT_MOUSE_BUTTON_UP:
  case SDL_EVENT_MOUSE_BUTTON_DOWN:
    motion(event.button.which, event.button.x, event.button.y);
    button(event.button.which, event.button.button-SDL_BUTTON_LEFT,
           event.button.down);
    break;
  case SDL_EVENT_DROP_FILE: {
    case SDL_EVENT_DROP_TEXT:
    case SDL_EVENT_DROP_BEGIN:
    case SDL_EVENT_DROP_COMPLETE:
      const char*droptype = 0;
      switch(event.type) {
      case SDL_EVENT_DROP_TEXT:
        droptype = "text";
        break;
      case SDL_EVENT_DROP_BEGIN:
        droptype = "begin";
        break;
      case SDL_EVENT_DROP_COMPLETE:
        droptype = "end";
        break;
      default:
        droptype = "file";
        break;
      }
      const char*dropped = event.drop.data;
      std::vector<t_atom>alist;
      t_atom a;
      PUSHATOM_S(alist, a, "drop");
      PUSHATOM_S(alist, a, droptype);
      if(dropped) {
        PUSHATOM_S(alist, a, dropped);
      }
      info(alist);
    }
    break;
  case SDL_EVENT_QUIT:
    info("window", "destroy");
    break;
  case SDL_EVENT_FINGER_DOWN:
  case SDL_EVENT_FINGER_UP:
  case SDL_EVENT_FINGER_MOTION: {
    std::vector<t_atom>alist;
    t_atom a;
    const char*direction = "unknown";
    switch(event.type) {
    case SDL_EVENT_FINGER_DOWN:
      direction = "down";
      break;
    case SDL_EVENT_FINGER_UP:
      direction = "up";
      break;
    case SDL_EVENT_FINGER_MOTION:
      direction = "motion";
      break;
    default:
      break;
    }
    PUSHATOM_S(alist, a, "finger");
    PUSHATOM_F(alist, a, s_touchID[event.tfinger.touchID]);
    PUSHATOM_F(alist, a, s_fingerID[event.tfinger.fingerID]);
    PUSHATOM_S(alist, a, direction);

    PUSHATOM_F(alist, a, event.tfinger.x);
    PUSHATOM_F(alist, a, event.tfinger.y);
    PUSHATOM_F(alist, a, event.tfinger.pressure);
    info(alist);

    if(SDL_EVENT_FINGER_MOTION == event.type) {
      SETSYMBOL(&alist[3], gensym("relative_motion"));
      SETFLOAT (&alist[4], event.tfinger.dx);
      SETFLOAT (&alist[5], event.tfinger.dy);
      info(alist);
    }
  }
  break;
  }
}


/////////////////////////////////////////////////////////
// bufferMess
//
/////////////////////////////////////////////////////////
void gemsdl3window :: bufferMess(int buf)
{
  switch(buf) {
  case 1:
  case 2:
    m_buffer=buf;
    if(m_window) {
      post("changing buffer type will only effect newly created windows");
    }
    break;
  default:
    error("buffer can only be '1' (single) or '2' (double) buffered");
    break;
  }
}

/////////////////////////////////////////////////////////
// titleMess
//
/////////////////////////////////////////////////////////
void gemsdl3window :: titleMess(const std::string&s)
{
  m_title = s;
  if(m_window) {
    SDL_SetWindowTitle(m_window, m_title.c_str());
  }
}
/////////////////////////////////////////////////////////
// dimensionsMess
//
/////////////////////////////////////////////////////////
void gemsdl3window :: dimensionsMess(unsigned int width,
                                     unsigned int height)
{
  if (width < 1) {
    error("width must be greater than 0");
    return;
  }

  if (height < 1) {
    error ("height must be greater than 0");
    return;
  }
  m_width = width;
  m_height = height;
  if(m_window) {
    SDL_SetWindowSize(m_window, m_width, m_height);
  }
}
void gemsdl3window :: offsetMess(int x, int y)
{
  m_xoffset = x;
  m_yoffset = y;
  if(m_window) {
    SDL_SetWindowPosition(m_window, x, y);
  }
}
/////////////////////////////////////////////////////////
// fullscreenMess
//
/////////////////////////////////////////////////////////
void gemsdl3window :: fullscreenMess(int on)
{
  m_fullscreen = on;
  if(!m_window) {
    return;
  }
  if(!SDL_SetWindowFullscreen(m_window, m_fullscreen?SDL_WINDOW_FULLSCREEN:0)) {
    const char*errstr = SDL_GetError();
    error("fullscreen failed: %s", (errstr&&*errstr)?errstr:"unknown reason");
  }
}
void gemsdl3window :: borderMess(bool on)
{
  m_border = on;
  if(m_window) {
    SDL_SetWindowBordered(m_window, m_border?true:false);
  }
}
void gemsdl3window :: cursorMess(bool state)
{
  m_cursor=state;
  if(state)
    SDL_ShowCursor();
  else
    SDL_HideCursor();
}
void gemsdl3window :: topmostMess(bool state)
{
  if(m_window) {
    SDL_RaiseWindow(m_window);
  }
}
void gemsdl3window :: grabmouseMess(bool state)
{
  m_grabmouse = state;
  if(m_window) {
    SDL_SetWindowMouseGrab(m_window, state);
  }
}
void gemsdl3window :: relativemouseMess(bool state)
{
  m_relativemouse = state;
  if(m_window)
    SDL_SetWindowRelativeMouseMode(m_window, m_relativemouse);
}
void gemsdl3window :: opacityMess(float opacity)
{
  m_opacity = opacity;
  if(m_window) {
    SDL_SetWindowOpacity(m_window, m_opacity);
  }
}
void gemsdl3window :: userGestureMess(t_symbol*, int argc, t_atom*argv)
{
  error("user gesture recording/saving/restoring not implemented");
}

/////////////////////////////////////////////////////////
// createMess
//
/////////////////////////////////////////////////////////
bool gemsdl3window :: create(void)
{
  if(m_window) {
    error("window already made!");
    return false;
  }

  if ( SDL_InitSubSystem( SDL_INIT_VIDEO ) < 0 ) {
    error("could not (re)initialize SDL window infrastructure");
    return false;
  }

  Uint32 flags = SDL_WINDOW_OPENGL;
  flags |= SDL_WINDOW_RESIZABLE; /* Enable window resizing */
  flags |= SDL_WINDOW_MOUSE_GRABBED;
  if(m_fullscreen) {
    flags |= SDL_WINDOW_FULLSCREEN;
  }
  if(!m_border) {
    flags |= SDL_WINDOW_BORDERLESS;
  }

  /* get a SDL surface */
  SDL_PropertiesID props = SDL_CreateProperties();
  SDL_SetStringProperty(props, SDL_PROP_WINDOW_CREATE_TITLE_STRING, m_title.c_str());
  SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_X_NUMBER, m_xoffset);
  SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_Y_NUMBER, m_yoffset);
  SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_WIDTH_NUMBER, m_width);
  SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_HEIGHT_NUMBER, m_height);
  SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_FLAGS_NUMBER, flags);

  m_window = SDL_CreateWindowWithProperties(props);
  SDL_DestroyProperties(props);

  if(!m_window) {
    return false;
  }
  s_windowmap[SDL_GetWindowID(m_window)] = this;
  if(s_context) {
    if (SDL_GL_MakeCurrent(m_window, s_context)) {
      error("unable to make shared openGL context current: %s", SDL_GetError());
      destroyMess();
      return false;
    }
    SDL_GL_SetAttribute(SDL_GL_SHARE_WITH_CURRENT_CONTEXT, 1);
  }

  m_context = SDL_GL_CreateContext(m_window);
  SDL_GL_SetAttribute(SDL_GL_SHARE_WITH_CURRENT_CONTEXT, 0);


  if(!m_context) {
    error("unable to create OpenGL context: %s", SDL_GetError());
    destroyMess();
    return false;
  }

  if (!SDL_GL_MakeCurrent(m_window, m_context)) {
    error("unable to make OpenGL context current: %s", SDL_GetError());
    destroyMess();
    return false;
  }

  if(!createGemWindow()) {
    destroyMess();
    return false;
  }

  m_videoFlags = flags;

  SDL_DisableScreenSaver();
  SDL_RaiseWindow(m_window);
  SDL_CaptureMouse(true);
  grabmouseMess(m_grabmouse);
  relativemouseMess(m_relativemouse);
  opacityMess(m_opacity);
  dispatch();
  return true;
}
void gemsdl3window :: createMess(const std::string&)
{
  create();
}


/////////////////////////////////////////////////////////
// destroy window
//
/////////////////////////////////////////////////////////
void gemsdl3window :: destroy(void)
{
  destroyGemWindow();
  s_windowmap.erase(SDL_GetWindowID(m_window));
  if(m_window) {
    SDL_DestroyWindow(m_window);
  }
  m_window=NULL;
  info("window", "closed");
}
void gemsdl3window :: destroyMess(void)
{
  if(makeCurrent()) {
    if(m_context) {
      SDL_GL_DestroyContext(m_context);
    }
    if(s_context == m_context) {
      s_context = 0;
    }
    m_context = 0;
  }
  destroy();
  SDL_QuitSubSystem( SDL_INIT_VIDEO );
}


/////////////////////////////////////////////////////////
// static member function
//
/////////////////////////////////////////////////////////
void gemsdl3window :: obj_setupCallback(t_class *classPtr)
{
  CPPEXTERN_MSG1(classPtr, "topmost", topmostMess, bool);
  CPPEXTERN_MSG1(classPtr, "grabmouse", grabmouseMess, bool);
  CPPEXTERN_MSG1(classPtr, "relativemouse", relativemouseMess, bool);
  CPPEXTERN_MSG1(classPtr, "opacity", opacityMess, float);

  CPPEXTERN_MSG(classPtr, "usergesture", userGestureMess);
}
