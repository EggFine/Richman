#include "Narration.hpp"
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <sapi.h>
#endif

namespace rich {
Narration::~Narration() {
#ifdef _WIN32
    if (voice) static_cast<ISpVoice*>(voice)->Release();
    if (initialized) CoUninitialize();
#endif
}
void Narration::update(const std::string& text) {
#ifdef _WIN32
    if (text.empty()) return;
    if (text == "-") {
        if (voice && speaking)
            static_cast<ISpVoice*>(voice)->Speak(nullptr, SPF_PURGEBEFORESPEAK | SPF_ASYNC, nullptr);
        speaking = false;
        return;
    }
    if (!voice) {
        if (!initialized) initialized = SUCCEEDED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED));
        if (FAILED(CoCreateInstance(CLSID_SpVoice, nullptr, CLSCTX_INPROC_SERVER, IID_ISpVoice, &voice))) return;
    }
    wchar_t words[512]{};
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.c_str(), -1, words, 512)) return;
    speaking = SUCCEEDED(
        static_cast<ISpVoice*>(voice)->Speak(words, SPF_PURGEBEFORESPEAK | SPF_ASYNC | SPF_IS_NOT_XML, nullptr));
#else
    (void)text;
#endif
}
} // namespace rich
