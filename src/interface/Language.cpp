#include "Language.h"
#if defined(__APPLE__)
#include <CoreFoundation/CoreFoundation.h>
#elif defined(_WIN32)
#include <windows.h>
#else
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#endif

namespace astrotrails {
bool PrefersSpanish() {
#if defined(__APPLE__)
   auto languages=CFLocaleCopyPreferredLanguages();
   bool spanish=languages && CFArrayGetCount(languages)>0 &&
      CFStringHasPrefix(static_cast<CFStringRef>(CFArrayGetValueAtIndex(languages,0)),CFSTR("es"));
   if(languages)CFRelease(languages);
   return spanish;
#elif defined(_WIN32)
   return PRIMARYLANGID(GetUserDefaultUILanguage())==LANG_SPANISH;
#else
   for(auto name:{"LANGUAGE","LC_ALL","LC_MESSAGES","LANG"})
      if(auto value=std::getenv(name); value && *value)return std::strncmp(value,"es",2)==0;
   return false;
#endif
}
}
